// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/baseline/baseline-optimizer.h"

#include "src/builtins/builtins.h"
#include "src/codegen/reloc-info-inl.h"
#include "src/codegen/reloc-info.h"
#include "src/common/code-memory-access.h"
#include "src/objects/code-inl.h"
#include "src/objects/feedback-vector.h"
#include "src/objects/instruction-stream.h"

namespace v8 {
namespace internal {
namespace baseline {

BaselineOptimizer::BaselineOptimizer(Isolate* isolate, DirectHandle<Code> code,
                                     Handle<FeedbackVector> feedback_vector)
    : isolate_(isolate), code_(code), feedback_vector_(feedback_vector) {}

void BaselineOptimizer::OptimizeBaselineCode() {
  DCHECK(code_->kind() == CodeKind::BASELINE);
  Tagged<InstructionStream> istream = code_->instruction_stream();
  WritableJitAllocation jit_allocation =
      WritableJitAllocation::ForInstructionStream(istream);
  for (WritableRelocIterator it(
           jit_allocation, istream, istream->constant_pool(),
           RelocInfo::ModeMask(
               RelocInfo::PATCHABLE_BASELINE_NEAR_BUILTIN_ENTRY));
       !it.done(); it.next()) {
    RelocInfoData data = RelocInfoData(static_cast<int>(it.rinfo()->data()));
    FeedbackNexus nexus(isolate_, feedback_vector_,
                        FeedbackSlot(data.feedback_slot_index()));
    InlineCacheHint ic_hint = nexus.ic_hint();
    if (data.hint() != ic_hint) {
      Builtin builtin;
      if (ic_hint == InlineCacheHint::kLoadICInObjectNonDoubleField) {
        builtin = Builtin::kLoadICInObjectNonDoubleFieldBaseline;
      } else {
        // TODO(hao): support other types of ICs.
        builtin = Builtin::kLoadICBaseline;
      }
      Address p = Builtins::EntryOf(builtin, isolate_);
      it.rinfo()->set_target_address(istream, p, UPDATE_WRITE_BARRIER,
                                     SKIP_ICACHE_FLUSH);
      DCHECK_EQ(p, it.rinfo()->target_address());
      it.rinfo()->set_data(
          RelocInfoData(data.feedback_slot_index(), ic_hint).data());
    }
  }
  feedback_vector_->set_request_baseline_optimization(false);
  if (v8_flags.print_code) {
    Print(*code_);
  }
}

}  // namespace baseline
}  // namespace internal
}  // namespace v8
