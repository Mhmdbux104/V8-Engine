// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/bytecode-copy-builder.h"

#include "src/handles-inl.h"
#include "src/interpreter/bytecode-array-iterator.h"
#include "src/objects/shared-function-info-inl.h"
#include "src/source-position-table.h"
#include "src/vector-slot-pair.h"

namespace v8 {
namespace internal {
namespace compiler {

// In the functions below, we call the ObjectRef (or subclass) constructor in
// order to trigger serialization if not yet done.

BytecodeCopyBuilder::BytecodeCopyBuilder(JSHeapBroker* broker,
                                         Handle<SharedFunctionInfo> info,
                                         Handle<FeedbackVector> feedback,
                                         Handle<JSFunction> closure)
    : broker_(broker),
      bytecode_array_(handle(info->GetBytecodeArray(), broker->isolate())),
      current_({info, feedback, closure}) {}

JSHeapBroker* BytecodeCopyBuilder::broker() { return broker_; }

void BytecodeCopyBuilder::ProcessFunction() {
  CopyCurrentFunction(current_.closure_);
  IterateFeedback(current_);

  BytecodeArrayRef barr_ref(broker(), bytecode_array_);
}

bool IsSmallInlineFunction(Handle<SharedFunctionInfo> shared) {
  // Forcibly inline small functions.
  // Don't forcibly inline functions that weren't compiled yet.
  return (shared->HasBytecodeArray() &&
          shared->GetBytecodeArray()->length() <=
              FLAG_max_inlined_bytecode_size_small);
}

void BytecodeCopyBuilder::IterateFeedback(FunctionInlineInfo inline_info,
                                          int level) {
  IterateContext(inline_info.closure_);
  if (level >= kMaxCopyingRecursionLevel ||
      inline_info.feedback_->length() == 0) {
    return;
  }

  SharedFunctionInfoRef sfi_ref(broker(), inline_info.info_);

  FeedbackVectorRef fv_ref(broker(), inline_info.feedback_);
  fv_ref.SerializeSlots();

  inline_info.closure_->Print();
  JSFunctionRef closure_ref = CopyCurrentFunction(inline_info.closure_);
  closure_ref.SerializeForInlining();

  for (int slot_id = 0; slot_id < inline_info.feedback_->length(); ++slot_id) {
    FeedbackSlot slot = FeedbackVector::ToSlot(slot_id);
    FeedbackNexus nexus(inline_info.feedback_, slot);

    // We only handle mononomorphic call sites
    if ((nexus.kind() != FeedbackSlotKind::kCall &&
         nexus.kind() != FeedbackSlotKind::kLoadProperty &&
         nexus.kind() != FeedbackSlotKind::kLoadGlobalNotInsideTypeof &&
         nexus.kind() != FeedbackSlotKind::kLoadGlobalInsideTypeof &&
         nexus.kind() != FeedbackSlotKind::kLoadKeyed) ||
        nexus.ic_state() != MONOMORPHIC) {
      continue;
    }

    HeapObject* heap_object;
    if (!nexus.GetFeedback()->GetHeapObjectIfWeak(&heap_object)) {
      continue;
    }

    Handle<HeapObject> feedback(heap_object, broker()->isolate());
    Handle<JSFunction> function;
    if (feedback->IsJSFunction()) {
      function = Handle<JSFunction>::cast(feedback);
    } else if (feedback->IsPropertyCell()) {
      Handle<PropertyCell> cell = Handle<PropertyCell>::cast(feedback);
      if (!cell->value()->IsJSFunction()) {
        continue;
      }
      function =
          Handle<JSFunction>::cast(handle(cell->value(), broker()->isolate()));
    } else {
      continue;
    }

    JSFunctionRef ref = CopyCurrentFunction(function);
    ref.SerializeForInlining();

    if (!function->has_feedback_vector()) {
      continue;
    }

    FunctionInlineInfo callee_info = {
        handle(function->shared(), broker()->isolate()),
        handle(function->feedback_vector(), broker()->isolate()), function};

    if (!ShouldCopyFunction(callee_info)) {
      continue;
    }

    cumulative_count_ += callee_info.info_->GetBytecodeArray()->length();
    IterateFeedback(callee_info, level + 1);
  }
}

void BytecodeCopyBuilder::IterateContext(Handle<JSFunction> closure) {
  Context* context = closure->context();
  if (context->IsNativeContext()) {
    return;
  }

  for (int i = 4; i < context->length(); ++i) {
    Handle<Object> candidate(context->get(i), broker()->isolate());
    if (candidate->IsJSFunction()) {
      Handle<JSFunction> function = Handle<JSFunction>::cast(candidate);

      JSFunctionRef ref = CopyCurrentFunction(function);
      ref.SerializeForInlining();
    }
  }
}

JSFunctionRef BytecodeCopyBuilder::CopyCurrentFunction(
    Handle<JSFunction> function) {
  JSFunctionRef function_ref(broker(), function);
  function_ref.Serialize();
  return function_ref;
}

// Borrowed from js-inlining-heuristic.cc.
// TODO(mslekova): Move this and the following to a common place instead.
bool CanInlineFunction(Handle<SharedFunctionInfo> shared) {
  // Built-in functions are handled by the JSCallReducer.
  if (shared->HasBuiltinFunctionId()) return false;

  // Only choose user code for inlining.
  if (!shared->IsUserJavaScript()) return false;

  // If there is no bytecode array, it is either not compiled or it is compiled
  // with WebAssembly for the asm.js pipeline. In either case we don't want to
  // inline.
  if (!shared->HasBytecodeArray()) return false;

  // Quick check on the size of the bytecode to avoid inlining large functions.
  if (shared->GetBytecodeArray()->length() > FLAG_max_inlined_bytecode_size) {
    return false;
  }

  return true;
}

bool BytecodeCopyBuilder::ShouldCopyFunction(
    FunctionInlineInfo inline_info) const {
  // TODO(mslekova): Respect the mode

  if (IsSmallInlineFunction(inline_info.info_) &&
      cumulative_count_ < FLAG_max_inlined_bytecode_size_absolute) {
    return true;
  }

  if (!CanInlineFunction(inline_info.info_)) {
    return false;
  }

  if (!inline_info.info_->IsInlineable()) {
    return false;
  }

  // TODO(mslekova): Can we implement these?
  // if (inline_info.function->IsConstructor() &&
  //   !IsConstructable(shared_info.kind())) {
  //   return false;
  // }

  // if (inline_info.function->IsCall() &&
  //   IsClassConstructor(shared_info.kind())) {
  //   return false;
  // }

  if (inline_info.info_->HasBreakInfo()) {
    return false;
  }

  return true;
}

}  // namespace compiler
}  // namespace internal
}  // namespace v8
