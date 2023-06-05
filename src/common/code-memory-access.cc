// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/common/code-memory-access-inl.h"
#include "src/utils/allocation.h"

namespace v8 {
namespace internal {

ThreadIsolation::TrustedData ThreadIsolation::trusted_data_;
ThreadIsolation::UntrustedData ThreadIsolation::untrusted_data_;

#if V8_HAS_PTHREAD_JIT_WRITE_PROTECT || V8_HAS_PKU_JIT_WRITE_PROTECT
thread_local int RwxMemoryWriteScope::code_space_write_nesting_level_ = 0;
#endif  // V8_HAS_PTHREAD_JIT_WRITE_PROTECT || V8_HAS_PKU_JIT_WRITE_PROTECT

#if V8_HAS_PKU_JIT_WRITE_PROTECT

bool RwxMemoryWriteScope::IsPKUWritable() {
  DCHECK(ThreadIsolation::initialized());
  return base::MemoryProtectionKey::GetKeyPermission(ThreadIsolation::pkey()) ==
         base::MemoryProtectionKey::kNoRestrictions;
}

void RwxMemoryWriteScope::SetDefaultPermissionsForSignalHandler() {
  DCHECK(ThreadIsolation::initialized());
  if (!RwxMemoryWriteScope::IsSupportedUntrusted()) return;
  base::MemoryProtectionKey::SetPermissionsForKey(
      ThreadIsolation::untrusted_pkey(),
      base::MemoryProtectionKey::kDisableWrite);
}

#endif  // V8_HAS_PKU_JIT_WRITE_PROTECT

RwxMemoryWriteScopeForTesting::RwxMemoryWriteScopeForTesting()
    : RwxMemoryWriteScope("For Testing") {}

RwxMemoryWriteScopeForTesting::~RwxMemoryWriteScopeForTesting() {}

// static
bool ThreadIsolation::Enabled() { return allocator() != nullptr; }

// static
template <class T, typename... Args>
void ThreadIsolation::ConstructNew(T** ptr, Args&&... args) {
  *ptr = reinterpret_cast<T*>(trusted_data_.allocator->Allocate(sizeof(T)));
  if (!*ptr) return;
  new (*ptr) T(std::forward<Args>(args)...);
}

// static
void ThreadIsolation::Initialize(
    ThreadIsolatedAllocator* thread_isolated_allocator) {
#if DEBUG
  untrusted_data_.initialized = true;
#endif

  if (!thread_isolated_allocator) {
    return;
  }

  if (v8_flags.jitless) {
    return;
  }

#if V8_HAS_PKU_JIT_WRITE_PROTECT
  if (!base::MemoryProtectionKey::InitializeMemoryProtectionKeySupport()) {
    return;
  }
#endif

  // Check that our compile time assumed page size that we use for padding was
  // large enough.
  CHECK_GE(THREAD_ISOLATION_ALIGN_SZ,
           GetPlatformPageAllocator()->CommitPageSize());

  trusted_data_.allocator = thread_isolated_allocator;

#if V8_HAS_PKU_JIT_WRITE_PROTECT
  trusted_data_.pkey = trusted_data_.allocator->Pkey();
  untrusted_data_.pkey = trusted_data_.pkey;

  {
    RwxMemoryWriteScope write_scope("Initialize thread isolation.");
    ConstructNew(&trusted_data_.jit_regions_mutex_);
    ConstructNew(&trusted_data_.jit_regions_);
  }

  base::MemoryProtectionKey::SetPermissionsAndKey(
      {reinterpret_cast<Address>(&trusted_data_), sizeof(trusted_data_)},
      v8::PageAllocator::Permission::kRead, trusted_data_.pkey);
#endif
}

// TODO(sroettger): use checked math

// static
JitPage& ThreadIsolation::JitPageFromAddressLocked(Address addr) {
  // Find an entry in the map with key > addr
  auto it = trusted_data_.jit_regions_->upper_bound(addr);

  // The previous region should contain our object.
  CHECK_NE(it, trusted_data_.jit_regions_->begin());
  it--;

  // Check that the object is actually inside the region.
  Address prev_addr = it->first;
  JitPage& prev_region = it->second;
  Address offset = addr - prev_addr;
  CHECK_GT(prev_region.Size(), offset);

  return prev_region;
}

namespace {

template <class T>
void CheckForMapOverlap(const T& map, Address addr, size_t size) {
  // Find an entry in the map with key > addr
  auto it = map.upper_bound(addr);
  bool is_begin = it == map.begin();
  bool is_end = it == map.end();

  // Check for overlap with the next entry
  if (!is_end) {
    Address next_addr = it->first;
    Address offset = next_addr - addr;
    CHECK_LE(size, offset);
  }

  // Check the previous entry for overlap
  if (!is_begin) {
    it--;
    Address prev_addr = it->first;
    const typename T::value_type::second_type& prev_region = it->second;
    Address offset = addr - prev_addr;
    CHECK_LE(prev_region.Size(), offset);
  }
}

}  // namespace

void JitPage::RegisterAllocation(Address addr, size_t size) {
  Address offset = addr - address_;
  Address end_offset = offset + size;
  CHECK_GT(size_, offset);
  CHECK_GT(size_, end_offset);

  CheckForMapOverlap(allocations_, addr, size);
  allocations_.emplace(addr, JitAllocation(size));
}

void JitPage::UnregisterAllocation(Address addr) {
  CHECK_EQ(allocations_.erase(addr), 1);
}

void JitPage::UnregisterAllocationsExcept(const std::vector<Address>& keep) {
  allocation_map_t keep_allocations;
  auto keep_iterator = keep.begin();
  for (const auto allocation : allocations_) {
    if (keep_iterator == keep.end()) break;
    if (allocation.first == *keep_iterator) {
      keep_allocations.emplace_hint(keep_allocations.end(), allocation.first,
                                    allocation.second);
      keep_iterator++;
    }
  }
  CHECK_EQ(keep_iterator, keep.end());
  allocations_.swap(keep_allocations);
}

void JitPage::UnregisterAllAllocations() { allocations_.clear(); }

// static
bool ThreadIsolation::RegisterJitPageAndMakeExecutable(Address address,
                                                       size_t size) {
  DCHECK(Enabled());

  RwxMemoryWriteScope write_scope("Adding new executable memory.");

  // TODO(sroettger): need to make sure that the memory is zero-initialized.
  // maybe map over it with MAP_FIXED, or call MADV_DONTNEED, or fall back to
  // memset.

  {
    base::MutexGuard guard(trusted_data_.jit_regions_mutex_);
    CheckForMapOverlap(*trusted_data_.jit_regions_, address, size);
    trusted_data_.jit_regions_->emplace(address, JitPage(address, size));
  }

#if V8_HAS_PKU_JIT_WRITE_PROTECT
  bool ret = base::MemoryProtectionKey::SetPermissionsAndKey(
      {address, size}, PageAllocator::Permission::kReadWriteExecute, pkey());
  if (!ret) return false;

  return true;
#else   // V8_HAS_PKU_JIT_WRITE_PROTECT
  UNREACHABLE();
#endif  // V8_HAS_PKU_JIT_WRITE_PROTECT
}

void ThreadIsolation::UnregisterJitPage(Address address) {
  if (!Enabled()) return;

  RwxMemoryWriteScope write_scope("Removing executable memory.");
  base::MutexGuard guard(trusted_data_.jit_regions_mutex_);
  // TODO(sroettger): make sure it's not in use before deleting it.
  CHECK_EQ(trusted_data_.jit_regions_->erase(address), 1);
}

void ThreadIsolation::RegisterJitAllocation(Address addr, size_t size) {
  if (!Enabled()) return;
  base::MutexGuard guard(trusted_data_.jit_regions_mutex_);
  JitPageFromAddressLocked(addr).RegisterAllocation(addr, size);
}

// static
void ThreadIsolation::UnregisterJitAllocationsInPageExcept(
    Address addr, const std::vector<Address>& keep) {
  if (!Enabled()) return;
  base::MutexGuard guard(trusted_data_.jit_regions_mutex_);

  // TODO(sroettger): does this need a nested lock to avoid contention?
  //       * lock jit_regions_mutex_
  //       * lookup jit_region (need to make sure addr can't change)
  //       * lock jit_region (should never clash, only for security)
  //       * unlock jit_regions_mutex_
  //       * process
  //       * unlock jit_region
  JitPageFromAddressLocked(addr).UnregisterAllocationsExcept(keep);
}

#if DEBUG

// static
void ThreadIsolation::CheckTrackedMemoryEmpty() {
  if (!Enabled()) return;
  DCHECK(trusted_data_.jit_regions_->empty());
}

#endif  // DEBUG

// static
template <class T>
ThreadIsolatedStlAllocator<T>::value_type*
ThreadIsolatedStlAllocator<T>::allocate(size_t n) {
  return reinterpret_cast<value_type*>(
      ThreadIsolation::allocator()->Allocate(n * sizeof(value_type)));
}

// static
template <class T>
void ThreadIsolatedStlAllocator<T>::deallocate(value_type* ptr, size_t n) {
  ThreadIsolation::allocator()->Free(ptr);
}

}  // namespace internal
}  // namespace v8
