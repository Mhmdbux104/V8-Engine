// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_MODIFYING_PHASE_H_
#define V8_COMPILER_TURBOSHAFT_MODIFYING_PHASE_H_

#include "src/compiler/turboshaft/graph.h"
#include "src/compiler/turboshaft/operations.h"
#include "src/zone/zone.h"

namespace v8::internal::compiler::turboshaft {

template <class Assembler>
class ModifyingVisitor {
  public:
   ModifyingVisitor(Graph& graph, Graph&, Zone* phase_zone)
       : graph_(graph), phase_zone_(phase_zone) {}

  private:
   Graph& graph_;
   Zone* phase_zone_;
};

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_MODIFYING_PHASE_H_
