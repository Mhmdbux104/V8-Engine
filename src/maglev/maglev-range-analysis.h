// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_MAGLEV_MAGLEV_RANGE_ANALYSIS_H_
#define V8_MAGLEV_MAGLEV_RANGE_ANALYSIS_H_

#include "src/base/logging.h"
#include "src/common/globals.h"
#include "src/maglev/maglev-graph-printer.h"
#include "src/maglev/maglev-graph.h"
#include "src/maglev/maglev-interpreter-frame-state.h"
#include "src/maglev/maglev-ir.h"
#include "src/zone/zone-containers.h"

#define TRACE_RANGE(...)                                    \
  do {                                                      \
    if (V8_UNLIKELY(v8_flags.trace_maglev_range_analysis && \
                    graph_->is_tracing_enabled())) {        \
      StdoutStream{} << __VA_ARGS__ << std::endl;           \
    }                                                       \
  } while (false)

namespace v8::internal::maglev {

struct Range {
  static const int64_t kInfMin = INT64_MIN;
  static const int64_t kInfMax = INT64_MAX;

  constexpr Range(int64_t min, int64_t max) : min_(min), max_(max) {
    if (!is_empty()) {
      DCHECK_IMPLIES(min != kInfMin, IsSafeInteger(min_));
      DCHECK_IMPLIES(max != kInfMax, IsSafeInteger(max_));
      DCHECK_LE(min_, max_);
    }
  }

  explicit Range(int64_t value) : Range(value, value) {}

  std::optional<int64_t> min() const {
    if (min_ == kInfMin) return {};
    return min_;
  }

  std::optional<int64_t> max() const {
    if (max_ == kInfMax) return {};
    return max_;
  }

  static constexpr Range All() { return Range(kInfMin, kInfMax); }
  static constexpr Range Empty() { return Range(kInfMax, kInfMin); }
  static constexpr Range Smi() { return Range(Smi::kMinValue, Smi::kMaxValue); }
  static constexpr Range Int32() { return Range(INT32_MIN, INT32_MAX); }
  static constexpr Range SafeInt() {
    return Range(kMinSafeInteger, kMaxSafeInteger);
  }

  bool is_all() const { return min_ == kInfMin && max_ == kInfMax; }
  bool is_empty() const { return max_ < min_; }

  bool contains(int64_t value) const { return min_ <= value && value <= max_; }

  bool contains(Range other) const {
    if (other.is_empty()) return true;
    if (is_empty()) return false;
    return min_ <= other.min_ && max_ >= other.max_;
  }

  bool overlaps(Range other) {
    if (is_empty() || other.is_empty()) return false;
    return min_ <= other.max_ && max_ >= other.min_;
  }

  bool operator==(const Range& other) const = default;

  bool operator<=(const Range& other) const {
    return *this == Range::Intersect(*this, other);
  }

  static Range Union(Range r1, Range r2) {
    if (r1.is_empty()) return r2;
    if (r2.is_empty()) return r1;
    int64_t min = std::min(r1.min_, r2.min_);
    int64_t max = std::max(r1.max_, r2.max_);
    if (!IsSafeInteger(min)) min = kInfMin;
    if (!IsSafeInteger(max)) max = kInfMax;
    return Range(min, max);
  }

  static Range Intersect(Range r1, Range r2) {
    if (r1.is_empty() || r2.is_empty()) return Range::Empty();
    int64_t min = std::max(r1.min_, r2.min_);
    int64_t max = std::min(r1.max_, r2.max_);
    if (!IsSafeInteger(min)) min = kInfMin;
    if (!IsSafeInteger(max)) max = kInfMax;
    if (min <= max) return Range(min, max);
    return Range::Empty();
  }

  static Range Widen(Range range, Range new_range) {
    if (range.is_empty()) return new_range;
    if (new_range.is_empty()) return range;
    int64_t min = (new_range.min_ < range.min_) ? kInfMin : range.min_;
    int64_t max = (new_range.max_ > range.max_) ? kInfMax : range.max_;
    Range widened_range = Range(min, max);
    // For soundness, widen operation must be an over-approximation.
    DCHECK_LE(Range::Union(range, new_range), widened_range);
    return widened_range;
  }

