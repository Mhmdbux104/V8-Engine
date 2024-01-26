// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_SIMPLIFIED_LOWERING_REDUCER_H_
#define V8_COMPILER_TURBOSHAFT_SIMPLIFIED_LOWERING_REDUCER_H_

#include <limits>

#include "src/base/utils/random-number-generator.h"
#include "src/compiler/globals.h"
#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/builtin-call-descriptors.h"
#include "src/compiler/turboshaft/index.h"
#include "src/compiler/turboshaft/operations.h"
#include "src/compiler/turboshaft/phase.h"
#include "src/compiler/turboshaft/representations.h"
#include "src/compiler/turboshaft/sidetable.h"
#include "src/compiler/turboshaft/utils.h"

namespace v8::internal::compiler::turboshaft {

#include "src/compiler/turboshaft/define-assembler-macros.inc"

using TType = v8::internal::compiler::Type;

constexpr uint32_t kInvalid = std::numeric_limits<uint32_t>::max();
enum SpeculativeNumberBinopLowering : uint32_t {
  // +
  kWord32Add = 1,
  kFloat64Add = 2,
  kGenericAdd = 3,

  // |
  kTruncatingWord32BitwiseOr = 11,
};
enum JSComparisonLowering : uint32_t {
  kFloat64LessThan,
};

using Rep = RegisterRepresentation;

enum class CheckKind {
  kNone,
  kSigned32,
  kNumberOrOddball,
};

struct InputRequirement {
  Rep representation;
  CheckKind type_check;
};

struct Data {
  struct OperationData {
    uint32_t lowering = kInvalid;
    TType output_type = TType::None();
  };

  FixedOpIndexSidetable<OperationData> operation;

  Data(const Graph& graph, Zone* phase_zone)
      : operation(graph.op_id_count(), phase_zone, &graph) {}

  void Print(const Graph& graph, std::ostream& os) const {
    os << "=== Operation Data: ===\n";
    for (const OpIndex index : graph.AllOperationIndices()) {
      os << std::setw(3) << index.id() << ": " << graph.Get(index)
         << "\n     lowering = " << operation[index].lowering
         << "\n     output_type = " << operation[index].output_type << "\n";
    }
  }
};

class FeedbackConsumptionPass {
 public:
  FeedbackConsumptionPass(const Graph& graph, Zone* phase_zone, Data* data)
      : graph_(graph),
        table_(phase_zone),
        op_to_key_mapping_(graph.op_id_count(), phase_zone, &graph),
        block_to_snapshot_mapping_(graph.block_count(), phase_zone),
        predecessors_(phase_zone),
        phase_zone_(phase_zone),
        data_(data) {}

  void Run() {
    for (uint32_t next_block_id = 0; next_block_id < graph_.block_count();) {
      BlockIndex block_index = static_cast<BlockIndex>(next_block_id);
      ++next_block_id;
      const Block& block = graph_.Get(block_index);

      ProcessBlock(block, &next_block_id);
    }
  }

  void ProcessBlock(const Block& block, uint32_t* next_block_id) {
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
        auto pred_snapshot = block_to_snapshot_mapping_[pred->index()];
        if (pred_snapshot.has_value()) {
          predecessors_.push_back(pred_snapshot.value());
        } else {
          // The only case where we might not have a snapshot for the
          // predecessor is when we visit a loop header for the first time.
          //          DCHECK(block.IsLoop() && pred == block.LastPredecessor()
          //          &&
          //                 !revisit_loop_header);
        }
      }
      std::reverse(predecessors_.begin(), predecessors_.end());
    }

    // Start a new snapshot for this block by merging information from
    // predecessors.
    {
      auto MergeTypes = [&](table_t::Key,
                            base::Vector<const TType> predecessors) -> TType {
        DCHECK_GT(predecessors.size(), 0);
        TType result_type = predecessors[0];
        for (size_t i = 1; i < predecessors.size(); ++i) {
          result_type = TType::Union(result_type, predecessors[i], phase_zone_);
        }
        return result_type;
      };

      table_.StartNewSnapshot(base::VectorOf(predecessors_), MergeTypes);
    }

