// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_OPTIMIZATION_PHASE_H_
#define V8_COMPILER_TURBOSHAFT_OPTIMIZATION_PHASE_H_

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <utility>

#include "src/base/iterator.h"
#include "src/base/logging.h"
#include "src/base/small-vector.h"
#include "src/base/vector.h"
#include "src/compiler/node-origin-table.h"
#include "src/compiler/turboshaft/graph.h"
#include "src/compiler/turboshaft/operations.h"
#include "src/compiler/turboshaft/variable-assembler.h"

namespace v8::internal::compiler::turboshaft {

// Forward declaration.
struct AutoVariable;

int CountDecimalDigits(uint32_t value);
struct PaddingSpace {
  int spaces;
};
std::ostream& operator<<(std::ostream& os, PaddingSpace padding);

struct AnalyzerBase {
  Zone* phase_zone;
  const Graph& graph;

  void Run() {}
  bool OpIsUsed(OpIndex i) const {
    const Operation& op = graph.Get(i);
    return op.saturated_use_count > 0 ||
           op.properties().is_required_when_unused;
  }

  explicit AnalyzerBase(const Graph& graph, Zone* phase_zone)
      : phase_zone(phase_zone), graph(graph) {}
};

struct LivenessAnalyzer : AnalyzerBase {
  using Base = AnalyzerBase;
  // Using `uint8_t` instead of `bool` prevents `std::vector` from using a
  // bitvector, which has worse performance.
  std::vector<uint8_t> op_used;

  LivenessAnalyzer(const Graph& graph, Zone* phase_zone)
      : AnalyzerBase(graph, phase_zone), op_used(graph.op_id_count(), false) {}

  bool OpIsUsed(OpIndex i) { return op_used[i.id()]; }

  void Run() {
    for (uint32_t unprocessed_count = graph.block_count();
         unprocessed_count > 0;) {
      BlockIndex block_index = static_cast<BlockIndex>(unprocessed_count - 1);
      --unprocessed_count;
      const Block& block = graph.Get(block_index);
      if (V8_UNLIKELY(block.IsLoop())) {
        ProcessBlock<true>(block, &unprocessed_count);
      } else {
        ProcessBlock<false>(block, &unprocessed_count);
      }
    }
  }

  template <bool is_loop>
  void ProcessBlock(const Block& block, uint32_t* unprocessed_count) {
    auto op_range = graph.OperationIndices(block);
    for (auto it = op_range.end(); it != op_range.begin();) {
      --it;
      OpIndex index = *it;
      const Operation& op = graph.Get(index);
      if (op.properties().is_required_when_unused) {
        op_used[index.id()] = true;
      } else if (!OpIsUsed(index)) {
        continue;
      }
      if constexpr (is_loop) {
        if (op.Is<PhiOp>()) {
          const PhiOp& phi = op.Cast<PhiOp>();
          // Mark the loop backedge as used. Trigger a revisit if it wasn't
          // marked as used already.
          if (!OpIsUsed(phi.inputs()[PhiOp::kLoopPhiBackEdgeIndex])) {
            Block* backedge = block.LastPredecessor();
            // Revisit the loop by increasing the `unprocessed_count` to include
            // all blocks of the loop.
            *unprocessed_count =
                std::max(*unprocessed_count, backedge->index().id() + 1);
          }
        }
      }
      for (OpIndex input : op.inputs()) {
        op_used[input.id()] = true;
      }
    }
  }
};

enum class VisitOrder : uint8_t { kAsEmitted, kDominator };

template <class Analyzer, class Assembler>
class OptimizationPhaseImpl;

template <class Analyzer, class Assembler>
class OptimizationPhase {
 public:
  static void Run(Graph* input, Zone* phase_zone, NodeOriginTable* origins,
                  VisitOrder visit_order = VisitOrder::kAsEmitted) {
    if (visit_order == VisitOrder::kDominator) input->GenerateDominatorTree();
    OptimizationPhaseImpl<Analyzer, Assembler> phase(*input, phase_zone,
                                                     visit_order, origins);
    if (v8_flags.turboshaft_trace_reduction) {
      phase.template Run<true>();
    } else {
      phase.template Run<false>();
    }
  }
  static void RunWithoutTracing(
      Graph* input, Zone* phase_zone,
      VisitOrder visit_order = VisitOrder::kAsEmitted) {
    if (visit_order == VisitOrder::kDominator) input->GenerateDominatorTree();
    OptimizationPhaseImpl<Analyzer, Assembler> phase(*input, phase_zone,
                                                     visit_order);
    phase.template Run<false>();
  }
};

struct OptimizationPhaseState {
 public:
  OptimizationPhaseState(Graph& input_graph, Zone* phase_zone,
                         VisitOrder visit_order,
                         compiler::NodeOriginTable* origins)
      : input_graph(input_graph),
        output_graph(input_graph.GetOrCreateCompanion()),
        phase_zone(phase_zone),
        origins(origins),
        visit_order(visit_order),
        current_input_block(nullptr),
        next_block_to_visit(nullptr),
        visiting_manually_added_block_(false),
        block_mapping(input_graph.block_count(), nullptr, phase_zone),
        op_mapping(input_graph.op_id_count(), OpIndex::Invalid(), phase_zone),
        old_opindex_to_variables(input_graph.op_id_count(), nullptr,
                                 phase_zone),
        blocks_needing_variables(phase_zone) {}

