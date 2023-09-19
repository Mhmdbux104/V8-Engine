// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/turboshaft/bytecode-graph-builder-phase.h"

#include "src/compiler/bytecode-graph-builder.h"
#include "src/compiler/heap-refs.h"
#include "src/compiler/js-heap-broker.h"
#include "src/compiler/pipeline.h"
#include "src/compiler/turboshaft/bytecode-graph-builder.h"
#include "src/objects/js-function.h"

namespace v8::internal::compiler::turboshaft {

void BytecodeGraphBuilderPhase::Run(Zone* temp_zone, Linkage* linkage) {
  PipelineData& data = PipelineData::Get();
  BytecodeGraphBuilderFlags flags;
  if (data.info()->analyze_environment_liveness()) {
    flags |= BytecodeGraphBuilderFlag::kAnalyzeEnvironmentLiveness;
  }
  if (data.info()->bailout_on_uninitialized()) {
    flags |= BytecodeGraphBuilderFlag::kBailoutOnUninitialized;
  }

  JSHeapBroker* broker = PipelineData::Get().broker();
  UnparkedScopeIfNeeded scope(broker);
  JSFunctionRef closure = MakeRef(broker, data.info()->closure());
  CallFrequency frequency(1.0f);
  turboshaft::BuildTurboshaftGraphFromBytecode(
      broker, temp_zone, linkage, closure.shared(broker),
      closure.raw_feedback_cell(broker), data.info()->osr_offset(), frequency,
      data.source_positions(), SourcePosition::kNotInlined,
      data.info()->code_kind(), flags, &data.info()->tick_counter());
}

}  // namespace v8::internal::compiler::turboshaft