    USE(phase_zone_);
    USE(data_);
  }

 private:
  using table_t = SnapshotTable<TType>;

  const Graph& graph_;
  table_t table_;
  FixedOpIndexSidetable<table_t::Key> op_to_key_mapping_;
  FixedBlockSidetable<table_t::MaybeSnapshot> block_to_snapshot_mapping_;
  // {predecessors_} is used during merging, but we use an instance variable for
  // it, in order to save memory and not reallocate it for each merge.
  ZoneVector<table_t::Snapshot> predecessors_;
  const Block* current_block_ = nullptr;
  Zone* phase_zone_;
  Data* data_;
};

class SimplifiedLoweringAnalysis {
 public:
  struct Result {
    FixedOpIndexSidetable<uint32_t> lowering_decisions;
    Result(const Graph& graph, Zone* temp_zone)
        : lowering_decisions(graph.op_id_count(), temp_zone, &graph) {}
  };

  Result Run(const Graph& graph, Zone* temp_zone) {
    Result result(graph, temp_zone);
    for (OpIndex index : graph.AllOperationIndices()) {
      result.lowering_decisions[index] = ProcessOperation(graph.Get(index));
    }
    return result;
  }

  std::pair<uint32_t, uint32_t> Range(const SpeculativeNumberBinopOp& op) {
    if (op.kind == SpeculativeNumberBinopOp::Kind::kAdd) {
      switch (op.feedback_kind) {
        case SpeculativeNumberBinopOp::FeedbackKind::kSafeInteger:
          // FIXME: That's actually not correct for safe integers.
          return {kWord32Add, kGenericAdd};
        case SpeculativeNumberBinopOp::FeedbackKind::kNumber:
          return {kFloat64Add, kGenericAdd};
        case SpeculativeNumberBinopOp::FeedbackKind::kAny:
          return {kGenericAdd, kGenericAdd};
      }
    } else if (op.kind == SpeculativeNumberBinopOp::Kind::kBitwiseOr) {
      switch (op.feedback_kind) {
        case SpeculativeNumberBinopOp::FeedbackKind::kSafeInteger:
        case SpeculativeNumberBinopOp::FeedbackKind::kAny:
          UNIMPLEMENTED();
        case SpeculativeNumberBinopOp::FeedbackKind::kNumber:
          return {kTruncatingWord32BitwiseOr, kTruncatingWord32BitwiseOr};
      }
    } else {
      UNIMPLEMENTED();
    }
  }

  std::pair<uint32_t, uint32_t> Range(const JSComparisonOp& op) {
    if (op.object_kind == JSComparisonOp::ObjectKind::kNumber) {
      switch (op.kind) {
        case JSComparisonOp::Kind::kLessThan:
          return {kFloat64LessThan, kFloat64LessThan};
        default:
          UNIMPLEMENTED();
      }
    } else {
      UNIMPLEMENTED();
    }
  }

  uint32_t ProcessOperation(const Operation& operation) {
    switch (operation.opcode) {
      case Opcode::kSpeculativeNumberBinop:
        return static_cast<uint32_t>(ProcessSpeculativeNumberBinop(
            operation.Cast<SpeculativeNumberBinopOp>()));
      case Opcode::kJSComparison:
        return static_cast<uint32_t>(
            ProcessJSComparison(operation.Cast<JSComparisonOp>()));
      default:
        return kInvalid;
    }
  }

