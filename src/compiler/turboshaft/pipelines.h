// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_PIPELINES_H_
#define V8_COMPILER_TURBOSHAFT_PIPELINES_H_

#include "src/compiler/backend/register-allocator-verifier.h"
#include "src/compiler/turboshaft/instruction-selection-phase.h"
#include "src/compiler/turboshaft/maglev-graph-building-phase.h"
#include "src/compiler/turboshaft/phase.h"
#include "src/compiler/turboshaft/register-allocation-phase.h"
#include "src/compiler/turboshaft/build-graph-phase.h"
#include "src/compiler/turboshaft/simplified-lowering-phase.h"
#include "src/compiler/turboshaft/machine-lowering-phase.h"
#include "src/compiler/turboshaft/loop-peeling-phase.h"
#include "src/compiler/turboshaft/loop-unrolling-phase.h"
#include "src/compiler/turboshaft/store-store-elimination-phase.h"
#include "src/compiler/turboshaft/optimize-phase.h"
#include "src/compiler/turboshaft/typed-optimizations-phase.h"
#include "src/compiler/turboshaft/type-assertions-phase.h"
#include "src/compiler/turboshaft/debug-feature-lowering-phase.h"
#include "src/compiler/turboshaft/code-elimination-and-simplification-phase.h"
#include "src/compiler/turboshaft/decompression-optimization-phase.h"
#include "src/codegen/optimized-compilation-info.h"

namespace v8::internal::compiler::turboshaft {

class Pipeline final {
 public:
  explicit Pipeline(PipelineData* data) : data_(data) {}

  PipelineData* data() const { return data_; }

  template <CONCEPT(TurboshaftPhase) Phase, typename... Args>
  auto Run(Args&&... args) {
    // Setup run scope.
    PhaseScope phase_scope(data_->pipeline_statistics(), Phase::phase_name());
    ZoneWithName<"TempZone" /*FIXME: Phase::static_phase_name*/> temp_zone(
        data_->zone_stats(), "TempZone");  // Phase::phase_name());
    NodeOriginTable::PhaseScope origin_scope(data_->node_origins(),
                                             Phase::phase_name());
#ifdef V8_RUNTIME_CALL_STATS
    RuntimeCallTimerScope runtime_call_timer_scope(data_->runtime_call_stats(),
                                                   Phase::kRuntimeCallCounterId,
                                                   Phase::kCounterMode);
#endif

    Phase phase;
    using result_t =
        decltype(phase.Run(data_, temp_zone, std::forward<Args>(args)...));
    if constexpr (std::is_same_v<result_t, void>) {
      phase.Run(data_, temp_zone, std::forward<Args>(args)...);
      if constexpr (produces_printable_graph<Phase>::value) {
        PrintGraph(temp_zone, Phase::phase_name());
      }
      return;
    } else {
      auto result = phase.Run(data_, temp_zone, std::forward<Args>(args)...);
      if constexpr (produces_printable_graph<Phase>::value) {
        PrintGraph(temp_zone, Phase::phase_name());
      }
      return result;
    }
    UNREACHABLE();
  }

  void PrintGraph(Zone* zone, const char* phase_name) {
    CodeTracer* code_tracer = nullptr;
    USE(code_tracer);
    if (data_->info()->trace_turbo_graph()) {
      // NOTE: We must not call `GetCodeTracer` if tracing is not enabled,
      // because it may not yet be initialized then and doing so from the
      // background thread is not threadsafe.
      code_tracer = data_->GetCodeTracer();
      DCHECK_NOT_NULL(code_tracer);
    }
    PrintTurboshaftGraph(data_, zone, code_tracer, phase_name);
  }

  bool CreateGraphWithMaglev() {
    UnparkedScopeIfNeeded unparked_scope(data_->broker());

    // FIXME: data->BeginPhaseKind("V8.TFGraphCreation");

    // FIXME: turboshaft::Tracing::Scope tracing_scope(data->info());

    Run<turboshaft::MaglevGraphBuildingPhase>();

    // FIXME: data->EndPhaseKind();

    return true;
  }

  bool CreateGraphFromTurbofan(compiler::PipelineData* turbofan_data, Linkage* linkage) {
    CHECK_IMPLIES(!v8_flags.disable_optimizing_compilers, v8_flags.turboshaft);

    UnparkedScopeIfNeeded scope(turbofan_data->broker(),
                                v8_flags.turboshaft_trace_reduction ||
                                    v8_flags.turboshaft_trace_emitted);

    // FIXME: turboshaft::Tracing::Scope tracing_scope(data_->info());

    DCHECK(!v8_flags.turboshaft_from_maglev);
    if (base::Optional<BailoutReason> bailout =
            Run<turboshaft::BuildGraphPhase>(turbofan_data, linkage)) {
      info()->AbortOptimization(*bailout);
      // FIXME: data->EndPhaseKind();
      return false;
    }

    return true;
  }

