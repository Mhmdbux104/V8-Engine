// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/branch-hint-inference.h"

#include <cstddef>

#include "src/ast/ast.h"
#include "src/base/logging.h"
#include "src/builtins/profile-data-reader.h"
#include "src/codegen/interface-descriptors.h"
#include "src/codegen/tick-counter.h"
#include "src/common/globals.h"
#include "src/compiler/common-operator.h"
#include "src/compiler/graph.h"
#include "src/compiler/js-heap-broker.h"
#include "src/compiler/js-operator.h"
#include "src/compiler/node-matchers.h"
#include "src/compiler/node-properties.h"
#include "src/compiler/opcodes.h"
#include "src/compiler/raw-machine-assembler.h"
#include "src/compiler/schedule.h"
#include "src/compiler/scheduler.h"
#include "src/objects/fixed-array.h"

namespace v8 {
namespace internal {
namespace compiler {

BranchHintInference::BranchHintInference(
    Zone* zone, Graph* graph, CommonOperatorBuilder* common,
    TickCounter* tick_counter, const ProfileDataFromFile* profile_data)
    : graph_(graph),
      zone_(zone),
      to_visit_(zone),
      branches_likelyness_(graph->NodeCount(), zone),
      seen_(graph, 3),
      common_(common),
      tick_counter_(tick_counter),
      profile_data_(profile_data),
      frequencies_(graph->NodeCount(), zone) {
  // TODO(dmercadier): use schedule_->BasicBlockCount instead of
  // graph->NodeCount for the size of frequencies_.
}

void BranchHintInference::UpdateHints() {
  for (BasicBlock* block : *(schedule_->rpo_order())) {
    if (block->control_input() == nullptr) continue;
    if (block->control_input()->opcode() != IrOpcode::kBranch) continue;
    if (block->NodeAt(0)->opcode() == IrOpcode::kLoop) continue;
    Node* branch = block->control_input();
    if (kPrint) PrintF("Branch: ");
    if (kPrint) branch->Print();
    if (BranchHintOf(branch->op()) != BranchHint::kNone) {
      // This branch already has a hint. We do not try to overwrite it.
      if (kPrint) PrintF("Already has a hint...\n");
      continue;
    }

    Node** projections = zone_->NewArray<Node*>(2);
    NodeProperties::CollectControlProjections(branch, projections, 2);
    Node* iftrue = projections[0];
    Node* iffalse = projections[1];

    auto iftrue_freq = GetFrequency(iftrue);
    auto iffalse_freq = GetFrequency(iffalse);

    if (iftrue_freq.has_value() && iffalse_freq.has_value()) {
      if (kPrint)
        PrintF("Frequencies: true=%f -- false=%f\n", iftrue_freq.value(),
               iffalse_freq.value());
      if (iffalse_freq.value() * kDeferThresholdFactor < iftrue_freq.value()) {
        // true branch is very likely.
        NodeProperties::ChangeOp(branch, common()->Branch(BranchHint::kTrue));
        if (kPrint) PrintF("Setting to true\n");
      } else if (iftrue_freq.value() * kDeferThresholdFactor <
                 iffalse_freq.value()) {
        // false branch is very likely.
        if (kPrint) PrintF("Setting to false\n");
        NodeProperties::ChangeOp(branch, common()->Branch(BranchHint::kFalse));
      } else {
        // No branch is likely enough to justify setting branch hints.
        if (kPrint) PrintF("Cannot really set\n");
      }
    } else if (iftrue_freq.has_value() && iftrue_freq.value() == 0) {
      // The frequency of IfTrue is 0, setting the hint to false.
      if (kPrint)
        PrintF("The frequency of IfTrue is 0, setting the hint to false.\n");
      NodeProperties::ChangeOp(branch, common()->Branch(BranchHint::kFalse));
    } else if (iffalse_freq.has_value() && iffalse_freq.value() == 0) {
      // The frequency of IfFalse is 0, setting the hint to true
      if (kPrint)
        PrintF("The frequency of IfFalse is 0, setting the hint to true\n");
      NodeProperties::ChangeOp(branch, common()->Branch(BranchHint::kTrue));
    } else {
      if (kPrint) PrintF("Well, missing frequencies...\n");
    }
  }
}

base::Optional<Node*> BranchHintInference::find_responsible_branch(
    Node* control_node) {
  if (control_node == nullptr) return {};
  switch (control_node->opcode()) {
    case IrOpcode::kIfTrue:
    case IrOpcode::kIfFalse:
    case IrOpcode::kIfValue:
    case IrOpcode::kIfDefault:
      return control_node;
    case IrOpcode::kStart:
    case IrOpcode::kLoop:
      return {};
    case IrOpcode::kLoopExit:
      // Skipping the loop
      return find_responsible_branch(NodeProperties::GetControlInput(
          NodeProperties::GetControlInput(control_node, kLoopExitBackedgeIndex),
          0));

    case IrOpcode::kMerge:
      if (control_node->op()->ControlInputCount() > 1) {
        return {};
      } else {
        return find_responsible_branch(
            NodeProperties::GetControlInput(control_node));
      }

    case IrOpcode::kBranch:
      // This function stops at kIfTrue and kIfFalse
      UNREACHABLE();
    case IrOpcode::kSwitch:
      // This function stops at kIfValue and kIfDefault
      UNREACHABLE();

    default:
      if (control_node->op()->ControlInputCount() != 1) {
        PrintF("Unexpected node: ");
        control_node->Print();
      }
      DCHECK_EQ(1, control_node->op()->ControlInputCount());
      return find_responsible_branch(
          NodeProperties::GetControlInput(control_node));
  }
}

void BranchHintInference::PropagateFrequencyUp(Node* node, double frequency) {
  if (kPrint) PrintF("PropagateFrequencyUp for node: ");
  if (kPrint) node->Print();

  BasicBlock* block = schedule_->block(node);

  bool prev_is_loopexit = false;
  while (block) {
    Node* first_node = *(block->begin());
    Node* last_node = *(block->rbegin());
    if (kPrint) PrintF("Current block: %d\n", block->id().ToInt());

    if (first_node->opcode() == IrOpcode::kLoop) {
      if (!prev_is_loopexit) {
        if (kPrint) PrintF("Exiting: inside a loop.\n");
        return;
      } else {
        // If we are on a kLoop opcode (and coming from a kLoopExit), then we
        // don't set the frequency of the current basic block, since 1) we
        // wouldn't really make any use of this frequency later and 2) it's a
        // bit confusing because this frequency doesn't account for the loop
        // iterations. Still, we propagate the frequency upwards in the graph.
      }
    } else {
      if (kPrint)
        PrintF("Setting frequency of block %d\n", block->id().ToInt());
      frequencies_[block->id().ToInt()] = frequency;
    }

    if ((first_node->opcode() == IrOpcode::kIfTrue ||
         first_node->opcode() == IrOpcode::kIfFalse) &&
        !(last_node->opcode() == IrOpcode::kLoopExit)) {
      if (kPrint) PrintF("Exiting: inside a ifTrue/ifFalse. (not loopexit)\n");
      return;
    }

    prev_is_loopexit = last_node->opcode() == IrOpcode::kLoopExit;
    block = block->dominator();
  }
}

void BranchHintInference::PropagateFrequenciesDown() {
  for (BasicBlock* block : *(schedule_->rpo_order())) {
    BasicBlock* dominator = block->dominator();
    if (kPrint)
      PrintF("PropagateFrequenciesDown. Block %d\n", block->id().ToInt());
    if ((*(block->begin()))->opcode() == IrOpcode::kLoop) {
      if (kPrint) PrintF(" It's a loop, skipping\n");
      continue;
    } else {
      if (kPrint) PrintF(" Not a loop\n");
    }

    if (frequencies_[block->id().ToInt()].has_value()) {
      if (kPrint) PrintF("  Has a value, but there might be work\n");
      goto set_branches_freq;
    } else {
      if (kPrint) PrintF("  Has no frequency\n");
    }

    if (dominator == nullptr) {
      if (kPrint) PrintF(" Has no dominator, skipping.\n");
      continue;
    } else {
      if (kPrint) PrintF("Has a dominator\n");
    }

    if ((*(block->rbegin()))->opcode() == IrOpcode::kLoopExit) {
      if (kPrint) PrintF("  is LoopExit, looking at dominator's dominator\n");
      dominator = dominator->dominator();
      if (dominator == nullptr) {
        if (kPrint) PrintF("  dominator's dominator is null\n");
        continue;
      } else {
        if (kPrint) PrintF("  dominator has a dominator\n");
      }
    }

    if (dominator->control_input() != nullptr &&
        dominator->control_input()->opcode() == IrOpcode::kBranch &&
        (block->NodeAt(0)->opcode() == IrOpcode::kIfTrue ||
         block->NodeAt(0)->opcode() == IrOpcode::kIfFalse)) {
      // We are in the IfTrue/IfFalse of a Branch, we can't use the dominator's
      // frequency. Skipping.
      if (kPrint) PrintF(" In an IfTrue/IfFalse; skipping\n");
      continue;
    } else {
      if (kPrint) PrintF("  Not an iftrue/iffalse\n");
    }

    if (frequencies_[dominator->id().ToInt()].has_value()) {
      if (kPrint)
        PrintF("Dominator has frequency: %f\n",
               frequencies_[dominator->id().ToInt()].value());
      frequencies_[block->id().ToInt()] =
          frequencies_[dominator->id().ToInt()].value();
    } else {
      if (kPrint) PrintF("Dominator has no frequency, sadly\n");
      continue;
    }

  set_branches_freq:
    CHECK(frequencies_[block->id().ToInt()].has_value());
    if (block->control_input() != nullptr &&
        block->control_input()->opcode() == IrOpcode::kBranch) {
      // We are in a branch. We'd like to set the IfTrue and IfFalse frequencies
      // if possible.
      if (kPrint) PrintF("Gonna try to set branches frequencies\n");

      Node** projections = zone_->NewArray<Node*>(2);
      NodeProperties::CollectControlProjections(block->control_input(),
                                                projections, 2);
      Node* iftrue = projections[0];
      Node* iffalse = projections[1];

      auto iftrue_freq = GetFrequency(iftrue);
      auto iffalse_freq = GetFrequency(iffalse);

      if (iftrue_freq.has_value() && !iffalse_freq.has_value()) {
        // Setting the frequency of the IfFalse branch
        if (kPrint) PrintF("Setting IfFalse frequency\n");
        SetFrequency(iffalse, frequencies_[block->id().ToInt()].value() -
                                  iftrue_freq.value());

      } else if (iffalse_freq.has_value() && !iftrue_freq.has_value()) {
        // Setting the frequency of the IfTrue branch
        if (kPrint) PrintF("Setting IfTrue frequency\n");
        SetFrequency(iftrue, frequencies_[block->id().ToInt()].value() -
                                 iffalse_freq.value());

      } else {
        if (kPrint) PrintF("No frequency to set.\n");
      }

    } else {
      if (kPrint) PrintF("Not a branch; work is done\n");
    }
  }
}

void BranchHintInference::PropagateTrueFalseFrequencies() {
  for (BasicBlock* block : *(schedule_->rpo_order())) {
    if (kPrint)
      PrintF("PropagateTrueFalseFrequencies for block %d\n",
             block->id().ToInt());
    if (block->control_input() == nullptr) {
      if (kPrint) PrintF("  Has no control input!\n");
      continue;
    }
    double total_frequency = 0;
    bool all_successors_have_frequency = true;
    for (BasicBlock* successor : block->successors()) {
      if (frequencies_[successor->id().ToInt()].has_value()) {
        total_frequency += frequencies_[successor->id().ToInt()].value();
      } else {
        all_successors_have_frequency = false;
        break;
      }
    }
    if (all_successors_have_frequency) {
      if (kPrint)
        PrintF("  All successors have frequencies. Total = %f\n",
               total_frequency);
      PropagateFrequencyUp(block->control_input(), total_frequency);
      // frequencies_[block->id().ToInt()] = total_frequency;
    } else {
      if (kPrint) PrintF("  Some successors have no freq\n");
    }
  }
}

void BranchHintInference::DiscoverDeopt(Node* node) {
  DCHECK(node->opcode() == IrOpcode::kDeoptimize);
  if (kPrint) PrintF("DiscoverDeopt: ");
  if (kPrint) node->Print();
  PropagateFrequencyUp(node, 0);
}

void BranchHintInference::DiscoverCall(Node* node) {
  DCHECK(node->opcode() == IrOpcode::kJSCall ||
         node->opcode() == IrOpcode::kJSConstruct);
  if (kPrint) PrintF("DiscoverCall: ");
  if (kPrint) node->Print();

  CallFrequency frequency;
  if (node->opcode() == IrOpcode::kJSCall) {
    CallParameters const p = CallParametersOf(node->op());
    frequency = p.frequency();
  } else {
    ConstructParameters const p = ConstructParametersOf(node->op());
    frequency = p.frequency();
  }

  if (!frequency.IsKnown()) {
    if (kPrint) PrintF("Unknown frequency\n");
    return;
  }

  PropagateFrequencyUp(node, frequency.value());

  // bool likelyness;
  // if (frequency.value() <= kUnlikelyFrequencyThreshold) {
  //   PrintF("Likely call\n");
  //   likelyness = false;
  // } else if (frequency.value() >= 1 - kUnlikelyFrequencyThreshold) {
  //   PrintF("Unlikely call\n");
  //   likelyness = true;
  // } else {
  //   PrintF("No likelyness info\n");
  //   return;
  // }

  // if (auto previous_branch =
  //         find_responsible_branch(NodeProperties::GetControlInput(node))) {
  //   PrintF("previous_branch: ");
  //   previous_branch.value()->Print();
  //   if (auto old_likelyness =
  //           branches_likelyness_[previous_branch.value()->id()]) {
  //     DCHECK_EQ(old_likelyness, likelyness);
  //   }
  //   branches_likelyness_[previous_branch.value()->id()] = likelyness;
  // } else {
  //   PrintF("Could not find previous branch...\n");
  // }
}

void BranchHintInference::UpdateBranch(Node* node) {
  DCHECK_EQ(node->opcode(), IrOpcode::kBranch);

  // PrintF("Let's update this branch: ");
  // node->Print();

  if (BranchHintOf(node->op()) != BranchHint::kNone) {
    // The branch already has a hint, which takes precedence.
    return;
  }

  Node** projections = zone_->NewArray<Node*>(2);
  NodeProperties::CollectControlProjections(node, projections, 2);
  Node* iftrue = projections[0];
  Node* iffalse = projections[1];

  auto true_likelyness = branches_likelyness_[iftrue->id()];
  auto false_likelyness = branches_likelyness_[iffalse->id()];

  if (true_likelyness.has_value() && false_likelyness.has_value() &&
      true_likelyness.value() != false_likelyness.value()) {
    // PrintF("DECISION: OK, updating hint\n");
    BranchHint new_hint =
        true_likelyness.value() ? BranchHint::kTrue : BranchHint::kFalse;
    NodeProperties::ChangeOp(node, common()->Branch(new_hint));
  } else {
    // PrintF("DECISION: Nothing to do because: ");
    if (!true_likelyness.has_value()) {
      // PrintF("[Missing true likelyness] ");
    }
    if (!false_likelyness.has_value()) {
      // PrintF("[Missing false likelyness] ");
    }
    if (true_likelyness.has_value() && false_likelyness.has_value() &&
        true_likelyness.value() == false_likelyness.value()) {
      // PrintF("[true likelyness == false likelyness]");
    }
    // PrintF("\n");
  }
}

template <BranchHintInference::Phase phase>
void BranchHintInference::VisitNode(Node* node) {
  UNREACHABLE();
}

template <>
void BranchHintInference::VisitNode<BranchHintInference::Phase::kUpdate>(
    Node* node) {
  if (node->opcode() == IrOpcode::kBranch) {
    UpdateBranch(node);
  }

  for (int i = 0; i < node->op()->ControlInputCount(); ++i) {
    Enqueue<Phase::kUpdate>(NodeProperties::GetControlInput(node, i));
  }
}

template <>
void BranchHintInference::VisitNode<BranchHintInference::Phase::kDiscover>(
    Node* node) {
  if (node->opcode() == IrOpcode::kJSCall ||
      node->opcode() == IrOpcode::kJSConstruct) {
    DiscoverCall(node);
  }

  if (node->opcode() == IrOpcode::kDeoptimize) {
    DiscoverDeopt(node);
  }

  for (Node* input : node->inputs()) {
    Enqueue<Phase::kDiscover>(input);
  }
}

template <BranchHintInference::Phase phase>
void BranchHintInference::Enqueue(Node* node) {
  if (SeenInPhase<phase>(node)) return;
  SetSeenInPhase<phase>(node);
  to_visit_.push(node);
}

template <BranchHintInference::Phase phase>
void BranchHintInference::ProcessGraph() {
  Enqueue<phase>(graph_->end());
  while (!to_visit_.empty()) {
    Node* node = to_visit_.front();
    to_visit_.pop();
    VisitNode<phase>(node);
  }
}

void BranchHintInference::Reduce() {
  if (kPrint) PrintF("@@@@@@@ ComputeSchedule @@@@@@@\n");
  schedule_ = Scheduler::ComputeSchedule(zone_, graph_, Scheduler::kNoFlags,
                                         tick_counter_, profile_data_);

  if (kPrint) {
    const BasicBlockVector* all_blocks = schedule_->all_blocks();
    for (BasicBlock* block : *all_blocks) {
      PrintF("++ Block: ");
      block->Print();
      for (Node* node : *(block->nodes())) {
        PrintF("Node: ");
        node->Print();
      }
      PrintF("Dominator = ");
      BasicBlock* dom = block->dominator();
      if (dom != nullptr) {
        dom->Print();
      } else {
        PrintF("nothing\n");
      }
      PrintF("Control input: ");
      if (block->control_input() != nullptr) {
        block->control_input()->Print();
      } else {
        PrintF("nothing\n");
      }
    }
  }

  if (kPrint) PrintF("@@@@@@@ FIRST PHASE @@@@@@@\n");
  ProcessGraph<Phase::kDiscover>();
  PropagateTrueFalseFrequencies();
  PropagateFrequenciesDown();

  if (kPrint) {
    PrintF("\nFREQUENCIES: \n");
    for (BasicBlock* block : *(schedule_->all_blocks())) {
      auto maybe_freq = frequencies_[block->id().ToInt()];
      if (maybe_freq.has_value()) {
        PrintF("Block %d: %f\n", block->id().ToInt(), maybe_freq.value());
      } else {
        PrintF("Block %d: nothing\n", block->id().ToInt());
      }
    }
  }

  if (kPrint) PrintF("\n@@@@@@@ SECOND PHASE @@@@@@@\n");
  // ProcessGraph<Phase::kUpdate>();
  UpdateHints();
}

}  // namespace compiler
}  // namespace internal
}  // namespace v8