  uint32_t ProcessOperationImpl(const Operation& operation) {
    std::pair<uint32_t, uint32_t> range;
    switch (operation.opcode) {
#define CASE(op)                             \
  case Opcode::k##op:                        \
    range = Range(operation.Cast<op##Op>()); \
    break;
      TURBOSHAFT_JS_OPERATION_LIST(CASE)
#undef CASE
      default:
        UNREACHABLE();
    }

    switch (selection_strategy_) {
      case SelectionStrategy::kSelectMin:
        return range.first;
      case SelectionStrategy::kSelectMax:
        return range.second;
      case SelectionStrategy::kSelectRandom: {
        int d = range.second - range.first;
        int choice = rng_.NextInt(d + 1);
        return range.first + choice;
      }
    }
  }

  uint32_t ProcessSpeculativeNumberBinop(const SpeculativeNumberBinopOp& op) {
    return ProcessOperationImpl(op);
  }

  uint32_t ProcessJSComparison(const JSComparisonOp& op) {
    return ProcessOperationImpl(op);
  }

  enum class SelectionStrategy {
    kSelectMin,  // Select most specific
    kSelectMax,  // Select most generic
    kSelectRandom,
  };
  SelectionStrategy selection_strategy_ = SelectionStrategy::kSelectMin;
  base::RandomNumberGenerator rng_;
};

template <typename Next>
class SimplifiedLoweringReducer : public Next {
 public:
  TURBOSHAFT_REDUCER_BOILERPLATE()

  void Analyze() {
    // FIXME: Use actual temp zone here.
    Zone* phase_zone = __ graph_zone();

    Data data(__ input_graph(), phase_zone);

    FeedbackConsumptionPass feedback_consumption(__ input_graph(), phase_zone,
                                                 &data);
    data.Print(__ input_graph(), std::cout);

    analysis_result_ = analysis_.Run(__ input_graph(), phase_zone);
    Next::Analyze();
  }

#if 0
  OpIndex REDUCE_INPUT_GRAPH(SpeculativeNumberBinop)(
      OpIndex ig_index, const SpeculativeNumberBinopOp& op) {
    DCHECK_EQ(op.kind, SpeculativeNumberBinopOp::Kind::kSafeIntegerAdd);

    OpIndex frame_state = Map(op.frame_state());
    V<Word32> left = ProcessInput(Map(op.left()), Rep::Word32(),
                                  CheckKind::kSigned32, frame_state);
    V<Word32> right = ProcessInput(Map(op.right()), Rep::Word32(),
                                   CheckKind::kSigned32, frame_state);

    V<Word32> result = __ OverflowCheckedBinop(
        left, right, OverflowCheckedBinopOp::Kind::kSignedAdd,
        WordRepresentation::Word32());

    V<Word32> overflow = __ Projection(result, 1, Rep::Word32());
    __ DeoptimizeIf(overflow, Map(op.frame_state()),
                    DeoptimizeReason::kOverflow, FeedbackSource{});
    return __ Projection(result, 0, Rep::Word32());
  }
#endif

#if 0
  OpIndex REDUCE_INPUT_GRAPH(SpeculativeNumberBinop)(
      OpIndex ig_index, const SpeculativeNumberBinopOp& op) {
    using Lowering = SLLowering<SpeculativeNumberBinopOp>;
    OpIndex frame_state = Map(op.frame_state());
    switch (analysis_result_->lowering_decisions[ig_index]) {
      case kWord32Add: {
        V<Word32> left = ProcessInput(Map(op.left()), Rep::Word32(),
                                      CheckKind::kSigned32, frame_state);
        V<Word32> right = ProcessInput(Map(op.right()), Rep::Word32(),
                                       CheckKind::kSigned32, frame_state);


        V<Word32> result = __ OverflowCheckedBinop(
            left, right, OverflowCheckedBinopOp::Kind::kSignedAdd,
            WordRepresentation::Word32());

        V<Word32> overflow = __ Projection(result, 1, Rep::Word32());
        __ DeoptimizeIf(overflow, Map(op.frame_state()),
                        DeoptimizeReason::kOverflow, FeedbackSource{});
        return __ Projection(result, 0, Rep::Word32());
      }
      case kFloat64Add: {
        V<Float64> left = ProcessInput(Map(op.left()), Rep::Float64(),
          CheckKind::kNumberOrOddball, frame_state);
        V<Float64> right = ProcessInput(Map(op.right()), Rep::Float64(),
          CheckKind::kNumberOrOddball, frame_state);

        return __ Float64Add(left, right);
      }
      default:
        UNREACHABLE();
    }
  }
#endif

