// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/turboshaft/wasm-bounds-check-elimination-phase.h"

#include "src/compiler/js-heap-broker.h"
#include "src/compiler/turboshaft/copying-phase.h"
#include "src/compiler/turboshaft/phase.h"
#include "src/compiler/turboshaft/wasm-bounds-check-elimination-analyzer.h"
#include "src/compiler/turboshaft/wasm-bounds-check-elimination-reducer.h"

namespace v8::internal::compiler::turboshaft {

void WasmBoundsCheckEliminationPhase::Run(PipelineData* data, Zone* temp_zone) {
  UnparkedScopeIfNeeded scope(data->broker(),
                              v8_flags.turboshaft_trace_reduction);

  if (data->info()->trace_turbo_graph()) {
    CodeTracer* code_tracer = data->GetCodeTracer();
    DCHECK_NOT_NULL(code_tracer);
    PrintTurboshaftGraph(data, temp_zone, code_tracer,
                         "Before WebAssembly bounds check elimination");
  }

  // Step 1: Run the analyzer with fixed-point iteration
  WasmBoundsCheckAnalyzer analyzer(temp_zone, &data->graph(),
                                   data->wasm_module_sig());
  data->set_wasm_bounds_check_analyzer(&analyzer);

  // Step 2: Run the reducer using the analysis results
  CopyingPhase<WasmBoundsCheckEliminationReducer>::Run(data, temp_zone);
}

}  // namespace v8::internal::compiler::turboshaft
