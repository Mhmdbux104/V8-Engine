// Copyright 2011 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/store-buffer.h"

#include <algorithm>

#include "src/base/macros.h"
#include "src/counters.h"
#include "src/heap/incremental-marking.h"
#include "src/isolate.h"
#include "src/objects-inl.h"
#include "src/v8.h"

namespace v8 {
namespace internal {

StoreBuffer::StoreBuffer(Heap* heap, bool for_incremental_marking)
    : heap_(heap),
      top_(nullptr),
      for_incremental_marking_(for_incremental_marking),
      current_(0),
      mode_(NOT_IN_GC) {
  for (int i = 0; i < kStoreBuffers; i++) {
    start_[i] = nullptr;
    limit_[i] = nullptr;
    lazy_top_[i] = nullptr;
  }
  task_running_ = false;
  insertion_callback = &InsertDuringRuntime;
  deletion_callback = &DeleteDuringRuntime;
}

void StoreBuffer::SetUp() {
  // Allocate 3x the buffer size, so that we can start the new store buffer
  // aligned to 2x the size.  This lets us use a bit test to detect the end of
  // the area.
  base::VirtualMemory reservation;
  if (!AllocVirtualMemory(kStoreBufferSize * 3, heap_->GetRandomMmapAddr(),
                          &reservation)) {
    V8::FatalProcessOutOfMemory("StoreBuffer::SetUp");
  }
  uintptr_t start_as_int = reinterpret_cast<uintptr_t>(reservation.address());
  start_[0] =
      reinterpret_cast<Address*>(::RoundUp(start_as_int, kStoreBufferSize));
  limit_[0] = start_[0] + (kStoreBufferSize / kPointerSize);
  start_[1] = limit_[0];
  limit_[1] = start_[1] + (kStoreBufferSize / kPointerSize);

  Address* vm_limit = reinterpret_cast<Address*>(
      reinterpret_cast<char*>(reservation.address()) + reservation.size());

  USE(vm_limit);
  for (int i = 0; i < kStoreBuffers; i++) {
    DCHECK(reinterpret_cast<Address>(start_[i]) >= reservation.address());
    DCHECK(reinterpret_cast<Address>(limit_[i]) >= reservation.address());
    DCHECK(start_[i] <= vm_limit);
    DCHECK(limit_[i] <= vm_limit);
    DCHECK((reinterpret_cast<uintptr_t>(limit_[i]) & kStoreBufferMask) == 0);
  }

  if (!reservation.Commit(reinterpret_cast<Address>(start_[0]),
                          kStoreBufferSize * kStoreBuffers,
                          false)) {  // Not executable.
    V8::FatalProcessOutOfMemory("StoreBuffer::SetUp");
  }
  current_ = 0;
  top_ = start_[current_];
  virtual_memory_.TakeControl(&reservation);
}


void StoreBuffer::TearDown() {
  if (virtual_memory_.IsReserved()) virtual_memory_.Release();
  top_ = nullptr;
  for (int i = 0; i < kStoreBuffers; i++) {
    start_[i] = nullptr;
    limit_[i] = nullptr;
    lazy_top_[i] = nullptr;
  }
}

int StoreBuffer::StoreBufferOverflow(Isolate* isolate) {
  isolate->heap()->store_buffer()->FlipStoreBuffers();
  isolate->counters()->store_buffer_overflows()->Increment();
  // Called by RecordWriteCodeStubAssembler, which doesnt accept void type
  return 0;
}

int StoreBuffer::IncrementalMarkingStoreBufferOverflow(Isolate* isolate) {
  isolate->heap()->incremental_marking_store_buffer()->FlipStoreBuffers();
  isolate->counters()
      ->incremental_marking_store_buffer_overflows()
      ->Increment();
  // Called by RecordWriteCodeStubAssembler, which doesnt accept void type
  return 0;
}

void StoreBuffer::FlushIncrementalMarkingStoreBuffer(int index) {
  if (!lazy_top_[index]) return;
  DCHECK_GE(index, 0);
  DCHECK_LT(index, kStoreBuffers);
  for (Address* current = start_[index]; current < lazy_top_[index];
       current++) {
    Address addr = *current;
    DCHECK(!IsDeletionAddress(addr));
    Page* obj_page = Page::FromAnyPointerAddress(heap_, addr);
    Object** slot = reinterpret_cast<Object**>(addr);
    Page* value_page = Page::FromAddress(reinterpret_cast<Address>(*slot));
    if ((*slot)->IsHeapObject()) {
      auto value = HeapObject::cast(*slot);
      auto incremental_marking = heap_->incremental_marking();
      // Assuming obj is black; maintain tri-color invariant.
      if (incremental_marking->WhiteToGreyAndPush(value)) {
        incremental_marking->RestartIfNotMarking();
      }
      if (value_page->IsEvacuationCandidate<AccessMode::ATOMIC>() &&
        !obj_page->ShouldSkipEvacuationSlotRecording<AccessMode::ATOMIC>()) {
        RememberedSet<OLD_TO_OLD>::Insert(obj_page, addr);
      }
    }
  }
  lazy_top_[index] = nullptr;
}

void StoreBuffer::FlipStoreBuffers() {
  base::LockGuard<base::Mutex> guard(&mutex_);
  int other = (current_ + 1) % kStoreBuffers;
  if (for_incremental_marking_) {
    FlushIncrementalMarkingStoreBuffer(other);
  } else {
    MoveEntriesToRememberedSet(other);
  }
  lazy_top_[current_] = top_;
  current_ = other;
  top_ = start_[current_];

  if (!for_incremental_marking_) {
    if (!task_running_ && FLAG_concurrent_store_buffer) {
      task_running_ = true;
      Task* task = new Task(heap_->isolate(), this);
      V8::GetCurrentPlatform()->CallOnBackgroundThread(
              task, v8::Platform::kShortRunningTask);
    }
  }
}

void StoreBuffer::MoveEntriesToRememberedSet(int index) {
  if (!lazy_top_[index]) return;
  DCHECK_GE(index, 0);
  DCHECK_LT(index, kStoreBuffers);
  Address last_inserted_addr = nullptr;
  for (Address* current = start_[index]; current < lazy_top_[index];
       current++) {
    Address addr = *current;
    Page* page = Page::FromAnyPointerAddress(heap_, addr);
    if (IsDeletionAddress(addr)) {
      last_inserted_addr = nullptr;
      current++;
      Address end = *current;
      DCHECK(!IsDeletionAddress(end));
      addr = UnmarkDeletionAddress(addr);
      if (end) {
        RememberedSet<OLD_TO_NEW>::RemoveRange(page, addr, end,
                                               SlotSet::PREFREE_EMPTY_BUCKETS);
      } else {
        RememberedSet<OLD_TO_NEW>::Remove(page, addr);
      }
    } else {
      DCHECK(!IsDeletionAddress(addr));
      if (addr != last_inserted_addr) {
        RememberedSet<OLD_TO_NEW>::Insert(page, addr);
        last_inserted_addr = addr;
      }
    }
  }
  lazy_top_[index] = nullptr;
}

void StoreBuffer::FlushAllEntries() {
  base::LockGuard<base::Mutex> guard(&mutex_);
  int other = (current_ + 1) % kStoreBuffers;
  FlushAllEntries(other);
  lazy_top_[current_] = top_;
  FlushAllEntries(current_);
  top_ = start_[current_];
}

void StoreBuffer::FlushAllEntries(int index) {
  if (for_incremental_marking_) {
    FlushIncrementalMarkingStoreBuffer(index);
  } else {
    MoveEntriesToRememberedSet(index);
  }
}

void StoreBuffer::MoveAllEntriesToRememberedSet() {
  DCHECK(!for_incremental_marking_);
  base::LockGuard<base::Mutex> guard(&mutex_);
  int other = (current_ + 1) % kStoreBuffers;
  MoveEntriesToRememberedSet(other);
  lazy_top_[current_] = top_;
  MoveEntriesToRememberedSet(current_);
  top_ = start_[current_];
}

void StoreBuffer::ConcurrentlyProcessStoreBuffer() {
  base::LockGuard<base::Mutex> guard(&mutex_);
  int other = (current_ + 1) % kStoreBuffers;
  DCHECK(!for_incremental_marking_);
  FlushAllEntries(other);
  task_running_ = false;
}

}  // namespace internal
}  // namespace v8