  bool IsDominatorOrder() { return visit_order == VisitOrder::kDominator; }
  void QueueBlockForVisit(const Block* block, int phi_input_to_use) {
    std::cout << "Queue block " << block->index() << " with cond "
              << phi_input_to_use << "\n";
    next_block_to_visit = block;
    added_block_phi_input_ = phi_input_to_use;
  }

  void SetNeedsVariables(const Block* block) {
    // {block} should not be visited/generated. Its operations will thus not be
    // visited/generated either. We thus mark them as Invalid. The assembler
    // will be in charge of providing valid mappings when those operations are
    // used (see OptimizationPhaseImpl::MapToNewGraph(OpIndex)).
    // TODO(dm): this is already the default, so maybe there is no need to
    // iterate through {op_mapping} here....
    for (OpIndex index : input_graph.OperationIndices(*block)) {
      op_mapping[index.id()] = OpIndex::Invalid();
    }
    blocks_needing_variables.insert(block->index());
  }

  OpIndex TryMapToNewGraph(OpIndex old_index) const {
    return op_mapping[old_index.id()];
  }

  Block* MapToNewGraph(BlockIndex old_index) const {
    Block* result = block_mapping[old_index.id()];
    DCHECK_NOT_NULL(result);
    return result;
  }

  AutoVariable* GetVariableFor(OpIndex old_index) const {
    return old_opindex_to_variables[old_index.id()];
  }
  void SetVariableFor(OpIndex old_index, AutoVariable* var) {
    old_opindex_to_variables[old_index.id()] = var;
  }

 private:
  Graph& input_graph;
  Graph& output_graph;
  Zone* phase_zone;
  compiler::NodeOriginTable* origins;
  const VisitOrder visit_order;

  const Block* current_input_block;

  // An optional block whose content should be visited right when all the
  // instructions of the current block have been visited.
  const Block* next_block_to_visit;
  bool visiting_manually_added_block_;
  bool added_block_phi_input_;
  bool current_block_needs_variables_;

  // Mappings from the old graph to the new graph.
  ZoneVector<Block*> block_mapping;
  ZoneVector<OpIndex> op_mapping;

  ZoneVector<AutoVariable*> old_opindex_to_variables;

  ZoneSet<BlockIndex> blocks_needing_variables;

  template <class Analyzer, class Assembler>
  friend class OptimizationPhaseImpl;
};

template <class Analyzer, class Assembler>
class OptimizationPhaseImpl {
 public:
  OptimizationPhaseImpl(Graph& input_graph, Zone* phase_zone,
                        VisitOrder visit_order,
                        compiler::NodeOriginTable* origins = nullptr)
      : state_(input_graph, phase_zone, visit_order, origins),
        analyzer(input_graph, phase_zone),
        assembler(input_graph, input_graph.GetOrCreateCompanion(), phase_zone) {
  }

