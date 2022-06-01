// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_BRANCH_HINT_INFERENCE_H_
#define V8_COMPILER_BRANCH_HINT_INFERENCE_H_

#include "src/builtins/profile-data-reader.h"
#include "src/codegen/tick-counter.h"
#include "src/compiler/common-operator.h"
#include "src/compiler/node-marker.h"
#include "src/compiler/node.h"
#include "src/compiler/schedule.h"
#include "src/zone/zone.h"

namespace v8 {
namespace internal {
namespace compiler {

// Forward declare.
class JSGraph;

class V8_EXPORT_PRIVATE BranchHintInference final {
 public:
  BranchHintInference(Zone* zone, Graph* graph, CommonOperatorBuilder* common,
                      TickCounter* tick_counter,
                      const ProfileDataFromFile* profile_data);
  ~BranchHintInference() = default;

  void Reduce();

 private:
  enum class Phase { kDiscover, kUpdate };

  base::Optional<Node*> find_responsible_branch(Node* control_node);

  // PropagateFrequencyUp propagates the frequency of |node| to its basic block
  // and its dominators. Conversely, PropagateFrequenciesDown propagates all of
  // the frequencies of the graph downwards (ie, from basic blocks to their
  // successors). An example:
  //
  //    x += 3;
  //    f(x);
  //    x *= 42;
  //
  // We'll assume, for simplicity, that those 3 instructions have their own
  // basic blocks. PropagateFrequencyUp, called on "f(x)" will propagate the
  // frequency of "f(x)" to "x += 3". After ProcessGraph<kDiscover> is complete,
  // we still have no frequency information for "x *= 42".
  // PropagateFrequenciesDown will thus propagate the frequency of "x += 3" to
  // "f(x)" (this is a no-op since "f(x)" already has a frequency though), and
  // then from "f(x)" to "x *= 42".
  void PropagateFrequencyUp(Node* node, double value);
  void PropagateFrequenciesDown();

  // When both sides of an if/else have a frequency,
  // PropagateTrueFalseFrequencies sets the frequency of the dominating "Branch"
  // basic block (and propagates it upwards with PropagateFrequencyUp).
  void PropagateTrueFalseFrequencies();

  void UpdateBranch(Node* node);
  void DiscoverCall(Node* node);
  void DiscoverDeopt(Node* node);

  template <Phase phase>
  void VisitNode(Node* node);

  template <Phase phase>
  void Enqueue(Node* node);

  template <Phase phase>
  void ProcessGraph();

  void UpdateHints();

  template <Phase phase>
  bool SeenInPhase(Node* node) {
    int seen_value = seen_.Get(node);
    if (seen_value == kNotSeen) {
      return false;
    } else if (phase == Phase::kDiscover) {
      return seen_value == kSeenInDiscover;
    } else {
      return seen_value == kSeenInUpdate;
    }
  }

  template <Phase phase>
  void SetSeenInPhase(Node* node) {
    int value = phase == Phase::kDiscover ? kSeenInDiscover : kSeenInUpdate;
    seen_.Set(node, value);
  }

  base::Optional<double> GetFrequency(BasicBlock* block) {
    return frequencies_[block->id().ToInt()];
  }
  base::Optional<double> GetFrequency(Node* node) {
    return GetFrequency(schedule_->block(node));
  }
  void SetFrequency(BasicBlock* block, double frequency) {
    frequencies_[block->id().ToInt()] = frequency;
  }
  void SetFrequency(Node* node, double frequency) {
    SetFrequency(schedule_->block(node), frequency);
  }

  const int kNotSeen = 0;
  const int kSeenInDiscover = 1;
  const int kSeenInUpdate = 2;

  // TODO(dmercadier): this should be defined globally for Turbofan.
  static const unsigned int kLoopExitBackedgeIndex = 1;

  // const double kUnlikelyFrequencyThreshold = 0.01;
  const double kDeferThresholdFactor = 98;

  const static bool kPrint = false;

  CommonOperatorBuilder* common() { return common_; }

  Graph* const graph_;
  Zone* zone_;
  ZoneQueue<Node*> to_visit_;
  ZoneVector<base::Optional<bool>> branches_likelyness_;
  NodeMarker<uint8_t> seen_;
  CommonOperatorBuilder* common_;
  TickCounter* const tick_counter_;
  const ProfileDataFromFile* profile_data_;
  Schedule* schedule_;
  ZoneVector<base::Optional<double>> frequencies_;
};

}  // namespace compiler
}  // namespace internal
}  // namespace v8

#endif  // V8_COMPILER_BRANCH_HINT_INFERENCE_H_