  template <typename Op>
  struct BinopLowering {
    using op_t = Op;
    InputRequirement input0_requirement;
    InputRequirement input1_requirement;

    std::function<OpIndex(const op_t&, OpIndex, OpIndex)> builder;
  };

  BinopLowering<SpeculativeNumberBinopOp> Word32AddLowering{
      InputRequirement{Rep::Word32(), CheckKind::kSigned32},
      InputRequirement{Rep::Word32(), CheckKind::kSigned32},
      [&](const SpeculativeNumberBinopOp& op, OpIndex left,
          OpIndex right) -> OpIndex {
        V<Word32> result = __ OverflowCheckedBinop(
            left, right, OverflowCheckedBinopOp::Kind::kSignedAdd,
            WordRepresentation::Word32());

        V<Word32> overflow = __ Projection(result, 1, Rep::Word32());
        __ DeoptimizeIf(overflow, Map(op.frame_state()),
                        DeoptimizeReason::kOverflow, FeedbackSource{});
        return __ Projection(result, 0, Rep::Word32());
      }};

  BinopLowering<SpeculativeNumberBinopOp> Float64AddLowering{
      InputRequirement{Rep::Float64(), CheckKind::kNumberOrOddball},
      InputRequirement{Rep::Float64(), CheckKind::kNumberOrOddball},
      [&](const SpeculativeNumberBinopOp& op, OpIndex left,
          OpIndex right) -> OpIndex { return __ Float64Add(left, right); }};

  BinopLowering<SpeculativeNumberBinopOp> GenericAddLowering{
      InputRequirement{Rep::Tagged(), CheckKind::kNone},
      InputRequirement{Rep::Tagged(), CheckKind::kNone},
      [&](const SpeculativeNumberBinopOp& op, OpIndex left,
          OpIndex right) -> OpIndex {
        V<WordPtr> feedback_slot =
            __ UintPtrConstant(0); /* FIXME: Feedback Slot*/
        return __ template CallBuiltin<
            typename BuiltinCallDescriptor::Add_Baseline>(
            isolate_, __ NoContextConstant(),
            std::make_tuple(left, right));  //, feedback_slot));
      }};

  BinopLowering<SpeculativeNumberBinopOp> TruncatingWord32BitwiseOr{
      InputRequirement{Rep::Word32(), CheckKind::kNone},
      InputRequirement{Rep::Word32(), CheckKind::kNone},
      [&](const SpeculativeNumberBinopOp& op, OpIndex left, OpIndex right)
          -> OpIndex { return __ Word32BitwiseOr(left, right); }};

  BinopLowering<JSComparisonOp> Float64LessThanLowering{
      InputRequirement{Rep::Float64(), CheckKind::kNone},
      InputRequirement{Rep::Float64(), CheckKind::kNone},
      [&](const JSComparisonOp& op, OpIndex left, OpIndex right) -> OpIndex {
        return __ Float64LessThan(left, right);
      }};

  OpIndex REDUCE_INPUT_GRAPH(SpeculativeNumberBinop)(
      OpIndex ig_index, const SpeculativeNumberBinopOp& op) {
    switch (analysis_result_->lowering_decisions[ig_index]) {
      // +
      case kWord32Add:
        return ReduceSpeculativeNumberBinopImpl(Word32AddLowering, ig_index,
                                                op);
      case kFloat64Add:
        return ReduceSpeculativeNumberBinopImpl(Float64AddLowering, ig_index,
                                                op);
      case kGenericAdd:
        return ReduceSpeculativeNumberBinopImpl(GenericAddLowering, ig_index,
                                                op);

      // |
      case kTruncatingWord32BitwiseOr:
        return ReduceSpeculativeNumberBinopImpl(TruncatingWord32BitwiseOr,
                                                ig_index, op);
      default:
        UNREACHABLE();
    }
  }