  // `trace_reduction` is a template parameter to avoid paying for tracing at
  // runtime.
  template <bool trace_reduction>
  void Run() {
    analyzer.Run();
    assembler.SetOptimizationPhaseState(&state_);

    for (const Block& input_block : state_.input_graph.blocks()) {
      state_.block_mapping[input_block.index().id()] =
          assembler.NewBlock(input_block.kind());
      DCHECK_EQ(
          state_.block_mapping[input_block.index().id()]->LastPredecessor(),
          nullptr);
      DCHECK_EQ(state_.block_mapping[input_block.index().id()]
                    ->NeighboringPredecessor(),
                nullptr);
    }

    if (state_.visit_order == VisitOrder::kDominator) {
      RunDominatorOrder<trace_reduction>();
    } else {
      RunAsEmittedOrder<trace_reduction>();
    }

    if (!state_.input_graph.source_positions().empty()) {
      for (OpIndex index : assembler.output_graph().AllOperationIndices()) {
        OpIndex origin = assembler.output_graph().operation_origins()[index];
        assembler.output_graph().source_positions()[index] =
            state_.input_graph.source_positions()[origin];
      }
    }
    if (state_.origins) {
      for (OpIndex index : assembler.output_graph().AllOperationIndices()) {
        OpIndex origin = assembler.output_graph().operation_origins()[index];
        state_.origins->SetNodeOrigin(index.id(), origin.id());
      }
    }

    state_.input_graph.SwapWithCompanion();
  }

 private:
  template <bool trace_reduction>
  void RunAsEmittedOrder() {
    for (const Block& input_block : state_.input_graph.blocks()) {
      VisitBlock<trace_reduction>(&input_block);
    }
  }

  template <bool trace_reduction>
  void RunDominatorOrder() {
    base::SmallVector<Block*, 128> dominator_visit_stack;
    DCHECK(state_.input_graph.DominatorsComputed());

    dominator_visit_stack.push_back(state_.input_graph.GetPtr(0));
    while (!dominator_visit_stack.empty()) {
      Block* block = dominator_visit_stack.back();
      dominator_visit_stack.pop_back();
      VisitBlock<trace_reduction>(block);

      for (Block* child = block->LastChild(); child != nullptr;
           child = child->NeighboringChild()) {
        std::cout << "Adding NeighboringChild: B" << child->index() << "\n";
        dominator_visit_stack.push_back(child);
      }
    }
  }

  template <bool trace_reduction>
  void VisitBlock(const Block* input_block) {
    std::cout << "\nVisitBlock: " << input_block->index() << "\n";
    state_.current_block_needs_variables_ =
        state_.blocks_needing_variables.find(input_block->index()) !=
        state_.blocks_needing_variables.end();
    Block* new_block = state_.MapToNewGraph(input_block->index());
    PrintF("new_block: %p\n", new_block);
    if (new_block->IsBranchTarget() &&
        new_block->LastPredecessor() != nullptr) {
      if (new_block->LastPredecessor()->NeighboringPredecessor() != nullptr) {
        // This block used to be a BranchTarget in the old graph, but is a Merge
        // in the new graph.
        new_block->SetKind(Block::Kind::kMerge);
      }
    } else if (new_block->IsMerge() &&
               new_block->LastPredecessor() != nullptr) {
      if (new_block->LastPredecessor()->NeighboringPredecessor() == nullptr) {
        // This block used to be a Merge in the old graph, but is a BranchTarget
        // in the new graph.
        new_block->SetKind(Block::Kind::kBranchTarget);
      }
    }
    new_block->ComputeDominator();
    assembler.EnterBlock(input_block);
    state_.current_input_block = input_block;
    if constexpr (trace_reduction) {
      std::cout << PrintAsBlockHeader{*input_block} << "\n";
    }
    if (!assembler.Bind(new_block)) {
      if constexpr (trace_reduction) TraceBlockUnreachable();
      assembler.ExitBlock(input_block);
      std::cout << "Finished visiting block " << input_block->index() << "\n";
      std::cout << "Because Bind failed\n";
      return;
    }
    std::cout << "MAPped to new block ID: " << new_block->index() << "\n";
    std::cout << "ASM current block: " << assembler.current_block() << "\n";
    PrintF("ASM current block adr: %p\n", assembler.current_block());
    assembler.current_block()->SetDeferred(input_block->IsDeferred());
    for (OpIndex index : state_.input_graph.OperationIndices(*input_block)) {
      if (!VisitOp<trace_reduction>(index, input_block)) break;
    }
    if (state_.next_block_to_visit != nullptr) {
      DCHECK(!state_.next_block_to_visit->IsLoop());
      state_.visiting_manually_added_block_ = true;
      for (OpIndex index :
           state_.input_graph.OperationIndices(*state_.next_block_to_visit)) {
        if (!VisitOp<trace_reduction>(index, input_block)) break;
      }
      state_.visiting_manually_added_block_ = false;
      state_.next_block_to_visit = nullptr;
    }
    assembler.ExitBlock(input_block);
    if constexpr (trace_reduction) TraceBlockFinished();
    std::cout << "Finished visiting block " << input_block->index() << "\n";
    std::cout << "(regular end)\n";
  }

