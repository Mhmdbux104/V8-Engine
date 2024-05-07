// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/guarded-spaces.h"

#include <random>

#include "src/codegen/assembler-inl.h"
#include "src/common/globals.h"
#include "src/execution/frames-inl.h"
#include "src/execution/isolate.h"
#include "src/heap/heap-inl.h"
#include "src/heap/remembered-set.h"
#include "src/objects/objects-body-descriptors-inl.h"

namespace v8 {
namespace internal {

// -----------------------------------------------------------------------------
// GuardedSpaceManager

GuardedSpaceManager* g_guarded_space_manager = nullptr;

// static
void GuardedSpaceManager::InitializeOncePerProcess() {
  g_guarded_space_manager = new GuardedSpaceManager();
  v8::base::debug::SetGwpAsanTrace(&GuardedSpaceManager::GetTrace);
}

// static
GuardedSpaceManager* GuardedSpaceManager::GetInstance() {
  DCHECK(g_guarded_space_manager);
  return g_guarded_space_manager;
}

// static
void GuardedSpaceManager::GetTrace(void* crash_addr) {
  GuardedSpaceManager* manager = GetInstance();
  base::MutexGuard guard(&manager->mutex_);

  Address addr = reinterpret_cast<Address>(crash_addr);

  GuardedSpace::SlotMetadata* metadata = nullptr;
  GuardedSpace* target_space = nullptr;
  for (GuardedSpace* space : manager->spaces_) {
    if (addr < space->begin_address() || addr >= space->end_address()) {
      continue;
    }

    metadata = space->GetMetadataForCrashedAddress(addr);
    target_space = space;
    break;
  }

  if (!metadata) return;

  std::cerr << "\nGWP-Asan Crash at " << std::hex << addr << "\n";

  std::cerr << "\nGWP-Asan Allocation (" << std::hex << metadata->obj_addr
            << ") at \n";
  v8::base::debug::StackTrace(metadata->alloc.trace,
                              metadata->alloc.trace_count)
      .Print();

  auto& last_flip_location = target_space->LastFlipLocation();
  if (last_flip_location.trace_count == 0) return;
  std::cerr << "\nGWP-Asan Last Flip at \n";
  v8::base::debug::StackTrace(last_flip_location.trace,
                              last_flip_location.trace_count)
      .Print();

  if (metadata->dealloc.trace_count == 0) return;
  std::cerr << "\nGWP-Asan Deallocation at \n";
  v8::base::debug::StackTrace(metadata->dealloc.trace,
                              metadata->dealloc.trace_count)
      .Print();
}

void GuardedSpaceManager::Add(GuardedSpace* space) {
  base::MutexGuard guard(&mutex_);
  spaces_.push_back(space);
}

void GuardedSpaceManager::Remove(GuardedSpace* space) {
  base::MutexGuard guard(&mutex_);
  auto it = std::find(spaces_.begin(), spaces_.end(), space);
  DCHECK(it != spaces_.end());
  spaces_.erase(it);
}

// -----------------------------------------------------------------------------
// GuardedSpace

namespace {
constexpr int RoundUp(int x, int y) { return (x + y - 1) & -y; }
}  // namespace

GuardedSpace::GuardedSpace(Heap* heap)
    : Space(heap, GUARDED_SPACE, nullptr),
      page_allocator_(heap->isolate()->page_allocator()),
      cage_base_(heap->isolate()),
      max_allocations_(v8_flags.gwp_asan_max_allocations),
      rng_(heap->isolate()->random_number_generator()) {
  const size_t area_size =
      PageMetadata::kPageSize - ObjectStartOffsetInGuardedPage();
  // We use the following layout for each page:
  // [guard][slot1][slot2][guard][slot1][slot2][guard]...
  const size_t slots_per_page = (area_size / kMinimumOSPageSize - 1) / 3;
  const size_t pages_needed =
      (v8_flags.gwp_asan_max_pages + slots_per_page - 1) / slots_per_page;
  reservation_ = VirtualMemory(page_allocator_,
                               PageMetadata::kPageSize * pages_needed, nullptr);
  const size_t slot_count =
      PageMetadata::kPageSize / kMinimumOSPageSize * pages_needed;
  allocated_slots_.resize(slot_count);
  metadata_.resize(slot_count);

  for (size_t i = 0; i < pages_needed; i++) {
    Address base = reservation_.address() + PageMetadata::kPageSize * i;
    Address area_start = base + ObjectStartOffsetInGuardedPage();
    Address area_end = base + PageMetadata::kPageSize;
    void* page_addr = reinterpret_cast<void*>(base);
    page_allocator_->SetPermissions(page_addr, ObjectStartOffsetInGuardedPage(),
                                    PageAllocator::kReadWrite);
    AccountCommitted(ObjectStartOffsetInGuardedPage());
    GuardedPageMetadata* page_metadata =
        new GuardedPageMetadata(heap, this, area_start, area_end);
    MemoryChunk::MainThreadFlags flags = page_metadata->InitialFlags();
    new (page_addr) MemoryChunk(flags, page_metadata);
    memory_chunk_list_.PushBack(page_metadata);
    page_metadata->SetOldGenerationPageFlags(
        heap->incremental_marking()->marking_mode());

    for (size_t j = 0; j < slots_per_page; j++) {
      free_slots_.push_back(area_start + kMinimumOSPageSize * (j * 3 + 1));
    }
  }

  CHECK(v8_flags.gwp_asan_sampling_multiplier >= 1);
  CHECK(v8_flags.gwp_asan_sampling_range >= 1);

  size_t frequency = v8_flags.gwp_asan_sampling_multiplier;
  frequency *= std::pow(v8_flags.gwp_asan_sampling_range, rng_->NextDouble());
  sampling_frequency_ = 1.0 / frequency;
  ResetSamplesLeft();

  // printf("GuardedSpace: %lx - %lx\n", begin_address(), end_address());

  GuardedSpaceManager::GetInstance()->Add(this);
}

GuardedSpace::~GuardedSpace() {
  GuardedSpaceManager::GetInstance()->Remove(this);

  std::vector<GuardedPageMetadata*> chunks;
  for (GuardedPageMetadata* chunk = first_page(); chunk != nullptr;
       chunk = chunk->next_page()) {
    chunks.push_back(chunk);
  }

  for (GuardedPageMetadata* chunk : chunks) {
    chunk->~GuardedPageMetadata();
  }
}

bool GuardedSpace::Sample() {
  if (V8_UNLIKELY(*heap()->DisableGwpAsanFlagAddress())) {
    return false;
  }
  return samples_left_-- == 1;
}

void GuardedSpace::ResetSamplesLeft() {
  std::geometric_distribution<size_t> distribution(sampling_frequency_);
  samples_left_ = distribution(*rng_) + 1;
}

AllocationResult GuardedSpace::AllocateRaw(int size_in_bytes) {
  ResetSamplesLeft();
  if (!heap_->deserialization_complete() || size_in_bytes > kMinimumOSPageSize)
    return AllocationResult::Failure();

  Address slot;
  {
    base::MutexGuard guard(&mutex_);
    if (num_allocated_ == max_allocations_) return AllocationResult::Failure();

    std::uniform_int_distribution<size_t> distribution(0,
                                                       free_slots_.size() - 1);
    size_t idx = distribution(*rng_);
    slot = free_slots_[idx];
    free_slots_[idx] = free_slots_.back();
    free_slots_.pop_back();

    AccountCommitted(kMinimumOSPageSize);
    size_ += kMinimumOSPageSize;
    num_allocated_++;
  }
  size_t slot_index = AddrToSlotIndex(slot);

  void* slot_addr = reinterpret_cast<void*>(slot);
  page_allocator_->SetPermissions(slot_addr, kMinimumOSPageSize,
                                  PageAllocator::kReadWrite);

  // We use two slots for each object by flipping on every GC. So, if the
  // flipped slot locates at the right, we align the object to the left. And,
  // vice versa.
  if (!flipped_) {
    slot = RightAligned(slot, size_in_bytes);
  }
  allocated_slots_[slot_index] = std::make_pair(slot, size_in_bytes);

  // StackFrameIterator it(heap_->isolate());
  SlotMetadata* metadata = GetMetadata(slot);
  // if (it.done()) {
  v8::base::debug::StackTrace stack_trace;
  size_t count = 0;
  const void* const* trace = stack_trace.Addresses(&count);
  MemCopy(&metadata->alloc.trace, trace, count * sizeof(void*));
  metadata->alloc.trace_count = count;
  // } else {
  //   size_t count = 0;
  //   for (; !it.done(); it.Advance()) {
  //     if (count >= kMaxTraces) break;
  //     metadata->alloc.trace[count] =
  //         reinterpret_cast<void*>(it.frame()->pc());
  //     metadata->alloc.trace_count = ++count;
  //   }
  // }
  metadata->obj_addr = slot;

  // TODO max allocations

  // if (slot == static_cast<Address>(0x128001474ee9-1)) {
  //   base::OS::DebugBreak();
  // }

  objects_size_ += size_in_bytes;
  Tagged<HeapObject> result = HeapObject::FromAddress(slot);
  UpdatePendingObject(result);  // TODO: do we need this?
  return AllocationResult::FromObject(result);
}

Tagged<HeapObject> GuardedSpace::AllocateFillerObject(int size_in_bytes) {
  // This must be called from the main thread.
  AllocationResult result = AllocateRaw(size_in_bytes);
  if (result.IsFailure()) {
    return HeapObject();
  }
  Tagged<HeapObject> object = result.ToObject();
  for (auto& tracker : heap_->allocation_trackers_) {
    tracker->AllocationEvent(object.address(), size_in_bytes);
  }
  heap_->CreateFillerObjectAt(object.address(), size_in_bytes);
  return object;
}

void GuardedSpace::MarkRemoved(Tagged<HeapObject> obj) {
  SLOW_DCHECK(Contains(obj));

  size_ -= kMinimumOSPageSize;
  Address slot_addr = obj.address() & ~(kMinimumOSPageSize - 1);
  size_t slot_index = AddrToSlotIndex(slot_addr);
  allocated_slots_[slot_index] = std::make_pair(kNullAddress, 0);
  AccountUncommitted(kMinimumOSPageSize);

  v8::base::debug::StackTrace stack_trace;
  size_t count = 0;
  const void* const* trace = stack_trace.Addresses(&count);
  MemCopy(&GetMetadata(slot_addr)->dealloc.trace, trace, count * sizeof(void*));
  GetMetadata(slot_addr)->dealloc.trace_count = count;

  removed_slots_.push_back(slot_addr);
  pending_free_slots_.push_back(slot_addr);
  // The page will be actually deallocated at FreeRemovedSlots.
}

void GuardedSpace::FreeRemovedSlots() {
  for (Address addr : removed_slots_) {
    page_allocator_->SetPermissions(reinterpret_cast<void*>(addr),
                                    kMinimumOSPageSize,
                                    PageAllocator::kNoAccess);
  }
  removed_slots_.clear();

  for (Address addr : pending_free_slots_) {
    free_slots_.push_back(addr);
    num_allocated_--;
  }
  pending_free_slots_.clear();
}

bool GuardedSpace::Contains(Tagged<HeapObject> object) const {
  return object.address() >= begin_address() &&
         object.address() < end_address();
}

bool GuardedSpace::ContainsSlow(Address addr) const {
  return addr >= begin_address() && addr < end_address() && is_allocated(addr);
}

namespace {

class RecordOldToNewSlotVisitor : public ObjectVisitorWithCageBases {
 public:
  explicit RecordOldToNewSlotVisitor(Heap* heap)
      : ObjectVisitorWithCageBases(heap->isolate()), heap_(heap) {}

