// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_BYTECODE_GRAPH_BUILDER_PHASE_H_
#define V8_COMPILER_TURBOSHAFT_BYTECODE_GRAPH_BUILDER_PHASE_H_

#include "src/compiler/turboshaft/phase.h"

namespace v8::internal::compiler::turboshaft {

struct BytecodeGraphBuilderPhase {
  DECL_TURBOSHAFT_PHASE_CONSTANTS(BytecodeGraphBuilder)

  void Run(Zone* temp_zone, Linkage* linkage);
};

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_BYTECODE_GRAPH_BUILDER_PHASE_H_