  template <bool trace_reduction>
  bool VisitOp(OpIndex index, const Block* input_block) {
    std::cout << "VisitOp " << index << "\n";
    if (!assembler.current_block()) return false;
    assembler.SetCurrentOrigin(index);
    OpIndex first_output_index =
        assembler.output_graph().next_operation_index();
    USE(first_output_index);
    if constexpr (trace_reduction) TraceReductionStart(index);
    if (!analyzer.OpIsUsed(index)) {
      if constexpr (trace_reduction) TraceOperationUnused();
      return true;
    }
    const Operation& op = state_.input_graph.Get(index);
    // std::cout << "Dealing with op: " << op << "\n";
    OpIndex new_index;
    if (input_block->IsLoop() && op.Is<PhiOp>()) {
      const PhiOp& phi = op.Cast<PhiOp>();
      new_index = assembler.PendingLoopPhi(MapToNewGraph(phi.inputs()[0]),
                                           phi.rep, phi.inputs()[1]);
      if constexpr (trace_reduction) {
        TraceReductionResult(first_output_index, new_index);
      }
    } else {
      switch (op.opcode) {
#define EMIT_INSTR_CASE(Name)                            \
  case Opcode::k##Name:                                  \
    new_index = this->Reduce##Name(op.Cast<Name##Op>()); \
    break;
        TURBOSHAFT_OPERATION_LIST(EMIT_INSTR_CASE)
#undef EMIT_INSTR_CASE
      }
      if constexpr (trace_reduction) {
        TraceReductionResult(first_output_index, new_index);
      }
    }
    // TODO(dm): should remove the DCHECK: I think it does not need to hold.
    DCHECK(index.valid());
    if (CanBeUsedAsInput(state_.input_graph.Get(index))) {
      CreateOldToNewMapping(index, new_index);
    }
    std::cout << "Done\n";
    return true;
  }

  void TraceReductionStart(OpIndex index) {
    std::cout << "╭── o" << index.id() << ": "
              << PaddingSpace{5 - CountDecimalDigits(index.id())}
              << OperationPrintStyle{state_.input_graph.Get(index), "#o"}
              << "\n";
  }
  void TraceOperationUnused() { std::cout << "╰─> unused\n\n"; }
  void TraceBlockUnreachable() { std::cout << "╰─> unreachable\n\n"; }
  void TraceReductionResult(OpIndex first_output_index, OpIndex new_index) {
    if (new_index < first_output_index) {
      // The operation was replaced with an already existing one.
      std::cout << "╰─> #n" << new_index.id() << "\n";
    }
    bool before_arrow = new_index >= first_output_index;
    for (const Operation& op : assembler.output_graph().operations(
             first_output_index,
             assembler.output_graph().next_operation_index())) {
      OpIndex index = assembler.output_graph().Index(op);
      const char* prefix;
      if (index == new_index) {
        prefix = "╰─>";
        before_arrow = false;
      } else if (before_arrow) {
        prefix = "│  ";
      } else {
        prefix = "   ";
      }
      std::cout << prefix << " n" << index.id() << ": "
                << PaddingSpace{5 - CountDecimalDigits(index.id())}
                << OperationPrintStyle{assembler.output_graph().Get(index),
                                       "#n"}
                << "\n";
    }
    std::cout << "\n";
  }
  void TraceBlockFinished() { std::cout << "\n"; }