  inline void VisitPointer(Tagged<HeapObject> host, ObjectSlot p) final {
    DCHECK(!HasWeakHeapObjectTag(p.load(cage_base())));
    RecordSlot(host, p.load(cage_base()), p.address());
  }

  inline void VisitMapPointer(Tagged<HeapObject> host) final {
    VisitPointer(host, host->map_slot());
  }

  inline void VisitPointer(Tagged<HeapObject> host, MaybeObjectSlot p) final {
    DCHECK(!MapWord::IsPacked(p.Relaxed_Load(cage_base()).ptr()));
    RecordSlot(host, p.load(cage_base()), p.address());
  }

  inline void VisitPointers(Tagged<HeapObject> host, ObjectSlot start,
                            ObjectSlot end) final {
    while (start < end) {
      VisitPointer(host, start);
      ++start;
    }
  }

  inline void VisitPointers(Tagged<HeapObject> host, MaybeObjectSlot start,
                            MaybeObjectSlot end) final {
    while (start < end) {
      VisitPointer(host, start);
      ++start;
    }
  }

  inline void VisitInstructionStreamPointer(Tagged<Code> host,
                                            InstructionStreamSlot slot) final {
    // This code is similar to the implementation of VisitPointer() modulo
    // new kind of slot.
    DCHECK(!HasWeakHeapObjectTag(slot.load(code_cage_base())));
    Tagged<Object> code = slot.load(code_cage_base());
    RecordSlot(host, code, slot.address());
  }

