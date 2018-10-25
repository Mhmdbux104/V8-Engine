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
  function_ref.Serialize();
}

bool BytecodeCopyBuilder::ShouldCopyFunction(
    FunctionInlineInfo inline_info) const {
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
