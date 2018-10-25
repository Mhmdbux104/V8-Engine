// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/bytecode-copy-builder.h"

#include "src/compiler/js-heap-broker.h"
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
      closure_({info, feedback, closure}) {}

JSHeapBroker* BytecodeCopyBuilder::broker() { return broker_; }

void BytecodeCopyBuilder::ProcessFunction() {
  IterateFeedback(closure_);

  BytecodeArrayRef barr_ref(broker(), bytecode_array_);
}

void BytecodeCopyBuilder::IterateFeedback(FunctionInlineInfo inline_info,
                                          int level) {
  if (level >= kMaxCopyingRecursionLevel ||
      inline_info.feedback_->length() == 0) {
    return;
  }

  SharedFunctionInfoRef sfi_ref(broker(), inline_info.info_);

  FeedbackVectorRef fv_ref(broker(), inline_info.feedback_);
  fv_ref.SerializeSlots();

  for (int slot_id = 0; slot_id < inline_info.feedback_->length(); ++slot_id) {
    FeedbackSlot slot = FeedbackVector::ToSlot(slot_id);
    FeedbackNexus nexus(inline_info.feedback_, slot);

    // We only handle mononomorphic call sites
    if (nexus.kind() != FeedbackSlotKind::kCall ||
        nexus.ic_state() != MONOMORPHIC) {
      continue;
    }

    HeapObject* heap_object;
    if (!nexus.GetFeedback()->GetHeapObjectIfWeak(&heap_object)) {
      continue;
    }

    Handle<HeapObject> feedback(heap_object, broker()->isolate());
    if (!feedback->IsJSFunction()) {
      continue;
    }

    Handle<JSFunction> function = Handle<JSFunction>::cast(feedback);

    FunctionInlineInfo callee_info = {
        handle(function->shared(), broker()->isolate()),
        handle(function->feedback_vector(), broker()->isolate()), function};

    if (!ShouldCopyFunction(callee_info)) {
      continue;
    }

    cumulative_count_ += callee_info.info_->GetBytecodeArray()->length();

    CopyCurrentFunction(function);
    if (function->has_feedback_vector()) {
      IterateFeedback(callee_info, level + 1);
    }
  }
}

void BytecodeCopyBuilder::CopyCurrentFunction(Handle<JSFunction> function) {
  ContextRef context_ref(broker(),
                         handle(function->context(), broker()->isolate()));
  context_ref.Serialize();

  JSFunctionRef function_ref(broker(), function);
  function_ref.SerializeForInlining();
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

bool IsSmallInlineFunction(Handle<SharedFunctionInfo> shared) {
  // Forcibly inline small functions.
  // Don't forcibly inline functions that weren't compiled yet.
  return (shared->HasBytecodeArray() &&
          shared->GetBytecodeArray()->length() <=
              FLAG_max_inlined_bytecode_size_small);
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