  inline void VisitEphemeron(Tagged<HeapObject> host, int index, ObjectSlot key,
                             ObjectSlot value) override {
    DCHECK(IsEphemeronHashTable(host));
    DCHECK(!Heap::InYoungGeneration(host));

    // Keys are handled separately and should never appear in this set.
    // VisitPointer(host, key);
    VisitPointer(host, value);
  }

  inline void VisitCodeTarget(Tagged<InstructionStream> host,
                              RelocInfo* rinfo) override {
    DCHECK(RelocInfo::IsCodeTargetMode(rinfo->rmode()));
    Tagged<InstructionStream> target =
        InstructionStream::FromTargetAddress(rinfo->target_address());
    // The target is always in old space, we don't have to record the slot in
    // the old-to-new remembered set.
    DCHECK(!Heap::InYoungGeneration(target));
    DCHECK(!InWritableSharedSpace(target));
    heap_->mark_compact_collector()->RecordRelocSlot(host, rinfo, target);
  }

  inline void VisitEmbeddedPointer(Tagged<InstructionStream> host,
                                   RelocInfo* rinfo) override {
    DCHECK(RelocInfo::IsEmbeddedObjectMode(rinfo->rmode()));
    Tagged<HeapObject> object = rinfo->target_object(cage_base());
    GenerationalBarrierForCode(host, rinfo, object);
    WriteBarrier::Shared(host, rinfo, object);
    heap_->mark_compact_collector()->RecordRelocSlot(host, rinfo, object);
  }

