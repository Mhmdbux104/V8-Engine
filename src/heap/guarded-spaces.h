// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_GUARDED_SPACES_H_
#define V8_HEAP_GUARDED_SPACES_H_

#include "src/base/debug/stack_trace.h"
#include "src/heap/guarded-page.h"
#include "src/heap/heap.h"
#include "src/heap/spaces.h"
#include "src/utils/allocation.h"

namespace v8 {
namespace internal {

class GuardedSpaceManager {
 public:
  static void InitializeOncePerProcess();
  static GuardedSpaceManager* GetInstance();
  static void GetTrace(void* addr);

  void Add(GuardedSpace* space);
  void Remove(GuardedSpace* space);

 private:
  base::Mutex mutex_;
  std::vector<GuardedSpace*> spaces_;
};

class GuardedSpace : public Space {
 public:
  V8_EXPORT_PRIVATE explicit GuardedSpace(Heap* heap);
  ~GuardedSpace();

  V8_EXPORT_PRIVATE bool Sample();
  V8_EXPORT_PRIVATE V8_WARN_UNUSED_RESULT AllocationResult
  AllocateRaw(int size_in_bytes);
  V8_EXPORT_PRIVATE Tagged<HeapObject> AllocateFillerObject(int size_in_bytes);
  void MarkRemoved(Tagged<HeapObject> obj);
  void FreeRemovedSlots();
  void ResetSamplesLeft();

  bool Contains(Tagged<HeapObject> o) const;
  bool ContainsSlow(Address a) const;

  // Swap slots with the next guard page so that any access to the previous slot
  // leads to a crash.
  void Flip(ObjectVisitorWithCageBases* visitor);

  // Some objects assume that they are always allocated in the new space.
  // And, skips the write barrier. So, for the guarded space, we must iterate
  // objects and add pointers to RememberedSet before updating pointers in GCs.
  void RecordSlots(ObjectVisitorWithCageBases* visitor);
  void RecordOldToNewSlots();

  // The last allocated object that is not guaranteed to be initialized when the
  // concurrent marker visits it.
  Address pending_object() const {
    return pending_object_.load(std::memory_order_acquire);
  }

  base::SharedMutex* pending_allocation_mutex() {
    return &pending_allocation_mutex_;
  }

  size_t CommittedPhysicalMemory() const override { return CommittedMemory(); }
  size_t Size() const override { return size_; }
  size_t SizeOfObjects() const override { return objects_size_; }
  size_t Available() const override { return 0; }
  std::unique_ptr<ObjectIterator> GetObjectIterator(Heap* heap) override;

#ifdef VERIFY_HEAP
  void Verify(Isolate* isolate, SpaceVerificationVisitor* visitor) const final;
#endif

#ifdef DEBUG
  void Print() override;
#endif

  GuardedPageMetadata* first_page() final {
    return GuardedPageMetadata::cast(memory_chunk_list_.front());
  }
  const GuardedPageMetadata* first_page() const final {
    return reinterpret_cast<const GuardedPageMetadata*>(
        memory_chunk_list_.front());
  }

  GuardedPageIterator begin() { return GuardedPageIterator(first_page()); }
  GuardedPageIterator end() { return GuardedPageIterator(nullptr); }
  ConstGuardedPageIterator begin() const {
    return ConstGuardedPageIterator(first_page());
  }
  ConstGuardedPageIterator end() const {
    return ConstGuardedPageIterator(nullptr);
  }
  Address begin_address() const { return reservation_.address(); }
  Address end_address() const {
    return reservation_.address() + reservation_.size();
  }

  bool is_allocated(Address addr) const {
    return allocated_slots_[AddrToSlotIndex(addr)].first != kNullAddress;
  }
  void set_objects_size(size_t objects_size) { objects_size_ = objects_size; }

  void ResetPendingObject() {
    pending_object_.store(0, std::memory_order_release);
  }
  Address GetObjectAddressAt(Address slot) const;

  PtrComprCageBase cage_base() const { return cage_base_; }

  static const int kMaxTraces = 62;
  struct AllocationInfo {
    void* trace[kMaxTraces];
    int16_t trace_count = 0;
    ThreadId tid;
  };
  struct SlotMetadata {
    Address obj_addr = kNullAddress;
    // TODO: Merge these two trace arrays.
    AllocationInfo alloc;
    AllocationInfo dealloc;
  };
  SlotMetadata* GetMetadata(Address slot) {
    return &metadata_[AddrToSlotIndex(slot) + (flipped_ ? -1 : 0)];
  }
  SlotMetadata* GetMetadataForCrashedAddress(Address addr);
  const AllocationInfo& LastFlipLocation() { return last_flip_location_; }

 private:
  constexpr intptr_t ObjectStartOffsetInGuardedPage() const;
  void UpdatePendingObject(Tagged<HeapObject> object);
  size_t AddrToSlotIndex(Address addr) const {
    return (addr - reservation_.address()) / kMinimumOSPageSize;
  }
  Address RightAligned(Address slot, int size) const {
    return slot + kMinimumOSPageSize -
           RoundUp(size, ALIGN_TO_ALLOCATION_ALIGNMENT(kDoubleSize));
  }

  PageAllocator* page_allocator_ = nullptr;
  std::vector<Address> free_slots_;
  std::vector<Address> pending_free_slots_;
  std::vector<Address> removed_slots_;
  std::vector<std::pair<Address, int>> allocated_slots_;
  VirtualMemory reservation_;

  std::vector<SlotMetadata> metadata_;
  AllocationInfo last_flip_location_;

  std::atomic<size_t> size_ = 0;
  std::atomic<size_t> objects_size_ = 0;
  bool flipped_ = false;

  // Current potentially uninitialized object. Protected by
  // pending_allocation_mutex_.
  base::SharedMutex pending_allocation_mutex_;
  std::atomic<Address> pending_object_;

  base::Mutex mutex_;
  PtrComprCageBase cage_base_;

  size_t samples_left_ = 0;
  double sampling_frequency_;
  int num_allocated_ = 0;
  const int max_allocations_;
  base::RandomNumberGenerator* rng_;

  friend class Heap;
};

class GuardedSpaceObjectIterator : public ObjectIterator {
 public:
  explicit GuardedSpaceObjectIterator(const GuardedSpace* space);

  Tagged<HeapObject> Next() override;

 private:
  const GuardedSpace* space_;
  Address current_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_GUARDED_SPACES_H_