  bool OptimizeTurboshaftGraph(Linkage* linkage) {
    if (v8_flags.turboshaft_frontend) {
      Run<turboshaft::SimplifiedLoweringPhase>();
    }

    Run<turboshaft::MachineLoweringPhase>();

    // TODO(dmercadier): find a way to merge LoopPeeling and LoopUnrolling. It's
    // not currently possible for 2 reasons. First, LoopPeeling reduces the
    // number of iteration of a loop, thus invalidating LoopUnrolling's
    // analysis. This could probably be worked around fairly easily though.
    // Second, LoopPeeling has to emit the non-peeled header of peeled loops, in
    // order to fix their loop phis (because their 1st input should be replace
    // by their 2nd input coming from the peeled iteration), but LoopUnrolling
    // has to be triggered before emitting the loop header. This could be fixed
    // by changing LoopUnrolling start unrolling after the 1st header has been
    // emitted, but this would also require updating CloneSubgraph.
    if (v8_flags.turboshaft_loop_peeling) {
      Run<turboshaft::LoopPeelingPhase>();
    }

    if (v8_flags.turboshaft_loop_unrolling) {
      Run<turboshaft::LoopUnrollingPhase>();
    }

    if (v8_flags.turbo_store_elimination) {
      Run<turboshaft::StoreStoreEliminationPhase>();
    }

    Run<turboshaft::OptimizePhase>();

    if (v8_flags.turboshaft_typed_optimizations) {
      Run<turboshaft::TypedOptimizationsPhase>();
    }

    if (v8_flags.turboshaft_assert_types) {
      Run<turboshaft::TypeAssertionsPhase>();
    }

    // Perform dead code elimination, reduce stack checks, simplify loads on
    // platforms where required, ...
    Run<turboshaft::CodeEliminationAndSimplificationPhase>();

#ifdef V8_ENABLE_DEBUG_CODE
    if (V8_UNLIKELY(v8_flags.turboshaft_enable_debug_features)) {
      // This phase has to run very late to allow all previous phases to use
      // debug features.
      Run<turboshaft::DebugFeatureLoweringPhase>();
    }
#endif  // V8_ENABLE_DEBUG_CODE

    Run<turboshaft::DecompressionOptimizationPhase>();

    return true;
  }

  bool SelectInstructionsTurboshaft(Linkage* linkage) {
    auto call_descriptor = linkage->GetIncomingDescriptor();

    // Depending on which code path led us to this function, the frame may or
    // may not have been initialized. If it hasn't yet, initialize it now.
    if (!data_->frame()) {
      data_->InitializeFrameData(call_descriptor);
    }

    // Select and schedule instructions covering the scheduled graph.
    CodeTracer* code_tracer = nullptr;
#if 0
    if (turbofan_data->info()->trace_turbo_graph()) {
      // NOTE: We must not call `GetCodeTracer` if tracing is not enabled,
      // because it may not yet be initialized then and doing so from the
      // background thread is not threadsafe.
      code_tracer = turbofan_data->GetCodeTracer();
    }
#endif
    if (base::Optional<BailoutReason> bailout = Run<InstructionSelectionPhase>(
            call_descriptor, linkage, code_tracer)) {
      data_->info()->AbortOptimization(*bailout);
      // FIXME: turbofan_data->EndPhaseKind();
      return false;
    }

    return true;

    // TODO(nicohartmann@): We might need to provide this.
    // if (info()->trace_turbo_json()) {
    //   UnparkedScopeIfNeeded scope(turbofan_data->broker());
    //   AllowHandleDereference allow_deref;
    //   TurboCfgFile tcf(isolate());
    //   tcf << AsC1V("CodeGen", turbofan_data->schedule(),
    //                turbofan_data->source_positions(),
    //                turbofan_data->sequence());

    //   std::ostringstream source_position_output;
    //   // Output source position information before the graph is deleted.
    //   if (data_->source_positions() != nullptr) {
    //     data_->source_positions()->PrintJson(source_position_output);
    //   } else {
    //     source_position_output << "{}";
    //   }
    //   source_position_output << ",\n\"nodeOrigins\" : ";
    //   data_->node_origins()->PrintJson(source_position_output);
    //   data_->set_source_position_output(source_position_output.str());
    // }
  }