  // These functions take an operation from the old graph and use the assembler
  // to emit a corresponding operation in the new graph, translating inputs and
  // blocks accordingly.

  V8_INLINE OpIndex ReduceGoto(const GotoOp& op) {
    Block* destination = state_.MapToNewGraph(op.destination->index());
    assembler.current_block()->SetOrigin(state_.current_input_block);
    assembler.Goto(destination);
    if (destination->IsBound()) {
      DCHECK(destination->IsLoop());
      FixLoopPhis(destination);
    }
    return OpIndex::Invalid();
  }
  V8_INLINE OpIndex ReduceBranch(const BranchOp& op) {
    Block* if_true = state_.MapToNewGraph(op.if_true->index());
    Block* if_false = state_.MapToNewGraph(op.if_false->index());
    return assembler.Branch(MapToNewGraph(op.condition()), if_true, if_false);
  }
  OpIndex ReduceCatchException(const CatchExceptionOp& op) {
    Block* if_success = state_.MapToNewGraph(op.if_success->index());
    Block* if_exception = state_.MapToNewGraph(op.if_exception->index());
    return assembler.CatchException(MapToNewGraph(op.call()), if_success,
                                    if_exception);
  }
  OpIndex ReduceSwitch(const SwitchOp& op) {
    base::SmallVector<SwitchOp::Case, 16> cases;
    for (SwitchOp::Case c : op.cases) {
      cases.emplace_back(c.value, state_.MapToNewGraph(c.destination->index()));
    }
    return assembler.Switch(
        MapToNewGraph(op.input()),
        assembler.graph_zone()->CloneVector(base::VectorOf(cases)),
        state_.MapToNewGraph(op.default_case->index()));
  }
  OpIndex ReducePhi(const PhiOp& op) {
    if (state_.visiting_manually_added_block_) {
      // This Phi has been hoisted up, and shouldn't be a Phi anymore.
      std::cout << "Phi: " << op << "\n";
      std::cout << "Replacing Phi by input " << state_.added_block_phi_input_
                << "\n";
      std::cout << "Input 0: " << op.input(0) << "\n";
      std::cout << "Input 1: " << op.input(1) << "\n";
      std::cout << "Selected input: " << op.input(state_.added_block_phi_input_)
                << "\n";
      return MapToNewGraph(op.input(state_.added_block_phi_input_));
    }
    base::Vector<const OpIndex> old_inputs = op.inputs();
    base::SmallVector<OpIndex, 8> new_inputs;
    Block* old_pred = state_.current_input_block->LastPredecessor();
    Block* new_pred = assembler.current_block()->LastPredecessor();
    // Control predecessors might be missing after the optimization phase. So we
    // need to skip phi inputs that belong to control predecessors that have no
    // equivalent in the new graph.

    // When iterating the graph in kAsEmitted order (ie, going through all of
    // the blocks in linear order), we assume that the order of control
    // predecessors did not change. In kDominator order, the order of control
    // predecessor might or might not change.
    for (OpIndex input : base::Reversed(old_inputs)) {
      if (new_pred && new_pred->Origin() == old_pred) {
        new_inputs.push_back(MapToNewGraph(input));
        new_pred = new_pred->NeighboringPredecessor();
      }
      old_pred = old_pred->NeighboringPredecessor();
    }
    DCHECK_IMPLIES(new_pred == nullptr, old_pred == nullptr);

    if (new_pred != nullptr) {
      DCHECK_EQ(state_.visit_order, VisitOrder::kDominator);
      // If {new_pred} is nullptr, then the order of the predecessors changed.
      // This should only happen when {visit_order} is kDominator. For instance,
      // consider this (partial) dominator tree:
      //
      //     ╠ 7
      //     ║ ╠ 8
      //     ║ ╚ 10
      //     ╠ 9
      //     ╚ 11
      //
      // Where the predecessors of block 11 are blocks 9 and 10 (in that order).
      // In kDominator visit order, block 10 will be visited before block 9.
      // Since blocks are added to predecessors when the predecessors are
      // visited, it means that in the new graph, the predecessors of block 11
      // are [10, 9] rather than [9, 10].
      // To account for this, we reorder the inputs of the Phi, and get rid of
      // inputs from blocks that vanished.

      base::SmallVector<uint32_t, 16> old_pred_vec;
      for (old_pred = state_.current_input_block->LastPredecessor();
           old_pred != nullptr; old_pred = old_pred->NeighboringPredecessor()) {
        old_pred_vec.push_back(old_pred->index().id());
        // Checking that predecessors are indeed sorted.
        DCHECK_IMPLIES(old_pred->NeighboringPredecessor() != nullptr,
                       old_pred->index().id() >
                           old_pred->NeighboringPredecessor()->index().id());
      }
      std::reverse(old_pred_vec.begin(), old_pred_vec.end());

      // Filling {new_inputs}: we iterate the new predecessors, and, for each
      // predecessor, we check the index of the input corresponding to the old
      // predecessor, and we put it next in {new_inputs}.
      new_inputs.clear();
      for (new_pred = assembler.current_block()->LastPredecessor();
           new_pred != nullptr; new_pred = new_pred->NeighboringPredecessor()) {
        const Block* origin = new_pred->Origin();
        // {old_pred_vec} is sorted. We can thus use a binary search to find the
        // index of {origin} in {old_pred_vec}: the index is the index of the
        // old input corresponding to {new_pred}.
        auto lower = std::lower_bound(old_pred_vec.begin(), old_pred_vec.end(),
                                      origin->index().id());
        DCHECK_NE(lower, old_pred_vec.end());
        new_inputs.push_back(
            MapToNewGraph(old_inputs[lower - old_pred_vec.begin()]));
      }
    }

    DCHECK_EQ(new_inputs.size(), assembler.current_block()->PredecessorCount());

    if (new_inputs.size() == 1) {
      // This Operation used to be a Phi in a Merge, but since one (or more) of
      // the inputs of the merge have been removed, there is no need for a Phi
      // anymore.
      return new_inputs[0];
    }

    std::reverse(new_inputs.begin(), new_inputs.end());
    return assembler.Phi(base::VectorOf(new_inputs), op.rep);
  }
  OpIndex ReducePendingLoopPhi(const PendingLoopPhiOp& op) { UNREACHABLE(); }
  V8_INLINE OpIndex ReduceFrameState(const FrameStateOp& op) {
    auto inputs = MapToNewGraph<32>(op.inputs());
    return assembler.FrameState(base::VectorOf(inputs), op.inlined, op.data);
  }
  OpIndex ReduceCall(const CallOp& op) {
    OpIndex callee = MapToNewGraph(op.callee());
    auto arguments = MapToNewGraph<16>(op.arguments());
    return assembler.Call(callee, base::VectorOf(arguments), op.descriptor);
  }
  OpIndex ReduceTailCall(const TailCallOp& op) {
    OpIndex callee = MapToNewGraph(op.callee());
    auto arguments = MapToNewGraph<16>(op.arguments());
    return assembler.TailCall(callee, base::VectorOf(arguments), op.descriptor);
  }
  OpIndex ReduceReturn(const ReturnOp& op) {
    // We very rarely have tuples longer than 4.
    auto return_values = MapToNewGraph<4>(op.return_values());
    return assembler.Return(MapToNewGraph(op.pop_count()),
                            base::VectorOf(return_values));
  }
  OpIndex ReduceOverflowCheckedBinop(const OverflowCheckedBinopOp& op) {
    return assembler.OverflowCheckedBinop(
        MapToNewGraph(op.left()), MapToNewGraph(op.right()), op.kind, op.rep);
  }
  OpIndex ReduceWordUnary(const WordUnaryOp& op) {
    return assembler.WordUnary(MapToNewGraph(op.input()), op.kind, op.rep);
  }
  OpIndex ReduceFloatUnary(const FloatUnaryOp& op) {
    return assembler.FloatUnary(MapToNewGraph(op.input()), op.kind, op.rep);
  }
  OpIndex ReduceShift(const ShiftOp& op) {
    return assembler.Shift(MapToNewGraph(op.left()), MapToNewGraph(op.right()),
                           op.kind, op.rep);
  }
  OpIndex ReduceEqual(const EqualOp& op) {
    return assembler.Equal(MapToNewGraph(op.left()), MapToNewGraph(op.right()),
                           op.rep);
  }
  OpIndex ReduceComparison(const ComparisonOp& op) {
    return assembler.Comparison(MapToNewGraph(op.left()),
                                MapToNewGraph(op.right()), op.kind, op.rep);
  }
  OpIndex ReduceChange(const ChangeOp& op) {
    return assembler.Change(MapToNewGraph(op.input()), op.kind, op.from, op.to);
  }
  OpIndex ReduceFloat64InsertWord32(const Float64InsertWord32Op& op) {
    return assembler.Float64InsertWord32(MapToNewGraph(op.float64()),
                                         MapToNewGraph(op.word32()), op.kind);
  }
  OpIndex ReduceTaggedBitcast(const TaggedBitcastOp& op) {
    return assembler.TaggedBitcast(MapToNewGraph(op.input()), op.from, op.to);
  }
  OpIndex ReduceSelect(const SelectOp& op) {
    return assembler.Select(MapToNewGraph(op.cond()), MapToNewGraph(op.vtrue()),
                            MapToNewGraph(op.vfalse()), op.rep, op.hint,
                            op.implem);
  }
  OpIndex ReduceConstant(const ConstantOp& op) {
    return assembler.Constant(op.kind, op.storage);
  }
  OpIndex ReduceLoad(const LoadOp& op) {
    return assembler.Load(MapToNewGraph(op.base()), op.kind, op.loaded_rep,
                          op.result_rep, op.offset);
  }
  OpIndex ReduceIndexedLoad(const IndexedLoadOp& op) {
    return assembler.IndexedLoad(
        MapToNewGraph(op.base()), MapToNewGraph(op.index()), op.kind,
        op.loaded_rep, op.result_rep, op.offset, op.element_size_log2);
  }
  OpIndex ReduceProtectedLoad(const ProtectedLoadOp& op) {
    return assembler.ProtectedLoad(MapToNewGraph(op.base()),
                                   MapToNewGraph(op.index()), op.loaded_rep,
                                   op.result_rep);
  }
  OpIndex ReduceStore(const StoreOp& op) {
    return assembler.Store(MapToNewGraph(op.base()), MapToNewGraph(op.value()),
                           op.kind, op.stored_rep, op.write_barrier, op.offset);
  }
  OpIndex ReduceIndexedStore(const IndexedStoreOp& op) {
    return assembler.IndexedStore(
        MapToNewGraph(op.base()), MapToNewGraph(op.index()),
        MapToNewGraph(op.value()), op.kind, op.stored_rep, op.write_barrier,
        op.offset, op.element_size_log2);
  }
  OpIndex ReduceProtectedStore(const ProtectedStoreOp& op) {
    return assembler.ProtectedStore(MapToNewGraph(op.base()),
                                    MapToNewGraph(op.index()),
                                    MapToNewGraph(op.value()), op.stored_rep);
  }
  OpIndex ReduceRetain(const RetainOp& op) {
    return assembler.Retain(MapToNewGraph(op.retained()));
  }
  OpIndex ReduceParameter(const ParameterOp& op) {
    return assembler.Parameter(op.parameter_index, op.debug_name);
  }
  OpIndex ReduceOsrValue(const OsrValueOp& op) {
    return assembler.OsrValue(op.index);
  }
  OpIndex ReduceStackPointerGreaterThan(const StackPointerGreaterThanOp& op) {
    return assembler.StackPointerGreaterThan(MapToNewGraph(op.stack_limit()),
                                             op.kind);
  }
  OpIndex ReduceStackSlot(const StackSlotOp& op) {
    return assembler.StackSlot(op.size, op.alignment);
  }
  OpIndex ReduceFrameConstant(const FrameConstantOp& op) {
    return assembler.FrameConstant(op.kind);
  }
  OpIndex ReduceCheckLazyDeopt(const CheckLazyDeoptOp& op) {
    return assembler.CheckLazyDeopt(MapToNewGraph(op.call()),
                                    MapToNewGraph(op.frame_state()));
  }
  OpIndex ReduceDeoptimize(const DeoptimizeOp& op) {
    return assembler.Deoptimize(MapToNewGraph(op.frame_state()), op.parameters);
  }
  OpIndex ReduceDeoptimizeIf(const DeoptimizeIfOp& op) {
    return assembler.DeoptimizeIf(MapToNewGraph(op.condition()),
                                  MapToNewGraph(op.frame_state()), op.negated,
                                  op.parameters);
  }
  OpIndex ReduceTrapIf(const TrapIfOp& op) {
    return assembler.TrapIf(MapToNewGraph(op.condition()), op.negated,
                            op.trap_id);
  }
  OpIndex ReduceTuple(const TupleOp& op) {
    return assembler.Tuple(base::VectorOf(MapToNewGraph<4>(op.inputs())));
  }
  OpIndex ReduceProjection(const ProjectionOp& op) {
    return assembler.Projection(MapToNewGraph(op.input()), op.index);
  }
  OpIndex ReduceWordBinop(const WordBinopOp& op) {
    return assembler.WordBinop(MapToNewGraph(op.left()),
                               MapToNewGraph(op.right()), op.kind, op.rep);
  }
  OpIndex ReduceFloatBinop(const FloatBinopOp& op) {
    return assembler.FloatBinop(MapToNewGraph(op.left()),
                                MapToNewGraph(op.right()), op.kind, op.rep);
  }
  OpIndex ReduceUnreachable(const UnreachableOp& op) {
    return assembler.Unreachable();
  }
  OpIndex ReduceStaticAssert(const StaticAssertOp& op) {
    return assembler.StaticAssert(op.input());
  }