  OpIndex ReduceSpeculativeNumberBinopImpl(
      const BinopLowering<SpeculativeNumberBinopOp>& lowering, OpIndex ig_index,
      const SpeculativeNumberBinopOp& op) {
    OpIndex frame_state = Map(op.frame_state());
    OpIndex left =
        ProcessInput(Map(op.left()), lowering.input0_requirement.representation,
                     lowering.input0_requirement.type_check, frame_state);
    OpIndex right = ProcessInput(
        Map(op.right()), lowering.input1_requirement.representation,
        lowering.input1_requirement.type_check, frame_state);
    return lowering.builder(op, left, right);
  }

  template <typename Op>
  OpIndex ReduceBinopImpl(const BinopLowering<Op>& lowering, OpIndex ig_index,
                          const Op& op) {
    OpIndex frame_state;  // = Map(op.frame_state());
    OpIndex left =
        ProcessInput(Map(op.left()), lowering.input0_requirement.representation,
                     lowering.input0_requirement.type_check, frame_state);
    OpIndex right = ProcessInput(
        Map(op.right()), lowering.input1_requirement.representation,
        lowering.input1_requirement.type_check, frame_state);
    return lowering.builder(op, left, right);
  }

  OpIndex REDUCE_INPUT_GRAPH(JSComparison)(OpIndex ig_index,
                                           const JSComparisonOp& op) {
    switch (analysis_result_->lowering_decisions[ig_index]) {
      case kFloat64LessThan:
        return ReduceBinopImpl(Float64LessThanLowering, ig_index, op);
      default:
        UNREACHABLE();
    }
  }

  OpIndex REDUCE_INPUT_GRAPH(Return)(OpIndex ig_index, const ReturnOp& ret) {
    base::SmallVector<OpIndex, 8> return_values;
    for (OpIndex input : ret.return_values()) {
      return_values.push_back(
          ProcessInput(Map(input), Rep::Tagged(), CheckKind::kNone, {}));
    }

    __ Return(Map(ret.pop_count()), base::VectorOf(return_values));
    return OpIndex::Invalid();
  }

  OpIndex REDUCE_INPUT_GRAPH(Phi)(OpIndex ig_index, const PhiOp& phi) {
    if (__ current_input_block()->IsLoop()) {
      // FIXME: We need forward type information here.
      base::Optional<RegisterRepresentation> phi_rep;
      base::SmallVector<OpIndex, 16> mapped_inputs;
      for (OpIndex old_input : phi.inputs()) {
        OpIndex input = MapMaybeInvalid(old_input);
        if (!input.valid()) break;
        mapped_inputs.push_back(input);
        const auto& outputs = __ output_graph().Get(input).outputs_rep();
        DCHECK_EQ(outputs.size(), 1);
        RegisterRepresentation output_rep = outputs[0];
        if (!phi_rep) {
          phi_rep = output_rep;
        } else {
          DCHECK_EQ(*phi_rep, output_rep);
        }
      }

      DCHECK_EQ(mapped_inputs.size(), 1);
      return __ PendingLoopPhi(mapped_inputs[0], *phi_rep);
    }

    return Next::ReduceInputGraphPhi(ig_index, phi);
  }

