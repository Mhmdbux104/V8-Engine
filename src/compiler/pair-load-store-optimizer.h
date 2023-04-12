// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_PAIR_LOAD_STORE_OPTIMIZER_H_
#define V8_COMPILER_PAIR_LOAD_STORE_OPTIMIZER_H_

#include "src/compiler/graph-assembler.h"
#include "src/compiler/memory-lowering.h"
#include "src/zone/zone-containers.h"

namespace v8 {
namespace internal {

class TickCounter;

namespace compiler {

class JSGraph;
class Graph;

// NodeIds are identifying numbers for nodes that can be used to index auxiliary
// out-of-line data associated with each node.
using NodeId = uint32_t;

// Performs allocation folding and store write barrier elimination
// implicitly, while lowering all simplified memory access and allocation
// related nodes (i.e. Allocate, LoadField, StoreField and friends) to machine
// operators.
class PairLoadStoreOptimizer final {
 public:
  PairLoadStoreOptimizer(JSHeapBroker* broker, JSGraph* jsgraph, Zone* zone,
                         MemoryLowering::AllocationFolding allocation_folding,
                         const char* function_debug_name,
                         TickCounter* tick_counter);
  ~PairLoadStoreOptimizer() = default;

  void Optimize();

 private:
  void ReplaceUsesAndKillNode(Node* node, Node* replacement);

  Graph* graph() const;
  JSGraph* jsgraph() const { return jsgraph_; }
  Zone* zone() const { return zone_; }

  JSGraphAssembler graph_assembler_;
  JSGraph* jsgraph_;
  Zone* const zone_;

  DISALLOW_IMPLICIT_CONSTRUCTORS(PairLoadStoreOptimizer);
};

}  // namespace compiler
}  // namespace internal
}  // namespace v8

#endif  // V8_COMPILER_PAIR_LOAD_STORE_OPTIMIZER_H_
