// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_CHECK_MINIMIZATION_REDUCER_H_
#define V8_COMPILER_TURBOSHAFT_CHECK_MINIMIZATION_REDUCER_H_

#include <compare>

#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/index.h"
#include "src/compiler/turboshaft/operations.h"
#include "src/compiler/turboshaft/representations.h"
#include "src/compiler/turboshaft/sidetable.h"
#include "src/compiler/turboshaft/utils.h"
#include "src/zone/zone-containers.h"

namespace v8::internal::compiler::turboshaft {

#include "src/compiler/turboshaft/define-assembler-macros.inc"

struct Bound {
  enum Kind : uint8_t {
    kNone,
    kConstant,  // b
    kAffine,    // ax+b
    kOverflowLimit,
  };

  int64_t a;
  int64_t b;
  Kind kind;
  OpIndex x;

  Bound() : Bound(kNone, 0, OpIndex::Invalid(), 0) {}
  Bound(Kind kind, int64_t a, OpIndex x, int64_t b)
      : a(a), b(b), kind(kind), x(x) {
    DCHECK_EQ(x.valid(), kind == Kind::kAffine);
  }

  static Bound None() { return Bound{}; }
  static Bound Constant(int64_t b) { return Bound{kConstant, 0, {}, b}; }
  static Bound Affine(int64_t a, OpIndex x, int64_t b) {
    return Bound{kAffine, a, x, b};
  }
  static Bound OverflowLimit() { return Bound{kOverflowLimit, 0, {}, 0}; }

  void ToStream(std::ostream& stream) const {
    switch (kind) {
      case kNone:
        stream << "?";
        break;
      case kConstant:
        stream << b;
        break;
      case kAffine:
        stream << a << "*v" << x.id() << (b > 0 ? "+" : "") << b;
        break;
      case kOverflowLimit:
        stream << "ovf";
        break;
    }
  }
};

inline constexpr bool operator==(const Bound& lhs, const Bound& rhs) {
  return lhs.kind == rhs.kind && lhs.x == rhs.x && lhs.b == rhs.b &&
         lhs.a == rhs.a;
}

inline std::ostream& operator<<(std::ostream& stream, const Bound& bound) {
  bound.ToStream(stream);
  return stream;
}

class ValueInformation {
 public:
  enum ObjectKind : uint8_t {
    kSmiObject = 1,
    kAny = 0xFF,
  };

  uint8_t object_kind = ObjectKind::kAny;
  Bound lower_bound;
  Bound upper_bound;

  ValueInformation(uint8_t object_kind = ObjectKind::kAny,
                   Bound lower_bound = {}, Bound upper_bound = {})
      : object_kind(object_kind),
        lower_bound(lower_bound),
        upper_bound(upper_bound) {}

  bool operator==(const ValueInformation& other) const {
    return object_kind == other.object_kind &&
           lower_bound == other.lower_bound && upper_bound == other.upper_bound;
  }

  void ToStream(std::ostream& stream) const {
    stream << lower_bound << " <= [";
    if (object_kind == kAny)
      stream << "any";
    else if (object_kind == kSmiObject)
      stream << "smi";
    else
      UNIMPLEMENTED();
    stream << "] <= " << upper_bound;
  }
};

inline std::ostream& operator<<(std::ostream& stream,
                                const ValueInformation& vi) {
  vi.ToStream(stream);
  return stream;
}

template <typename State, typename Analysis>
class AnalysisBase {
 protected:
  using state_t = State;
  using analysis_t = Analysis;
  using table_t = SnapshotTable<state_t>;

  AnalysisBase(const Graph& graph, Zone* zone)
      : graph_(graph),
        table_(zone),
        op_to_key_mapping_(zone, &graph),
        block_to_snapshot_mapping_(graph.block_count(), zone),
        predecessors_(zone) {}

  void RunSinglePassAnalysis() {
    for (uint32_t unprocessed_index = 0;
         unprocessed_index < graph_.block_count(); ++unprocessed_index) {
      BlockIndex block_index = static_cast<BlockIndex>(unprocessed_index);
      const Block& block = graph_.Get(block_index);

      analysis()->ProcessBlock(block_index, block);
    }
  }

