// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <limits>

#include "src/counters.h"
#include "src/heap/heap-inl.h"
#include "src/objects-inl.h"
#include "src/objects/js-array-buffer-inl.h"
#include "src/wasm/wasm-engine.h"
#include "src/wasm/wasm-limits.h"
#include "src/wasm/wasm-memory.h"
#include "src/wasm/wasm-module.h"

namespace v8 {
namespace internal {
namespace wasm {

namespace {

constexpr size_t kNegativeGuardSize = 1u << 31;  // 2GiB

void AddAllocationStatusSample(Isolate* isolate,
                               WasmMemoryTracker::AllocationStatus status) {
  isolate->counters()->wasm_memory_allocation_result()->AddSample(
      static_cast<int>(status));
}

size_t GetAllocationLength(uint32_t size, bool require_full_guard_regions) {
  if (require_full_guard_regions) {
    return RoundUp(kWasmMaxHeapOffset + kNegativeGuardSize, CommitPageSize());
  } else {
    return RoundUp(
        base::bits::RoundUpToPowerOfTwo32(static_cast<uint32_t>(size)),
        kWasmPageSize);
  }
}

void* TryAllocateBackingStore(WasmMemoryTracker* memory_tracker, Heap* heap,
                              size_t size, size_t max_size,
                              void** allocation_base,
                              size_t* allocation_length) {
  using AllocationStatus = WasmMemoryTracker::AllocationStatus;
#if V8_TARGET_ARCH_64_BIT
  bool require_full_guard_regions = true;
#else
  bool require_full_guard_regions = false;
#endif
  // Let the WasmMemoryTracker know we are going to reserve a bunch of
  // address space.
  // Try up to three times; getting rid of dead JSArrayBuffer allocations might
  // require two GCs because the first GC maybe incremental and may have
  // floating garbage.
  static constexpr int kAllocationRetries = 2;
  // TODO(7881): do not use static_cast<uint32_t>() here
  uint32_t reservation_size =
      static_cast<uint32_t>((max_size > size) ? max_size : size);
  // TODO(8898): Cleanup the allocation retry flow
  bool did_retry = false;
  for (int trial = 0;; ++trial) {
    // For guard regions, we always allocate the largest possible offset into
    // the heap, so the addressable memory after the guard page can be made
    // inaccessible.
    //
    // To protect against 32-bit integer overflow issues, we also protect the
    // 2GiB before the valid part of the memory buffer.
    *allocation_length =
        GetAllocationLength(reservation_size, require_full_guard_regions);
    DCHECK_GE(*allocation_length, size);
    DCHECK_GE(*allocation_length, kWasmPageSize);

    auto limit = require_full_guard_regions ? WasmMemoryTracker::kSoftLimit
                                            : WasmMemoryTracker::kHardLimit;
    if (memory_tracker->ReserveAddressSpace(*allocation_length, limit)) break;

    did_retry = true;
    // After first and second GC: retry.
    if (trial == kAllocationRetries) {
      // Always reset reservation_size to initial size so that at least the
      // initial size can be allocated if maximum size reservation is not
      // possible.
      reservation_size = static_cast<uint32_t>(size);

      // If we fail to allocate guard regions and the fallback is enabled, then
      // retry without full guard regions.
      if (require_full_guard_regions && FLAG_wasm_trap_handler_fallback) {
        require_full_guard_regions = false;
        --trial;  // one more try.
        continue;
      }
      // We are over the address space limit. Fail.
      //
      // When running under the correctness fuzzer (i.e.
      // --abort-on-stack-or-string-length-overflow is preset), we crash
      // instead so it is not incorrectly reported as a correctness
      // violation. See https://crbug.com/828293#c4
      if (FLAG_abort_on_stack_or_string_length_overflow) {
        FATAL("could not allocate wasm memory");
      }
      AddAllocationStatusSample(
          heap->isolate(), AllocationStatus::kAddressSpaceLimitReachedFailure);
      return nullptr;
    }
    // Collect garbage and retry.
    heap->MemoryPressureNotification(MemoryPressureLevel::kCritical, true);
  }

  // The Reserve makes the whole region inaccessible by default.
  DCHECK_NULL(*allocation_base);
  for (int trial = 0;; ++trial) {
    *allocation_base =
        AllocatePages(GetPlatformPageAllocator(), nullptr, *allocation_length,
                      kWasmPageSize, PageAllocator::kNoAccess);
    if (*allocation_base != nullptr) break;
    if (trial == kAllocationRetries) {
      memory_tracker->ReleaseReservation(*allocation_length);
      AddAllocationStatusSample(heap->isolate(),
                                AllocationStatus::kOtherFailure);
      return nullptr;
    }
    heap->MemoryPressureNotification(MemoryPressureLevel::kCritical, true);
  }
  byte* memory = reinterpret_cast<byte*>(*allocation_base);
  if (require_full_guard_regions) {
    memory += kNegativeGuardSize;
  }

  // Make the part we care about accessible.
  if (size > 0) {
    bool result =
        SetPermissions(GetPlatformPageAllocator(), memory,
                       RoundUp(size, kWasmPageSize), PageAllocator::kReadWrite);
    // SetPermissions commits the extra memory, which may put us over the
    // process memory limit. If so, report this as an OOM.
    if (!result) {
      V8::FatalProcessOutOfMemory(nullptr, "TryAllocateBackingStore");
    }
  }

  memory_tracker->RegisterAllocation(heap->isolate(), *allocation_base,
                                     *allocation_length, memory, size);
  AddAllocationStatusSample(heap->isolate(),
                            did_retry ? AllocationStatus::kSuccessAfterRetry
                                      : AllocationStatus::kSuccess);
  return memory;
}

#if V8_TARGET_ARCH_MIPS64
// MIPS64 has a user space of 2^40 bytes on most processors,
// address space limits needs to be smaller.
constexpr size_t kAddressSpaceSoftLimit = 0x2100000000L;  // 132 GiB
constexpr size_t kAddressSpaceHardLimit = 0x4000000000L;  // 256 GiB
#elif V8_TARGET_ARCH_64_BIT
constexpr size_t kAddressSpaceSoftLimit = 0x6000000000L;   // 384 GiB
constexpr size_t kAddressSpaceHardLimit = 0x10100000000L;  // 1 TiB + 4 GiB
#else
constexpr size_t kAddressSpaceSoftLimit = 0x90000000;  // 2 GiB + 256 MiB
constexpr size_t kAddressSpaceHardLimit = 0xC0000000;  // 3 GiB
#endif

}  // namespace

WasmMemoryTracker::~WasmMemoryTracker() {
  // All reserved address space should be released before the allocation tracker
  // is destroyed.
  DCHECK_EQ(reserved_address_space_, 0u);
  DCHECK_EQ(allocated_address_space_, 0u);
  DCHECK(allocations_.empty());
  DCHECK(shared_allocations_.empty());
}

void* WasmMemoryTracker::TryAllocateBackingStoreForTesting(
    Heap* heap, size_t size, void** allocation_base,
    size_t* allocation_length) {
  return TryAllocateBackingStore(this, heap, size, size, allocation_base,
                                 allocation_length);
}

void WasmMemoryTracker::FreeBackingStoreForTesting(base::AddressRegion memory,
                                                   void* buffer_start) {
  ReleaseAllocation(nullptr, buffer_start);
  CHECK(FreePages(GetPlatformPageAllocator(),
                  reinterpret_cast<void*>(memory.begin()), memory.size()));
}

bool WasmMemoryTracker::ReserveAddressSpace(size_t num_bytes,
                                            ReservationLimit limit) {
  size_t reservation_limit =
      limit == kSoftLimit ? kAddressSpaceSoftLimit : kAddressSpaceHardLimit;
  while (true) {
    size_t old_count = reserved_address_space_.load();
    if (old_count > reservation_limit) return false;
    if (reservation_limit - old_count < num_bytes) return false;
    if (reserved_address_space_.compare_exchange_weak(old_count,
                                                      old_count + num_bytes)) {
      return true;
    }
  }
}

void WasmMemoryTracker::ReleaseReservation(size_t num_bytes) {
  size_t const old_reserved = reserved_address_space_.fetch_sub(num_bytes);
  USE(old_reserved);
  DCHECK_LE(num_bytes, old_reserved);
}

void WasmMemoryTracker::RegisterAllocation(Isolate* isolate,
                                           void* allocation_base,
                                           size_t allocation_length,
                                           void* buffer_start,
                                           size_t buffer_length) {
  base::MutexGuard scope_lock(&mutex_);

  allocated_address_space_ += allocation_length;
  AddAddressSpaceSample(isolate);

  allocations_.emplace(buffer_start,
                       AllocationData{allocation_base, allocation_length,
                                      buffer_start, buffer_length});
}

WasmMemoryTracker::AllocationData WasmMemoryTracker::ReleaseAllocation(
    Isolate* isolate, const void* buffer_start) {
  base::MutexGuard scope_lock(&mutex_);
  auto shared_result = shared_allocations_.find(buffer_start);
  if (shared_result != shared_allocations_.end()) {
    shared_allocations_.erase(shared_result);
  }

  auto find_result = allocations_.find(buffer_start);
  CHECK_NE(find_result, allocations_.end());
  if (find_result != allocations_.end()) {
    size_t num_bytes = find_result->second.allocation_length;
    DCHECK_LE(num_bytes, reserved_address_space_);
    DCHECK_LE(num_bytes, allocated_address_space_);
    reserved_address_space_ -= num_bytes;
    allocated_address_space_ -= num_bytes;
    // ReleaseAllocation might be called with a nullptr as isolate if the
    // embedder is releasing the allocation and not a specific isolate. This
    // happens if the allocation was shared between multiple isolates (threads).
    if (isolate) AddAddressSpaceSample(isolate);

    AllocationData allocation_data = find_result->second;
    allocations_.erase(find_result);
    return allocation_data;
  }
  UNREACHABLE();
}

const WasmMemoryTracker::AllocationData* WasmMemoryTracker::FindAllocationData(
    const void* buffer_start) {
  base::MutexGuard scope_lock(&mutex_);
  const auto& result = allocations_.find(buffer_start);
  if (result != allocations_.end()) {
    return &result->second;
  }
  return nullptr;
}

bool WasmMemoryTracker::IsWasmMemory(const void* buffer_start) {
  base::MutexGuard scope_lock(&mutex_);
  return allocations_.find(buffer_start) != allocations_.end();
}

bool WasmMemoryTracker::IsWasmSharedMemory(const void* buffer_start) {
  base::MutexGuard scope_lock(&mutex_);
  return shared_allocations_.find(buffer_start) != shared_allocations_.end();
}

void WasmMemoryTracker::RegisterAllocationAsSharedMemory(
    Isolate* isolate, const void* buffer_start) {
  base::MutexGuard scope_lock(&mutex_);
  // Memory can be shared between multiple workers, register only once with the
  // memory tracker.
  shared_allocations_.emplace(buffer_start);
}

bool WasmMemoryTracker::HasFullGuardRegions(const void* buffer_start) {
  base::MutexGuard scope_lock(&mutex_);
  const auto allocation = allocations_.find(buffer_start);

  if (allocation == allocations_.end()) {
    return false;
  }

  Address start = reinterpret_cast<Address>(buffer_start);
  Address limit =
      reinterpret_cast<Address>(allocation->second.allocation_base) +
      allocation->second.allocation_length;
  return start + kWasmMaxHeapOffset < limit;
}

bool WasmMemoryTracker::FreeMemoryIfIsWasmMemory(Isolate* isolate,
                                                 const void* buffer_start) {
  if (IsWasmSharedMemory(buffer_start)) {
    FreeMemoryIfNotShared(isolate, buffer_start);
    return true;
  }
  if (IsWasmMemory(buffer_start)) {
    const AllocationData allocation = ReleaseAllocation(isolate, buffer_start);
    CHECK(FreePages(GetPlatformPageAllocator(), allocation.allocation_base,
                    allocation.allocation_length));
    return true;
  }
  return false;
}

void WasmMemoryTracker::AddIsolateToBackingStore(Isolate* isolate,
                                                 const void* backing_store) {
  base::MutexGuard guard(&mutex_);
  auto isolates = isolates_per_buffer_.find(backing_store);
  if (isolates != isolates_per_buffer_.end()) {
    isolates->second.emplace(isolate);
  } else {
    std::unordered_set<Isolate*> isolates{isolate};
    isolates_per_buffer_.emplace(backing_store, isolates);
  }
}

void WasmMemoryTracker::RemoveBackingStoreFromMap(const void* backing_store) {
  base::MutexGuard guard(&mutex_);
  if (isolates_per_buffer_.find(backing_store) != isolates_per_buffer_.end()) {
    isolates_per_buffer_.erase(backing_store);
  }
}

void WasmMemoryTracker::RemoveIsolateFromBackingStore(
    Isolate* isolate, const void* backing_store) {
  base::MutexGuard guard(&mutex_);
  const auto& isolates = isolates_per_buffer_.find(backing_store);
  if (isolates == isolates_per_buffer_.end() || isolates->second.empty())
    return;
  if (isolates->second.find(isolate) != isolates->second.end()) {
    isolates->second.erase(isolate);
  }
}

void WasmMemoryTracker::RegisterWasmMemoryAsShared(
    Handle<WasmMemoryObject> object, Isolate* isolate) {
  const void* backing_store = object->array_buffer()->backing_store();
  // TODO(V8:8810): This should be a DCHECK, currently some tests do not
  // use a full WebAssembly.Memory, and fail on registering so return early.
  if (!IsWasmMemory(backing_store)) return;
  // Register as shared allocation whe it is post messaged.
  RegisterAllocationAsSharedMemory(isolate, backing_store);
  // Add isolate to backing store mapping.
  AddIsolateToBackingStore(isolate, backing_store);
  // Track all the memory objects that are associated with this backing store.
  RegisterWasmMemoryObjects(object, isolate);
}

void WasmMemoryTracker::RegisterWasmMemoryObjects(
    Handle<WasmMemoryObject> object, Isolate* isolate) {
  base::MutexGuard scope_lock(&mutex_);
  DCHECK(object->array_buffer()->is_shared());

  void* backing_store = object->array_buffer()->backing_store();
  // Only register with the memory tracker if the memory was allocated
  // by the WasmMemoryTracker.
  // Create persistent global handles for the memory objects that are shared
  GlobalHandles* global_handles = isolate->global_handles();
  object = global_handles->Create(*object);

  // Add to shared_memory_map_ to track MemoryObjects, Instance objects
  // that will need to be updated on a Grow call
  const auto& value = shared_memory_map_.find(backing_store);
  if (value != shared_memory_map_.end()) {
    // TODO(gdeepti): Duplicates of memory objects, but with different
    // a different set of instances can be stored here, figure out how to
    // dedup without dropping instances
    value->second.push_back(SharedMemoryObjectState(object, isolate));
  } else {
    std::vector<SharedMemoryObjectState> memory_states;
    memory_states.push_back(SharedMemoryObjectState{object, isolate});
    shared_memory_map_.emplace(backing_store, memory_states);
  }
}

void WasmMemoryTracker::TriggerSharedGrowInterruptOnAllThreads(
    Handle<JSArrayBuffer> old_buffer) {
  // Request a GrowShareMemory interrupt on all the isolates that share
  // the backing store.
  base::MutexGuard guard(&mutex_);
  const auto& isolates = isolates_per_buffer_.find(old_buffer->backing_store());
  for (const auto& isolate : isolates->second) {
    isolate->stack_guard()->RequestGrowSharedMemory();
  }
}

void WasmMemoryTracker::UpdateSharedMemoryStateOnInterrupt(Isolate* isolate,
                                                           void* backing_store,
                                                           size_t new_size) {
  // Update objects only if there are memory objects that share this backing
  // store, and this isolate is marked as one of the isolates that shares this
  // buffer.
  if (MemoryObjectsNeedUpdate(isolate, backing_store)) {
    UpdateMemoryObjectsForIsolate(isolate, backing_store, new_size);
    // As the memory objects are updated, add this isolate to a set of isolates
    // that are updated on grow. This state is maintained to track if all the
    // isolates that share the isolate have hit a StackCheck.
    AddIsolateToUpdatedSet(isolate, backing_store);
  }
}

bool WasmMemoryTracker::MemoryObjectsNeedUpdate(Isolate* isolate,
                                                const void* backing_store) {
  // Return true if this buffer has memory_objects it needs to update.
  base::MutexGuard scope_lock(&mutex_);
  const auto& entry = shared_memory_map_.find(backing_store);
  // Only update if the buffer has memory objects that need to be updated.
  if (entry == shared_memory_map_.end() || entry->second.empty()) return false;
  const auto& isolate_entry = isolates_per_buffer_.find(backing_store);
  if (isolate_entry == isolates_per_buffer_.end() ||
      isolate_entry->second.find(isolate) == isolate_entry->second.end())
    return false;
  return true;
}

void WasmMemoryTracker::FlushUpdatedInstances(const void* backing_store) {
  base::MutexGuard scope_lock(&mutex_);
  // On multiple grows to the same buffer, the entries for that buffer should be
  // flushed. This is done so that any consecutive grows to the same buffer will
  // update all instances that share this buffer.
  const auto& value = isolates_updated_on_grow_.find(backing_store);
  if (value != isolates_updated_on_grow_.end() && !value->second.empty()) {
    value->second.clear();
  }
}

void WasmMemoryTracker::AddIsolateToUpdatedSet(Isolate* isolate,
                                               const void* backing_store) {
  base::MutexGuard scope_lock(&mutex_);
  const auto& isolates = isolates_updated_on_grow_.find(backing_store);
  if (isolates != isolates_updated_on_grow_.end()) {
    isolates->second.emplace(isolate);
  } else {
    std::unordered_set<Isolate*> isolates{isolate};
    isolates_updated_on_grow_.emplace(backing_store, isolates);
  }
}

bool WasmMemoryTracker::AreAllIsolatesUpdated(Isolate* isolate,
                                              const void* backing_store) {
  base::MutexGuard scope_lock(&mutex_);
  const auto& buffer_isolates = isolates_per_buffer_.find(backing_store);
  const auto& updated_isolates = isolates_updated_on_grow_.find(backing_store);
  // No isolates share this buffer.
  if (buffer_isolates == isolates_per_buffer_.end()) return true;
  // Some isolates share the buffer, but no isolates have been updated yet.
  if (updated_isolates == isolates_updated_on_grow_.end()) return false;
  if (buffer_isolates->second == updated_isolates->second) {
    // If all the isolates that share this backing_store have hit a stack check,
    // and the memory objects have been updated, remove the entry from the
    // updatemap, and return true.
    isolates_updated_on_grow_.erase(backing_store);
    return true;
  }
  return false;
}

void WasmMemoryTracker::UpdateMemoryObjectsForIsolate(Isolate* isolate,
                                                      void* backing_store,
                                                      size_t new_size) {
  base::MutexGuard scope_lock(&mutex_);
  const auto& value = shared_memory_map_.find(backing_store);
  for (auto it = value->second.begin(); it != value->second.end(); ++it) {
    DCHECK_NE(it->isolate, nullptr);
    if (isolate == it->isolate) {
      HandleScope scope(isolate);
      Handle<WasmMemoryObject> memory_object = it->memory_object;
      DCHECK(memory_object->IsWasmMemoryObject());
      DCHECK(memory_object->array_buffer()->is_shared());
      // Permissions adjusted, but create a new buffer with new size
      // and old attributes. Buffer has already been allocated,
      // just create a new buffer with same backing store.
      bool is_external = memory_object->array_buffer()->is_external();
      Handle<JSArrayBuffer> new_buffer = SetupArrayBuffer(
          isolate, backing_store, new_size, is_external, SharedFlag::kShared);
      it->memory_object->update_instances(isolate, new_buffer);
    }
  }
}

void WasmMemoryTracker::FreeMemoryIfNotShared(Isolate* isolate,
                                              const void* backing_store) {
  RemoveSharedBufferState(isolate, backing_store);
  if (FreeSharedMemory(backing_store)) {
    const AllocationData allocation = ReleaseAllocation(isolate, backing_store);
    CHECK(FreePages(GetPlatformPageAllocator(), allocation.allocation_base,
                    allocation.allocation_length));
  }
}

bool WasmMemoryTracker::FreeSharedMemory(const void* backing_store) {
  base::MutexGuard scope_lock(&mutex_);
  const auto& value = isolates_per_buffer_.find(backing_store);
  // If no memory objects are associated with the buffer, backing store can be
  // freed. Erase the buffer entry.
  return (value == isolates_per_buffer_.end() || value->second.empty());
}

void WasmMemoryTracker::RemoveSharedBufferState(Isolate* isolate,
                                                const void* backing_store) {
  if (isolate != nullptr) {
    DestroyBackingStoreMemoryObjects(isolate, backing_store);
    RemoveIsolateFromBackingStore(isolate, backing_store);
  } else {
    // TODO(gdeepti): This happens for externalized contents, additional
    // bookkeeping maybe needed for when this is called from chromium.
    // For now, cleanup shared memory state associates with this buffer
    // across isolates.
    DestroyBackingStoreMemoryObjects(backing_store);
    RemoveBackingStoreFromMap(backing_store);
  }
}

void WasmMemoryTracker::DestroyBackingStoreMemoryObjects(
    const void* backing_store) {
  base::MutexGuard scope_lock(&mutex_);
  const auto& value = shared_memory_map_.find(backing_store);
  if (value == shared_memory_map_.end()) return;
  for (auto it = value->second.begin(); it != value->second.end();) {
    GlobalHandles::Destroy(it->memory_object.location());
    it = value->second.erase(it);
  }
}

void WasmMemoryTracker::DestroyBackingStoreMemoryObjects(
    Isolate* isolate, const void* backing_store) {
  base::MutexGuard scope_lock(&mutex_);
  // This gets called when an internal handle to the ArrayBuffer should be
  // freed, on heap tear down for that isolate, remove the memory objects
  // that are associated with this buffer and isolate.
  const auto& value = shared_memory_map_.find(backing_store);
  if (value == shared_memory_map_.end()) return;
  for (auto it = value->second.begin(); it != value->second.end();) {
    if (isolate == it->isolate) {
      GlobalHandles::Destroy(it->memory_object.location());
      it = value->second.erase(it);
    } else {
      ++it;
    }
  }
}

void WasmMemoryTracker::CleanupSharedMemoryDataOnIsolate(Isolate* isolate) {
  base::MutexGuard scope_lock(&mutex_);
  // This is possible for buffers that are externalized, and their handles have
  // been freed, the backing store wasn't released because externalized contents
  // were using it.
  for (auto& entry : isolates_per_buffer_) {
    if (entry.second.find(isolate) == entry.second.end()) continue;
    const void* backing_store = entry.first;
    entry.second.erase(isolate);
    const auto& map_entry = shared_memory_map_.find(backing_store);
    if (map_entry == shared_memory_map_.end() || map_entry->second.empty())
      continue;
    for (auto it = map_entry->second.begin(); it != map_entry->second.end();) {
      // TODO(gdeepti): Do something better here to track when objects
      // should be destroyed. Make the global handles weak, and handle
      // accounting through callbacks instead.
      if (isolate == it->isolate) {
        GlobalHandles::Destroy(it->memory_object.location());
        it = map_entry->second.erase(it);
      } else {
        ++it;
      }
    }
  }
  for (auto& buffer_isolates : isolates_updated_on_grow_) {
    auto& isolates = buffer_isolates.second;
    isolates.erase(isolate);
  }
}

void WasmMemoryTracker::AddAddressSpaceSample(Isolate* isolate) {
  // Report address space usage in MiB so the full range fits in an int on all
  // platforms.
  isolate->counters()->wasm_address_space_usage_mb()->AddSample(
      static_cast<int>(allocated_address_space_ >> 20));
}

Handle<JSArrayBuffer> SetupArrayBuffer(Isolate* isolate, void* backing_store,
                                       size_t size, bool is_external,
                                       SharedFlag shared) {
  Handle<JSArrayBuffer> buffer =
      isolate->factory()->NewJSArrayBuffer(shared, TENURED);
  constexpr bool is_wasm_memory = true;
  JSArrayBuffer::Setup(buffer, isolate, is_external, backing_store, size,
                       shared, is_wasm_memory);
  buffer->set_is_detachable(false);
  buffer->set_is_growable(true);
  return buffer;
}

MaybeHandle<JSArrayBuffer> AllocateAndSetupArrayBuffer(Isolate* isolate,
                                                       size_t size,
                                                       size_t maximum_size,
                                                       SharedFlag shared) {
  // Enforce flag-limited maximum allocation size.
  if (size > max_mem_bytes()) return {};

  WasmMemoryTracker* memory_tracker = isolate->wasm_engine()->memory_tracker();

  // Set by TryAllocateBackingStore or GetEmptyBackingStore
  void* allocation_base = nullptr;
  size_t allocation_length = 0;

  void* memory = TryAllocateBackingStore(memory_tracker, isolate->heap(), size,
                                         maximum_size, &allocation_base,
                                         &allocation_length);
  if (memory == nullptr) return {};

#if DEBUG
  // Double check the API allocator actually zero-initialized the memory.
  const byte* bytes = reinterpret_cast<const byte*>(memory);
  for (size_t i = 0; i < size; ++i) {
    DCHECK_EQ(0, bytes[i]);
  }
#endif

  reinterpret_cast<v8::Isolate*>(isolate)
      ->AdjustAmountOfExternalAllocatedMemory(size);

  constexpr bool is_external = false;
  return SetupArrayBuffer(isolate, memory, size, is_external, shared);
}

MaybeHandle<JSArrayBuffer> NewArrayBuffer(Isolate* isolate, size_t size) {
  return AllocateAndSetupArrayBuffer(isolate, size, size,
                                     SharedFlag::kNotShared);
}

MaybeHandle<JSArrayBuffer> NewSharedArrayBuffer(Isolate* isolate,
                                                size_t initial_size,
                                                size_t max_size) {
  return AllocateAndSetupArrayBuffer(isolate, initial_size, max_size,
                                     SharedFlag::kShared);
}

void DetachMemoryBuffer(Isolate* isolate, Handle<JSArrayBuffer> buffer,
                        bool free_memory) {
  if (buffer->is_shared()) return;  // Detaching shared buffers is impossible.
  DCHECK(!buffer->is_detachable());

  const bool is_external = buffer->is_external();
  DCHECK(!buffer->is_detachable());
  if (!is_external) {
    buffer->set_is_external(true);
    isolate->heap()->UnregisterArrayBuffer(*buffer);
    if (free_memory) {
      // We need to free the memory before detaching the buffer because
      // FreeBackingStore reads buffer->allocation_base(), which is nulled out
      // by Detach. This means there is a dangling pointer until we detach the
      // buffer. Since there is no way for the user to directly call
      // FreeBackingStore, we can ensure this is safe.
      buffer->FreeBackingStoreFromMainThread();
    }
  }

  DCHECK(buffer->is_external());
  buffer->set_is_wasm_memory(false);
  buffer->set_is_detachable(true);
  buffer->Detach();
}

}  // namespace wasm
}  // namespace internal
}  // namespace v8
