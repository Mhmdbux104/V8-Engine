// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc/page-memory.h"

#include <algorithm>
#include <cstddef>

#include "src/base/macros.h"
#include "src/base/sanitizer/asan.h"
#include "src/heap/cppgc/memory.h"
#include "src/heap/cppgc/platform.h"

namespace cppgc {
namespace internal {

namespace {

V8_WARN_UNUSED_RESULT bool TryUnprotect(PageAllocator& allocator,
                                        const PageMemory& page_memory) {
  if (SupportsCommittingGuardPages(allocator)) {
    return allocator.SetPermissions(page_memory.writeable_region().base(),
                                    page_memory.writeable_region().size(),
                                    PageAllocator::Permission::kReadWrite);
  }
  // No protection using guard pages in case the allocator cannot commit at
  // the required granularity. Only protect if the allocator supports
  // committing at that granularity.
  //
  // The allocator needs to support committing the overall range.
  CHECK_EQ(0u,
           page_memory.overall_region().size() % allocator.CommitPageSize());
  return allocator.SetPermissions(page_memory.overall_region().base(),
                                  page_memory.overall_region().size(),
                                  PageAllocator::Permission::kReadWrite);
}

V8_WARN_UNUSED_RESULT bool TryProtect(PageAllocator& allocator,
                                      const PageMemory& page_memory) {
  if (SupportsCommittingGuardPages(allocator)) {
    // Swap the same region, providing the OS with a chance for fast lookup and
    // change.
    return allocator.SetPermissions(page_memory.writeable_region().base(),
                                    page_memory.writeable_region().size(),
                                    PageAllocator::Permission::kNoAccess);
  }
  // See Unprotect().
  CHECK_EQ(0u,
           page_memory.overall_region().size() % allocator.CommitPageSize());
  return allocator.SetPermissions(page_memory.overall_region().base(),
                                  page_memory.overall_region().size(),
                                  PageAllocator::Permission::kNoAccess);
}

v8::base::Optional<MemoryRegion> ReserveMemoryRegion(PageAllocator& allocator,
                                                     size_t allocation_size) {
  void* region_memory =
      allocator.AllocatePages(nullptr, allocation_size, kPageSize,
                              PageAllocator::Permission::kNoAccess);
  if (!region_memory) {
    return v8::base::nullopt;
  }
  const MemoryRegion reserved_region(static_cast<Address>(region_memory),
                                     allocation_size);
  DCHECK_EQ(reserved_region.base() + allocation_size, reserved_region.end());
  return reserved_region;
}

void FreeMemoryRegion(PageAllocator& allocator,
                      const MemoryRegion& reserved_region) {
  // Make sure pages returned to OS are unpoisoned.
  ASAN_UNPOISON_MEMORY_REGION(reserved_region.base(), reserved_region.size());
  allocator.FreePages(reserved_region.base(), reserved_region.size());
}

std::unique_ptr<PageMemoryRegion> CreateNormalPageMemoryRegion(
    PageAllocator& allocator) {
  DCHECK_EQ(0u, kPageSize % allocator.AllocatePageSize());
  const auto region = ReserveMemoryRegion(allocator, kPageSize);
  if (!region) return {};
  auto result = std::unique_ptr<PageMemoryRegion>(
      new PageMemoryRegion(allocator, *region));
  return result;
}

std::unique_ptr<PageMemoryRegion> CreateLargePageMemoryRegion(
    PageAllocator& allocator, size_t length) {
  const auto region = ReserveMemoryRegion(
      allocator,
      RoundUp(length + 2 * kGuardPageSize, allocator.AllocatePageSize()));
  if (!region) return {};
  auto result = std::unique_ptr<PageMemoryRegion>(
      new PageMemoryRegion(allocator, *region));
  return result;
}

}  // namespace

PageMemoryRegion::PageMemoryRegion(PageAllocator& allocator,
                                   MemoryRegion reserved_region)
    : allocator_(allocator), reserved_region_(reserved_region) {}

PageMemoryRegion::~PageMemoryRegion() {
  FreeMemoryRegion(allocator_, reserved_region());
}

void PageMemoryRegion::UnprotectForTesting() {
  CHECK(TryUnprotect(allocator_, GetPageMemory()));
}

PageMemoryRegionTree::PageMemoryRegionTree() = default;

PageMemoryRegionTree::~PageMemoryRegionTree() = default;

void PageMemoryRegionTree::Add(PageMemoryRegion* region) {
  DCHECK(region);
  auto result = set_.emplace(region->reserved_region().base(), region);
  USE(result);
  DCHECK(result.second);
}

void PageMemoryRegionTree::Remove(PageMemoryRegion* region) {
  DCHECK(region);
  auto size = set_.erase(region->reserved_region().base());
  USE(size);
  DCHECK_EQ(1u, size);
}

NormalPageMemoryPool::NormalPageMemoryPool(PageAllocator& allocator,
                                           size_t pool_capacity)
    : page_allocator_(allocator), primary_pool_capacity_(pool_capacity) {
  primary_pool_.reserve(pool_capacity);
}

void NormalPageMemoryPool::Add(PageMemoryRegion* pmr) {
  DCHECK_NOT_NULL(pmr);
  DCHECK_EQ(pmr->GetPageMemory().overall_region().size(), kPageSize);
  // Try adding `pmr` into the primary page pool, if there is enough room.
  if (primary_pool_.size() < primary_pool_capacity_) {
    // Oilpan requires the pages to be zero-initialized.
    {
      void* base = pmr->GetPageMemory().writeable_region().base();
      const size_t size = pmr->GetPageMemory().writeable_region().size();
      AsanUnpoisonScope unpoison_for_memset(base, size);
      std::memset(base, 0, size);
    }
    primary_pool_.push_back(pmr);
  } else {
    // Otherwise, add to the backup pool.
    CHECK(TryProtect(page_allocator_, pmr->GetPageMemory()));
    backup_pool_.push_back(pmr);
  }
}

PageMemoryRegion* NormalPageMemoryPool::Take() {
  // Try allocating a pmr from the primary pool.
  if (!primary_pool_.empty()) {
    auto* result = primary_pool_.back();
    DCHECK_NOT_NULL(result);
    primary_pool_.pop_back();
    void* base = result->GetPageMemory().writeable_region().base();
    const size_t size = result->GetPageMemory().writeable_region().size();
    ASAN_UNPOISON_MEMORY_REGION(base, size);
#if DEBUG
    CheckMemoryIsZero(base, size);
#endif
    return result;
  }
  // Otherwise, try allocating from the backup pool.
  if (!backup_pool_.empty()) {
    auto* result = backup_pool_.back();
    DCHECK_NOT_NULL(result);
    backup_pool_.pop_back();
    CHECK(TryUnprotect(page_allocator_, result->GetPageMemory()));
    return result;
  }
  return nullptr;
}

void NormalPageMemoryPool::RefillPrimaryPoolFromBackupPool() {
  while (!backup_pool_.empty() &&
         primary_pool_.size() < primary_pool_capacity_) {
    auto* pmr = backup_pool_.back();
    DCHECK_NOT_NULL(pmr);
    backup_pool_.pop_back();
    CHECK(TryUnprotect(page_allocator_, pmr->GetPageMemory()));
#if DEBUG
    CheckMemoryIsZero(pmr->GetPageMemory().writeable_region().base(),
                      pmr->GetPageMemory().writeable_region().size());
#endif
    primary_pool_.push_back(pmr);
  }
}

void NormalPageMemoryPool::ReconfigureCapacityAndRefillThePool(
    size_t new_capacity) {
  const auto old_capacity = std::exchange(primary_pool_capacity_, new_capacity);
  if (new_capacity >= old_capacity) {
    primary_pool_.reserve(new_capacity);
    RefillPrimaryPoolFromBackupPool();
    return;
  }
  if (new_capacity > primary_pool_.size()) {
    // Just refill the primary pool.
    RefillPrimaryPoolFromBackupPool();
    return;
  }
  // Otherwise, shrink the primary pool and move the pages into the backup pool.
  size_t to_steal = primary_pool_.size() - new_capacity;
  while (to_steal--) {
    auto* pmr = primary_pool_.back();
    DCHECK_NOT_NULL(pmr);
    primary_pool_.pop_back();
    CHECK(TryProtect(page_allocator_, pmr->GetPageMemory()));
    backup_pool_.push_back(pmr);
  }
}

PageBackend::PageBackend(PageAllocator& normal_page_allocator,
                         PageAllocator& large_page_allocator, size_t pool_size)
    : normal_page_allocator_(normal_page_allocator),
      large_page_allocator_(large_page_allocator),
      page_pool_(normal_page_allocator_, pool_size) {}

PageBackend::~PageBackend() = default;

Address PageBackend::TryAllocateNormalPageMemory() {
  v8::base::MutexGuard guard(&mutex_);
  if (PageMemoryRegion* cached = page_pool_.Take()) {
    const auto writeable_region = cached->GetPageMemory().writeable_region();
    DCHECK_NE(normal_page_memory_regions_.end(),
              normal_page_memory_regions_.find(cached));
    page_memory_region_tree_.Add(cached);
    return writeable_region.base();
  }
  auto pmr = CreateNormalPageMemoryRegion(normal_page_allocator_);
  if (!pmr) {
    return nullptr;
  }
  const PageMemory pm = pmr->GetPageMemory();
  if (V8_LIKELY(TryUnprotect(normal_page_allocator_, pm))) {
    page_memory_region_tree_.Add(pmr.get());
    normal_page_memory_regions_.emplace(pmr.get(), std::move(pmr));
    return pm.writeable_region().base();
  }
  return nullptr;
}

void PageBackend::FreeNormalPageMemory(Address writeable_base) {
  v8::base::MutexGuard guard(&mutex_);
  auto* pmr = page_memory_region_tree_.Lookup(writeable_base);
  DCHECK_NOT_NULL(pmr);
  page_pool_.Add(pmr);
  page_memory_region_tree_.Remove(pmr);
}

Address PageBackend::TryAllocateLargePageMemory(size_t size) {
  v8::base::MutexGuard guard(&mutex_);
  auto pmr = CreateLargePageMemoryRegion(large_page_allocator_, size);
  if (!pmr) {
    return nullptr;
  }
  const PageMemory pm = pmr->GetPageMemory();
  if (V8_LIKELY(TryUnprotect(large_page_allocator_, pm))) {
    page_memory_region_tree_.Add(pmr.get());
    large_page_memory_regions_.emplace(pmr.get(), std::move(pmr));
    return pm.writeable_region().base();
  }
  return nullptr;
}

void PageBackend::FreeLargePageMemory(Address writeable_base) {
  v8::base::MutexGuard guard(&mutex_);
  PageMemoryRegion* pmr = page_memory_region_tree_.Lookup(writeable_base);
  page_memory_region_tree_.Remove(pmr);
  auto size = large_page_memory_regions_.erase(pmr);
  USE(size);
  DCHECK_EQ(1u, size);
}

void PageBackend::ReconfigurePagePoolCapacity() {
  // We want the pool size to be 20% of all allocated memory.
  static constexpr double kPooledPagesRatio = 0.2;
  static constexpr size_t kPoolMinimalSize = 32;

  const size_t pages_in_pool = page_pool_.pooled();
  const size_t all_allocated_pages = normal_page_memory_regions_.size();
  DCHECK_GE(all_allocated_pages, pages_in_pool);

  const size_t used_pages = all_allocated_pages - pages_in_pool;
  const size_t new_pool_size = std::max(
      static_cast<size_t>(used_pages * kPooledPagesRatio), kPoolMinimalSize);

  page_pool_.ReconfigureCapacityAndRefillThePool(new_pool_size);
}

}  // namespace internal
}  // namespace cppgc