  bool AllocateRegisters(CallDescriptor* call_descriptor) {
    // FIXME: data->BeginPhaseKind("V8.TFRegisterAllocation");

    // FIXME: bool run_verifier = v8_flags.turbo_verify_allocation;
    bool run_verifier = false;

    // Allocate registers.

    const RegisterConfiguration* config = RegisterConfiguration::Default();
    std::unique_ptr<const RegisterConfiguration> restricted_config;
    if (call_descriptor->HasRestrictedAllocatableRegisters()) {
      RegList registers = call_descriptor->AllocatableRegisters();
      DCHECK_LT(0, registers.Count());
      restricted_config.reset(
          RegisterConfiguration::RestrictGeneralRegisters(registers));
      config = restricted_config.get();
    }
    AllocateRegisters(config, call_descriptor, run_verifier);

    // Verify the instruction sequence has the same hash in two stages.
    // FIXME: VerifyGeneratedCodeIsIdempotent();

    Run<FrameElisionPhase>();

    // TODO(mtrofin): move this off to the register allocator.
    bool generate_frame_at_start =
        data_->sequence()->instruction_blocks().front()->must_construct_frame();
    // Optimimize jumps.
    if (v8_flags.turbo_jt) {
      Run<JumpThreadingPhase>(generate_frame_at_start);
    }

    // FIXME: data->EndPhaseKind();

    return true;
  }

  void AllocateRegisters(const RegisterConfiguration* config,
                         CallDescriptor* call_descriptor, bool run_verifier) {
    // Don't track usage for this zone in compiler stats.
    std::unique_ptr<Zone> verifier_zone;
    RegisterAllocatorVerifier* verifier = nullptr;
    if (run_verifier) {
      UNIMPLEMENTED();
      //      verifier_zone.reset(
      //          new Zone(data->allocator(),
      //          kRegisterAllocatorVerifierZoneName));
      //      verifier = verifier_zone->New<RegisterAllocatorVerifier>(
      //          verifier_zone.get(), config, data->sequence(), data->frame());
    }

#ifdef DEBUG
    // FIXME:
    // data_->sequence()->ValidateEdgeSplitForm();
    // data_->sequence()->ValidateDeferredBlockEntryPaths();
    // data_->sequence()->ValidateDeferredBlockExitPaths();
#endif

    data_->InitializeRegisterComponent(config, call_descriptor);
    // data->InitializeRegisterAllocationData(config, call_descriptor);

    Run<MeetRegisterConstraintsPhase>();
    Run<ResolvePhisPhase>();
    Run<BuildLiveRangesPhase>();
    Run<BuildLiveRangeBundlesPhase>();

    // FIXME: TraceSequence(info(), data, "before register allocation");
    if (verifier != nullptr) {
      UNIMPLEMENTED();
      //      CHECK(!data->register_allocation_data()->ExistsUseWithoutDefinition());
      //      CHECK(data->register_allocation_data()
      //                ->RangesDefinedInDeferredStayInDeferred());
    }

    if (data_->info()->trace_turbo_json()) {
      // FIXME: && !data->MayHaveUnverifiableGraph()) {
      UNIMPLEMENTED();
      //      TurboCfgFile tcf(isolate());
      //      tcf << AsC1VRegisterAllocationData("PreAllocation",
      //                                         data->register_allocation_data());
    }

    Run<AllocateGeneralRegistersPhase<LinearScanAllocator>>();

    if (data_->sequence()->HasFPVirtualRegisters()) {
      Run<AllocateFPRegistersPhase<LinearScanAllocator>>();
    }

    if (data_->sequence()->HasSimd128VirtualRegisters() &&
        (kFPAliasing == AliasingKind::kIndependent)) {
      Run<AllocateSimd128RegistersPhase<LinearScanAllocator>>();
    }

    Run<DecideSpillingModePhase>();
    Run<AssignSpillSlotsPhase>();
    Run<CommitAssignmentPhase>();

    // TODO(chromium:725559): remove this check once
    // we understand the cause of the bug. We keep just the
    // check at the end of the allocation.
    if (verifier != nullptr) {
      verifier->VerifyAssignment("Immediately after CommitAssignmentPhase.");
    }

    Run<ConnectRangesPhase>();

    Run<ResolveControlFlowPhase>();

    Run<PopulateReferenceMapsPhase>();

    if (v8_flags.turbo_move_optimization) {
      Run<OptimizeMovesPhase>();
    }

    // FIXME: TraceSequence(info(), data, "after register allocation");

    if (verifier != nullptr) {
      verifier->VerifyAssignment("End of regalloc pipeline.");
      verifier->VerifyGapMoves();
    }

    if (data_->info()->trace_turbo_json()) {
      // FIXME: && !data->MayHaveUnverifiableGraph()) {
      UNIMPLEMENTED();
      //      TurboCfgFile tcf(isolate());
      //      tcf << AsC1VRegisterAllocationData("CodeGen",
      //                                         data->register_allocation_data());
    }

    // FIXME: data->DeleteRegisterAllocationZone();
  }

