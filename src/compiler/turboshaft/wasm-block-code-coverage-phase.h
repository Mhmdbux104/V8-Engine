// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_WASM_BLOCK_CODE_COVERAGE_PHASE_H_
#define V8_COMPILER_TURBOSHAFT_WASM_BLOCK_CODE_COVERAGE_PHASE_H_

#if !V8_ENABLE_WEBASSEMBLY
#error This header should only be included if WebAssembly is enabled.
#endif  // !V8_ENABLE_WEBASSEMBLY

#include "src/compiler/turboshaft/phase.h"

namespace v8::internal::compiler::turboshaft {

struct WasmBlockCodeCoveragePhase {
  DECL_TURBOSHAFT_PHASE_CONSTANTS(WasmBlockCodeCoverage)

  void Run(PipelineData* data, Zone* temp_zone);
};

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_WASM_BLOCK_CODE_COVERAGE_PHASE_H_
