// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/turboshaft/wasm-block-code-coverage-phase.h"

#include "src/compiler/turboshaft/copying-phase.h"
#include "src/compiler/turboshaft/wasm-block-code-coverage-reducer.h"

namespace v8::internal::compiler::turboshaft {

void WasmBlockCodeCoveragePhase::Run(PipelineData* data, Zone* temp_zone) {
  CopyingPhase<WasmBlockCodeCoverageReducer>::Run(data, temp_zone);
}

}  // namespace v8::internal::compiler::turboshaft