  void AssembleCode(Linkage* linkage) {
    PipelineData* data = this->data_;
    // FIXME: data->BeginPhaseKind("V8.TFCodeGeneration");
    data->InitializeCodeGenerator(linkage);

    UnparkedScopeIfNeeded unparked_scope(data->broker());

    Run<AssembleCodePhase>();
    if (data->info()->trace_turbo_json()) {
      UNIMPLEMENTED();
      // TurboJsonFile json_of(data->info(), std::ios_base::app);
      // json_of << "{\"name\":\"code generation\""
      //         << ", \"type\":\"instructions\""
      //         <<
      //         InstructionStartsAsJSON{&data->code_generator()->instr_starts()}
      //         << TurbolizerCodeOffsetsInfoAsJSON{
      //                &data->code_generator()->offsets_info()};
      // json_of << "},\n";
    }

    // FIXME: data->DeleteInstructionZone();
    // FIXME: data->EndPhaseKind();
  }

  MaybeHandle<Code> GenerateCode(CallDescriptor* call_descriptor) {
    Linkage linkage(call_descriptor);
    SelectInstructionsTurboshaft(&linkage);
    AllocateRegisters(linkage.GetIncomingDescriptor());
    AssembleCode(&linkage);
    return FinalizeCode();
  }

  void RecreateTurbofanGraph(compiler::PipelineData* turbofan_data, Linkage* linkage);

  OptimizedCompilationInfo* info() { return data_->info(); }

  MaybeHandle<Code> FinalizeCode(bool retire_broker = true) {
    // FIXME: data->BeginPhaseKind("V8.TFFinalizeCode");
    if (data_->broker() && retire_broker) {
      data_->broker()->Retire();
    }
    Run<FinalizeCodePhase>();

    MaybeHandle<Code> maybe_code = data_->code();
    Handle<Code> code;
    if (!maybe_code.ToHandle(&code)) {
      return maybe_code;
    }

    data_->info()->SetCode(code);
    PrintCode(data_->isolate(), code, data_->info());

    // Functions with many inline candidates are sensitive to correct call
    // frequency feedback and should therefore not be tiered up early.
    if (v8_flags.profile_guided_optimization &&
        info()->could_not_inline_all_candidates()) {
      info()->shared_info()->set_cached_tiering_decision(
          CachedTieringDecision::kNormal);
    }

    if (info()->trace_turbo_json()) {
      UNIMPLEMENTED();
      //      TurboJsonFile json_of(info(), std::ios_base::app);

      //       json_of << "{\"name\":\"disassembly\",\"type\":\"disassembly\""
      //               <<
      //               BlockStartsAsJSON{&data->code_generator()->block_starts()}
      //               << "\"data\":\"";
      // #ifdef ENABLE_DISASSEMBLER
      //       std::stringstream disassembly_stream;
      //       code->Disassemble(nullptr, disassembly_stream, isolate());
      //       std::string disassembly_string(disassembly_stream.str());
      //       for (const auto& c : disassembly_string) {
      //         json_of << AsEscapedUC16ForJSON(c);
      //       }
      // #endif  // ENABLE_DISASSEMBLER
      //       json_of << "\"}\n],\n";
      //       json_of << "\"nodePositions\":";
      //       // TODO(nicohartmann@): We should try to always provide source
      //       positions. json_of << (data->source_position_output().empty()
      //                       ? "{}"
      //                       : data->source_position_output())
      //               << ",\n";
      //       JsonPrintAllSourceWithPositions(json_of, data->info(),
      //       isolate()); if (info()->has_bytecode_array()) {
      //         json_of << ",\n";
      //         JsonPrintAllBytecodeSources(json_of, info());
      //       }
      //       json_of << "\n}";
    }
    if (info()->trace_turbo_json() || info()->trace_turbo_graph()) {
      UNIMPLEMENTED();
      //      CodeTracer::StreamScope tracing_scope(data->GetCodeTracer());
      //      tracing_scope.stream()
      //          << "---------------------------------------------------\n"
      //          << "Finished compiling method " <<
      //          info()->GetDebugName().get()
      //          << " using TurboFan" << std::endl;
    }
    // FIXME: data->EndPhaseKind();
    return code;
  }