  void ProcessBlock(BlockIndex block_index, const Block& block,
                    bool revisit_loop_header = false) {
    // Seal the current block first.
    if (table_.IsSealed()) {
      DCHECK_NULL(current_block_);
    } else {
      // If we process a new block while the previous one is still unsealed, we
      // finalize it.
      DCHECK_NOT_NULL(current_block_);
      DCHECK(current_block_->index().valid());
      block_to_snapshot_mapping_[current_block_->index()].Set(table_.Seal());
      current_block_ = nullptr;
    }

    // Collect the snapshots of all predecessors.
    {
      predecessors_.clear();
      for (const Block* pred : block.PredecessorsIterable()) {
        typename table_t::MaybeSnapshot pred_snapshot =
            block_to_snapshot_mapping_[pred->index()];
        if (pred_snapshot.has_value()) {
          predecessors_.push_back(pred_snapshot.value());
        } else {
          // The only case where we might not have a snapshot for the
          // predecessor is when we visit a loop header for the first time.
          DCHECK(block.IsLoop() && pred == block.LastPredecessor() &&
                 !revisit_loop_header);
        }
      }
      std::reverse(predecessors_.begin(), predecessors_.end());
    }

    // Start a new snapshot for this block by merging information from
    // predecessors.
    {
      using namespace std::placeholders;
      auto merge_fun = std::bind(&analysis_t::MergeState, analysis(), _1, _2);
      table_.StartNewSnapshot(base::VectorOf(predecessors_), merge_fun);
    }

    current_block_ = &block;

    if (trace_enabled_) {
      std::cout << "B" << block_index.id() << ":\n";
    }

    // Process operations in this block.
    auto op_range = graph_.OperationIndices(block);
    for (auto it = op_range.begin(); it != op_range.end(); ++it) {
      OpIndex index = *it;
      const Operation& op = graph_.Get(index);
      analysis()->ProcessOperation(index, op);

      if (trace_enabled_) {
        std::cout << std::setw(4) << std::right << index.id() << ": " << op
                  << "\n";
        for (auto key_it = op_to_key_mapping_.begin();
             key_it != op_to_key_mapping_.end(); ++key_it) {
          OpIndex index_with_state = key_it->first;
          std::cout << "      " << index_with_state << " -> "
                    << GetState(index_with_state) << "\n";
        }
      }
    }
  }

  const bool trace_enabled_ = false;

  state_t GetState(OpIndex index) {
    auto key = GetOrCreateKey(index);
    return table_.Get(key);
  }

  void SetState(OpIndex index, const state_t& state) {
    auto key = GetOrCreateKey(index);
    table_.Set(key, state);
  }

  table_t::Key GetOrCreateKey(OpIndex index) {
    const typename table_t::Key* pkey;
    if (op_to_key_mapping_.contains(index, &pkey)) return *pkey;
    typename table_t::Key key = table_.NewKey();
    op_to_key_mapping_[index] = key;
    return key;
  }

  analysis_t* analysis() { return static_cast<analysis_t*>(this); }
  const analysis_t* analysis() const {
    return static_cast<const analysis_t*>(this);
  }

  const Graph& graph() const { return graph_; }