  void CreateOldToNewMapping(OpIndex old_index, OpIndex new_index) {
    std::cout << "CreateOldToNewMapping: " << old_index << " --> " << new_index
              << "\n";
    if (state_.visiting_manually_added_block_ ||
        state_.current_block_needs_variables_) {
      std::cout << "visiting_manually_added_block_\n";
      AutoVariable* var = state_.GetVariableFor(old_index);
      if (var == nullptr) {
        std::cout << "Allocating a Fresh Variable\n";
        var = assembler.GetFreshVariable(GetRegisterRepresentation(
            state_.input_graph.Get(old_index), state_.input_graph));
        state_.SetVariableFor(old_index, var);
      } else {
        std::cout << "We already have a Variable\n";
      }
      PrintF("Variable: %p\n", var);
      assembler.Set(var, new_index);
      return;
    }
    std::cout << "Regular thing\n";
    state_.op_mapping[old_index.id()] = new_index;
  }

  OpIndex MapToNewGraph(OpIndex old_index) {
    OpIndex result = state_.TryMapToNewGraph(old_index);
    std::cout << "MapToNewGraph(" << old_index << ") [state] = " << result
              << "\n";
    if (!result.valid()) {
      // {op_mapping} doesn't have a mapping for {old_index}. The assembler
      // should provide the mapping.
      std::cout << "Need to use assembler for MapToNewGraph\n";
      AutoVariable* var = state_.GetVariableFor(old_index);
      PrintF("Variable: %p\n", var);
      DCHECK_NOT_NULL(var);
      result = assembler.Get(var);
      std::cout << "Assembler returned: " << result << "\n";
    }
    DCHECK(result.valid());
    return result;
  }

  template <size_t expected_size>
  base::SmallVector<OpIndex, expected_size> MapToNewGraph(
      base::Vector<const OpIndex> inputs) {
    base::SmallVector<OpIndex, expected_size> result;
    for (OpIndex input : inputs) {
      result.push_back(MapToNewGraph(input));
    }
    return result;
  }

  void FixLoopPhis(Block* loop) {
    DCHECK(loop->IsLoop());
    for (Operation& op : assembler.output_graph().operations(*loop)) {
      if (auto* pending_phi = op.TryCast<PendingLoopPhiOp>()) {
        assembler.output_graph().template Replace<PhiOp>(
            assembler.output_graph().Index(*pending_phi),
            base::VectorOf({pending_phi->first(),
                            MapToNewGraph(pending_phi->old_backedge_index)}),
            pending_phi->rep);
      }
    }
  }

  OptimizationPhaseState state_;

  Analyzer analyzer;
  Assembler assembler;
};

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_OPTIMIZATION_PHASE_H_
