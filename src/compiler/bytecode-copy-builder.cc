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
      info_(info),
      feedback_(feedback),
      closure_(closure) {}

JSHeapBroker* BytecodeCopyBuilder::broker() { return broker_; }

void BytecodeCopyBuilder::ProcessFunction() {
  printf("Start processing...\n");
  info_->Print();
  printf("\n");

  IterateBytecode();
  IterateFeedback();

  printf("Done processing...\n");
}

int BytecodeCopyBuilder::GetFeedbackSlotId() {
  switch (bytecode_iterator_->current_bytecode()) {
    case interpreter::Bytecode::kCallUndefinedReceiver0:
      return bytecode_iterator_->GetIndexOperand(1);
    case interpreter::Bytecode::kCallProperty0:
    case interpreter::Bytecode::kCallUndefinedReceiver1:
      return bytecode_iterator_->GetIndexOperand(2);
    case interpreter::Bytecode::kCallProperty2:
      return bytecode_iterator_->GetIndexOperand(4);
    case interpreter::Bytecode::kCallProperty1:
    default:
      return bytecode_iterator_->GetIndexOperand(3);
  }
}

void BytecodeCopyBuilder::IterateBytecode() {
  interpreter::BytecodeArrayIterator iterator(bytecode_array_);
  bytecode_iterator_ = &iterator;
  SourcePositionTableIterator source_position_iterator(
      handle(bytecode_array_->SourcePositionTable(), broker_->isolate()));
  // TODO(mslekova): think if we should do AdvanceToOsrEntryAndPeelLoops

  for (; !iterator.done(); iterator.Advance()) {
    // VisitSingleBytecode();
    CheckQueueInlineeTarget();
  }
}

void BytecodeCopyBuilder::VisitSingleBytecode() {
  // We only handle call bytecodes
  if (!interpreter::Bytecodes::IsCallOrConstruct(
          bytecode_iterator_->current_bytecode()))
    return;

  // TODO(mslekova): Recursively call VisitSingleBytecode on all calls

  int const slot_id = GetFeedbackSlotId();
  FeedbackSlot slot = FeedbackVector::ToSlot(slot_id);
  FeedbackNexus nexus(feedback_, slot);
  VectorSlotPair feedback = VectorSlotPair(feedback_, slot, nexus.ic_state());

  // We only handle mononomorphic call sites
  if (feedback.ic_state() != MONOMORPHIC) return;

  // TODO(mslekova): think if we can check if the call target is a constant
  CopyCurrentFunction();
}

void BytecodeCopyBuilder::CheckQueueInlineeTarget() {
  // We only handle call bytecodes
  if (!interpreter::Bytecodes::IsCallOrConstruct(
          bytecode_iterator_->current_bytecode()))
    return;

  interpreter::Register callee_reg = bytecode_iterator_->GetRegisterOperand(0);
  USE(callee_reg);

  // TODO(mslekova): Implement some magic to extract the callee's sfi and fv
  Handle<SharedFunctionInfo> info;
  Handle<FeedbackVector> feedback;
  Handle<JSFunction> closure;

  queuedInlinees.push_back({info, feedback, closure});
}

void BytecodeCopyBuilder::IterateFeedback() {
  for (int slot_id = 0; slot_id < feedback_->length(); ++slot_id) {
    FeedbackSlot slot = FeedbackVector::ToSlot(slot_id);
    FeedbackNexus nexus(feedback_, slot);

    // We only handle mononomorphic call sites
    if (nexus.kind() != FeedbackSlotKind::kCall) continue;
    if (nexus.ic_state() != MONOMORPHIC) continue;

    printf("Call count: %d\n", nexus.GetCallCount());
    CopyCurrentFunction();
  }
}

void BytecodeCopyBuilder::CopyCurrentFunction() {
  SharedFunctionInfoRef sfi_ref(broker(), info_);

  FeedbackVectorRef fv_ref(broker(), feedback_);
  fv_ref.SerializeSlots();

  ContextRef context_ref(broker(),
                         handle(closure_->context(), broker()->isolate()));
  context_ref.Serialize();

  BytecodeArrayRef barr_ref(broker(), bytecode_array_);
}

}  // namespace compiler
}  // namespace internal
}  // namespace v8
