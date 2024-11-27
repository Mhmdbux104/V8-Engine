// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/turboshaft/bounds-check-elimination-phase.h"

#include "src/compiler/turboshaft/bounds-check-elimination-reducer.h"
#include "src/compiler/turboshaft/copying-phase.h"

namespace v8::internal::compiler::turboshaft {

void BoundsCheckEliminationPhase::Run(PipelineData* data, Zone* temp_zone) {
  CopyingPhase<BoundsCheckEliminationReducer>::Run(data, temp_zone);
}

}  // namespace v8::internal::compiler::turboshaft
