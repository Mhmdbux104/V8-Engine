// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/turboshaft/precondition-optimization-phase.h"

#include "src/compiler/js-heap-broker.h"
#include "src/compiler/turboshaft/check-minimization-reducer.h"
#include "src/compiler/turboshaft/copying-phase.h"
#include "src/compiler/turboshaft/dead-code-elimination-reducer.h"
#include "src/compiler/turboshaft/phase.h"
#include "src/compiler/turboshaft/precondition-optimization-reducer.h"

namespace v8::internal::compiler::turboshaft {

void PreconditionOptimizationPhase::Run(PipelineData* data, Zone* temp_zone) {
  // turboshaft::CopyingPhase<turboshaft::PreconditionOptimizationReducer>::Run(
  //     data, temp_zone);

  turboshaft::CopyingPhase<turboshaft::CheckMinimizationReducer>::Run(
      data, temp_zone);

  turboshaft::CopyingPhase<turboshaft::DeadCodeEliminationReducer>::Run(
      data, temp_zone);
}

}  // namespace v8::internal::compiler::turboshaft