 public:
 private:
  const Graph& graph_;
  table_t table_;
  SparseOpIndexSideTable<typename table_t::Key> op_to_key_mapping_;
  FixedBlockSidetable<typename table_t::MaybeSnapshot>
      block_to_snapshot_mapping_;
  ZoneVector<typename table_t::Snapshot> predecessors_;
  const Block* current_block_ = nullptr;
};

class ValueInformationAnalysis
    : public AnalysisBase<ValueInformation, ValueInformationAnalysis> {
  using Base = AnalysisBase<ValueInformation, ValueInformationAnalysis>;

 public:
  ValueInformationAnalysis(const Graph& graph, Zone* zone)
      : Base(graph, zone) {}

  void Run(
      SparseOpIndexSideTable<std::pair<OpIndex, ValueInformation>>& result) {
    result_ = &result;
    Base::RunSinglePassAnalysis();
  }

  void ProcessOperation(OpIndex index, const Operation& op) {
    switch (op.opcode) {
      case Opcode::kDeoptimizeIf:
        return ProcessDeoptimizeIf(index, op.Cast<DeoptimizeIfOp>());
      case Opcode::kConvertJSPrimitiveToUntaggedOrDeopt:
        return ProcessConvertJSPrimitiveToUntaggedOrDeopt(
            index, op.Cast<ConvertJSPrimitiveToUntaggedOrDeoptOp>());
      default:
        break;
    }
  }

  void ProcessDeoptimizeIf(OpIndex index, const DeoptimizeIfOp& deoptimize_if) {
    if (!deoptimize_if.negated) return;

    if (const ObjectIsOp* object_is =
            graph().Get(deoptimize_if.condition()).TryCast<ObjectIsOp>()) {
      if (object_is->kind == ObjectIsOp::Kind::kSmi) {
        state_t s = GetState(object_is->input());
        s.object_kind = ValueInformation::kSmiObject;
        SetState(object_is->input(), s);
        return;
      }
    }
  }

  void ProcessConvertJSPrimitiveToUntaggedOrDeopt(
      OpIndex index,
      const ConvertJSPrimitiveToUntaggedOrDeoptOp& convert_or_deopt) {
    OpIndex input_index = convert_or_deopt.input();
    (*result_)[index] = std::make_pair(input_index, GetState(input_index));

    // TODO: Gather some additional information.
  }

  state_t MergeState(table_t::Key, base::Vector<const state_t> predecessors) {
    uint8_t object_kind = predecessors[0].object_kind;
    for (size_t i = 1; i < predecessors.size(); ++i) {
      object_kind |= predecessors[i].object_kind;
    }
    return ValueInformation{object_kind};
  }

 private:
  SparseOpIndexSideTable<std::pair<OpIndex, ValueInformation>>* result_ =
      nullptr;
};

template <typename Next>
class CheckMinimizationReducer
    : public UniformReducerAdapter<CheckMinimizationReducer, Next> {
 public:
  TURBOSHAFT_REDUCER_BOILERPLATE(PreconditionOptimization)

  using Adapter = UniformReducerAdapter<CheckMinimizationReducer, Next>;

  void Analyze() {
    ValueInformationAnalysis analysis(graph_, temp_zone_);

    analysis.Run(value_info_);

    Next::Analyze();
  }

  OpIndex REDUCE_INPUT_GRAPH(ConvertJSPrimitiveToUntaggedOrDeopt)(
      OpIndex ig_index, const ConvertJSPrimitiveToUntaggedOrDeoptOp& op) {
    const std::pair<OpIndex, ValueInformation>* pinfo;
    if (value_info_.contains(ig_index, &pinfo)) {
      if (pinfo->first == op.input()) {
        const ValueInformation& info = pinfo->second;
        // Check if we can simplify this with the given information.
        using JSP = ConvertJSPrimitiveToUntaggedOrDeoptOp::JSPrimitiveKind;
        switch (op.from_kind) {
          case JSP::kNumberOrString: {
            if (info.object_kind == ValueInformation::kSmiObject) {
              // We can only have a Smi here, so we can simplify.
              return __ ConvertJSPrimitiveToUntagged(
                  __ MapToNewGraph(V<Smi>::Cast(op.input())),
                  ConvertJSPrimitiveToUntaggedOp::UntaggedKind::kArrayIndex,
                  ConvertJSPrimitiveToUntaggedOp::InputAssumptions::kSmi);
            }
            break;
          }
          default:
            break;
        }
      }
    }

    return Next::ReduceInputGraphConvertJSPrimitiveToUntaggedOrDeopt(ig_index,
                                                                     op);
  }

 private:
  const Graph& graph_{__ input_graph()};
  Zone* temp_zone_{__ phase_zone()};
  SparseOpIndexSideTable<std::pair<OpIndex, ValueInformation>> value_info_{
      temp_zone_, &graph_};
};

#include "src/compiler/turboshaft/undef-assembler-macros.inc"

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_CHECK_MINIMIZATION_REDUCER_H_
