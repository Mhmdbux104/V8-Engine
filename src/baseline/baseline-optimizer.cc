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
    if (nexus.ic_hint() == InlineCacheHint::kLoadInObjectNonDoubleField) {
      if (data.hint() != InlineCacheHint::kLoadInObjectNonDoubleField) {
        Builtin builtin = Builtin::kLoadInObjectNonDoubleFieldICBaseline;
        Address p = Builtins::EntryOf(builtin, isolate_);
        it.rinfo()->set_target_address(istream, p, UPDATE_WRITE_BARRIER,
                                       SKIP_ICACHE_FLUSH);
        DCHECK_EQ(p, it.rinfo()->target_address());
        it.rinfo()->set_data(
            RelocInfoData(data.feedback_slot_index(),
                          InlineCacheHint::kLoadInObjectNonDoubleField)
                .data());
      }
    }
  }
}

}  // namespace baseline
}  // namespace internal
}  // namespace v8
