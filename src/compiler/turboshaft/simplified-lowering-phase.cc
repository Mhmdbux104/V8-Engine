// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/turboshaft/simplified-lowering-phase.h"

#include "src/compiler/turboshaft/dead-code-elimination-reducer.h"
#include "src/compiler/turboshaft/optimization-phase.h"
#include "src/compiler/turboshaft/stack-check-reducer.h"

namespace v8::internal::compiler::turboshaft {

void SimplifiedLoweringPhase::Run(Zone* temp_zone) {
  turboshaft::OptimizationPhase<turboshaft::DeadCodeEliminationReducer,
                                turboshaft::StackCheckReducer>::Run(temp_zone);
}

}  // namespace v8::internal::compiler::turboshaft