 private:
  OpIndex ProcessInput(OpIndex input_index, RegisterRepresentation target_rep,
                       CheckKind type_check, OptionalOpIndex frame_state) {
    const Operation& input_op = __ output_graph().Get(input_index);
    DCHECK_EQ(input_op.outputs_rep().size(), 1);

    RegisterRepresentation output_rep = input_op.outputs_rep()[0];
    if (output_rep == target_rep) {
      if (type_check == CheckKind::kNone) return input_index;
      // TODO(nicohartmann@): Perform actual type check here.
      return input_index;
    }

    switch (multi(output_rep, target_rep)) {
      case multi(Rep::Tagged(), Rep::Word32()): {
        // TODO(nicohartmann@): More cases.
        if (type_check == CheckKind::kSigned32) {
          return __ ConvertJSPrimitiveToUntaggedOrDeopt(
              input_index, frame_state.value(),
              ConvertJSPrimitiveToUntaggedOrDeoptOp::JSPrimitiveKind::kNumber,
              ConvertJSPrimitiveToUntaggedOrDeoptOp::UntaggedKind::kInt32,
              // TODO(nicohartmann@): Feedback?
              CheckForMinusZeroMode::kCheckForMinusZero, {});
        } else if (type_check == CheckKind::kNone) {
          // FIXME: We assume number to word32 truncation for now.
          return __ TruncateJSPrimitiveToUntagged(
              input_index,
              TruncateJSPrimitiveToUntaggedOp::UntaggedKind::kInt32,
              TruncateJSPrimitiveToUntaggedOp::InputAssumptions::
                  kNumberOrOddball);
        } else {
          UNIMPLEMENTED();
        }
      }
      case multi(Rep::Tagged(), Rep::Float64()): {
        // TODO(nicohartmann@): More cases.
        if (type_check == CheckKind::kNumberOrOddball) {
          return __ ConvertJSPrimitiveToUntaggedOrDeopt(
              input_index, frame_state.value(),
              ConvertJSPrimitiveToUntaggedOrDeoptOp::JSPrimitiveKind::
                  kNumberOrOddball,
              ConvertJSPrimitiveToUntaggedOrDeoptOp::UntaggedKind::kFloat64,
              // TODO(nicohartmann@): Feedback?
              CheckForMinusZeroMode::kDontCheckForMinusZero, {});
        } else if (type_check == CheckKind::kNone) {
          // FIXME: Check input type.
          return __ ConvertJSPrimitiveToUntagged(
              input_index,
              ConvertJSPrimitiveToUntaggedOp::UntaggedKind::kFloat64,
              ConvertJSPrimitiveToUntaggedOp::InputAssumptions::
                  kNumberOrOddball);
        } else {
          UNIMPLEMENTED();
        }
      }
      case multi(Rep::Word32(), Rep::Tagged()): {
        // TODO(nicohartmann@): More cases.
        return __ ConvertUntaggedToJSPrimitive(
            input_index,
            ConvertUntaggedToJSPrimitiveOp::JSPrimitiveKind::kNumber,
            Rep::Word32(),
            ConvertUntaggedToJSPrimitiveOp::InputInterpretation::kSigned,
            CheckForMinusZeroMode::kDontCheckForMinusZero);
      }
      case multi(Rep::Float64(), Rep::Tagged()): {
        // TODO(nicohartmann@): More cases.
        return __ ConvertUntaggedToJSPrimitive(
            input_index,
            ConvertUntaggedToJSPrimitiveOp::JSPrimitiveKind::kNumber,
            Rep::Float64(),
            ConvertUntaggedToJSPrimitiveOp::InputInterpretation::kSigned,
            CheckForMinusZeroMode::kDontCheckForMinusZero);
      }
      case multi(Rep::Float64(), Rep::Word32()): {
        // TODO(nicohartmann@): More cases.
        if (type_check == CheckKind::kNone) {
          // Just truncate (or assume the value fits).
          return __ JSTruncateFloat64ToWord32(input_index);
        } else {
          UNIMPLEMENTED();
        }
      }
      case multi(Rep::Word32(), Rep::Float64()): {
        if (type_check == CheckKind::kNumberOrOddball ||
            type_check == CheckKind::kNone) {
          // FIXME: This needs to be specific for the type: Int32/Uint32.
          return __ ChangeInt32ToFloat64(input_index);
        } else {
          UNIMPLEMENTED();
        }
      }

      default:
        UNIMPLEMENTED();
    }
  }

  inline OpIndex Map(OpIndex ig_index) { return __ MapToNewGraph(ig_index); }
  inline OpIndex MapMaybeInvalid(OpIndex ig_index) {
    return __ template MapToNewGraph<true>(ig_index);
  }

  Isolate* isolate_ = PipelineData::Get().isolate();
  SimplifiedLoweringAnalysis analysis_;
  base::Optional<SimplifiedLoweringAnalysis::Result> analysis_result_;
};

#include "src/compiler/turboshaft/undef-assembler-macros.inc"

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_SIMPLIFIED_LOWERING_REDUCER_H_