  // [a, b] + [c, d] = [a+c, b+d]
  static Range Add(Range r1, Range r2) {
    if (r1.is_empty() || r2.is_empty()) return Range::Empty();
    int64_t min = kInfMin;
    if (r1.min_ != kInfMin && r2.min_ != kInfMin) {
      min = r1.min_ + r2.min_;
      if (!IsSafeInteger(min)) min = kInfMin;
    }
    int64_t max = kInfMax;
    if (r1.max_ != kInfMax && r2.max_ != kInfMax) {
      max = r1.max_ + r2.max_;
      if (!IsSafeInteger(max)) max = kInfMax;
    }
    return Range(min, max);
  }

  // [a, b] - [c, d] = [a-c, b-d]
  static Range Sub(Range r1, Range r2) { UNIMPLEMENTED(); }

  // [a, b] * [c, d] = [min(ac,ad,bc,bd), max(ac,ad,bc,bd)]
  static Range Mul(Range r1, Range r2) { UNIMPLEMENTED(); }

  // [a, b] / [c, d] = [min(a/c,a/d,b/c,b/d), max(a/c,a/d,b/c,b/d)]
  // If [c, d] contains 0, then return All().
  static Range Div(Range r1, Range r2) { UNIMPLEMENTED(); }

  Range ConstrainLessEqual(Range upper_bound) {
    int64_t new_max = std::min(max_, upper_bound.max_);
    if (!IsSafeInteger(new_max)) new_max = kInfMax;
    // if (new_max < min_) return Empty();
    // return Range(range.min_, max);
    max_ = new_max;
    return *this;
  }

  Range ConstraintGreater(Range lower_bound) {
    int64_t new_min = std::max(min_, lower_bound.min_);
    // if (range.max_ < new_min) return Empty();
    if (!IsSafeInteger(new_min)) new_min = kInfMin;
    // return Range(min, range.max_);
    min_ = new_min;
    return *this;
  }

  friend std::ostream& operator<<(std::ostream& os, const Range& r) {
    os << "[";
    if (r.min_ == kInfMin) {
      os << "-∞";
    } else {
      os << r.min_;
    }
    os << ", ";
    if (r.max_ == kInfMax) {
      os << "+∞";
    } else {
      os << r.max_;
    }
    os << "]";
    return os;
  }

 private:
  // These values are either in the safe integer range or they are kInfMin
  // and/or kInfMax.
  int64_t min_;
  int64_t max_;
};

class NodeRanges {
 public:
  explicit NodeRanges(Graph* graph)
      : graph_(graph), ranges_(graph->max_block_id(), zone()) {}

  Range Get(BasicBlock* block, ValueNode* node) {
    if (IsConstantNode(node->opcode())) {
      return GetConstantRange(node);
    }
    if (SameRangeAsFirstInput(node->opcode())) {
      return Get(block, node->input_node(0));
    }
    auto*& map = ranges_[block->id()];
    DCHECK_NOT_NULL(map);
    auto it = map->find(node);
    if (it == map->end()) return Range::All();
    return it->second;
  }

  void ProcessGraph() {
    ZoneVector<BasicBlock*> bbs(zone());
    BasicBlock* prologue = *graph_->begin();
    bbs.push_back(prologue);
    ranges_[prologue->id()] = zone()->New<ZoneMap<ValueNode*, Range>>(zone());
    while (!bbs.empty()) {
      BasicBlock* block = bbs.back();
      bbs.pop_back();
      ProcessBlock(block);

      // If a loop backedge.
      if (auto control = block->control_node()->TryCast<JumpLoop>()) {
        if (!ProcessLoopPhisBackedge(control->target(), block)) {
          // We didn't reach a fixpoint for this loop, try this loop header
          // again.
          bbs.push_back(control->target());
        }
        continue;
      }

      block->ForEachSuccessor([&](BasicBlock* succ) {
        Join(succ, block);
        if (succ->has_state() && succ->has_phi()) {
          ProcessPhis(succ, block);
        }
        ProcessNodeBase(block->control_node(), succ);
        bbs.push_back(succ);
      });
    }
  }

