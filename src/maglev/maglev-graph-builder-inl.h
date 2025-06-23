// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_MAGLEV_MAGLEV_GRAPH_BUILDER_INL_H_
#define V8_MAGLEV_MAGLEV_GRAPH_BUILDER_INL_H_

#include "src/maglev/maglev-graph-builder.h"
// Include the non-inl header before the rest of the headers.

#include "src/compiler-dispatcher/optimizing-compile-dispatcher.h"
#include "src/interpreter/bytecode-decoder.h"

namespace v8 {
namespace internal {
namespace maglev {

void MaglevGraphBuilder::Build() {
  DCHECK(!is_inline());

  DCHECK_EQ(inlining_id_, SourcePosition::kNotInlined);
  current_source_position_ = SourcePosition(
      compilation_unit_->shared_function_info().StartPosition(), inlining_id_);

  StartPrologue();
  for (int i = 0; i < parameter_count(); i++) {
    // TODO(v8:7700): Consider creating InitialValue nodes lazily.
    InitialValue* v = AddNewNode<InitialValue>(
        {}, interpreter::Register::FromParameterIndex(i));
    DCHECK_EQ(graph()->parameters().size(), static_cast<size_t>(i));
    graph()->parameters().push_back(v);
    SetArgument(i, v);
  }

  BuildRegisterFrameInitialization();

  // Don't use the AddNewNode helper for the function entry stack check, so
  // that we can set a custom deopt frame on it.
  FunctionEntryStackCheck* function_entry_stack_check =
      NodeBase::New<FunctionEntryStackCheck>(zone(), 0);
  new (function_entry_stack_check->lazy_deopt_info()) LazyDeoptInfo(
      zone(), GetDeoptFrameForEntryStackCheck(),
      interpreter::Register::invalid_value(), 0, compiler::FeedbackSource());
  AddInitializedNodeToGraph(function_entry_stack_check);

  BuildMergeStates();
  EndPrologue();
  in_prologue_ = false;

  compiler::ScopeInfoRef scope_info =
      compilation_unit_->shared_function_info().scope_info(broker());
  if (scope_info.HasOuterScopeInfo()) {
    scope_info = scope_info.OuterScopeInfo(broker());
    CHECK(scope_info.HasContext());
    graph()->record_scope_info(GetContext(), scope_info);
  }
  if (compilation_unit_->is_osr()) {
    OsrAnalyzePrequel();
  }

  BuildBody();
}

void MaglevGraphBuilder::BuildBody() {
  while (!source_position_iterator_.done() &&
         source_position_iterator_.code_offset() < entrypoint_) {
    current_source_position_ = SourcePosition(
        source_position_iterator_.source_position().ScriptOffset(),
        inlining_id_);
    source_position_iterator_.Advance();
  }
  for (iterator_.SetOffset(entrypoint_); !iterator_.done();
       iterator_.Advance()) {
    local_isolate_->heap()->Safepoint();
    if (V8_UNLIKELY(
            loop_headers_to_peel_.Contains(iterator_.current_offset()))) {
      PeelLoop();
      DCHECK_EQ(iterator_.current_bytecode(), interpreter::Bytecode::kJumpLoop);
      continue;
    }
    VisitSingleBytecode();
  }
  DCHECK_EQ(loop_effects_stack_.size(),
            is_inline() && caller_details_->loop_effects ? 1 : 0);
}

void MaglevGraphBuilder::RecordUseReprHint(Phi* phi,
                                           UseRepresentationSet reprs) {
  phi->RecordUseReprHint(reprs);
}
void MaglevGraphBuilder::RecordUseReprHint(Phi* phi, UseRepresentation repr) {
  RecordUseReprHint(phi, UseRepresentationSet{repr});
}
void MaglevGraphBuilder::RecordUseReprHintIfPhi(ValueNode* node,
                                                UseRepresentation repr) {
  if (Phi* phi = node->TryCast<Phi>()) {
    RecordUseReprHint(phi, repr);
  }
}

void MaglevGraphBuilder::set_current_block(BasicBlock* block) {
  current_block_ = block;
}

bool MaglevGraphBuilder::ShouldEmitInterruptBudgetChecks() {
  if (is_inline()) {
    return false;
  }
  if (is_turbolev()) {
    // As the top-tier compiler, Turboshaft doesn't need interrupt budget
    // checks.
    return false;
  }
  return v8_flags.force_emit_interrupt_budget_checks || v8_flags.turbofan;
}

bool MaglevGraphBuilder::ShouldEmitOsrInterruptBudgetChecks() {
  if (!v8_flags.turbofan || !v8_flags.use_osr || !v8_flags.osr_from_maglev)
    return false;
  if (!graph_->is_osr() && !v8_flags.always_osr_from_maglev) {
    return false;
  }
  // TODO(olivf) OSR from maglev requires lazy recompilation (see
  // CompileOptimizedOSRFromMaglev for details). Without this we end up in
  // deopt loops, e.g., in chromium content_unittests.
  if (!OptimizingCompileDispatcher::Enabled()) {
    return false;
  }
  // TODO(olivf) OSR'ing from inlined loops is something we might want, but
  // can't with our current osr-from-maglev implementation. The reason is that
  // we OSR up by first going down to the interpreter. For inlined loops this
  // means we would deoptimize to the caller and then probably end up in the
  // same maglev osr code again, before reaching the turbofan OSR code in the
  // callee. The solution is to support osr from maglev without
  // deoptimization.
  return !is_inline();
}

BasicBlock* MaglevGraphBuilder::CreateEdgeSplitBlock(
    BasicBlockRef& jump_targets, BasicBlock* predecessor) {
  if (v8_flags.trace_maglev_graph_building) {
    std::cout << "== New empty block ==" << std::endl;
    PrintVirtualObjects();
  }
  DCHECK_NULL(current_block_);
  current_block_ = zone()->New<BasicBlock>(nullptr, zone());
  BasicBlock* result = FinishBlock<Jump>({}, &jump_targets);
  result->set_edge_split_block(predecessor);
#ifdef DEBUG
  new_nodes_.clear();
#endif
  return result;
}

void MaglevGraphBuilder::ProcessMergePointAtExceptionHandlerStart(int offset) {
  DCHECK_EQ(current_allocation_block_, nullptr);

  MergePointInterpreterFrameState& merge_state = *merge_states_[offset];
  DCHECK_EQ(merge_state.predecessor_count(), 0);

  // Copy state.
  current_interpreter_frame_.CopyFrom(*compilation_unit_, merge_state);
  // Expressions would have to be explicitly preserved across exceptions.
  // However, at this point we do not know which ones might be used.
  current_interpreter_frame_.known_node_aspects()->ClearAvailableExpressions();

  // Merges aren't simple fallthroughs, so we should reset the checkpoint
  // validity.
  ResetBuilderCachedState();

  // Register exception phis.
  if (has_graph_labeller()) {
    for (Phi* phi : *merge_states_[offset]->phis()) {
      graph_labeller()->RegisterNode(phi, compilation_unit_,
                                     BytecodeOffset(offset),
                                     current_source_position_);
      if (v8_flags.trace_maglev_graph_building) {
        std::cout << "  " << phi << "  "
                  << PrintNodeLabel(graph_labeller(), phi) << ": "
                  << PrintNode(graph_labeller(), phi) << std::endl;
      }
    }
  }
}

void MaglevGraphBuilder::ProcessMergePoint(int offset,
                                           bool preserve_known_node_aspects) {
  // First copy the merge state to be the current state.
  MergePointInterpreterFrameState& merge_state = *merge_states_[offset];
  current_interpreter_frame_.CopyFrom(*compilation_unit_, merge_state,
                                      preserve_known_node_aspects, zone());

  ProcessMergePointPredecessors(merge_state, jump_targets_[offset]);
}

void MaglevGraphBuilder::ProcessMergePointPredecessors(
    MergePointInterpreterFrameState& merge_state, BasicBlockRef& jump_targets) {
  // TODO(olivf): Support allocation folding across control flow.
  DCHECK_EQ(current_allocation_block_, nullptr);

  // Merges aren't simple fallthroughs, so we should reset state which is
  // cached directly on the builder instead of on the merge states.
  ResetBuilderCachedState();

  if (merge_state.is_loop()) {
    DCHECK_EQ(merge_state.predecessors_so_far(),
              merge_state.predecessor_count() - 1);
  } else {
    DCHECK_EQ(merge_state.predecessors_so_far(),
              merge_state.predecessor_count());
  }

  if (merge_state.predecessor_count() == 1) return;

  // Set up edge-split.
  int predecessor_index = merge_state.predecessor_count() - 1;
  if (merge_state.is_loop()) {
    // For loops, the JumpLoop block hasn't been generated yet, and so isn't
    // in the list of jump targets. IT's the last predecessor, so drop the
    // index by one.
    DCHECK(merge_state.is_unmerged_loop());
    predecessor_index--;
  }
  BasicBlockRef* old_jump_targets = jump_targets.Reset();
  while (old_jump_targets != nullptr) {
    BasicBlock* predecessor = merge_state.predecessor_at(predecessor_index);
    CHECK(predecessor);
    ControlNode* control = predecessor->control_node();
    if (control->Is<ConditionalControlNode>()) {
      // CreateEmptyBlock automatically registers itself with the offset.
      predecessor = CreateEdgeSplitBlock(jump_targets, predecessor);
      // Set the old predecessor's (the conditional block) reference to
      // point to the new empty predecessor block.
      old_jump_targets = old_jump_targets->SetToBlockAndReturnNext(predecessor);
      merge_state.set_predecessor_at(predecessor_index, predecessor);
    } else {
      // Re-register the block in the offset's ref list.
      old_jump_targets = old_jump_targets->MoveToRefList(&jump_targets);
    }
    // We only set the predecessor id after splitting critical edges, to make
    // sure the edge split blocks pick up the correct predecessor index.
    predecessor->set_predecessor_id(predecessor_index--);
  }
  DCHECK_EQ(predecessor_index, -1);
  RegisterPhisWithGraphLabeller(merge_state);
}

void MaglevGraphBuilder::RegisterPhisWithGraphLabeller(
    MergePointInterpreterFrameState& merge_state) {
  if (!has_graph_labeller()) return;

  for (Phi* phi : *merge_state.phis()) {
    graph_labeller()->RegisterNode(phi);
    if (v8_flags.trace_maglev_graph_building) {
      std::cout << "  " << phi << "  " << PrintNodeLabel(graph_labeller(), phi)
                << ": " << PrintNode(graph_labeller(), phi) << std::endl;
    }
  }
}

// Called when a block is killed by an unconditional eager deopt.
ReduceResult MaglevGraphBuilder::EmitUnconditionalDeopt(
    DeoptimizeReason reason) {
  current_block_->set_deferred(true);
  // Create a block rather than calling finish, since we don't yet know the
  // next block's offset before the loop skipping the rest of the bytecodes.
  FinishBlock<Deopt>({}, reason);
  return ReduceResult::DoneWithAbort();
}

void MaglevGraphBuilder::KillPeeledLoopTargets(int peelings) {
  DCHECK_EQ(iterator_.current_bytecode(), interpreter::Bytecode::kJumpLoop);
  int target = iterator_.GetJumpTargetOffset();
  // Since we ended up not peeling we must kill all the doubly accounted
  // jumps out of the loop.
  interpreter::BytecodeArrayIterator iterator(bytecode().object());
  for (iterator.SetOffset(target);
       iterator.current_offset() < iterator_.current_offset();
       iterator.Advance()) {
    interpreter::Bytecode bc = iterator.current_bytecode();
    DCHECK_NE(bc, interpreter::Bytecode::kJumpLoop);
    int kill = -1;
    if (interpreter::Bytecodes::IsJump(bc) &&
        iterator.GetJumpTargetOffset() > iterator_.current_offset()) {
      kill = iterator.GetJumpTargetOffset();
    } else if (is_inline() && interpreter::Bytecodes::Returns(bc)) {
      kill = inline_exit_offset();
    }
    if (kill != -1) {
      if (merge_states_[kill]) {
        for (int i = 0; i < peelings; ++i) {
          merge_states_[kill]->MergeDead(*compilation_unit_);
        }
      }
      UpdatePredecessorCount(kill, -peelings);
    }
  }
}

void MaglevGraphBuilder::MarkBytecodeDead() {
  DCHECK_NULL(current_block_);
  if (v8_flags.trace_maglev_graph_building) {
    std::cout << "== Dead ==\n"
              << std::setw(4) << iterator_.current_offset() << " : ";
    interpreter::BytecodeDecoder::Decode(std::cout,
                                         iterator_.current_address());
    std::cout << std::endl;
  }

  // If the current bytecode is a jump to elsewhere, then this jump is
  // also dead and we should make sure to merge it as a dead predecessor.
  interpreter::Bytecode bytecode = iterator_.current_bytecode();
  if (interpreter::Bytecodes::IsForwardJump(bytecode)) {
    // Jumps merge into their target, and conditional jumps also merge into
    // the fallthrough.
    MergeDeadIntoFrameState(iterator_.GetJumpTargetOffset());
    if (interpreter::Bytecodes::IsConditionalJump(bytecode)) {
      MergeDeadIntoFrameState(iterator_.next_offset());
    }
  } else if (bytecode == interpreter::Bytecode::kJumpLoop) {
    // JumpLoop merges into its loop header, which has to be treated
    // specially by the merge.
    if (!in_peeled_iteration() || in_optimistic_peeling_iteration()) {
      MergeDeadLoopIntoFrameState(iterator_.GetJumpTargetOffset());
    }
  } else if (interpreter::Bytecodes::IsSwitch(bytecode)) {
    // Switches merge into their targets, and into the fallthrough.
    for (auto offset : iterator_.GetJumpTableTargetOffsets()) {
      MergeDeadIntoFrameState(offset.target_offset);
    }
    MergeDeadIntoFrameState(iterator_.next_offset());
  } else if (!interpreter::Bytecodes::Returns(bytecode) &&
             !interpreter::Bytecodes::UnconditionallyThrows(bytecode)) {
    // Any other bytecode that doesn't return or throw will merge into the
    // fallthrough.
    MergeDeadIntoFrameState(iterator_.next_offset());
  } else if (interpreter::Bytecodes::Returns(bytecode) && is_inline()) {
    MergeDeadIntoFrameState(inline_exit_offset());
  }

  // TODO(leszeks): We could now continue iterating the bytecode
}

void MaglevGraphBuilder::UpdateSourceAndBytecodePosition(int offset) {
  if (source_position_iterator_.done()) return;
  if (source_position_iterator_.code_offset() == offset) {
    current_source_position_ = SourcePosition(
        source_position_iterator_.source_position().ScriptOffset(),
        inlining_id_);
    source_position_iterator_.Advance();
  } else {
    DCHECK_GT(source_position_iterator_.code_offset(), offset);
  }
}

void MaglevGraphBuilder::PrintVirtualObjects() {
  if (!v8_flags.trace_maglev_graph_building) return;
  current_interpreter_frame_.virtual_objects().Print(
      std::cout, "* VOs (Interpreter Frame State): ", graph_labeller());
}

void MaglevGraphBuilder::VisitSingleBytecode() {
  if (v8_flags.trace_maglev_graph_building) {
    std::cout << std::setw(4) << iterator_.current_offset() << " : ";
    interpreter::BytecodeDecoder::Decode(std::cout,
                                         iterator_.current_address());
    std::cout << std::endl;
  }

  int offset = iterator_.current_offset();
  UpdateSourceAndBytecodePosition(offset);

  MergePointInterpreterFrameState* merge_state = merge_states_[offset];
  if (V8_UNLIKELY(merge_state != nullptr)) {
    bool preserve_known_node_aspects = in_optimistic_peeling_iteration() &&
                                       loop_headers_to_peel_.Contains(offset);
    if (merge_state->is_resumable_loop()) {
      current_for_in_state.enum_cache_indices = nullptr;
    }
    if (current_block_ != nullptr) {
      DCHECK(!preserve_known_node_aspects);
      // TODO(leszeks): Re-evaluate this DCHECK, we might hit it if the only
      // bytecodes in this basic block were only register juggling.
      // DCHECK(!node_buffer().empty());
      BasicBlock* predecessor;
      if (merge_state->is_loop() && !merge_state->is_resumable_loop() &&
          need_checkpointed_loop_entry()) {
        predecessor = FinishBlock<CheckpointedJump>({}, &jump_targets_[offset]);
      } else {
        predecessor = FinishBlock<Jump>({}, &jump_targets_[offset]);
      }
      merge_state->Merge(this, *compilation_unit_, current_interpreter_frame_,
                         predecessor);
    }
    if (v8_flags.trace_maglev_graph_building) {
      auto detail = merge_state->is_exception_handler() ? "exception handler"
                    : merge_state->is_loop()            ? "loop header"
                                                        : "merge";
      std::cout << "== New block (" << detail << " @" << merge_state << ") at "
                << compilation_unit()->shared_function_info().object()
                << "==" << std::endl;
      PrintVirtualObjects();
    }

    if (V8_UNLIKELY(merge_state->is_exception_handler())) {
      CHECK_EQ(predecessor_count(offset), 0);
      // If we have no reference to this block, then the exception handler is
      // dead.
      if (!jump_targets_[offset].has_ref() ||
          !merge_state->exception_handler_was_used()) {
        MarkBytecodeDead();
        return;
      }
      ProcessMergePointAtExceptionHandlerStart(offset);
    } else if (merge_state->is_unmerged_unreachable_loop()) {
      // We encountered a loop header that is only reachable by the JumpLoop
      // back-edge, but the bytecode_analysis didn't notice upfront. This can
      // e.g. be a loop that is entered on a dead fall-through.
      static_assert(kLoopsMustBeEnteredThroughHeader);
      MarkBytecodeDead();
      return;
    } else {
      ProcessMergePoint(offset, preserve_known_node_aspects);
    }

    if (is_loop_effect_tracking_enabled() && merge_state->is_loop()) {
      BeginLoopEffects(offset);
    }
    // We pass nullptr for the `predecessor` argument of StartNewBlock because
    // this block is guaranteed to have a merge_state_, and hence to not have
    // a `predecessor_` field.
    StartNewBlock(offset, /*predecessor*/ nullptr);
  } else if (V8_UNLIKELY(current_block_ == nullptr)) {
    // If we don't have a current block, the bytecode must be dead (because of
    // some earlier deopt). Mark this bytecode dead too and return.
    // TODO(leszeks): Merge these two conditions by marking dead states with
    // a sentinel value.
    if (predecessor_count(offset) == 1) {
      CHECK_NULL(merge_state);
      CHECK(bytecode_analysis().IsLoopHeader(offset));
    } else {
      CHECK_EQ(predecessor_count(offset), 0);
    }
    MarkBytecodeDead();
    return;
  }

  // Handle exceptions if we have a table.
  if (bytecode().handler_table_size() > 0) {
    // Pop all entries where offset >= end.
    while (IsInsideTryBlock()) {
      HandlerTableEntry& entry = catch_block_stack_.top();
      if (offset < entry.end) break;
      catch_block_stack_.pop();
    }
    // Push new entries from interpreter handler table where offset >= start
    // && offset < end.
    HandlerTable table(*bytecode().object());
    while (next_handler_table_index_ < table.NumberOfRangeEntries()) {
      int start = table.GetRangeStart(next_handler_table_index_);
      if (offset < start) break;
      int end = table.GetRangeEnd(next_handler_table_index_);
      if (offset >= end) {
        next_handler_table_index_++;
        continue;
      }
      int handler = table.GetRangeHandler(next_handler_table_index_);
      catch_block_stack_.push({end, handler});
      DCHECK_NOT_NULL(merge_states_[handler]);
      next_handler_table_index_++;
    }
  }

  DCHECK_NOT_NULL(current_block_);
#ifdef DEBUG
  // Clear new nodes for the next VisitFoo
  new_nodes_.clear();
#endif

  if (iterator_.current_bytecode() == interpreter::Bytecode::kJumpLoop &&
      iterator_.GetJumpTargetOffset() < entrypoint_) {
    static_assert(kLoopsMustBeEnteredThroughHeader);
    CHECK(EmitUnconditionalDeopt(DeoptimizeReason::kOSREarlyExit)
              .IsDoneWithAbort());
    MarkBytecodeDead();
    return;
  }

  switch (iterator_.current_bytecode()) {
#define BYTECODE_CASE(name, ...)           \
  case interpreter::Bytecode::k##name: {   \
    if (Visit##name().IsDoneWithAbort()) { \
      MarkBytecodeDead();                  \
    }                                      \
    break;                                 \
  }
    BYTECODE_LIST(BYTECODE_CASE, BYTECODE_CASE)
#undef BYTECODE_CASE
  }
}

void MaglevGraphBuilder::AddInitializedNodeToGraph(Node* node) {
  // VirtualObjects should never be add to the Maglev graph.
  DCHECK(!node->Is<VirtualObject>());
  node_buffer().push_back(node);
  node->set_owner(current_block_);
  if (has_graph_labeller())
    graph_labeller()->RegisterNode(node, compilation_unit_,
                                   BytecodeOffset(iterator_.current_offset()),
                                   current_source_position_);
  if (v8_flags.trace_maglev_graph_building) {
    std::cout << "  " << node << "  " << PrintNodeLabel(graph_labeller(), node)
              << ": " << PrintNode(graph_labeller(), node) << std::endl;
  }
#ifdef DEBUG
  new_nodes_.insert(node);
#endif
}

// Add a new node with a dynamic set of inputs which are initialized by the
// `post_create_input_initializer` function before the node is added to the
// graph.
template <typename NodeT, typename Function, typename... Args>
NodeT* MaglevGraphBuilder::AddNewNode(size_t input_count,
                                      Function&& post_create_input_initializer,
                                      Args&&... args) {
  NodeT* node =
      NodeBase::New<NodeT>(zone(), input_count, std::forward<Args>(args)...);
  post_create_input_initializer(node);
  return AttachExtraInfoAndAddToGraph(node);
}

template <typename NodeT, typename... Args>
NodeT* MaglevGraphBuilder::AddNewNodeOrGetEquivalent(
    std::initializer_list<ValueNode*> raw_inputs, Args&&... args) {
  DCHECK(v8_flags.maglev_cse);
  static constexpr Opcode op = Node::opcode_of<NodeT>;
  static_assert(Node::participate_in_cse(op));
  using options_result =
      std::invoke_result_t<decltype(&NodeT::options), const NodeT>;
  static_assert(std::is_assignable_v<options_result, std::tuple<Args...>>,
                "Instruction participating in CSE needs options() returning "
                "a tuple matching the constructor arguments");
  static_assert(IsFixedInputNode<NodeT>());
  static_assert(NodeT::kInputCount <= 3);

  std::array<ValueNode*, NodeT::kInputCount> inputs;
  // Nodes with zero input count don't have kInputTypes defined.
  if constexpr (NodeT::kInputCount > 0) {
    int i = 0;
    constexpr UseReprHintRecording hint = ShouldRecordUseReprHint<NodeT>();
    for (ValueNode* raw_input : raw_inputs) {
      // TODO(marja): Here we might already have the empty type for the
      // node. Generate a deopt and make callers handle it.
      inputs[i] = ConvertInputTo<hint>(raw_input, NodeT::kInputTypes[i]);
      i++;
    }
    if constexpr (IsCommutativeNode(Node::opcode_of<NodeT>)) {
      static_assert(NodeT::kInputCount == 2);
      if ((IsConstantNode(inputs[0]->opcode()) || inputs[0] > inputs[1]) &&
          !IsConstantNode(inputs[1]->opcode())) {
        std::swap(inputs[0], inputs[1]);
      }
    }
  }

  uint32_t value_number;
  {
    size_t tmp_value_number = base::hash_value(op);
    (
        [&] {
          tmp_value_number =
              fast_hash_combine(tmp_value_number, gvn_hash_value(args));
        }(),
        ...);
    for (const auto& inp : inputs) {
      tmp_value_number =
          fast_hash_combine(tmp_value_number, base::hash_value(inp));
    }
    value_number = static_cast<uint32_t>(tmp_value_number);
  }

  auto exists = known_node_aspects().available_expressions.find(value_number);
  if (exists != known_node_aspects().available_expressions.end()) {
    auto candidate = exists->second.node;
    const bool sanity_check =
        candidate->Is<NodeT>() &&
        static_cast<size_t>(candidate->input_count()) == inputs.size();
    DCHECK_IMPLIES(sanity_check,
                   (StaticPropertiesForOpcode(op) & candidate->properties()) ==
                       candidate->properties());
    const bool epoch_check =
        !Node::needs_epoch_check(op) ||
        known_node_aspects().effect_epoch() <= exists->second.effect_epoch;
    if (sanity_check && epoch_check) {
      if (static_cast<NodeT*>(candidate)->options() ==
          std::tuple{std::forward<Args>(args)...}) {
        int i = 0;
        for (const auto& inp : inputs) {
          if (inp != candidate->input(i).node()) {
            break;
          }
          i++;
        }
        if (static_cast<size_t>(i) == inputs.size()) {
          return static_cast<NodeT*>(candidate);
        }
      }
    }
    if (!epoch_check) {
      known_node_aspects().available_expressions.erase(exists);
    }
  }
  NodeT* node =
      NodeBase::New<NodeT>(zone(), inputs.size(), std::forward<Args>(args)...);
  int i = 0;
  for (ValueNode* input : inputs) {
    DCHECK_NOT_NULL(input);
    node->set_input(i++, input);
  }
  DCHECK_EQ(node->options(), std::tuple{std::forward<Args>(args)...});
  uint32_t epoch = Node::needs_epoch_check(op)
                       ? known_node_aspects().effect_epoch()
                       : KnownNodeAspects::kEffectEpochForPureInstructions;
  if (epoch != KnownNodeAspects::kEffectEpochOverflow) {
    known_node_aspects().available_expressions[value_number] = {node, epoch};
  }
  return AttachExtraInfoAndAddToGraph(node);
}

// Add a new node with a static set of inputs.
template <typename NodeT, typename... Args>
NodeT* MaglevGraphBuilder::AddNewNode(std::initializer_list<ValueNode*> inputs,
                                      Args&&... args) {
  static_assert(IsFixedInputNode<NodeT>());
  if constexpr (Node::participate_in_cse(Node::opcode_of<NodeT>)) {
    if (v8_flags.maglev_cse) {
      return AddNewNodeOrGetEquivalent<NodeT>(inputs,
                                              std::forward<Args>(args)...);
    }
  }
  NodeT* node =
      NodeBase::New<NodeT>(zone(), inputs.size(), std::forward<Args>(args)...);
  SetNodeInputs(node, inputs);
  return AttachExtraInfoAndAddToGraph(node);
}

template <typename NodeT, typename... Args>
NodeT* MaglevGraphBuilder::CreateNewConstantNode(Args&&... args) const {
  static_assert(IsConstantNode(Node::opcode_of<NodeT>));
  NodeT* node = NodeBase::New<NodeT>(zone(), std::forward<Args>(args)...);
  static_assert(!NodeT::kProperties.can_eager_deopt());
  static_assert(!NodeT::kProperties.can_lazy_deopt());
  static_assert(!NodeT::kProperties.can_throw());
  static_assert(!NodeT::kProperties.can_write());
  if (has_graph_labeller()) graph_labeller()->RegisterNode(node);
  if (v8_flags.trace_maglev_graph_building) {
    std::cout << "  " << node << "  " << PrintNodeLabel(graph_labeller(), node)
              << ": " << PrintNode(graph_labeller(), node) << std::endl;
  }
  return node;
}

template <typename NodeT>
NodeT* MaglevGraphBuilder::AttachExtraInfoAndAddToGraph(NodeT* node) {
  static_assert(NodeT::kProperties.is_deopt_checkpoint() +
                    NodeT::kProperties.can_eager_deopt() +
                    NodeT::kProperties.can_lazy_deopt() <=
                1);
  AttachDeoptCheckpoint(node);
  AttachEagerDeoptInfo(node);
  AttachLazyDeoptInfo(node);
  AttachExceptionHandlerInfo(node);
  AddInitializedNodeToGraph(node);
  MarkPossibleSideEffect(node);
  return node;
}

template <typename NodeT>
void MaglevGraphBuilder::AttachDeoptCheckpoint(NodeT* node) {
  if constexpr (NodeT::kProperties.is_deopt_checkpoint()) {
    node->SetEagerDeoptInfo(zone(), GetLatestCheckpointedFrame());
  }
}

template <typename NodeT>
void MaglevGraphBuilder::AttachEagerDeoptInfo(NodeT* node) {
  if constexpr (NodeT::kProperties.can_eager_deopt()) {
    node->SetEagerDeoptInfo(zone(), GetLatestCheckpointedFrame(),
                            current_speculation_feedback_);
  }
}

template <typename NodeT>
void MaglevGraphBuilder::AttachLazyDeoptInfo(NodeT* node) {
  if constexpr (NodeT::kProperties.can_lazy_deopt()) {
    interpreter::Register result_location;
    int result_size;
    if (lazy_deopt_result_location_scope_) {
      result_location = lazy_deopt_result_location_scope_->result_location();
      result_size = lazy_deopt_result_location_scope_->result_size();
    } else {
      std::tie(result_location, result_size) = GetResultLocationAndSize();
    }
    new (node->lazy_deopt_info()) LazyDeoptInfo(
        zone(), GetDeoptFrameForLazyDeopt(result_location, result_size),
        result_location, result_size, current_speculation_feedback_);
  }
}

template <typename NodeT>
void MaglevGraphBuilder::AttachExceptionHandlerInfo(NodeT* node) {
  if constexpr (NodeT::kProperties.can_throw()) {
    CatchBlockDetails catch_block = GetCurrentTryCatchBlock();
    if (catch_block.ref) {
      if (!catch_block.exception_handler_was_used) {
        // Attach an empty live exception handler to mark that there's a
        // matching catch but we'll lazy deopt if we ever throw.
        new (node->exception_handler_info())
            ExceptionHandlerInfo(ExceptionHandlerInfo::kLazyDeopt);
        DCHECK(node->exception_handler_info()->HasExceptionHandler());
        DCHECK(node->exception_handler_info()->ShouldLazyDeopt());
        if constexpr (std ::is_same_v<NodeT, CallKnownJSFunction>) {
          if (is_non_eager_inlining_enabled()) {
            // Ensure that we always have the handler of inline call
            // candidates.
            current_block_->AddExceptionHandler(node->exception_handler_info());
          }
        }
        return;
      }

      DCHECK_IMPLIES(!IsInsideTryBlock(), is_inline());
      if (catch_block.block_already_exists) {
        DCHECK(!IsInsideTryBlock());
        // If we are inlining a function non-eagerly and we are not inside a
        // try block, then the catch block already exists.
        new (node->exception_handler_info()) ExceptionHandlerInfo(
            catch_block.ref->block_ptr(), catch_block.deopt_frame_distance);
      } else {
        // If we are inside a try block for the current builder or if we are
        // inside an eager inlined call inside a try block, the catch basic
        // block doesn't exist yet, use the ref-list mechanism.
        new (node->exception_handler_info()) ExceptionHandlerInfo(
            catch_block.ref, catch_block.deopt_frame_distance);
      }

      DCHECK(node->exception_handler_info()->HasExceptionHandler());
      DCHECK(!node->exception_handler_info()->ShouldLazyDeopt());

      current_block_->AddExceptionHandler(node->exception_handler_info());

      if (IsInsideTryBlock()) {
        // Merge the current state into the handler state.
        auto state = GetCatchBlockFrameState();
        DCHECK_NOT_NULL(state);
        state->MergeThrow(this, compilation_unit_,
                          *current_interpreter_frame_.known_node_aspects(),
                          current_interpreter_frame_.virtual_objects());
      }
    } else {
      // Patch no exception handler marker.
      // TODO(victorgomes): Avoid allocating exception handler data in this
      // case.
      new (node->exception_handler_info()) ExceptionHandlerInfo();
      DCHECK(!node->exception_handler_info()->HasExceptionHandler());
      if constexpr (std ::is_same_v<NodeT, CallKnownJSFunction>) {
        if (is_non_eager_inlining_enabled()) {
          // Ensure that we always have the handler of inline call candidates.
          current_block_->AddExceptionHandler(node->exception_handler_info());
        }
      }
    }
  }
}

CatchBlockDetails MaglevGraphBuilder::GetCurrentTryCatchBlock() {
  if (IsInsideTryBlock()) {
    // Inside a try-block.
    int offset = catch_block_stack_.top().handler;
    return {&jump_targets_[offset],
            merge_states_[offset]->exception_handler_was_used(), false, 0};
  }
  if (!is_inline()) {
    return CatchBlockDetails{};
  }
  return caller_details_->catch_block;
}

CatchBlockDetails MaglevGraphBuilder::GetTryCatchBlockForNonEagerInlining(
    ExceptionHandlerInfo* info) {
  if (IsInsideTryBlock()) {
    return {info->catch_block_ref_address(), !info->ShouldLazyDeopt(), true, 0};
  }
  if (!is_inline()) {
    return CatchBlockDetails{};
  }
  // Since this CatchBlockDetails is stored in a non-eager call site,
  // the catch block will already exist by the time inlining is attempted.
  CatchBlockDetails catch_details = caller_details_->catch_block;
  catch_details.block_already_exists = true;
  return catch_details;
}

template <Builtin kBuiltin>
CallBuiltin* MaglevGraphBuilder::BuildCallBuiltin(
    std::initializer_list<ValueNode*> inputs) {
  using Descriptor = typename CallInterfaceDescriptorFor<kBuiltin>::type;
  if constexpr (Descriptor::HasContextParameter()) {
    return AddNewNode<CallBuiltin>(
        inputs.size() + 1,
        [&](CallBuiltin* call_builtin) {
          int arg_index = 0;
          for (auto* input : inputs) {
            call_builtin->set_arg(arg_index++, input);
          }
        },
        kBuiltin, GetContext());
  } else {
    return AddNewNode<CallBuiltin>(
        inputs.size(),
        [&](CallBuiltin* call_builtin) {
          int arg_index = 0;
          for (auto* input : inputs) {
            call_builtin->set_arg(arg_index++, input);
          }
        },
        kBuiltin);
  }
}

template <Builtin kBuiltin>
CallBuiltin* MaglevGraphBuilder::BuildCallBuiltin(
    std::initializer_list<ValueNode*> inputs,
    compiler::FeedbackSource const& feedback,
    CallBuiltin::FeedbackSlotType slot_type) {
  CallBuiltin* call_builtin = BuildCallBuiltin<kBuiltin>(inputs);
  call_builtin->set_feedback(feedback, slot_type);
#ifdef DEBUG
  // Check that the last parameters are kSlot and kVector.
  using Descriptor = typename CallInterfaceDescriptorFor<kBuiltin>::type;
  int slot_index = call_builtin->InputCountWithoutContext();
  int vector_index = slot_index + 1;
  DCHECK_EQ(slot_index, Descriptor::kSlot);
  // TODO(victorgomes): Rename all kFeedbackVector parameters in the builtins
  // to kVector.
  DCHECK_EQ(vector_index, Descriptor::kVector);
#endif  // DEBUG
  return call_builtin;
}

CallCPPBuiltin* MaglevGraphBuilder::BuildCallCPPBuiltin(
    Builtin builtin, ValueNode* target, ValueNode* new_target,
    std::initializer_list<ValueNode*> inputs) {
  DCHECK(Builtins::IsCpp(builtin));
  const size_t input_count = inputs.size() + CallCPPBuiltin::kFixedInputCount;
  return AddNewNode<CallCPPBuiltin>(
      input_count,
      [&](CallCPPBuiltin* call_builtin) {
        int arg_index = 0;
        for (auto* input : inputs) {
          call_builtin->set_arg(arg_index++, input);
        }
      },
      builtin, GetTaggedValue(target), GetTaggedValue(new_target),
      GetTaggedValue(GetContext()));
}

ReduceResult MaglevGraphBuilder::BuildCallRuntime(
    Runtime::FunctionId function_id, std::initializer_list<ValueNode*> inputs) {
  CallRuntime* result = AddNewNode<CallRuntime>(
      inputs.size() + CallRuntime::kFixedInputCount,
      [&](CallRuntime* call_runtime) {
        int arg_index = 0;
        for (auto* input : inputs) {
          call_runtime->set_arg(arg_index++, GetTaggedValue(input));
        }
      },
      function_id, GetContext());

  if (RuntimeFunctionCanThrow(function_id)) {
    return BuildAbort(AbortReason::kUnexpectedReturnFromThrow);
  }
  return result;
}

ReduceResult MaglevGraphBuilder::BuildAbort(AbortReason reason) {
  // Create a block rather than calling finish, since we don't yet know the
  // next block's offset before the loop skipping the rest of the bytecodes.
  FinishBlock<Abort>({}, reason);
  return ReduceResult::DoneWithAbort();
}

// TODO(victorgomes): Should register inputs be like constants? Ie,
// registered/allocated directly in the graph.
ValueNode* MaglevGraphBuilder::GetRegisterInput(Register reg) {
  DCHECK(!graph_->register_inputs().has(reg));
  graph_->register_inputs().set(reg);
  return AddNewNode<RegisterInput>({}, reg);
}

void MaglevGraphBuilder::Print(const char* str) {
  Handle<String> string_handle =
      local_isolate()->factory()->NewStringFromAsciiChecked(
          str, AllocationType::kOld);
  ValueNode* string_node = graph()->GetConstant(MakeRefAssumeMemoryFence(
      broker(), broker()->CanonicalPersistentHandle(string_handle)));
  CHECK(BuildCallRuntime(Runtime::kGlobalPrint, {string_node}).IsDone());
}

void MaglevGraphBuilder::Print(ValueNode* value) {
  CHECK(BuildCallRuntime(Runtime::kDebugPrint, {value}).IsDone());
}

void MaglevGraphBuilder::Print(const char* str, ValueNode* value) {
  Print(str);
  Print(value);
}

ValueNode* MaglevGraphBuilder::GetSilencedNaN(ValueNode* value) {
  DCHECK_EQ(value->properties().value_representation(),
            ValueRepresentation::kFloat64);

  // We only need to check for silenced NaN in non-conversion nodes or
  // conversion from tagged, since they can't be signalling NaNs.
  if (value->properties().is_conversion()) {
    // A conversion node should have at least one input.
    DCHECK_GE(value->input_count(), 1);
    // If the conversion node is tagged, we could be reading a fabricated sNaN
    // value (built using a BufferArray for example).
    if (!value->input(0).node()->properties().is_tagged()) {
      return value;
    }
  }

  // Special case constants, since we know what they are.
  Float64Constant* constant = value->TryCast<Float64Constant>();
  if (constant) {
    constexpr double quiet_NaN = std::numeric_limits<double>::quiet_NaN();
    if (!constant->value().is_nan()) return constant;
    return GetFloat64Constant(quiet_NaN);
  }

  // Silence all other values.
  return AddNewNode<HoleyFloat64ToMaybeNanFloat64>({value});
}

ValueNode* MaglevGraphBuilder::GetSecondValue(ValueNode* result) {
  // GetSecondReturnedValue must be added just after a node that calls a
  // builtin that expects 2 returned values. It simply binds kReturnRegister1
  // to a value node. Since the previous node must have been a builtin
  // call, the register is available in the register allocator. No gap moves
  // would be emitted between these two nodes.
  if (result->opcode() == Opcode::kCallRuntime) {
    DCHECK_EQ(result->Cast<CallRuntime>()->ReturnCount(), 2);
  } else if (result->opcode() == Opcode::kCallBuiltin) {
    DCHECK_EQ(result->Cast<CallBuiltin>()->ReturnCount(), 2);
  } else {
    DCHECK_EQ(result->opcode(), Opcode::kForInPrepare);
  }
  // {result} must be the last node in the current block.
  DCHECK_EQ(node_buffer().back(), result);
  return AddNewNode<GetSecondReturnedValue>({});
}

template <typename NodeT>
void MaglevGraphBuilder::StoreRegisterPair(
    std::pair<interpreter::Register, interpreter::Register> target,
    NodeT* value) {
  const interpreter::Register target0 = target.first;
  const interpreter::Register target1 = target.second;

  DCHECK_EQ(interpreter::Register(target0.index() + 1), target1);
  DCHECK_EQ(value->ReturnCount(), 2);

  if (!v8_flags.maglev_cse) {
    // TODO(olivf): CSE might deduplicate this value and the one below.
    DCHECK_NE(0, new_nodes_.count(value));
  }
  DCHECK(HasOutputRegister(target0));
  current_interpreter_frame_.set(target0, value);

  ValueNode* second_value = GetSecondValue(value);
  if (!v8_flags.maglev_cse) {
    DCHECK_NE(0, new_nodes_.count(second_value));
  }
  DCHECK(HasOutputRegister(target1));
  current_interpreter_frame_.set(target1, second_value);

  // Make sure the lazy deopt info of this value, if any, is registered as
  // mutating these registers.
  DCHECK_IMPLIES(value->properties().can_lazy_deopt() &&
                     IsNodeCreatedForThisBytecode(value),
                 value->lazy_deopt_info()->IsResultRegister(target0));
  DCHECK_IMPLIES(value->properties().can_lazy_deopt() &&
                     IsNodeCreatedForThisBytecode(value),
                 value->lazy_deopt_info()->IsResultRegister(target1));
}

template <typename NodeT>
void MaglevGraphBuilder::MarkPossibleSideEffect(NodeT* node) {
  if constexpr (NodeT::kProperties.can_read() ||
                NodeT::kProperties.can_deopt() ||
                NodeT::kProperties.can_throw()) {
    unobserved_context_slot_stores_.clear();
  }

  if constexpr (Node::opcode_of<NodeT> != Opcode::kAllocationBlock &&
                (NodeT::kProperties.can_deopt() ||
                 NodeT::kProperties.can_throw() ||
                 NodeT::kProperties.can_allocate())) {
    ClearCurrentAllocationBlock();
  }

  // Don't do anything for nodes without side effects.
  if constexpr (!NodeT::kProperties.can_write()) return;

  if (v8_flags.maglev_cse) {
    known_node_aspects().increment_effect_epoch();
  }

  // We only need to clear unstable node aspects on the current builder, not
  // the parent, since we'll anyway copy the known_node_aspects to the parent
  // once we finish the inlined function.

  if constexpr (IsElementsArrayWrite(Node::opcode_of<NodeT>)) {
    node->ClearElementsProperties(known_node_aspects());
    if (is_loop_effect_tracking()) {
      loop_effects_->keys_cleared.insert(
          KnownNodeAspects::LoadedPropertyMapKey::Elements());
    }
  } else if constexpr (!IsSimpleFieldStore(Node::opcode_of<NodeT>) &&
                       !IsTypedArrayStore(Node::opcode_of<NodeT>)) {
    // Don't change known node aspects for simple field stores. The only
    // relevant side effect on these is writes to objects which invalidate
    // loaded properties and context slots, and we invalidate these already as
    // part of emitting the store.
    node->ClearUnstableNodeAspects(known_node_aspects());
    if (is_loop_effect_tracking()) {
      loop_effects_->unstable_aspects_cleared = true;
    }
  }

  // Simple field stores can't possibly change or migrate the map.
  static constexpr bool is_possible_map_change =
      !IsSimpleFieldStore(Node::opcode_of<NodeT>);

  // All user-observable side effects need to clear state that is cached on
  // the builder. This reset has to be propagated up through the parents.
  // TODO(leszeks): What side effects aren't observable? Maybe migrations?
  ResetBuilderCachedState<is_possible_map_change>();
}

template <bool is_possible_map_change>
void MaglevGraphBuilder::ResetBuilderCachedState() {
  latest_checkpointed_frame_.reset();

  // If a map might have changed, then we need to re-check it for for-in.
  // TODO(leszeks): Track this on merge states / known node aspects, rather
  // than on the graph, so that it can survive control flow.
  if constexpr (is_possible_map_change) {
    current_for_in_state.receiver_needs_map_check = true;
  }
}

void MaglevGraphBuilder::StartNewBlock(int offset, BasicBlock* predecessor) {
  StartNewBlock(predecessor, merge_states_[offset], jump_targets_[offset]);
}

void MaglevGraphBuilder::StartNewBlock(
    BasicBlock* predecessor, MergePointInterpreterFrameState* merge_state,
    BasicBlockRef& refs_to_block) {
  DCHECK_NULL(current_block_);
  current_block_ = zone()->New<BasicBlock>(merge_state, zone());
  if (merge_state == nullptr) {
    DCHECK_NOT_NULL(predecessor);
    current_block_->set_predecessor(predecessor);
  } else {
    merge_state->InitializeWithBasicBlock(current_block_);
  }
  refs_to_block.Bind(current_block_);
}

template <UseReprHintRecording hint>
ValueNode* MaglevGraphBuilder::ConvertInputTo(ValueNode* input,
                                              ValueRepresentation expected) {
  ValueRepresentation repr = input->properties().value_representation();
  if (repr == expected) return input;
  switch (expected) {
    case ValueRepresentation::kTagged:
      return GetTaggedValue(input, hint);
    case ValueRepresentation::kInt32:
      return GetInt32(input);
    case ValueRepresentation::kFloat64:
    case ValueRepresentation::kHoleyFloat64:
      return GetFloat64(input);
    case ValueRepresentation::kUint32:
    case ValueRepresentation::kIntPtr:
      // These conversion should be explicitly done beforehand.
      UNREACHABLE();
  }
}

void MaglevGraphBuilder::FlushNodesToBlock() {
  ZoneVector<Node*>& nodes = current_block_->nodes();
  size_t old_size = nodes.size();
  nodes.resize(old_size + node_buffer().size());
  std::copy(node_buffer().begin(), node_buffer().end(),
            nodes.begin() + old_size);
  node_buffer().clear();
}

template <typename NodeT>
void MaglevGraphBuilder::SetNodeInputs(
    NodeT* node, std::initializer_list<ValueNode*> inputs) {
  // Nodes with zero input count don't have kInputTypes defined.
  if constexpr (NodeT::kInputCount > 0) {
    constexpr UseReprHintRecording hint = ShouldRecordUseReprHint<NodeT>();
    int i = 0;
    for (ValueNode* input : inputs) {
      DCHECK_NOT_NULL(input);
      node->set_input(i, ConvertInputTo<hint>(input, NodeT::kInputTypes[i]));
      i++;
    }
  }
}

template <typename ControlNodeT, typename... Args>
BasicBlock* MaglevGraphBuilder::FinishBlock(
    std::initializer_list<ValueNode*> control_inputs, Args&&... args) {
  ControlNodeT* control_node = NodeBase::New<ControlNodeT>(
      zone(), control_inputs.size(), std::forward<Args>(args)...);
  SetNodeInputs(control_node, control_inputs);
  AttachEagerDeoptInfo(control_node);
  AttachDeoptCheckpoint(control_node);
  static_assert(!ControlNodeT::kProperties.can_lazy_deopt());
  static_assert(!ControlNodeT::kProperties.can_throw());
  static_assert(!ControlNodeT::kProperties.can_write());
  control_node->set_owner(current_block_);
  current_block_->set_control_node(control_node);
  // Clear unobserved context slot stores when there is any controlflow.
  // TODO(olivf): More precision could be achieved by tracking dominating
  // stores within known_node_aspects. For this we could use a stack of
  // stores, which we push on split and pop on merge.
  unobserved_context_slot_stores_.clear();

  // TODO(olivf): Support allocation folding across control flow.
  ClearCurrentAllocationBlock();

  BasicBlock* block = current_block_;
  FlushNodesToBlock();
  current_block_ = nullptr;

  graph()->Add(block);
  if (has_graph_labeller()) {
    graph_labeller()->RegisterNode(control_node, compilation_unit_,
                                   BytecodeOffset(iterator_.current_offset()),
                                   current_source_position_);
    if (v8_flags.trace_maglev_graph_building) {
      bool kSkipTargets = true;
      std::cout << "  " << control_node << "  "
                << PrintNodeLabel(graph_labeller(), control_node) << ": "
                << PrintNode(graph_labeller(), control_node, kSkipTargets)
                << std::endl;
    }
  }
  return block;
}

void MaglevGraphBuilder::StartFallthroughBlock(int next_block_offset,
                                               BasicBlock* predecessor) {
  // Start a new block for the fallthrough path, unless it's a merge point, in
  // which case we merge our state into it. That merge-point could also be a
  // loop header, in which case the merge state might not exist yet (if the
  // only predecessors are this path and the JumpLoop).
  DCHECK_NULL(current_block_);

  if (predecessor_count(next_block_offset) == 1) {
    if (v8_flags.trace_maglev_graph_building) {
      std::cout << "== New block (single fallthrough) at "
                << *compilation_unit_->shared_function_info().object()
                << "==" << std::endl;
      PrintVirtualObjects();
    }
    StartNewBlock(next_block_offset, predecessor);
  } else {
    MergeIntoFrameState(predecessor, next_block_offset);
  }
}

template <typename Instruction, typename... Args>
ValueNode* MaglevGraphBuilder::BuildLoadTaggedField(ValueNode* object,
                                                    uint32_t offset,
                                                    Args&&... args) {
  if (offset != HeapObject::kMapOffset &&
      CanTrackObjectChanges(object, TrackObjectMode::kLoad)) {
    VirtualObject* vobject =
        GetObjectFromAllocation(object->Cast<InlinedAllocation>());
    ValueNode* value;
    CHECK_NE(vobject->type(), VirtualObject::kHeapNumber);
    if (vobject->type() == VirtualObject::kDefault) {
      value = vobject->get(offset);
    } else {
      DCHECK_EQ(vobject->type(), VirtualObject::kFixedDoubleArray);
      // The only offset we're allowed to read from the a FixedDoubleArray as
      // tagged field is the length.
      CHECK_EQ(offset, offsetof(FixedDoubleArray, length_));
      value = GetInt32Constant(vobject->double_elements_length());
    }
    if (v8_flags.trace_maglev_object_tracking) {
      std::cout << "  * Reusing value in virtual object "
                << PrintNodeLabel(graph_labeller(), vobject) << "[" << offset
                << "]: " << PrintNode(graph_labeller(), value) << std::endl;
    }
    return value;
  }
  return AddNewNode<Instruction>({object}, offset, std::forward<Args>(args)...);
}

void MaglevGraphBuilder::AddDeoptUse(ValueNode* node) {
  if (node == nullptr) return;
  DCHECK(!node->Is<VirtualObject>());
  if (InlinedAllocation* alloc = node->TryCast<InlinedAllocation>()) {
    VirtualObject* vobject =
        current_interpreter_frame_.virtual_objects().FindAllocatedWith(alloc);
    if (vobject) {
      CHECK_NOT_NULL(vobject);
      AddDeoptUse(vobject);
      // Add an escaping use for the allocation.
      AddNonEscapingUses(alloc, 1);
    } else {
      DCHECK(alloc->is_returned_value_from_inline_call());
    }
    alloc->add_use();
  } else {
    node->add_use();
  }
}

void MaglevGraphBuilder::CalculatePredecessorCounts() {
  // Add 1 after the end of the bytecode so we can always write to the offset
  // after the last bytecode.
  uint32_t array_length = bytecode().length() + 1;
  predecessor_count_ = zone()->AllocateArray<uint32_t>(array_length);
  MemsetUint32(predecessor_count_, 0, entrypoint_);
  MemsetUint32(predecessor_count_ + entrypoint_, 1, array_length - entrypoint_);

  const int max_peelings = v8_flags.maglev_optimistic_peeled_loops ? 2 : 1;
  // We count jumps from peeled loops to outside of the loop twice.
  bool is_loop_peeling_iteration = false;
  std::optional<int> peeled_loop_end;
  interpreter::BytecodeArrayIterator iterator(bytecode().object());
  for (iterator.AdvanceTo(entrypoint_); !iterator.done(); iterator.Advance()) {
    interpreter::Bytecode bytecode = iterator.current_bytecode();
    if (allow_loop_peeling_ &&
        bytecode_analysis().IsLoopHeader(iterator.current_offset())) {
      const compiler::LoopInfo& loop_info =
          bytecode_analysis().GetLoopInfoFor(iterator.current_offset());
      // Generators use irreducible control flow, which makes loop peeling too
      // complicated.
      int size = loop_info.loop_end() - loop_info.loop_start();
      if (loop_info.innermost() && !loop_info.resumable() &&
          iterator.next_offset() < loop_info.loop_end() &&
          size < v8_flags.maglev_loop_peeling_max_size &&
          size + graph_->total_peeled_bytecode_size() <
              v8_flags.maglev_loop_peeling_max_size_cumulative) {
        DCHECK(!is_loop_peeling_iteration);
        graph_->add_peeled_bytecode_size(size);
        is_loop_peeling_iteration = true;
        loop_headers_to_peel_.Add(iterator.current_offset());
        peeled_loop_end = bytecode_analysis().GetLoopEndOffsetForInnermost(
            iterator.current_offset());
      }
    }
    if (interpreter::Bytecodes::IsJump(bytecode)) {
      if (is_loop_peeling_iteration &&
          bytecode == interpreter::Bytecode::kJumpLoop) {
        DCHECK_EQ(iterator.next_offset(), peeled_loop_end);
        is_loop_peeling_iteration = false;
        peeled_loop_end = {};
      }
      if (iterator.GetJumpTargetOffset() < entrypoint_) {
        static_assert(kLoopsMustBeEnteredThroughHeader);
        if (predecessor_count(iterator.GetJumpTargetOffset()) == 1) {
          // We encountered a JumpLoop whose loop header is not reachable
          // otherwise. This loop is either dead or the JumpLoop will bail
          // with DeoptimizeReason::kOSREarlyExit.
          InitializePredecessorCount(iterator.GetJumpTargetOffset(), 0);
        }
      } else {
        UpdatePredecessorCount(iterator.GetJumpTargetOffset(), 1);
      }
      if (is_loop_peeling_iteration &&
          iterator.GetJumpTargetOffset() >= *peeled_loop_end) {
        // Jumps from within the peeled loop to outside need to be counted
        // twice, once for the peeled and once for the regular loop body.
        UpdatePredecessorCount(iterator.GetJumpTargetOffset(), max_peelings);
      }
      if (!interpreter::Bytecodes::IsConditionalJump(bytecode)) {
        UpdatePredecessorCount(iterator.next_offset(), -1);
      }
    } else if (interpreter::Bytecodes::IsSwitch(bytecode)) {
      for (auto offset : iterator.GetJumpTableTargetOffsets()) {
        UpdatePredecessorCount(offset.target_offset, 1);
      }
    } else if (interpreter::Bytecodes::Returns(bytecode) ||
               interpreter::Bytecodes::UnconditionallyThrows(bytecode)) {
      UpdatePredecessorCount(iterator.next_offset(), -1);
      // Collect inline return jumps in the slot after the last bytecode.
      if (is_inline() && interpreter::Bytecodes::Returns(bytecode)) {
        UpdatePredecessorCount(array_length - 1, 1);
        if (is_loop_peeling_iteration) {
          UpdatePredecessorCount(array_length - 1, max_peelings);
        }
      }
    }
    // TODO(leszeks): Also consider handler entries (the bytecode analysis)
    // will do this automatically I guess if we merge this into that.
  }
  if (!is_inline()) {
    DCHECK_EQ(0, predecessor_count(bytecode().length()));
  }
}

bool MaglevGraphBuilder::IsInsideLoop() const {
  if (is_inline() && caller_details()->is_inside_loop) return true;
  int loop_header_offset =
      bytecode_analysis().GetLoopOffsetFor(iterator_.current_offset());
  if (loop_header_offset != -1) {
    const compiler::LoopInfo& loop_info =
        bytecode_analysis().GetLoopInfoFor(loop_header_offset);
    if (loop_info.parent_offset() == -1) {
      // This is the outmost loop, if we're actually inside the peel, we are
      // not really in a loop.
      return !in_peeled_iteration() || in_optimistic_peeling_iteration();
    }
    return true;
  }
  return false;
}

}  // namespace maglev
}  // namespace internal
}  // namespace v8

#endif  // V8_MAGLEV_MAGLEV_GRAPH_BUILDER_INL_H_
