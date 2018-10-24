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

  IterateFeedback();

  printf("Done processing\n===============\n");
}

void BytecodeCopyBuilder::IterateFeedback() {
  for (int slot_id = 0; slot_id < feedback_->length(); ++slot_id) {
    FeedbackSlot slot = FeedbackVector::ToSlot(slot_id);
    FeedbackNexus nexus(feedback_, slot);

    // We only handle mononomorphic call sites
    if (nexus.kind() != FeedbackSlotKind::kCall ||
        nexus.ic_state() != MONOMORPHIC) {
      continue;
    }

    CopyCurrentFunction(nexus);
  }
}

void BytecodeCopyBuilder::CopyCurrentFunction(FeedbackNexus nexus) {
  SharedFunctionInfoRef sfi_ref(broker(), info_);

  FeedbackVectorRef fv_ref(broker(), feedback_);
  fv_ref.SerializeSlots();

  HeapObject* heap_object;
  if (nexus.GetFeedback()->GetHeapObjectIfWeak(&heap_object)) {
    Handle<HeapObject> feedback(heap_object, broker()->isolate());
    if (feedback->IsJSFunction()) {
      Handle<JSFunction> function = Handle<JSFunction>::cast(feedback);
      JSFunctionRef function_ref(broker(), function);
      function_ref.Serialize();
    }
  }

  ContextRef context_ref(broker(),
                         handle(closure_->context(), broker()->isolate()));
  context_ref.Serialize();

  JSFunctionRef closure_ref(broker(), closure_);
  closure_ref.Serialize();

  BytecodeArrayRef barr_ref(broker(), bytecode_array_);
}

}  // namespace compiler
}  // namespace internal
}  // namespace v8
