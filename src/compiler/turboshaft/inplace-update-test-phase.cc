// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/turboshaft/inplace-update-test-phase.h"

#include "src/compiler/turboshaft/machine-lowering-reducer-inl.h"
#include "src/compiler/turboshaft/machine-optimization-reducer.h"
#include "src/compiler/turboshaft/required-optimization-reducer.h"
#include "src/compiler/turboshaft/variable-reducer.h"

namespace v8::internal::compiler::turboshaft {

void InplaceUpdateTestPhase::Run(Zone* temp_zone) {
  PipelineData& data = PipelineData::Get();
  Graph& graph = data.graph();
  // TODO(dmercadier): will the VariableReducer really work out-of-the-box?
  Assembler<reducer_list<MachineLoweringReducer, MachineOptimizationReducer,
                         VariableReducer, RequiredOptimizationReducer>>
      assembler(graph, graph, temp_zone, data.node_origins(),
                /* inplace */ true);

  for (OpIndex index : graph.AllOperationIndices()) {
    Operation& op = graph.Get(index);
    // if (op.Is<ConvertJSPrimitiveToUntaggedOrDeoptOp>()) {
    //   assembler.TestInPlace(index);
    //   continue;
    // }
    if (op.Is<CallOp>()) {
      // We lower call so that we have an example of lowering something that can
      // throw.
      assembler.ReduceInPlaceCall(index);
      continue;
    }
    switch (op.opcode) {
#define CASE(Name)                        \
  case Opcode::k##Name:                   \
    assembler.ReduceInPlace##Name(index); \
    break;
      TURBOSHAFT_SIMPLIFIED_OPERATION_LIST(CASE)
#undef CASE
      default:
        // No need to lower.
        break;
    }
  }

  assembler.RevisitUses();
}

}  // namespace v8::internal::compiler::turboshaft
