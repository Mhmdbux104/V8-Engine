// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_PRETENURING_PROPAGATION_REDUCER_H_
#define V8_COMPILER_TURBOSHAFT_PRETENURING_PROPAGATION_REDUCER_H_

#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/phase.h"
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
// Implementation TL;DR
// We're using a union-find-like structure to store sets of Allocations, were
// all of the allocations in the same set are "connected" through stores (ie,
// `a` and `b` are in the set if `a` is stored to `b` or `b` is stored to `a`,
// or `b` is stored to an Allocation that is stored to `a`, etc). If a single
// Allocation of a set is an Old allocation, then all of the allocations of the
// set are old. Otherwise, they all are young.
//
// Implementation details
// TODO

struct AllocGroup {
  int id;
  AllocationType type;
  int moved_to;
};

struct PretenuringPropagationAnalyzer {
  PretenuringPropagationAnalyzer(Zone* phase_zone, Graph& mutable_input_graph)
      : graph(mutable_input_graph),
        allocs_to_groups(phase_zone),
        groups(phase_zone) {}

  void Run();

 private:
  void RecordAllocations(StoreOp* store);
  void PropagateAllocationTypes();

  AllocGroup* TryGetGroupFor(OpIndex idx);

  AllocationType Oldest(AllocationType a, AllocationType b) {
    DCHECK((a == AllocationType::kOld || a == AllocationType::kYoung) &&
           (b == AllocationType::kOld || b == AllocationType::kYoung));

    if (a == AllocationType::kOld || b == AllocationType::kOld) {
      return AllocationType::kOld;
    }
    return AllocationType::kYoung;
  }

  Graph& graph;
  ZoneUnorderedMap<OpIndex, int> allocs_to_groups;
  ZoneVector<AllocGroup> groups;
  int next_group_index = 0;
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
