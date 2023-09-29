// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_IDENTITY_PHI_REDUCER_H_
#define V8_COMPILER_TURBOSHAFT_IDENTITY_PHI_REDUCER_H_

#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/graph.h"
#include "src/compiler/turboshaft/index.h"
#include "src/compiler/turboshaft/operations.h"
#include "src/compiler/turboshaft/sidetable.h"

namespace v8::internal::compiler::turboshaft {

#include "src/compiler/turboshaft/define-assembler-macros.inc"

template <class Next>
class IdentityPhiReducer : public Next {
 public:
  TURBOSHAFT_REDUCER_BOILERPLATE()

  struct OpIndexHash {
    size_t operator()(const OpIndex& index) const { return index.hash(); }
  };

  IdentityPhiReducer()
      : Next(),
        replacements_(__ input_graph().op_id_capacity(), __ phase_zone()) {}

  bool IsPhiCycle(std::unordered_set<OpIndex, OpIndexHash>* visited_phis,
                  OpIndex value, OpIndex current) {
    if (visited_phis->contains(current)) return true;
    DCHECK(__ input_graph().Get(current).template Is<PhiOp>());
    visited_phis->insert(current);
    const PhiOp& current_op =
        __ input_graph().Get(current).template Cast<PhiOp>();

    if (current_op.input_count == 2 && current_op.input(1) > current) {
      // Loop phi.
      OpIndex reduction = ProcessLoopPhi(current, current_op);
      if (reduction == current) return false;
      if (!__ input_graph().Get(reduction).template Is<PhiOp>()) {
        return reduction == value;
      }
      return IsPhiCycle(visited_phis, value, reduction);
    }
    OpIndex reduction = ProcessPhi(current, current_op);
    if (reduction == current) return false;
    if (!__ input_graph().Get(reduction).template Is<PhiOp>()) {
      return reduction == value;
    }
    return IsPhiCycle(visited_phis, value, reduction);
  }

  OpIndex ProcessPhi(OpIndex phi_index, const PhiOp& op) {
    OpIndex first = OpIndex::Invalid();
    for (const OpIndex& input : op.inputs()) {
      DCHECK_NE(input, phi_index);
      OpIndex input_with_replacements = OpIndex::Invalid();
      if (__ input_graph().Get(input).template Is<PhiOp>()) {
        input_with_replacements = ResolveReplacement(input);
      } else {
        input_with_replacements = input;
      }
      if (!first.valid()) {
        first = input_with_replacements;
      } else {
        if (first != input_with_replacements) {
          // The phi cannot be replaced with an identity.
          replacements_[phi_index] = phi_index;
          return phi_index;
        }
      }
    }
    replacements_[phi_index] = ResolveReplacement(first);
    return first;
  }

  OpIndex ProcessLoopPhi(OpIndex phi_index, const PhiOp& op) {
    OpIndex value = op.input(0);
    OpIndex second = op.input(1);
    if (value == second || phi_index == second) {
      DCHECK(!replacements_[phi_index].valid());
      replacements_[phi_index] = value;
      return value;
    }
    if (second < phi_index) {
      replacements_[phi_index] = phi_index;
      return phi_index;
    }
    if (!__ input_graph().Get(second).template Is<PhiOp>()) {
      replacements_[phi_index] = phi_index;
      return phi_index;
    }

    std::unordered_set<OpIndex, OpIndexHash> visited_phis;
    visited_phis.insert(phi_index);
    if (IsPhiCycle(&visited_phis, value, second)) {
      for (const OpIndex& phi : visited_phis) {
        replacements_[phi] = value;
      }
      return value;
    }

    return phi_index;
  }

  OpIndex REDUCE_INPUT_GRAPH(Phi)(OpIndex phi_index, const PhiOp& op) {
    OpIndex replacement = replacements_[phi_index];
    if (replacement == phi_index) {
      return Next::ReduceInputGraphPhi(phi_index, op);
    }
    if (replacement.valid()) {
      return __ MapToNewGraph(ResolveReplacement(replacement));
    }

    if (__ current_block()->IsLoop()) {
      OpIndex reduction = ProcessLoopPhi(phi_index, op);
      if (reduction != phi_index) {
        if (replacement.valid()) {
          return __ MapToNewGraph(ResolveReplacement(replacement));
        }
        return __ MapToNewGraph(reduction);
      }
      return Next::ReduceInputGraphPhi(phi_index, op);
    }

    OpIndex reduction = ProcessPhi(phi_index, op);
    if (reduction != phi_index) {
      if (replacement.valid()) {
        return __ MapToNewGraph(ResolveReplacement(replacement));
      }
      return __ MapToNewGraph(reduction);
    }
    return Next::ReduceInputGraphPhi(phi_index, op);
  }

 private:
  OpIndex ResolveReplacement(OpIndex replacement) {
    OpIndex next = replacements_[replacement];
    while (next != OpIndex::Invalid() && next != replacement) {
      replacement = next;
      next = replacements_[replacement];
    }
    return replacement;
  }

  FixedSidetable<OpIndex> replacements_;
};

#include "src/compiler/turboshaft/undef-assembler-macros.inc"

}  // namespace v8::internal::compiler::turboshaft
#endif  // V8_COMPILER_TURBOSHAFT_IDENTITY_PHI_REDUCER_H_