  void Print() {
    std::cout << "Node ranges:\n";
    for (BasicBlock* block : graph_->blocks()) {
      int id = block->id();
      std::cout << "Block b" << id << ":\n";
      auto* map = ranges_[id];
      if (!map) continue;
      for (auto& [node, range] : *map) {
        std::cout << "  " << PrintNodeLabel(node) << ": " << PrintNode(node)
                  << ": " << range << std::endl;
      }
    }
  }

 private:
  Graph* graph_;
  // TODO(victorgomes): Use SnapshotTale.
  ZoneVector<ZoneMap<ValueNode*, Range>*> ranges_;
  BasicBlock* current_block_ = nullptr;

  Zone* zone() const { return graph_->zone(); }

  static bool SameRangeAsFirstInput(Opcode opcode) {
    switch (opcode) {
      case Opcode::kIdentity:
      case Opcode::kReturnedValue:
      case Opcode::kInt32ToNumber:
        return true;
      default:
        return false;
    }
  }

  void Update(BasicBlock* block, ValueNode* node, Range range) {
    auto* map = ranges_[block->id()];
    DCHECK_NOT_NULL(map);
    auto it = map->find(node);
    if (it == map->end()) {
      map->emplace(node, range);
    } else {
      Range new_range = Range::Union(it->second, range);
      if (new_range.is_all()) {
        map->erase(it);
      } else {
        it->second = new_range;
      }
    }
  }

  void Update(ValueNode* node, Range range) {
    DCHECK_NOT_NULL(current_block_);
    Update(current_block_, node, range);
  }

  // It differs from Update, since it does not Union the known value.
  void NarrowUpdate(BasicBlock* block, ValueNode* node, Range narrowed_range) {
    if (IsConstantNode(node->opcode())) {
      return;
    }
    auto* map = ranges_[block->id()];
    DCHECK_NOT_NULL(map);
    auto it = map->find(node);
    if (it == map->end()) {
      map->emplace(node, narrowed_range);
    } else {
      it->second = narrowed_range;
    }
  }

  Range Get(ValueNode* node) {
    DCHECK_NOT_NULL(current_block_);
    return Get(current_block_, node);
  }

  Range GetConstantRange(ValueNode* node) {
    // TODO(victorgomes): Support other constant nodes.
    switch (node->opcode()) {
      case Opcode::kInt32Constant:
        return Range(node->Cast<Int32Constant>()->value());
      case Opcode::kUint32Constant:
        return Range(node->Cast<Uint32Constant>()->value());
      case Opcode::kSmiConstant:
        return Range(node->Cast<SmiConstant>()->value().value());
      case Opcode::kFloat64Constant: {
        double value = node->Cast<Float64Constant>()->value().get_scalar();
        if (!IsSafeInteger(value)) return Range::All();
        int64_t int_value = static_cast<int64_t>(value);
        return Range{int_value, int_value};
      }
      default:
        return Range::All();
    }
  }

  void Join(BasicBlock* block, BasicBlock* pred) {
    auto*& map = ranges_[block->id()];
    auto*& pred_map = ranges_[pred->id()];
    DCHECK_NOT_NULL(pred_map);
    if (map == nullptr) {
      map = zone()->New<ZoneMap<ValueNode*, Range>>(*pred_map);
      return;
    }
    for (auto it = map->begin(); it != map->end(); ++it) {
      auto pred_it = pred_map->find(it->first);
      if (pred_it != pred_map->end()) {
        it->second = Range::Union(it->second, pred_it->second);
      }
    }
  }

  void ProcessPhis(BasicBlock* block, BasicBlock* pred) {
    int predecessor_id = 0;
    for (int i = block->predecessor_count() - 1; i >= 0; i--) {
      if (block->predecessor_at(i) == pred) {
        predecessor_id = i;
      }
    }
    for (Phi* phi : *block->phis()) {
      Update(block, phi, Get(pred, phi->input_node(predecessor_id)));
    }
  }

