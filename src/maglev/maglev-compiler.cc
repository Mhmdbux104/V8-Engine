// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/maglev/maglev-compiler.h"

#include <algorithm>
#include <iomanip>
#include <ostream>
#include <type_traits>
#include <unordered_map>

#include "src/base/iterator.h"
#include "src/base/logging.h"
#include "src/base/threaded-list.h"
#include "src/codegen/interface-descriptors-inl.h"
#include "src/codegen/machine-type.h"
#include "src/codegen/register-configuration.h"
#include "src/codegen/register.h"
#include "src/codegen/reglist.h"
#include "src/common/globals.h"
#include "src/compiler/backend/instruction.h"
#include "src/compiler/bytecode-liveness-map.h"
#include "src/compiler/compilation-dependencies.h"
#include "src/compiler/heap-refs.h"
#include "src/compiler/js-heap-broker.h"
#include "src/deoptimizer/frame-translation-builder.h"
#include "src/execution/frames.h"
#include "src/flags/flags.h"
#include "src/ic/handler-configuration.h"
#include "src/maglev/maglev-basic-block.h"
#include "src/maglev/maglev-code-generator.h"
#include "src/maglev/maglev-compilation-info.h"
#include "src/maglev/maglev-compilation-unit.h"
#include "src/maglev/maglev-graph-builder.h"
#include "src/maglev/maglev-graph-labeller.h"
#include "src/maglev/maglev-graph-printer.h"
#include "src/maglev/maglev-graph-processor.h"
#include "src/maglev/maglev-graph-verifier.h"
#include "src/maglev/maglev-graph.h"
#include "src/maglev/maglev-interpreter-frame-state.h"
#include "src/maglev/maglev-ir-inl.h"
#include "src/maglev/maglev-ir.h"
#include "src/maglev/maglev-phi-representation-selector.h"
#include "src/maglev/maglev-post-hoc-optimizations-processors.h"
#include "src/maglev/maglev-pre-regalloc-codegen-processors.h"
#include "src/maglev/maglev-regalloc-data.h"
#include "src/maglev/maglev-regalloc.h"
#include "src/objects/code-inl.h"
#include "src/objects/js-function.h"
#include "src/utils/identity-map.h"
#include "src/zone/zone.h"

namespace v8 {
namespace internal {
namespace maglev {

namespace {

class SubstitueUseProcessor {
 public:
  explicit SubstitueUseProcessor(ValueNode* from, ValueNode* to)
      : from_(from), to_(to) {}

  void PreProcessGraph(Graph* graph) {}
  void PostProcessGraph(Graph* graph) {}
  BlockProcessResult PreProcessBasicBlock(BasicBlock* block) {
    return BlockProcessResult::kContinue;
  }
  void PostPhiProcessing() {}

  template <typename NodeT>
  ProcessResult Process(NodeT* node, const ProcessingState& state) {
    for (Input& input : *node) {
      if (input.node() == from_) {
        std::cout << "Substituting " << from_ << " with " << to_ << std::endl;
        input.set_node(to_);
        to_->add_use();
      }
    }
    if constexpr (NodeT::kProperties.can_eager_deopt()) {
      detail::DeepForEachInputForEager<detail::DeoptFrameVisitMode::kOther>(
          node->eager_deopt_info(),
          [&](ValueNode*& node, InputLocation* input) {
            if (node == from_) {
              std::cout << "Substituting (in eager deopt) " << from_ << " with "
                        << to_ << std::endl;
              node = to_;
              to_->add_use();
            }
          });
    }
    if constexpr (NodeT::kProperties.can_lazy_deopt()) {
      detail::DeepForEachInputForLazy<detail::DeoptFrameVisitMode::kOther>(
          node->lazy_deopt_info(), [&](ValueNode*& node, InputLocation* input) {
            if (node == from_) {
              std::cout << "Substituting (in lazy deopt) " << from_ << " with "
                        << to_ << std::endl;
              node = to_;
              to_->add_use();
            }
          });
    }
    return ProcessResult::kContinue;
  }

