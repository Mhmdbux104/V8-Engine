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

NormalPageMemoryPool::NormalPageMemoryPool(size_t pool_capacity)
    : pool_(pool_capacity) {}

PageMemoryRegion* NormalPageMemoryPool::Add(PageMemoryRegion* pmr) {
  return AddImpl(pmr, ZeroOutPage::kYes);
}

PageMemoryRegion* NormalPageMemoryPool::AddImpl(PageMemoryRegion* pmr,
                                                ZeroOutPage zero_out) {
  DCHECK_EQ(pmr->GetPageMemory().overall_region().size(), kPageSize);
  if (pool_.empty()) {
    DCHECK_EQ(current_index_, 0u);
    return nullptr;
  }
  DCHECK_LT(current_index_, pool_.size());
  PageMemoryRegion* to_be_evicted = pool_[current_index_];
  if (to_be_evicted) {
    DCHECK(std::none_of(pool_.begin(), pool_.end(),
                        [](auto* page) { return page == nullptr; }));
  }
  pool_[current_index_] = pmr;
  current_index_ = (current_index_ + 1) % pool_.size();
  // Oilpan requires the pages to be zero-initialized.
  std::memset(pmr->GetPageMemory().writeable_region().base(), 0,
              pmr->GetPageMemory().writeable_region().size());
  if (!to_be_evicted) {
    ++available_;
    DCHECK_LT(available_, pool_.size());
  }
  return to_be_evicted;
}

PageMemoryRegion* NormalPageMemoryPool::Take() {
  if (pool_.empty()) {
    DCHECK_EQ(current_index_, 0u);
    return nullptr;
  }
  DCHECK_LT(current_index_, pool_.size());
  const size_t last_allocated = (current_index_ - 1) % pool_.size();
  PageMemoryRegion* result = pool_[last_allocated];
  if (!result) {
    DCHECK(std::all_of(pool_.begin(), pool_.end(),
                       [](auto* page) { return page == nullptr; }));
    return nullptr;
  }
#if DEBUG
  CheckMemoryIsZero(result->GetPageMemory().writeable_region().base(),
                    result->GetPageMemory().writeable_region().size());
#endif
  pool_[last_allocated] = nullptr;
  current_index_ = last_allocated;
  DCHECK_GT(available_, 0u);
  --available_;
  return result;
}

std::vector<PageMemoryRegion*> NormalPageMemoryPool::ReconfigureCapacity(
    size_t new_size) {
  // Prepare the reconfigured temporary pool.
  NormalPageMemoryPool temp_pool(new_size);
  for (auto* pmr = Take(); pmr && new_size; --new_size, pmr = Take()) {
    temp_pool.AddImpl(pmr, ZeroOutPage::kNo);
  }
  // Move the remaining pages to the list of to-be-evicted pages.
  std::vector<PageMemoryRegion*> to_be_evicted;
  while (auto* pmr = Take()) {
    to_be_evicted.push_back(pmr);
  }
  *this = std::move(temp_pool);
  return to_be_evicted;
}

PageBackend::PageBackend(PageAllocator& normal_page_allocator,
                         PageAllocator& large_page_allocator, size_t pool_size)
    : normal_page_allocator_(normal_page_allocator),
      large_page_allocator_(large_page_allocator),
      page_pool_(pool_size) {}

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
  if (auto* old_pmr = page_pool_.Add(pmr)) {
    auto size = normal_page_memory_regions_.erase(old_pmr);
    USE(size);
    DCHECK_EQ(1u, size);
  }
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
  // We want the pool size to be 10% of all allocated memory.
  static constexpr double kPooledPagesRatio = 0.1;

  const size_t pages_in_pool = page_pool_.available();
  const size_t all_allocated_pages = normal_page_memory_regions_.size();
  DCHECK_GE(all_allocated_pages, pages_in_pool);

  const size_t used_pages = all_allocated_pages - pages_in_pool;
  const size_t new_pool_size =
      static_cast<size_t>(used_pages * kPooledPagesRatio);

  auto pmrs_to_evict = page_pool_.ReconfigureCapacity(new_pool_size);
  for (auto* pmr_to_evict : pmrs_to_evict) {
    DCHECK_NULL(page_memory_region_tree_.Lookup(
        pmr_to_evict->reserved_region().base()));
    auto size = normal_page_memory_regions_.erase(pmr_to_evict);
    USE(size);
    DCHECK_EQ(1u, size);
  }
}

}  // namespace internal
}  // namespace cppgc
