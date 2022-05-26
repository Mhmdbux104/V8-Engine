// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_VISUALIZER_H
#define V8_COMPILER_TURBOSHAFT_VISUALIZER_H

#include "src/compiler/turboshaft/graph.h"

#include "src/common/globals.h"
#include "src/handles/handles.h"

namespace v8::internal::compiler::turboshaft {

struct TurboshaftGraphAsJSON {
  TurboshaftGraphAsJSON(const Graph& tg): turboshaft_graph(tg) {}
  const Graph& turboshaft_graph;
};

V8_INLINE V8_EXPORT_PRIVATE TurboshaftGraphAsJSON AsJSON(const Graph& tg) {
  return TurboshaftGraphAsJSON(tg);
}

V8_EXPORT_PRIVATE std::ostream& operator<<(std::ostream& os,
                                           const TurboshaftGraphAsJSON& ad);

} // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_VISUALIZER_H