 private:
  ValueNode* from_;
  ValueNode* to_;
};

ValueNode* BuildInlineFunction(LocalIsolate* local_isolate, Graph* graph,
                               MaglevCallerDetails* details) {
  compiler::JSHeapBroker* broker = details->builder->broker();
  const compiler::SharedFunctionInfoRef shared =
      details->callee->shared_function_info();
  compiler::FeedbackVectorRef feedback_vector = details->callee->feedback();
  compiler::BytecodeArrayRef bytecode = shared.GetBytecodeArray(broker);

  if (v8_flags.maglev_print_inlined &&
      details->builder->TopLevelFunctionPassMaglevPrintFilter() &&
      (v8_flags.print_maglev_code || v8_flags.print_maglev_graph ||
       v8_flags.print_maglev_graphs ||
       v8_flags.trace_maglev_inlining_verbose)) {
    std::cout << "== Inlining " << Brief(*shared.object()) << std::endl;
    BytecodeArray::Disassemble(bytecode.object(), std::cout);
    if (v8_flags.maglev_print_feedback) {
      i::Print(*feedback_vector.object(), std::cout);
    }
  } else if (v8_flags.trace_maglev_graph_building) {
    std::cout << "== Inlining " << shared.object() << std::endl;
  }

  graph->add_inlined_bytecode_size(bytecode.length());
  // TODO(victorgomes): propagate source position correctly.
  graph->inlined_functions().push_back(
      OptimizedCompilationInfo::InlinedFunctionHolder(
          shared.object(), bytecode.object(), SourcePosition()));
  if (feedback_vector.object()->invocation_count_before_stable(kRelaxedLoad) >
      v8_flags.invocation_count_for_early_optimization) {
    details->builder->compilation_unit()
        ->info()
        ->set_could_not_inline_all_candidates();
  }
  int inlining_id = static_cast<int>(graph->inlined_functions().size() - 1);

  // Create a new graph builder for the inlined function.
  MaglevGraphBuilder inner_graph_builder(local_isolate, details->callee, graph,
                                         inlining_id, details);

  auto generic_node = details->generic_call_node;
  BasicBlock* current_block = generic_node->owner();

  auto it =
      std::find(graph->blocks().begin(), graph->blocks().end(), current_block);
  CHECK_NE(it, graph->blocks().end());
  size_t index = std::distance(graph->blocks().begin(), it);

  std::vector<BasicBlock*> saved_blocks(graph->blocks().begin() + index + 1,
                                        graph->blocks().end());
  graph->blocks().resize(index + 1);

  Node::List rem_nodes;
  ControlNode* control_node = current_block->SplitAt(generic_node, rem_nodes);
  DCHECK_EQ(*rem_nodes.begin(), generic_node);
  rem_nodes.DropHead();  // Drop generic node.

  //  split basic block at generic_node.
  // Set the inner graph builder to build in the current block.
  inner_graph_builder.set_current_block(current_block);

  ReduceResult result = inner_graph_builder.BuildInlineFunction(
      generic_node->context().node(), generic_node->closure().node(),
      generic_node->new_target().node(), details->arguments);

  if (result.IsDoneWithAbort()) {
    UNREACHABLE();
    // // DCHECK_NULL(inner_graph_builder.current_block_);
    // // current_block_ = nullptr;
    // if (v8_flags.trace_maglev_graph_building) {
    //   std::cout << "== Finished inlining (abort) " << shared.object()
    //             << std::endl;
    // }
    // // return ReduceResult::DoneWithAbort();
  }

  DCHECK(result.IsDoneWithValue());
  // Resume execution using the final block of the inner builder.

  BasicBlock* end_block = inner_graph_builder.current_block();

  // Modify owners in rem_nodes.
  for (Node* n : rem_nodes) {
    n->set_owner(end_block);
  }
  // Append to end_block.
  end_block->nodes().Append(std::move(rem_nodes));
  CHECK_NULL(end_block->control_node());
  control_node->set_owner(end_block);
  end_block->set_control_node(control_node);

  if (control_node->Is<JumpLoop>()) {
    // We need to update the predecessor of the LoopHeader.
    BasicBlock* loop_header = control_node->Cast<JumpLoop>()->target();
    CHECK(loop_header->is_loop());
    auto state = loop_header->state();
    CHECK_EQ(state->predecessor_count(), 2);
    state->set_predecessor_at(1, end_block);
  }

  graph->Add(end_block);
  if (details->callee->has_graph_labeller()) {
    // details->callee->graph_labeller()->RegisterNode(control_node,
    // compilation_unit_,
    //                                BytecodeOffset(iterator_.current_offset()),
    //                                current_source_position_);
    details->callee->graph_labeller()->RegisterBasicBlock(end_block);
    // if (v8_flags.trace_maglev_graph_building) {
    //   bool kSkipTargets = true;
    //   std::cout << "  " << control_node << "  "
    //             << PrintNodeLabel(graph_labeller(), control_node) << ": "
    //             << PrintNode(graph_labeller(), control_node, kSkipTargets)
    //             << std::endl;
    // }
  }

  for (auto bb : saved_blocks) {
    graph->Add(bb);
  }

  if (v8_flags.trace_maglev_graph_building) {
    std::cout << "== Finished inlining " << shared.object() << std::endl;
  }

  return inner_graph_builder.current_interpreter_frame_.accumulator();

  // Now substitute all uses of generic_node to result!!

  // return result;
}
}  // namespace

// static
bool MaglevCompiler::Compile(LocalIsolate* local_isolate,
                             MaglevCompilationInfo* compilation_info) {
  compiler::CurrentHeapBrokerScope current_broker(compilation_info->broker());
  Graph* graph =
      Graph::New(compilation_info->zone(),
                 compilation_info->toplevel_compilation_unit()->is_osr());

  bool is_tracing_enabled = false;
  {
    UnparkedScopeIfOnBackground unparked_scope(local_isolate->heap());

    // Build graph.
    if (v8_flags.print_maglev_code || v8_flags.code_comments ||
        v8_flags.print_maglev_graph || v8_flags.print_maglev_graphs ||
        v8_flags.trace_maglev_graph_building ||
        v8_flags.trace_maglev_escape_analysis ||
        v8_flags.trace_maglev_phi_untagging || v8_flags.trace_maglev_regalloc ||
        v8_flags.trace_maglev_object_tracking) {
      is_tracing_enabled = compilation_info->toplevel_compilation_unit()
                               ->shared_function_info()
                               .object()
                               ->PassesFilter(v8_flags.maglev_print_filter);
      compilation_info->set_graph_labeller(new MaglevGraphLabeller());
    }

    if (is_tracing_enabled &&
        (v8_flags.print_maglev_code || v8_flags.print_maglev_graph ||
         v8_flags.print_maglev_graphs || v8_flags.trace_maglev_graph_building ||
         v8_flags.trace_maglev_phi_untagging ||
         v8_flags.trace_maglev_regalloc)) {
      MaglevCompilationUnit* top_level_unit =
          compilation_info->toplevel_compilation_unit();
      std::cout << "Compiling " << Brief(*compilation_info->toplevel_function())
                << " with Maglev\n";
      BytecodeArray::Disassemble(top_level_unit->bytecode().object(),
                                 std::cout);
      if (v8_flags.maglev_print_feedback) {
        Print(*top_level_unit->feedback().object(), std::cout);
      }
    }

    MaglevGraphBuilder graph_builder(
        local_isolate, compilation_info->toplevel_compilation_unit(), graph);

    {
      TRACE_EVENT0(TRACE_DISABLED_BY_DEFAULT("v8.compile"),
                   "V8.Maglev.GraphBuilding");
      graph_builder.Build();

      if (is_tracing_enabled && v8_flags.print_maglev_graphs) {
        std::cout << "\nAfter graph building" << std::endl;
        PrintGraph(std::cout, compilation_info, graph);
      }
    }

    if (v8_flags.maglev_non_greedy_inlining) {
      // TODO(victorgomes): Add some logic to choose which function to inline.
      // TODO(victorgomes): Check maximum before inlining?
      while (!graph->inlineable_calls().empty()) {
        if (graph->total_inlined_bytecode_size() >
            v8_flags.max_maglev_inlined_bytecode_size_cumulative) {
          // No more inlining.
          break;
        }
        MaglevCallerDetails* details = graph->inlineable_calls().back();
        graph->inlineable_calls().pop_back();
        ValueNode* result = BuildInlineFunction(local_isolate, graph, details);
        GraphProcessor<SubstitueUseProcessor> substitute_use(
            details->generic_call_node, result);
        substitute_use.ProcessGraph(graph);
      }

      if (is_tracing_enabled && v8_flags.print_maglev_graphs) {
        std::cout << "\nAfter inlining" << std::endl;
        PrintGraph(std::cout, compilation_info, graph);
      }
    }

    if (v8_flags.maglev_licm) {
      TRACE_EVENT0(TRACE_DISABLED_BY_DEFAULT("v8.compile"),
                   "V8.Maglev.LoopOptimizations");

      GraphProcessor<LoopOptimizationProcessor> loop_optimizations(
          &graph_builder);
      loop_optimizations.ProcessGraph(graph);

      if (is_tracing_enabled && v8_flags.print_maglev_graphs) {
        std::cout << "\nAfter loop optimizations" << std::endl;
        PrintGraph(std::cout, compilation_info, graph);
      }
    }

    if (v8_flags.maglev_untagged_phis) {
      TRACE_EVENT0(TRACE_DISABLED_BY_DEFAULT("v8.compile"),
                   "V8.Maglev.PhiUntagging");

      GraphProcessor<MaglevPhiRepresentationSelector> representation_selector(
          &graph_builder);
      representation_selector.ProcessGraph(graph);

      if (is_tracing_enabled && v8_flags.print_maglev_graphs) {
        std::cout << "\nAfter Phi untagging" << std::endl;
        PrintGraph(std::cout, compilation_info, graph);
      }
    }
  }

#ifdef DEBUG
  {
    GraphProcessor<MaglevGraphVerifier> verifier(compilation_info);
    verifier.ProcessGraph(graph);
  }
#endif

  {
    // Post-hoc optimisation:
    //   - Dead node marking
    //   - Cleaning up identity nodes
    TRACE_EVENT0(TRACE_DISABLED_BY_DEFAULT("v8.compile"),
                 "V8.Maglev.DeadCodeMarking");
    GraphMultiProcessor<AnyUseMarkingProcessor> processor;
    processor.ProcessGraph(graph);
  }

  if (is_tracing_enabled && v8_flags.print_maglev_graphs) {
    UnparkedScopeIfOnBackground unparked_scope(local_isolate->heap());
    std::cout << "After use marking" << std::endl;
    PrintGraph(std::cout, compilation_info, graph);
  }

#ifdef DEBUG
  {
    GraphProcessor<MaglevGraphVerifier> verifier(compilation_info);
    verifier.ProcessGraph(graph);
  }
#endif

  {
    // Preprocessing for register allocation and code gen:
    //   - Remove dead nodes
    //   - Collect input/output location constraints
    //   - Find the maximum number of stack arguments passed to calls
    //   - Collect use information, for SSA liveness and next-use distance.
    //   - Mark
    TRACE_EVENT0(TRACE_DISABLED_BY_DEFAULT("v8.compile"),
                 "V8.Maglev.NodeProcessing");
    GraphMultiProcessor<DeadNodeSweepingProcessor,
                        ValueLocationConstraintProcessor, MaxCallDepthProcessor,
                        LiveRangeAndNextUseProcessor,
                        DecompressedUseMarkingProcessor>
        processor(DeadNodeSweepingProcessor{compilation_info},
                  LiveRangeAndNextUseProcessor{compilation_info});
    processor.ProcessGraph(graph);
  }

  if (is_tracing_enabled && v8_flags.print_maglev_graphs) {
    UnparkedScopeIfOnBackground unparked_scope(local_isolate->heap());
    std::cout << "After register allocation pre-processing" << std::endl;
    PrintGraph(std::cout, compilation_info, graph);
  }

  {
    TRACE_EVENT0(TRACE_DISABLED_BY_DEFAULT("v8.compile"),
                 "V8.Maglev.RegisterAllocation");
    StraightForwardRegisterAllocator allocator(compilation_info, graph);

    if (is_tracing_enabled &&
        (v8_flags.print_maglev_graph || v8_flags.print_maglev_graphs)) {
      UnparkedScopeIfOnBackground unparked_scope(local_isolate->heap());
      std::cout << "After register allocation" << std::endl;
      PrintGraph(std::cout, compilation_info, graph);
    }
  }

  {
    TRACE_EVENT0(TRACE_DISABLED_BY_DEFAULT("v8.compile"),
                 "V8.Maglev.CodeAssembly");
    UnparkedScopeIfOnBackground unparked_scope(local_isolate->heap());
    std::unique_ptr<MaglevCodeGenerator> code_generator =
        std::make_unique<MaglevCodeGenerator>(local_isolate, compilation_info,
                                              graph);
    bool success = code_generator->Assemble();
    if (!success) {
      return false;
    }

    // Stash the compiled code_generator on the compilation info.
    compilation_info->set_code_generator(std::move(code_generator));
  }

  return true;
}

// static
MaybeHandle<Code> MaglevCompiler::GenerateCode(
    Isolate* isolate, MaglevCompilationInfo* compilation_info) {
  compiler::CurrentHeapBrokerScope current_broker(compilation_info->broker());
  MaglevCodeGenerator* const code_generator =
      compilation_info->code_generator();
  DCHECK_NOT_NULL(code_generator);

  Handle<Code> code;
  {
    TRACE_EVENT0(TRACE_DISABLED_BY_DEFAULT("v8.compile"),
                 "V8.Maglev.CodeGeneration");
    if (compilation_info->is_detached() ||
        !code_generator->Generate(isolate).ToHandle(&code)) {
      compilation_info->toplevel_compilation_unit()
          ->shared_function_info()
          .object()
          ->set_maglev_compilation_failed(true);
      return {};
    }
  }

  {
    TRACE_EVENT0(TRACE_DISABLED_BY_DEFAULT("v8.compile"),
                 "V8.Maglev.CommittingDependencies");
    if (!compilation_info->broker()->dependencies()->Commit(code)) {
      // Don't `set_maglev_compilation_failed` s.t. we may reattempt
      // compilation.
      // TODO(v8:7700): Make this more robust, i.e.: don't recompile endlessly.
      compilation_info->toplevel_function()->SetInterruptBudget(
          isolate, BudgetModification::kReduce);
      return {};
    }
  }

  if (v8_flags.print_maglev_code) {
#ifdef OBJECT_PRINT
    std::unique_ptr<char[]> debug_name =
        compilation_info->toplevel_function()->shared()->DebugNameCStr();
    CodeTracer::StreamScope tracing_scope(isolate->GetCodeTracer());
    auto& os = tracing_scope.stream();
    code->CodePrint(os, debug_name.get());
#else
    Print(*code);
#endif
  }

  return code;
}

}  // namespace maglev
}  // namespace internal
}  // namespace v8
