// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_PHASE_H_
#define V8_COMPILER_TURBOSHAFT_PHASE_H_

#include <type_traits>

#include "src/base/contextual.h"
#include "src/base/template-meta-programming/functional.h"
#include "src/codegen/assembler.h"
#include "src/codegen/optimized-compilation-info.h"
#include "src/common/globals.h"
#include "src/compiler/access-info.h"
#include "src/compiler/backend/code-generator.h"
#include "src/compiler/backend/instruction.h"
#include "src/compiler/backend/register-allocator.h"
#include "src/compiler/compilation-dependencies.h"
#include "src/compiler/compiler-source-position-table.h"
#include "src/compiler/node-origin-table.h"
#include "src/compiler/osr.h"
#include "src/compiler/phase.h"
#include "src/compiler/turboshaft/graph.h"
#include "src/compiler/turboshaft/sidetable.h"
#include "src/compiler/turboshaft/zone-with-name.h"
#include "src/zone/zone.h"

#ifdef __cpp_concepts
#define STATIC_ASSERT_IF_CONCEPTS(cond) static_assert(cond)
#else
#define STATIC_ASSERT_IF_CONCEPTS(cond)
#endif  // __cpp_concepts

#define DECL_TURBOSHAFT_PHASE_CONSTANTS_IMPL(Name, CallStatsName)             \
  DECL_PIPELINE_PHASE_CONSTANTS_HELPER(CallStatsName, PhaseKind::kTurboshaft, \
                                       RuntimeCallStats::kThreadSpecific)     \
  static constexpr char static_phase_name[] = "V8.TF" #CallStatsName;         \
  static void AssertTurboshaftPhase() {                                       \
    STATIC_ASSERT_IF_CONCEPTS(TurboshaftPhase<Name##Phase>);                  \
  }

#define DECL_TURBOSHAFT_PHASE_CONSTANTS(Name) \
  DECL_TURBOSHAFT_PHASE_CONSTANTS_IMPL(Name, Turboshaft##Name)
#define DECL_TURBOSHAFT_PHASE_CONSTANTS_WITH_LEGACY_NAME(Name) \
  DECL_TURBOSHAFT_PHASE_CONSTANTS_IMPL(Name, Name)

#define DECL_TURBOSHAFT_MAIN_THREAD_PIPELINE_PHASE_CONSTANTS_WITH_LEGACY_NAME( \
    Name)                                                                      \
  DECL_PIPELINE_PHASE_CONSTANTS_HELPER(Name, PhaseKind::kTurboshaft,           \
                                       RuntimeCallStats::kExact)               \
  static constexpr char static_phase_name[] = "V8.TF" #Name;                   \
  static void AssertTurboshaftPhase() {                                        \
    STATIC_ASSERT_IF_CONCEPTS(TurboshaftPhase<Name##Phase>);                   \
  }

namespace v8::internal::compiler {
class Schedule;
class TurbofanPipelineStatistics;
}  // namespace v8::internal::compiler

namespace v8::internal::compiler::turboshaft {

class PipelineData;

#ifdef __cpp_concepts
template <typename Phase>
struct HasProperRunMethod {
  using parameters = base::tmp::call_parameters_t<decltype(&Phase::Run)>;
  static_assert(
      base::tmp::length_v<parameters> >= 2,
      "Phase::Run needs at least two parameters (PipelineData* and Zone*)");
  using parameter0 = base::tmp::element_t<parameters, 0>;
  using parameter1 = base::tmp::element_t<parameters, 1>;
  static constexpr bool value = std::is_same_v<parameter0, PipelineData*> &&
                                std::is_same_v<parameter1, Zone*>;
};

template <typename Phase, typename... Args>
concept TurboshaftPhase =
    HasProperRunMethod<Phase>::value &&
    requires(Phase p) { p.kKind == PhaseKind::kTurboshaft; };

template <typename Phase>
concept TurbofanPhase = requires(Phase p) { p.kKind == PhaseKind::kTurbofan; };

template <typename Phase>
concept CompilerPhase = TurboshaftPhase<Phase> || TurbofanPhase<Phase>;

#define CONCEPT(name) name
#else  // __cpp_concepts
#define CONCEPT(name) typename
#endif  // __cpp_concepts

template <typename P>
struct produces_printable_graph : public std::true_type {};

enum class TurboshaftPipelineKind { kJS, kWasm, kCSA, kJSToWasm };

class LoopUnrollingAnalyzer;
class WasmRevecAnalyzer;

class V8_EXPORT_PRIVATE PipelineData {
 public:
  explicit PipelineData(
      ZoneStats* zone_stats, TurboshaftPipelineKind pipeline_kind,
      Isolate* isolate, OptimizedCompilationInfo* info,
      int start_source_position = kNoSourcePosition,
      const AssemblerOptions& assembler_options = AssemblerOptions{})
      : zone_stats_(zone_stats),
        pipeline_kind_(pipeline_kind),
        isolate_(isolate),
        info_(info),
        debug_name_(info_ ? info_->GetDebugName() : std::unique_ptr<char[]>{}),
        start_source_position_(start_source_position),
        assembler_options_(assembler_options) {
#if V8_ENABLE_WEBASSEMBLY
    if (info != nullptr) {
      DCHECK_EQ(assembler_options_.is_wasm,
                info->IsWasm() || info->IsWasmBuiltin());
    }
#endif
  }

  void InitializeBrokerAndDependencies(std::shared_ptr<JSHeapBroker> broker,
                                       CompilationDependencies* dependencies) {
    DCHECK_NULL(broker_.get());
    DCHECK_NULL(dependencies_);
    DCHECK_NOT_NULL(broker);
    DCHECK_NOT_NULL(dependencies);
    broker_ = std::move(broker);
    dependencies_ = dependencies;
  }

  void InitializeGraphComponent(SourcePositionTable* source_positions) {
    DCHECK(!graph_component_.has_value());
    graph_component_.emplace(zone_stats_);
    auto& zone = graph_component_->zone;
    graph_component_->graph = zone.New<Graph>(zone);
    graph_component_->source_positions =
        static_cast<GraphComponent::Pointer<SourcePositionTable>>(
            source_positions);
    if (info_ && info_->trace_turbo_json()) {
      graph_component_->node_origins = zone.New<NodeOriginTable>(zone);
    }
  }

  void InitializeGraphComponent(Zone* existing_zone, Graph* existing_graph,
                                SourcePositionTable* source_positions,
                                NodeOriginTable* node_origins) {
    DCHECK(!graph_component_.has_value());
    graph_component_.emplace(existing_zone);
    graph_component_->graph =
        static_cast<GraphComponent::Pointer<Graph>>(existing_graph);
    graph_component_->source_positions =
        static_cast<GraphComponent::Pointer<SourcePositionTable>>(
            source_positions);
    graph_component_->node_origins =
        static_cast<GraphComponent::Pointer<NodeOriginTable>>(node_origins);
  }

  void InitializeCodegenComponent(
      std::shared_ptr<OsrHelper> osr_helper,
      JumpOptimizationInfo* jump_optimization_info = nullptr) {
    DCHECK(!codegen_component_.has_value());
    codegen_component_.emplace(zone_stats_);
    codegen_component_->osr_helper = std::move(osr_helper);
    codegen_component_->jump_optimization_info = jump_optimization_info;
  }

  void ClearCodegenComponent() {
    DCHECK(codegen_component_.has_value());
    codegen_component_.reset();
  }

  void InitializeCodeGenerator(Linkage* linkage) {
    DCHECK(codegen_component_.has_value());
    CodegenComponent& cg = *codegen_component_;
    DCHECK_NULL(codegen_component_->code_generator);
#if V8_ENABLE_WEBASSEMBLY
    DCHECK_EQ(assembler_options_.is_wasm,
              info()->IsWasm() || info()->IsWasmBuiltin());
#endif
    base::Optional<OsrHelper> osr_helper;
    if (cg.osr_helper) osr_helper = *cg.osr_helper;
    CodeGenerator* generator = new CodeGenerator(
        cg.zone, cg.frame, linkage, sequence(), info_, isolate_,
        std::move(osr_helper), start_source_position_,
        cg.jump_optimization_info, assembler_options_, info_->builtin(),
        cg.max_unoptimized_frame_height, cg.max_pushed_argument_count,
        v8_flags.trace_turbo_stack_accesses ? debug_name_.get() : nullptr);
    cg.code_generator =
        static_cast<CodegenComponent::Pointer<CodeGenerator>>(generator);
  }

  void InitializeInstructionComponent(const CallDescriptor* call_descriptor) {
    DCHECK(!instruction_component_.has_value());
    instruction_component_.emplace(zone_stats());
    auto& zone = instruction_component_->zone;
    InstructionBlocks* instruction_blocks =
        InstructionSequence::InstructionBlocksFor(zone, graph());
    instruction_component_->sequence =
        zone.New<InstructionSequence>(isolate(), zone, instruction_blocks);
    if (call_descriptor && call_descriptor->RequiresFrameAsIncoming()) {
      instruction_component_->sequence->instruction_blocks()[0]
          ->mark_needs_frame();
    } else {
      DCHECK(call_descriptor->CalleeSavedFPRegisters().is_empty());
    }
  }

  void ClearInstructionComponent() {
    DCHECK(instruction_component_.has_value());
    instruction_component_.reset();
  }

  void InitializeRegisterComponent(const RegisterConfiguration* config,
                                   CallDescriptor* call_descriptor) {
    DCHECK(!register_component_.has_value());
    register_component_.emplace(zone_stats());
    auto& zone = register_component_->zone;
    register_component_->allocation_data = zone.New<RegisterAllocationData>(
        config, zone, frame(), sequence(), &info()->tick_counter(),
        debug_name_.get());
  }

  void ClearRegisterComponent() {
    DCHECK(register_component_.has_value());
    register_component_.reset();
  }

#if 0
  explicit PipelineData(TurboshaftPipelineKind pipeline_kind,
                        OptimizedCompilationInfo* info,
                        Schedule*& schedule, Zone*& graph_zone,
                        Zone* shared_zone, JSHeapBroker*& broker,
                        Isolate* const& isolate,
                        SourcePositionTable*& source_positions,
                        NodeOriginTable*& node_origins,
                        InstructionSequence*& sequence, Frame*& frame,
                        AssemblerOptions& assembler_options,
                        size_t* address_of_max_unoptimized_frame_height,
                        size_t* address_of_max_pushed_argument_count,
                        Zone*& instruction_zone, Graph* graph = nullptr)
      : pipeline_kind_(pipeline_kind),
        isolate_(isolate),
        info_(info),
        assembler_options_(assembler_options),
        shared_zone_(shared_zone),
        schedule_(schedule),
        // graph_zone_(graph_zone),
        broker_(broker),
        // source_positions_(source_positions),
        node_origins_(node_origins),
        sequence_(sequence),
        frame_(frame),
        address_of_max_unoptimized_frame_height_(
            address_of_max_unoptimized_frame_height),
        address_of_max_pushed_argument_count_(
            address_of_max_pushed_argument_count),
        instruction_zone_(instruction_zone) {
    DCHECK_NOT_NULL(graph_zone);
    if(graph == nullptr) {
      graph = graph_zone->New<Graph>(graph_zone);
    }
    InitializeGraphComponent(graph_zone, graph, source_positions);
  }
#endif

  ZoneStats* zone_stats() const { return zone_stats_; }
  TurboshaftPipelineKind pipeline_kind() const { return pipeline_kind_; }
  Isolate* isolate() const { return isolate_; }
  OptimizedCompilationInfo* info() const { return info_; }
  const char* debug_name() const { return debug_name_.get(); }
  JSHeapBroker* broker() const { return broker_.get(); }
  CompilationDependencies* depedencies() const { return dependencies_; }
  const AssemblerOptions& assembler_options() const {
    return assembler_options_;
  }

  bool has_graph() const {
    DCHECK_IMPLIES(graph_component_.has_value(),
                   graph_component_->graph != nullptr);
    return graph_component_.has_value();
  }
  Zone* graph_zone() { return graph_component().zone; }
  turboshaft::Graph& graph() const { return *graph_component().graph; }
  SourcePositionTable* source_positions() const {
    return graph_component().source_positions;
  }
  NodeOriginTable* node_origins() const {
    if (!graph_component_.has_value()) return nullptr;
    return graph_component().node_origins;
  }
  RegisterAllocationData* register_allocation_data() const {
    return register_component().allocation_data;
  }
  CodeGenerator* code_generator() const {
    return codegen_component().code_generator;
  }
  void set_code(MaybeHandle<Code> code) {
    DCHECK(code_.is_null());
    code_ = code;
  }
  MaybeHandle<Code> code() const { return code_; }
  InstructionSequence* sequence() const {
    return instruction_component().sequence;
  }
  Frame* frame() const { return codegen_component().frame; }
  CodeTracer* GetCodeTracer() const {
    DCHECK_NOT_NULL(isolate_);
    return isolate_->GetCodeTracer();
  }
  size_t& max_unoptimized_frame_height() {
    return codegen_component().max_unoptimized_frame_height;
  }
  size_t& max_pushed_argument_count() {
    return codegen_component().max_pushed_argument_count;
  }
  // The {shared_zone_} outlives the entire compilation pipeline. It is shared
  // between all phases (including code gen where the graph zone is gone
  // already).
  Zone* shared_zone() const { return info_->zone(); }

#if 0
 Zone* instruction_zone() const { return instruction_zone_; }
#endif

  // TODO: Properly do those.
  TurbofanPipelineStatistics* pipeline_statistics() const { return nullptr; }
  RuntimeCallStats* runtime_call_stats() const { return nullptr; }

#if V8_ENABLE_WEBASSEMBLY
  const wasm::FunctionSig* wasm_sig() const {
    DCHECK(wasm_sig_ != nullptr);
    return wasm_sig_;
  }

  const wasm::WasmModule* wasm_module() const { return wasm_module_; }

  bool wasm_shared() const { return wasm_shared_; }

  void SetIsWasm(const wasm::WasmModule* module, const wasm::FunctionSig* sig,
                 bool shared) {
    wasm_module_ = module;
    wasm_sig_ = sig;
    wasm_shared_ = shared;
    DCHECK(pipeline_kind() == TurboshaftPipelineKind::kWasm ||
           pipeline_kind() == TurboshaftPipelineKind::kJSToWasm);
  }
#ifdef V8_ENABLE_WASM_SIMD256_REVEC
  WasmRevecAnalyzer* wasm_revec_analyzer() const {
    DCHECK_NOT_NULL(wasm_revec_analyzer_);
    return wasm_revec_analyzer_;
  }

  void set_wasm_revec_analyzer(WasmRevecAnalyzer* wasm_revec_analyzer) {
    DCHECK_NULL(wasm_revec_analyzer_);
    wasm_revec_analyzer_ = wasm_revec_analyzer;
  }

  void clear_wasm_revec_analyzer() { wasm_revec_analyzer_ = nullptr; }
#endif  // V8_ENABLE_WASM_SIMD256_REVEC
#endif  // V8_ENABLE_WEBASSEMBLY

  bool is_wasm() const {
    return pipeline_kind() == TurboshaftPipelineKind::kWasm ||
           pipeline_kind() == TurboshaftPipelineKind::kJSToWasm;
  }
  bool is_js_to_wasm() const {
    return pipeline_kind() == TurboshaftPipelineKind::kJSToWasm;
  }

#if 0
  void reset_schedule() { schedule_ = nullptr; }
#endif

  void InitializeFrameData(CallDescriptor* call_descriptor) {
    DCHECK(codegen_component_.has_value());
    auto& frame = codegen_component_->frame;
    DCHECK_NULL(frame);
    int fixed_frame_size = 0;
    if (call_descriptor != nullptr) {
      fixed_frame_size =
          call_descriptor->CalculateFixedFrameSize(info()->code_kind());
    }
    frame = codegen_component_->zone.New<Frame>(fixed_frame_size,
                                                codegen_component_->zone);
    if (codegen_component_->osr_helper) {
      codegen_component_->osr_helper->SetupFrame(frame);
    }
  }

#if 0
  void InitializeInstructionSequence(const CallDescriptor* call_descriptor) {
    DCHECK(!owned_.has_value());
    DCHECK_NULL(sequence_);
    InstructionBlocks* instruction_blocks =
        InstructionSequence::InstructionBlocksFor(instruction_zone(), graph());
    sequence_ = instruction_zone()->New<InstructionSequence>(
        isolate(), instruction_zone(), instruction_blocks);
    if (call_descriptor && call_descriptor->RequiresFrameAsIncoming()) {
      sequence_->instruction_blocks()[0]->mark_needs_frame();
    } else {
      DCHECK(call_descriptor->CalleeSavedFPRegisters().is_empty());
    }
  }
#endif

  void set_source_position_output(std::string source_position_output) {
    source_position_output_ = std::move(source_position_output);
  }
  std::string source_position_output() const { return source_position_output_; }

  bool graph_has_special_rpo() const {
    return graph_component().graph_has_special_rpo;
  }
  void set_graph_has_special_rpo() {
    graph_component().graph_has_special_rpo = true;
  }

 private:
  ZoneStats* zone_stats_;
  TurboshaftPipelineKind pipeline_kind_;
  Isolate* const isolate_;
  OptimizedCompilationInfo* info_ = nullptr;
  std::unique_ptr<char[]> debug_name_;
  // TODO(nicohartmann): Use unique_ptr once TurboFan's pipeline data is gone.
  std::shared_ptr<JSHeapBroker> broker_;
  CompilationDependencies* dependencies_ = nullptr;
  int start_source_position_ = kNoSourcePosition;
  const AssemblerOptions assembler_options_;
  MaybeHandle<Code> code_;
  std::string source_position_output_;

#if 0
  // This is used for instances of the PipelineData that own the actual data
  // instead of being an adapter ontop of TurboFan's data. This is a temporary
  // solution and will become the default once everything has been migrated.
  struct OwnedData {
    Schedule* schedule = nullptr;
    // Zone* graph_zone = nullptr;
    JSHeapBroker* broker = nullptr;
    Isolate* const isolate = nullptr;
    // SourcePositionTable* source_positions = nullptr;
    NodeOriginTable* node_origins = nullptr;
    InstructionSequence* sequence = nullptr;
    Frame* frame = nullptr;
    size_t max_unoptimized_frame_height = 0;
    size_t max_pushed_argument_count = 0;
    Zone* instruction_zone = nullptr;

    OwnedData() = default;
  };
  base::Optional<OwnedData> owned_;
#endif

#ifdef HAS_CPP_CONCEPTS
  template <base::tmp::StringLiteral ZoneName>
#else
  template <auto ZoneName>
#endif
  struct ComponentWithZone {
    template <typename T>
    using Pointer = ZoneWithNamePointer<T, ZoneName>;

    explicit ComponentWithZone(ZoneStats* zone_stats)
        : zone(zone_stats,
#ifdef HAS_CPP_CONCEPTS
               ZoneName.c_str()
#else
               ZONE_NAME
#endif
          ) {
    }
    explicit ComponentWithZone(Zone* existing_zone) : zone(existing_zone) {}

    ZoneWithName<ZoneName> zone;
  };

  struct GraphComponent : public ComponentWithZone<kGraphZoneName> {
    using ComponentWithZone::ComponentWithZone;

    Pointer<Graph> graph = nullptr;
    Pointer<SourcePositionTable> source_positions = nullptr;
    Pointer<NodeOriginTable> node_origins = nullptr;
    bool graph_has_special_rpo = false;
  };
  base::Optional<GraphComponent> graph_component_;
  GraphComponent& graph_component() {
    DCHECK(graph_component_.has_value());
    return *graph_component_;
  }
  const GraphComponent& graph_component() const {
    DCHECK(graph_component_.has_value());
    return *graph_component_;
  }

  struct CodegenComponent : public ComponentWithZone<kCodegenZoneName> {
    using ComponentWithZone::ComponentWithZone;

    Pointer<Frame> frame = nullptr;
    Pointer<CodeGenerator> code_generator = nullptr;
    Pointer<CompilationDependency> dependencies = nullptr;
    // TODO(nicohartmann): Make {osr_helper} an optional once TurboFan's
    // PipelineData is gone.
    std::shared_ptr<OsrHelper> osr_helper;
    JumpOptimizationInfo* jump_optimization_info = nullptr;
    size_t max_unoptimized_frame_height = 0;
    size_t max_pushed_argument_count = 0;
  };
  base::Optional<CodegenComponent> codegen_component_;
  CodegenComponent& codegen_component() {
    DCHECK(codegen_component_.has_value());
    return *codegen_component_;
  }
  const CodegenComponent& codegen_component() const {
    DCHECK(codegen_component_.has_value());
    return *codegen_component_;
  }

  struct InstructionComponent : public ComponentWithZone<kInstructionZoneName> {
    using ComponentWithZone::ComponentWithZone;

    Pointer<InstructionSequence> sequence = nullptr;
  };
  base::Optional<InstructionComponent> instruction_component_;
  InstructionComponent& instruction_component() {
    DCHECK(instruction_component_.has_value());
    return *instruction_component_;
  }
  const InstructionComponent& instruction_component() const {
    DCHECK(instruction_component_.has_value());
    return *instruction_component_;
  }

  struct RegisterComponent
      : public ComponentWithZone<kRegisterAllocationZoneName> {
    using ComponentWithZone::ComponentWithZone;

    Pointer<RegisterAllocationData> allocation_data = nullptr;
  };
  RegisterComponent& register_component() {
    DCHECK(register_component_.has_value());
    return *register_component_;
  }
  const RegisterComponent& register_component() const {
    DCHECK(register_component_.has_value());
    return *register_component_;
  }
  base::Optional<RegisterComponent> register_component_;

#if 0
  // Turbofan's PipelineData owns most of these objects. We only hold references
  // to them.
  // TODO(v8:12783, nicohartmann@): Change this once Turbofan pipeline is fully
  // replaced.
  Zone* shared_zone_;
  Schedule*& schedule_;
  // Zone*& graph_zone_;
  JSHeapBroker*& broker_;
  // SourcePositionTable*& source_positions_;
  NodeOriginTable*& node_origins_;
  InstructionSequence*& sequence_;
  Frame*& frame_;
  size_t* address_of_max_unoptimized_frame_height_;
  size_t* address_of_max_pushed_argument_count_;
  Zone*& instruction_zone_;
#endif

#if V8_ENABLE_WEBASSEMBLY
  // TODO(14108): Consider splitting wasm members into its own WasmPipelineData
  // if we need many of them.
  const wasm::FunctionSig* wasm_sig_ = nullptr;
  const wasm::WasmModule* wasm_module_ = nullptr;
  bool wasm_shared_ = false;
#ifdef V8_ENABLE_WASM_SIMD256_REVEC

  WasmRevecAnalyzer* wasm_revec_analyzer_ = nullptr;
#endif  // V8_ENABLE_WASM_SIMD256_REVEC
#endif  // V8_ENABLE_WEBASSEMBLY
};

void PrintTurboshaftGraph(PipelineData* data, Zone* temp_zone,
                          CodeTracer* code_tracer, const char* phase_name);
void PrintTurboshaftGraphForTurbolizer(std::ofstream& stream,
                                       const Graph& graph,
                                       const char* phase_name,
                                       NodeOriginTable* node_origins,
                                       Zone* temp_zone);

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_PHASE_H_
