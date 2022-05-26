// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/turboshaft/graph-visualizer.h"

namespace v8::internal::compiler::turboshaft {

std::ostream& operator<<(std::ostream& os, const TurboshaftGraphAsJSON& ad) {
  // TODO (danyloboiko) Extend JSON output fot turboshaft graph
  const Graph& graph = ad.turboshaft_graph;
  bool first_node = true;
  os << "{\n\"nodes\":[";
  for (const Block& block : graph.blocks()) {
    for (const Operation& op : graph.operations(block)) {
      if (!first_node) os << ",\n";
      first_node = false;
      os << "{\"id\":\"" << graph.Index(op).id() << "\"}";
    }
  }
  os << "]\n}";
  return os;
}

} // namespace v8::internal::compiler::turboshaft