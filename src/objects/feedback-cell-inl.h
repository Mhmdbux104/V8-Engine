// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_FEEDBACK_CELL_INL_H_
#define V8_OBJECTS_FEEDBACK_CELL_INL_H_

#include "src/execution/tiering-manager.h"
#include "src/heap/heap-write-barrier-inl.h"
#include "src/objects/feedback-cell.h"
#include "src/objects/feedback-vector-inl.h"
#include "src/objects/objects-inl.h"
#include "src/objects/struct-inl.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

#include "torque-generated/src/objects/feedback-cell-tq-inl.inc"

TQ_OBJECT_CONSTRUCTORS_IMPL(FeedbackCell)

RELEASE_ACQUIRE_ACCESSORS(FeedbackCell, value, Tagged<HeapObject>, kValueOffset)

#ifdef V8_ENABLE_LEAPTIERING

Tagged<Code> FeedbackCell::dispatch_cell(IsolateForSandbox isolate) const {
  return ReadCodePointerField(kDispatchCellOffset, isolate);
}

void FeedbackCell::set_dispatch_cell(Tagged<Code> value,
                                     WriteBarrierMode mode) {
  if (!v8_flags.jitless) DCHECK_EQ(value->kind(), CodeKind::JMP_TABLE_ENTRY);
  WriteCodePointerField(kDispatchCellOffset, value);
  CONDITIONAL_CODE_POINTER_WRITE_BARRIER(*this, kDispatchCellOffset, value,
                                         mode);
}

Tagged<Code> FeedbackCell::dispatch_cell(IsolateForSandbox isolate,
                                         AcquireLoadTag tag) const {
  return ReadCodePointerField(kDispatchCellOffset, isolate);
}

void FeedbackCell::set_dispatch_cell(Tagged<Code> value, ReleaseStoreTag tag,
                                     WriteBarrierMode mode) {
  if (!v8_flags.jitless) DCHECK_EQ(value->kind(), CodeKind::JMP_TABLE_ENTRY);
  WriteCodePointerField(kDispatchCellOffset, value);
  CONDITIONAL_CODE_POINTER_WRITE_BARRIER(*this, kDispatchCellOffset, value,
                                         mode);
}

bool FeedbackCell::has_dispatch_cell() const {
  return !IsCodePointerFieldCleared(kDispatchCellOffset);
}

void FeedbackCell::clear_dispatch_cell() {
  ClearCodePointerField(kDispatchCellOffset);
}

// static
void FeedbackCell::EnsureNotContextSpecialized(
    Tagged<FeedbackCell> feedback_cell, Tagged<SharedFunctionInfo> sfi) {
  if (v8_flags.jitless) return;
  // In case the code is context specialized we need to remove it when
  // creating a second closure.
  Isolate* isolate = GetIsolateFromWritableObject(feedback_cell);
  if (feedback_cell->map() == ReadOnlyRoots(isolate).one_closure_cell_map()) {
    auto trampoline = feedback_cell->dispatch_cell(isolate);
    auto code = trampoline->GetDispatchCellTarget(isolate);
    if (code->is_context_specialized()) {
      Code::PatchDispatchCellTarget(*trampoline,
                                    *BUILTIN_CODE(isolate, CompileLazy));
      // TODO(olivf): This needs to move somewhere sane....
      DCHECK(sfi->is_compiled());
      const int bytecode_length = sfi->GetBytecodeArray(isolate)->length();
      feedback_cell->set_interrupt_budget(
          (v8_flags.maglev ? v8_flags.invocation_count_for_maglev
                           : v8_flags.invocation_count_for_turbofan) *
          bytecode_length);
    }
  }
}

#endif  // V8_ENABLE_LEAPTIERING

void FeedbackCell::clear_padding() {
  if (FeedbackCell::kAlignedSize == FeedbackCell::kUnalignedSize) return;
  DCHECK_GE(FeedbackCell::kAlignedSize, FeedbackCell::kUnalignedSize);
  memset(reinterpret_cast<uint8_t*>(address() + FeedbackCell::kUnalignedSize),
         0, FeedbackCell::kAlignedSize - FeedbackCell::kUnalignedSize);
}

void FeedbackCell::reset_feedback_vector(
    base::Optional<std::function<void(
        Tagged<HeapObject> object, ObjectSlot slot, Tagged<HeapObject> target)>>
        gc_notify_updated_slot) {
  clear_interrupt_budget();
  if (IsUndefined(value()) || IsClosureFeedbackCellArray(value())) return;

  CHECK(IsFeedbackVector(value()));
  Tagged<ClosureFeedbackCellArray> closure_feedback_cell_array =
      FeedbackVector::cast(value())->closure_feedback_cell_array();
  set_value(closure_feedback_cell_array, kReleaseStore);
  if (gc_notify_updated_slot) {
    (*gc_notify_updated_slot)(*this, RawField(FeedbackCell::kValueOffset),
                              closure_feedback_cell_array);
  }
}

void FeedbackCell::clear_interrupt_budget() {
  // This value is always reset to a proper budget before it's used.
  set_interrupt_budget(0);
}

void FeedbackCell::IncrementClosureCount(Isolate* isolate) {
  ReadOnlyRoots r(isolate);
  if (map() == r.no_closures_cell_map()) {
    set_map(r.one_closure_cell_map());
  } else if (map() == r.one_closure_cell_map()) {
    set_map(r.many_closures_cell_map());
  } else {
    DCHECK(map() == r.many_closures_cell_map());
  }
}

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_FEEDBACK_CELL_INL_H_