  // Entries that are skipped for recording.
  inline void VisitExternalReference(Tagged<InstructionStream> host,
                                     RelocInfo* rinfo) final {}
  inline void VisitInternalReference(Tagged<InstructionStream> host,
                                     RelocInfo* rinfo) final {}
  inline void VisitExternalPointer(Tagged<HeapObject> host,
                                   ExternalPointerSlot slot) final {}

  inline void VisitIndirectPointer(Tagged<HeapObject> host,
                                   IndirectPointerSlot slot,
                                   IndirectPointerMode mode) final {}

  inline void VisitTrustedPointerTableEntry(Tagged<HeapObject> host,
                                            IndirectPointerSlot slot) final {}

  inline void VisitProtectedPointer(Tagged<TrustedObject> host,
                                    ProtectedPointerSlot slot) final {
    RecordSlot(host, slot.load(), slot.address());
  }

 protected:
  inline void RecordSlot(Tagged<HeapObject> host, Tagged<MaybeObject> value,
                         Address slot) {
    if (value.IsStrongOrWeak()) {
      MemoryChunk* value_chunk = MemoryChunk::FromAddress(value.ptr());
      MemoryChunk* host_chunk = MemoryChunk::FromHeapObject(host);
      if (value_chunk->InYoungGeneration()) {
        MutablePageMetadata* host_metadata =
            MutablePageMetadata::cast(host_chunk->Metadata());
        DCHECK_IMPLIES(value_chunk->IsToPage(), v8_flags.minor_ms ||
                                                    v8_flags.gwp_asan ||
                                                    value_chunk->IsLargePage());
        DCHECK(host_metadata->SweepingDone());
        RememberedSet<OLD_TO_NEW>::Insert<AccessMode::NON_ATOMIC>(
            host_metadata, host_chunk->Offset(slot));
      } else if (value_chunk->InWritableSharedSpace() &&
                 !InWritableSharedSpace(host)) {
        MutablePageMetadata* host_metadata =
            MutablePageMetadata::cast(host_chunk->Metadata());
        RememberedSet<OLD_TO_SHARED>::Insert<AccessMode::NON_ATOMIC>(
            host_metadata, host_chunk->Offset(slot));
      }
    }
  }