  // Returns true if the loop reach a fixpoint.
  bool ProcessLoopPhisBackedge(BasicBlock* block, BasicBlock* backedge_pred) {
    if (!block->has_phi()) return true;
    if (ranges_[block->id()] == nullptr) {
      // It must be a resumable loop.
      ranges_[block->id()] = zone()->New<ZoneMap<ValueNode*, Range>>(
          *ranges_[backedge_pred->id()]);
      return false;
    }
    int backedge_id = block->state()->predecessor_count() - 1;
    DCHECK_EQ(backedge_pred, block->backedge_predecessor());
    bool is_done = true;
    for (Phi* phi : *block->phis()) {
      auto range = Get(block, phi);
      auto backedge = Get(backedge_pred, phi->input_node(backedge_id));
      auto widened = Range::Widen(range, backedge);
      TRACE_RANGE("[ranges]: Processing " << PrintNodeLabel(phi) << ": "
                                          << PrintNode(phi) << ":");
      TRACE_RANGE("  before = " << range);
      TRACE_RANGE("  new    = " << backedge);
      TRACE_RANGE("  widen  = " << widened);
      if (range != widened) {
        is_done = false;
        Update(block, phi, widened);
      }
    }
    return is_done;
  }

  void ProcessNode(CheckedSmiUntag* node) {
    Update(node, Range::Intersect(Get(node->input_node(0)), Range::Smi()));
  }
  void ProcessNode(TruncateCheckedNumberOrOddballToInt32* node) {
    Update(node, Range::Intersect(Get(node->input_node(0)), Range::Int32()));
  }
  void ProcessNode(Int32IncrementWithOverflow* node) {
    Update(node, Range::Add(Get(node->input_node(0)), Range(1)));
  }
  void ProcessNode(Int32AddWithOverflow* node) {
    Update(node,
           Range::Add(Get(node->input_node(0)), Get(node->input_node(1))));
  }
  void ProcessNode(Int32ToNumber* node) {
    // TODO(victorgomes): Maybe this should just be read directly from Get?
    Update(node, Get(current_block_, node->input_node(0)));
  }

  void ProcessNode(Node* node) {}

  void ProcessNodeBase(NodeBase* node) {
    switch (node->opcode()) {
#define CASE(OPCODE)                   \
  case Opcode::k##OPCODE:              \
    ProcessNode(node->Cast<OPCODE>()); \
    break;
      NODE_LIST(CASE)
#undef CASE
      default:
        UNREACHABLE();
    }
  }

  void ProcessBlock(BasicBlock* block) {
    current_block_ = block;
    for (Node* node : block->nodes()) {
      if (node == nullptr) continue;
      ProcessNodeBase(node);
    }
  }

  void ProcessControlNodeFor(BranchIfInt32Compare* node, BasicBlock* succ) {
    ValueNode* lhs = node->input_node(0);
    ValueNode* rhs = node->input_node(1);
    Range lhs_range = Get(succ, lhs);
    Range rhs_range = Get(succ, rhs);
    if (node->if_true() == succ) {
      NarrowUpdate(succ, lhs, lhs_range.ConstrainLessEqual(rhs_range));
      NarrowUpdate(succ, rhs, rhs_range.ConstraintGreater(lhs_range));
    } else {
      DCHECK_EQ(node->if_false(), succ);
      NarrowUpdate(succ, lhs, lhs_range.ConstraintGreater(rhs_range));
      NarrowUpdate(succ, rhs, rhs_range.ConstrainLessEqual(lhs_range));
    }
  }

  void ProcessControlNodeFor(ControlNode* node, BasicBlock* succ) {}

  void ProcessNodeBase(ControlNode* node, BasicBlock* succ) {
    switch (node->opcode()) {
#define CASE(OPCODE)                                   \
  case Opcode::k##OPCODE:                              \
    ProcessControlNodeFor(node->Cast<OPCODE>(), succ); \
    break;
      CONTROL_NODE_LIST(CASE)
#undef CASE
      default:
        UNREACHABLE();
    }
  }
};

}  // namespace v8::internal::maglev

#endif  // V8_MAGLEV_MAGLEV_RANGE_ANALYSIS_H_
