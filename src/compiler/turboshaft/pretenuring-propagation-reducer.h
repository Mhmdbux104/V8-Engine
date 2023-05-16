// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_PRETENURING_PROPAGATION_REDUCER_H_
#define V8_COMPILER_TURBOSHAFT_PRETENURING_PROPAGATION_REDUCER_H_

#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/phase.h"
#include "src/compiler/turboshaft/union-find.h"
#include "src/compiler/turboshaft/utils.h"

namespace v8::internal::compiler::turboshaft {

// This reducer propagates pretenuring (= allocations of Old objects rather than
// Young objects) throughout the graph.
// For instance, if we have:
//
//     a = Allocate(old)
//     b = Allocate(young)
//     c = Allocate(young)
//     b.x = c
//     a.x = b
//
// Then we'll make `b` and `c` allocate Old objects directly, because they'll be
// stored to old objects (transitively for `c`, but it still counts).
//
//
// Implementation
// We're using a Union-Find to store sets of Allocations, were all of the
// allocations in the same set are "connected" through stores (ie, `a` and `b`
// are in the set if `a` is stored to `b` or `b` is stored to `a`, or `b` is
// stored to an Allocation that is stored to `a`, etc). If at least one
// Allocation of a set is an Old allocation, then all of the allocations of the
// set are old. Otherwise, they all are young.

static constexpr AllocationType Oldest(AllocationType a, AllocationType b) {
  DCHECK((a == AllocationType::kOld || a == AllocationType::kYoung) &&
         (b == AllocationType::kOld || b == AllocationType::kYoung));

  if (a == AllocationType::kOld || b == AllocationType::kOld) {
    return AllocationType::kOld;
  }
  return AllocationType::kYoung;
}

class PretenuringPropagationAnalyzer {
  using Set = UnionFind<AllocationType>::Set;

 public:
  PretenuringPropagationAnalyzer(Zone* phase_zone, Graph& mutable_input_graph)
      : graph(mutable_input_graph),
        alloc_sets_(phase_zone, Oldest),
        allocs_to_sets_(phase_zone) {}

  void Run();

 private:
  void ReprocessLoopPhis(const Block& block);
  void ProcessBlock(const Block& block);
  void ProcessStore(const StoreOp& store);
  void ProcessPhi(const PhiOp& phi);
  void ProcessAllocate(const AllocateOp& allocate);
  void PropagateAllocationTypes();

  Set* Create(OpIndex idx, AllocationType type) {
    Set* set = alloc_sets_.MakeSet(type);
    allocs_to_sets_.insert({idx, set});
    return set;
  }

  Set* Find(OpIndex idx) {
    DCHECK_NE(allocs_to_sets_.count(idx), 0);
    return alloc_sets_.Find(allocs_to_sets_.find(idx)->second);
  }

  Set* TryFind(OpIndex idx) { return TryFind(graph.Get(idx), idx); }

  Set* TryFind(const Operation& op, OpIndex idx) {
    if (!(op.Is<PhiOp>() || op.Is<AllocateOp>())) {
      // Only PhiOps and AllocateOps can have an AllocationType.
      return nullptr;
    }
    auto it = allocs_to_sets_.find(idx);
    if (it == allocs_to_sets_.end()) return nullptr;
    return alloc_sets_.Find(it->second);
  }

  Graph& graph;
  UnionFind<AllocationType> alloc_sets_;
  ZoneUnorderedMap<OpIndex, Set*> allocs_to_sets_;
};

template <class Next>
class PretenuringPropagationReducer : public Next {
 public:
  TURBOSHAFT_REDUCER_BOILERPLATE()

  void Analyze() {
    PretenuringPropagationAnalyzer analyzer(Asm().phase_zone(),
                                            Asm().modifiable_input_graph());
    analyzer.Run();
    Next::Analyze();
  }
};

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_PRETENURING_PROPAGATION_REDUCER_H_