  Heap* const heap_;
};

}  // namespace

void GuardedSpace::Flip(ObjectVisitorWithCageBases* visitor) {
  std::vector<std::pair<Address, int>> new_allocated_slots(
      allocated_slots_.size());

  bool log_object_relocation = heap_->isolate()->log_object_relocation();

  // StackFrameIterator it(heap_->isolate());
  // if (it.done()) {
  v8::base::debug::StackTrace stack_trace;
  size_t count = 0;
  const void* const* trace = stack_trace.Addresses(&count);
  MemCopy(&last_flip_location_.trace, trace, count * sizeof(void*));
  last_flip_location_.trace_count = count;
  // } else {
  //   size_t count = 0;
  //   for (; !it.done(); it.Advance()) {
  //     if (count >= kMaxTraces) break;
  //     last_flip_location_.trace[count] =
  //         reinterpret_cast<void*>(it.frame()->pc());
  //     last_flip_location_.trace_count = ++count;
  //   }
  // }

  // Update allocated slots.
  for (Address current = begin_address(); current < end_address();
       current += kMinimumOSPageSize) {
    if (!is_allocated(current)) continue;
    Address obj_addr = GetObjectAddressAt(current);
    if (obj_addr == kNullAddress) continue;

    constexpr size_t kOSPageMask = kMinimumOSPageSize - 1;
    Address slot = obj_addr & ~kOSPageMask;

    // Allocate new slot.
    Address new_slot =
        slot + (flipped_ ? -kMinimumOSPageSize : kMinimumOSPageSize);
    page_allocator_->SetPermissions(reinterpret_cast<void*>(new_slot),
                                    kMinimumOSPageSize,
                                    PageAllocator::kReadWrite);

    Tagged<HeapObject> obj = HeapObject::FromAddress(obj_addr);
    int obj_size = ALIGN_TO_ALLOCATION_ALIGNMENT(obj->Size(cage_base()));

    // Copy object to new slot.
    Address new_obj_addr =
        flipped_ ? RightAligned(new_slot, obj_size) : new_slot;
    heap_->CopyBlock(new_obj_addr, obj_addr, obj_size);

    // We set a forwarding pointer to the old slot.
    Tagged<HeapObject> src = HeapObject::FromAddress(obj_addr);
    Tagged<HeapObject> dst = HeapObject::FromAddress(new_obj_addr);
    dst->IterateFast(dst->map(cage_base()), obj_size, visitor);
    src->set_map_word_forwarded(dst, kRelaxedStore);
    GetMetadata(slot)->obj_addr = new_obj_addr;

    if (log_object_relocation) {
      heap_->OnMoveEvent(src, dst, obj_size);
    }

    // The old slot will be deallocated at FreeRemovedSlots.
    removed_slots_.push_back(slot);

    // Move the object metadata to the new slot index.
    size_t next_index = AddrToSlotIndex(current) + (flipped_ ? -1 : 1);
    new_allocated_slots[next_index] = std::make_pair(new_obj_addr, obj_size);
  }
  allocated_slots_ = std::move(new_allocated_slots);

  // Updated free slots.
  for (Address& slot : free_slots_) {
    slot = slot + (flipped_ ? -kMinimumOSPageSize : kMinimumOSPageSize);
  }
  for (Address& slot : pending_free_slots_) {
    slot = slot + (flipped_ ? -kMinimumOSPageSize : kMinimumOSPageSize);
  }

  flipped_ = !flipped_;
}

void GuardedSpace::RecordSlots(ObjectVisitorWithCageBases* visitor) {
  GuardedSpaceObjectIterator it(this);
  for (Tagged<HeapObject> obj = it.Next(); !obj.is_null(); obj = it.Next()) {
    obj->IterateFast(cage_base(), visitor);
  }
}

void GuardedSpace::RecordOldToNewSlots() {
  RecordOldToNewSlotVisitor visitor(heap_);
  RecordSlots(&visitor);
}

std::unique_ptr<ObjectIterator> GuardedSpace::GetObjectIterator(Heap* heap) {
  return std::unique_ptr<ObjectIterator>(new GuardedSpaceObjectIterator(this));
}

#ifdef VERIFY_HEAP
void GuardedSpace::Verify(Isolate* isolate,
                          SpaceVerificationVisitor* visitor) const {
  for (const GuardedPageMetadata* chunk = first_page(); chunk != nullptr;
       chunk = chunk->next_page()) {
    visitor->VerifyPage(chunk);

    for (Address current = chunk->area_start(); current < chunk->area_end();
         current += kMinimumOSPageSize) {
      if (!is_allocated(current)) continue;
      Address obj_addr = GetObjectAddressAt(current);
      if (obj_addr == kNullAddress) continue;
      Tagged<HeapObject> object = HeapObject::FromAddress(obj_addr);
      visitor->VerifyObject(object);
    }

    visitor->VerifyPageDone(chunk);
  }
}
#endif  // VERIFY_HEAP

#ifdef DEBUG
void GuardedSpace::Print() {
  StdoutStream os;
  GuardedSpaceObjectIterator it(this);
  for (Tagged<HeapObject> obj = it.Next(); !obj.is_null(); obj = it.Next()) {
    i::Print(obj, os);
  }
}
#endif  // DEBUG

constexpr intptr_t GuardedSpace::ObjectStartOffsetInGuardedPage() const {
  return RoundUp(MutablePageMetadata::kHeaderSize,
                 ALIGN_TO_ALLOCATION_ALIGNMENT(kMinimumOSPageSize));
}

void GuardedSpace::UpdatePendingObject(Tagged<HeapObject> object) {
  base::SharedMutexGuard<base::kExclusive> guard(&pending_allocation_mutex_);
  pending_object_.store(object.address(), std::memory_order_release);
}

Address GuardedSpace::GetObjectAddressAt(Address slot) const {
  DCHECK((slot & (kMinimumOSPageSize - 1)) == 0);
  auto [cur_addr, size] = allocated_slots_[AddrToSlotIndex(slot)];
  Address slot_end = cur_addr + size;
  // Object start address can move.
  while (cur_addr < slot_end) {
    Tagged<HeapObject> obj = HeapObject::FromAddress(cur_addr);
    size_t obj_size = ALIGN_TO_ALLOCATION_ALIGNMENT(obj->Size(cage_base()));
    if (IsFreeSpaceOrFiller(obj, cage_base())) {
      cur_addr += obj_size;
    } else {
      return cur_addr;
    }
  }
  return kNullAddress;
}

GuardedSpace::SlotMetadata* GuardedSpace::GetMetadataForCrashedAddress(
    Address addr) {
  Address offset = (addr - begin_address()) % PageMetadata::kPageSize;
  offset -= ObjectStartOffsetInGuardedPage();
  offset %= kMinimumOSPageSize * 3;

  size_t slot_index = AddrToSlotIndex(addr);
  if (offset >= kMinimumOSPageSize) {  // It's not a guard slot.
    return offset >= kMinimumOSPageSize * 2 ? &metadata_[slot_index - 1]
                                            : &metadata_[slot_index];
  } else {
    if (addr % kMinimumOSPageSize > kMinimumOSPageSize / 2) {
      return &metadata_[slot_index + 1];
    } else {
      return &metadata_[slot_index - 2];
    }
  }
}

// -----------------------------------------------------------------------------
// GuardedSpaceObjectIterator

GuardedSpaceObjectIterator::GuardedSpaceObjectIterator(
    const GuardedSpace* space)
    : space_(space), current_(space->begin_address()) {}

Tagged<HeapObject> GuardedSpaceObjectIterator::Next() {
  while (current_ < space_->end_address()) {
    if (!space_->is_allocated(current_)) {
      current_ += kMinimumOSPageSize;
      continue;
    }

    Address obj_addr = space_->GetObjectAddressAt(current_);
    current_ += kMinimumOSPageSize;
    if (obj_addr != kNullAddress) {
      return HeapObject::FromAddress(obj_addr);
    }
  }
  return Tagged<HeapObject>();
}

}  // namespace internal
}  // namespace v8

V8_DONT_STRIP_SYMBOL
V8_EXPORT_PRIVATE extern void _v8_internal_Print_GwpAsan(void* pc) {
  v8::internal::GuardedSpaceManager::GetInstance()->GetTrace(pc);
}