  bool CommitDependencies(Handle<Code> code) {
    UNIMPLEMENTED();
  }

 private:
  PipelineData* data_;
};

}  // namespace v8::internal::compiler::turboshaft

#if 0

#include "src/codegen/optimized-compilation-info.h"
#include "src/compiler/node-origin-table.h"
#include "src/compiler/pipeline-statistics.h"
#include "src/compiler/turboshaft/phase.h"
#include "src/compiler/turboshaft/zone-with-name.h"
#include "src/compiler/zone-stats.h"
#include "src/logging/runtime-call-stats.h"

namespace v8::internal::compiler::turboshaft {

class PipelineBase {
protected:
  explicit PipelineBase(PipelineDataEx* data)
      : data_(data) {}

public:
  // FIXME:
  // template <CONCEPT(TurboshaftPhase) Phase, typename... Args>
  template<typename Phase, typename... Args>
  auto Run(Args&&... args) {
    // Setup run scope.
    PhaseScope phase_scope(data_->pipeline_statistics(), Phase::phase_name());
    ZoneWithName<Phase::static_phase_name> temp_zone(data_->zone_stats(), Phase::phase_name());
    NodeOriginTable::PhaseScope origin_scope(data_->node_origins(), Phase::phase_name());
#ifdef V8_RUNTIME_CALL_STATS
    RuntimeCallTimerScope runtime_call_timer_scope(data_->runtime_call_stats(),
      Phase::kRuntimeCallCounterId, Phase::kCounterMode);
#endif

    Phase phase;
    using result_t = decltype(phase.Run(data_, temp_zone,
                                        std::forward<Args>(args)...));
    if constexpr (std::is_same_v<result_t, void>) {
      phase.Run(data_, temp_zone, std::forward<Args>(args)...);
      if constexpr (produces_printable_graph<Phase>::value) {
        PrintGraph(temp_zone, Phase::phase_name());
      }
      return;
    } else {
      auto result =
          phase.Run(data_, temp_zone, std::forward<Args>(args)...);
      if constexpr (produces_printable_graph<Phase>::value) {
        PrintGraph(temp_zone, Phase::phase_name());
      }
      return result;
    }
    UNREACHABLE();
  }

  void PrintGraph(Zone* zone, const char* phase_name) {
    CodeTracer* code_tracer = nullptr;
    USE(code_tracer);
    if (data_->info()->trace_turbo_graph()) {
      // NOTE: We must not call `GetCodeTracer` if tracing is not enabled,
      // because it may not yet be initialized then and doing so from the
      // background thread is not threadsafe.
      code_tracer = data_->GetCodeTracer();
      DCHECK_NOT_NULL(code_tracer);
    }
    PrintTurboshaftGraph(data_, zone, code_tracer, phase_name);
  }

  PipelineDataEx* data_;
};

class Pipeline final : public PipelineBase {
 public:
  explicit Pipeline(PipelineDataEx* data)
    : PipelineBase(data) {}

  bool RunInstructionSelection(Linkage* linkage);
  bool RunRegisterAllocation(CallDescriptor* call_descriptor);
  void RunCodeAssembling(Linkage* linkage);
  MaybeHandle<Code> FinalizeCode(bool retire_broker); 
  bool CommitDependencies(Handle<Code> code);

 private:
  void AllocateRegisters(const RegisterConfiguration* config,
                         CallDescriptor* call_descriptor,
                         bool run_verifier);
};

#if 0
class BuiltinPipeline : public PipelineBase {
 public:
  explicit BuiltinPipeline(DataComponentProvider* data_provider)
      : PipelineBase(data_provider) {}

  base::Optional<BailoutReason> RunGraphConstructonFromTurbofan(
      Schedule* schedule, SourcePositionTable* source_positions,
      NodeOriginTable* node_origins, Linkage* linkage);

  void RunOptimizations();
  bool RunInstructionSelection(Linkage* linkage,
                               const AssemblerOptions& assembler_options);
  bool RunRegisterAllocation(CallDescriptor* call_descriptor);
  void AssembleCode(Linkage* linkage);
  MaybeHandle<Code> FinalizeCode(bool retire_broker = true);

 private:
  void AllocateRegisters(const RegisterConfiguration* config,
                         CallDescriptor* call_descriptor, bool run_verifier);
};

class CodegenPipeline : public PipelineBase {
 public:
  explicit CodegenPipeline(DataComponentProvider* data_provider)
    : PipelineBase(data_provider) {}
}
#endif

}  // namespace v8::internal::compiler::turboshaft

#endif

#endif  // V8_COMPILER_TURBOSHAFT_PIPELINES_H_
