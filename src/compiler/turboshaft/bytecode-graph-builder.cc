// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/turboshaft/bytecode-graph-builder.h"

#include "src/compiler/bytecode-analysis.h"
#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/graph.h"
#include "src/compiler/turboshaft/js-type-hint-lowering-reducer.h"
#include "src/compiler/turboshaft/operations.h"
#include "src/compiler/turboshaft/required-optimization-reducer.h"
#include "src/compiler/turboshaft/variable-reducer.h"
#include "src/heap/factory-inl.h"
#include "src/interpreter/bytecode-array-iterator.h"
#include "src/interpreter/bytecode-flags.h"
#include "src/interpreter/bytecodes.h"

namespace v8::internal::compiler::turboshaft {

#include "src/compiler/turboshaft/define-assembler-macros.inc"

class BytecodeGraphBuilder {
 public:
  BytecodeGraphBuilder(JSHeapBroker* broker, Zone* phase_zone, Linkage* linkage,
                       NativeContextRef native_context,
                       SharedFunctionInfoRef shared_info,
                       FeedbackCellRef feedback_cell, BytecodeOffset osr_offset,
                       CallFrequency const& invocation_frequency,
                       SourcePositionTable* source_positions, int inlining_id,
                       CodeKind code_kind, BytecodeGraphBuilderFlags flags,
                       TickCounter* tick_counter)
      : assembler_(PipelineData::Get().graph(), PipelineData::Get().graph(),
                   phase_zone, nullptr),
        phase_zone_(phase_zone),
        broker_(broker),
        isolate_(broker->isolate()),
        linkage_(linkage),
        native_context_(native_context),
        bytecode_array_(shared_info.GetBytecodeArray(broker)),
        feedback_cell_(feedback_cell),
        feedback_vector_(feedback_cell.feedback_vector(broker).value()),
        bytecode_iterator_(bytecode().object()),
        bytecode_analysis_(
            bytecode().object(), phase_zone, osr_offset,
            flags & BytecodeGraphBuilderFlag::kAnalyzeEnvironmentLiveness),
        tick_counter_(tick_counter),
        skip_first_stack_and_tierup_check_(
            flags & BytecodeGraphBuilderFlag::kSkipFirstStackAndTierupCheck),
        parameter_count_(bytecode().parameter_count()),
        register_count_(bytecode().register_count()),
        blocks_(phase_zone),
        params_(phase_zone) {
    // TODO(dmercadier): support OSR.
    DCHECK(osr_offset.IsNone());
    accumulator_ = __ NewVariable(RegisterRepresentation::Tagged());
    frame_state_function_info_ = graph_zone()->New<FrameStateFunctionInfo>(
        FrameStateType::kUnoptimizedFunction, bytecode().parameter_count(),
        bytecode().register_count(), shared_info.object());

    // Setting up registers
    // The first local is at index zero, parameters are behind it with
    // negative indices, and the unoptimized frame header is between the two,
    // so the entire frame state including parameters is the number of locals
    // and parameters, plus the number of slots between them.
    constexpr interpreter::Register first_param =
        interpreter::Register::FromParameterIndex(0);
    static_assert(first_param.index() < 0);
    static_assert(interpreter::Register(0).index() == 0);
    constexpr int frame_size_between_params_and_locals = -first_param.index();
    Variable* reg_array = phase_zone->AllocateArray<Variable>(
        parameter_count_ + register_count_ +
        frame_size_between_params_and_locals + 1);
    registers_ =
        reg_array + parameter_count_ + frame_size_between_params_and_locals;
  }

  BytecodeGraphBuilder(const BytecodeGraphBuilder&) = delete;
  BytecodeGraphBuilder& operator=(const BytecodeGraphBuilder&) = delete;

  // Creates a graph by visiting bytecodes.
  void CreateGraph();

 private:
  void VisitBytecodes();
  void VisitSingleBytecode();

#define DECLARE_VISIT_BYTECODE(name, ...) void Visit##name();
  BYTECODE_LIST(DECLARE_VISIT_BYTECODE)
#undef DECLARE_VISIT_BYTECODE

  void CreateInitialBlocks();
  void BuildInitialOperations();
  void BuildFunctionEntryStackCheck();

  OpIndex FrameStateForFunctionEntryStackCheck();

  // Creates a FrameState.
  OpIndex CreateFrameState(BytecodeOffset bailout_id,
                           OutputFrameStateCombine combine,
                           const BytecodeLivenessState* liveness);

  void CreateEagerFrameState();
  OpIndex CreateLazyFrameState(OutputFrameStateCombine combine);

  V<Object> GetAccumulator() { return __ GetVariable(accumulator_); }
  void SetAccumulator(V<Object> value) { __ SetVariable(accumulator_, value); }
  V<Object> GetRegister(interpreter::Register reg) {
    return __ GetVariable(registers_[reg.index()]);
  }
  void SetRegister(interpreter::Register reg, V<Object> value) {
    __ SetVariable(registers_[reg.index()], value);
  }
  V<Object> GetContext() {
    return GetRegister(interpreter::Register::current_context());
  }
  void SetContext(V<Object> value) {
    SetRegister(interpreter::Register::current_context(), value);
  }
  V<Object> GetClosure() {
    return GetRegister(interpreter::Register::function_closure());
  }
  void SetClosure(V<Object> value) {
    SetRegister(interpreter::Register::function_closure(), value);
  }

  FeedbackSource CreateFeedbackSource(FeedbackSlot slot);
  V<Object> GetSmiOperand() {
    return __ SmiConstant(Smi::FromInt((iterator().GetImmediateOperand(0))));
  }

  using AssemblerT =
      Assembler<reducer_list<JSTypeHintLoweringReducer, VariableReducer,
                             RequiredOptimizationReducer>>;
  AssemblerT& Asm() { return assembler_; }
  Graph& graph() const { return assembler_.output_graph(); }
  Zone* phase_zone() const { return phase_zone_; }
  Zone* graph_zone() const { return graph().graph_zone(); }
  JSHeapBroker* broker() const { return broker_; }
  Isolate* isolate() const { return isolate_; }
  Factory* factory() const { return isolate()->factory(); }
  const Linkage* linkage() const { return linkage_; }
  NativeContextRef native_context() const { return native_context_; }
  BytecodeArrayRef bytecode() const { return bytecode_array_; }
  FeedbackCellRef feedback_cell() const { return feedback_cell_; }
  FeedbackVectorRef feedback_vector() const { return feedback_vector_; }
  const FrameStateFunctionInfo* frame_state_function_info() const {
    return frame_state_function_info_;
  }
  interpreter::BytecodeArrayIterator& iterator() { return bytecode_iterator_; }
  BytecodeAnalysis const& bytecode_analysis() const {
    return bytecode_analysis_;
  }
  bool skip_first_stack_check() const {
    return skip_first_stack_and_tierup_check_;
  }

  AssemblerT assembler_;
  Zone* phase_zone_;
  JSHeapBroker* broker_;
  Isolate* const isolate_;
  const Linkage* linkage_;
  NativeContextRef const native_context_;
  BytecodeArrayRef const bytecode_array_;
  FeedbackCellRef const feedback_cell_;
  FeedbackVectorRef const feedback_vector_;
  const FrameStateFunctionInfo* frame_state_function_info_;
  interpreter::BytecodeArrayIterator bytecode_iterator_;
  BytecodeAnalysis const bytecode_analysis_;
  TickCounter* const tick_counter_;

  const bool skip_first_stack_and_tierup_check_;

  int parameter_count_;
  int register_count_;

  V<FeedbackVector> feedback_vector_op_ = OpIndex::Invalid();
  V<Context> native_context_op_ = OpIndex::Invalid();

  // Mapping from Bytecode to blocks.
  ZoneVector<Block*> blocks_;
  // Mapping from Interpreter Registers to Variables.
  // TODO(dmercadier): introduce cleaner datastructure for registers (register_
  // is currently a pointer to the middle of a ZoneVector).
  Variable* registers_;
  Variable accumulator_;
  // Cache for parameters so that each parameter is emitted only once.
  ZoneVector<OpIndex> params_;

  static constexpr int kBinaryOperationHintIndex = 1;
  static constexpr int kBinaryOperationSmiHintIndex = 1;
  static constexpr int kCompareOperationHintIndex = 1;
  static constexpr int kCountOperationHintIndex = 0;
  static constexpr int kUnaryOperationHintIndex = 0;
};

FeedbackSource BytecodeGraphBuilder::CreateFeedbackSource(FeedbackSlot slot) {
  return FeedbackSource(feedback_vector(), slot);
}

void BytecodeGraphBuilder::CreateInitialBlocks() {
  blocks_.reserve(bytecode().length());
  for (int i = 0; i < bytecode().length(); i++) {
    blocks_.push_back(assembler_.NewBlock());
  }

  // Searching for loop headers to set their Kind as kLoopHeader.
  interpreter::BytecodeArrayIterator iterator(bytecode().object());
  for (; !iterator.done(); iterator.Advance()) {
    if (bytecode_analysis().IsLoopHeader(iterator.current_offset())) {
      blocks_[iterator.GetJumpTargetOffset()]->SetKind(
          Block::Kind::kLoopHeader);
    }
  }
}

void BytecodeGraphBuilder::BuildInitialOperations() {
  // Binding the 1st block so that we can then start emitting operations.
  DCHECK_GE(blocks_.size(), 1);
  __ Bind(blocks_[0]);

  // Creating initial FeedbackVector and NativeContext nodes.
  feedback_vector_op_ = __ HeapConstant(feedback_vector_.object());
  native_context_op_ = __ HeapConstant(native_context_.object());

  // Creating parameter operations.
  registers_[interpreter::Register::function_closure().index()] =
      __ NewVariable(
          RegisterRepresentation::Tagged(),
          __ Parameter(Linkage::kJSCallClosureParamIndex,
                       RegisterRepresentation::Tagged(), "%closure"));
  for (int i = 0; i < parameter_count_; i++) {
    const char* debug_name = (i == 0) ? "%this" : nullptr;
    RegisterRepresentation rep =
        RegisterRepresentation::FromMachineRepresentation(
            linkage()->GetParameterType(i).representation());
    OpIndex init_val = __ Parameter(i, rep, debug_name);
    params_.push_back(init_val);
    registers_[interpreter::Register::FromParameterIndex(i).index()] =
        __ NewVariable(RegisterRepresentation::Tagged(), init_val);
  }
  registers_[interpreter::Register::current_context().index()] = __ NewVariable(
      RegisterRepresentation::Tagged(),
      __ Parameter(Linkage::GetJSCallContextParamIndex(parameter_count_),
                   RegisterRepresentation::Tagged(), "%context"));

  // Initializing registers.
  V<Undefined> undefined = __ HeapConstant(factory()->undefined_value());
  for (int i = 0; i < register_count_; i++) {
    registers_[i] = __ NewVariable(RegisterRepresentation::Tagged(), undefined);
  }
  __ SetVariable(accumulator_, undefined);
}

void BytecodeGraphBuilder::CreateGraph() {
  // TODO(dmercadier): add reducer to record source positions.

  // Creating initial blocks (one per bytecode).
  CreateInitialBlocks();

  // Emitting initial operations (ie, native context, parameters...).
  BuildInitialOperations();

  VisitBytecodes();
}

void BytecodeGraphBuilder::VisitBytecodes() {
  // TODO(dmercadier): support generators.

  // TODO(dmercadier): don't do for OSR.
  BuildFunctionEntryStackCheck();

  for (; !iterator().done(); iterator().Advance()) {
    VisitSingleBytecode();
  }
}

void BytecodeGraphBuilder::VisitSingleBytecode() {
  // TODO(dmercadier): detect dead bytecodes.
  tick_counter_->TickAndMaybeEnterSafepoint();
  int current_offset = iterator().current_offset();
  Block* block_for_this_offset = blocks_[current_offset];
  if (block_for_this_offset->LastPredecessor() != nullptr) {
    // There is a least one jump to this Block. We end the current block by
    // jumping there as well.
    __ Goto(block_for_this_offset);
    __ Bind(block_for_this_offset);
  }

  switch (iterator().current_bytecode()) {
#define BYTECODE_CASE(name, ...)       \
  case interpreter::Bytecode::k##name: \
    Visit##name();                     \
    break;
    BYTECODE_LIST(BYTECODE_CASE)
#undef BYTECODE_CASE
  }
}

void BytecodeGraphBuilder::BuildFunctionEntryStackCheck() {
  if (!skip_first_stack_check()) {
    OpIndex frame_state = FrameStateForFunctionEntryStackCheck();
    __ JSStackCheck(frame_state, StackCheckKind::kFunctionEntry);
  }
}

OpIndex BytecodeGraphBuilder::FrameStateForFunctionEntryStackCheck() {
  return CreateFrameState(BytecodeOffset(kFunctionEntryBytecodeOffset),
                          OutputFrameStateCombine::Ignore(),
                          bytecode_analysis().GetInLivenessFor(0));
}

OpIndex BytecodeGraphBuilder::CreateFrameState(
    BytecodeOffset bailout_id, OutputFrameStateCombine combine,
    const BytecodeLivenessState* liveness) {
  // TODO(dmercadier): handle inlined frame states.
  // TODO(dmercadier): look into the usefulness of BuildTree's optimizations in
  // Turbofan.
  FrameStateData::Builder builder;
  base::SmallVector<OpIndex, 24> inputs;

  // Function closure
  builder.AddInput(MachineType::AnyTagged(), GetClosure());

  // Parameters
  for (int param_idx = 0; param_idx < parameter_count_; param_idx++) {
    builder.AddInput(MachineType::AnyTagged(), params_[param_idx]);
  }

  // Context
  builder.AddInput(MachineType::AnyTagged(), GetContext());

  // Registers
  for (int reg_idx = 0; reg_idx < register_count_; reg_idx++) {
    if (liveness == nullptr || liveness->RegisterIsLive(reg_idx)) {
      builder.AddInput(MachineType::AnyTagged(),
                       __ GetVariable(registers_[reg_idx]));
    } else {
      builder.AddUnusedRegister();
    }
  }

  // Accumulator
  bool accumulator_is_live = !liveness || liveness->AccumulatorIsLive();
  V<Object> accumulator =
      accumulator_is_live && combine != OutputFrameStateCombine::PokeAt(0)
          ? __ GetVariable(accumulator_)
          : __ HeapConstant(factory()->optimized_out());
  builder.AddInput(MachineType::AnyTagged(), accumulator);

  // TODO(dmercadier): bailout if {builder} has too many inputs.

  FrameStateInfo* info = graph_zone()->New<FrameStateInfo>(
      bailout_id, combine, frame_state_function_info());

  return __ FrameState(builder.Inputs(), builder.inlined(),
                       builder.AllocateFrameStateData(*info, graph_zone()));
}

void BytecodeGraphBuilder::CreateEagerFrameState() {
  // TODO(dmercadier): re-use existing still up-to-date FrameState.
  BytecodeOffset bailout_id(iterator().current_offset());
  const BytecodeLivenessState* liveness_before =
      bytecode_analysis().GetInLivenessFor(iterator().current_offset());
  OpIndex frame_state = CreateFrameState(
      bailout_id, OutputFrameStateCombine::Ignore(), liveness_before);
  __ Checkpoint(frame_state);
}

OpIndex BytecodeGraphBuilder::CreateLazyFrameState(
    OutputFrameStateCombine combine) {
  BytecodeOffset bailout_id(iterator().current_offset());
  const BytecodeLivenessState* liveness_after =
      bytecode_analysis().GetOutLivenessFor(iterator().current_offset());
  return CreateFrameState(bailout_id, combine, liveness_after);
}

#define SHORT_STAR_VISITOR(Name, ...)                                         \
  void BytecodeGraphBuilder::Visit##Name() {                                  \
    V<Object> value = GetAccumulator();                                       \
    SetRegister(                                                              \
        interpreter::Register::FromShortStar(interpreter::Bytecode::k##Name), \
        value);                                                               \
  }
SHORT_STAR_BYTECODE_LIST(SHORT_STAR_VISITOR)
#undef SHORT_STAR_VISITOR

void BytecodeGraphBuilder::VisitReturn() { __ Return(GetAccumulator()); }

void BytecodeGraphBuilder::VisitLdaSmi() {
  // TODO(dmercadier): consider introducing Smi constants.
  // V<WordPtr> cst = __ IntPtrConstant(base::bit_cast<intptr_t>(
  //     Smi::FromInt(iterator().GetImmediateOperand(0))));
  // // TODO(dmercadier): use Change rather than TaggedBitcast.
  // SetAccumulator(__ BitcastWordPtrToTagged(cst));
  SetAccumulator(GetSmiOperand());
}

void BytecodeGraphBuilder::VisitCallRuntime() {
  Runtime::FunctionId function_id = iterator().GetRuntimeIdOperand(0);
  interpreter::RegisterList args_regs = iterator().GetRegisterListOperand(1);
  base::SmallVector<OpIndex, 8> args;
  for (int i = 0; i < args_regs.register_count(); ++i) {
    args.push_back(GetRegister(args_regs[i]));
  }
  bool needs_frame_state = Linkage::NeedsFrameStateInput(function_id);
  V<Object> call;
  if (needs_frame_state) {
    V<Object> frame_state =
        CreateLazyFrameState(OutputFrameStateCombine::PokeAt(0));
    call = __ CallRuntimeGeneric(isolate(), function_id, frame_state,
                                 GetContext(), base::VectorOf(args));
  } else {
    call = __ CallRuntimeGeneric(isolate(), function_id, GetContext(),
                                 base::VectorOf(args));
  }
  SetAccumulator(call);
}

void BytecodeGraphBuilder::VisitLdaUndefined() {
  SetAccumulator(__ HeapConstant(factory()->undefined_value()));
}
void BytecodeGraphBuilder::VisitLdaNull() {
  SetAccumulator(__ HeapConstant(factory()->null_value()));
}
void BytecodeGraphBuilder::VisitLdaTheHole() {
  SetAccumulator(__ HeapConstant(factory()->the_hole_value()));
}
void BytecodeGraphBuilder::VisitLdaTrue() {
  SetAccumulator(__ HeapConstant(factory()->true_value()));
}
void BytecodeGraphBuilder::VisitLdaFalse() {
  SetAccumulator(__ HeapConstant(factory()->false_value()));
}
void BytecodeGraphBuilder::VisitLdar() {
  SetAccumulator(GetRegister(iterator().GetRegisterOperand(0)));
}

void BytecodeGraphBuilder::VisitAddSmi() {
  CreateEagerFrameState();
  OpIndex lazy_frame_state =
      CreateLazyFrameState(OutputFrameStateCombine::PokeAt(0));
  FeedbackSource feedback = CreateFeedbackSource(
      iterator().GetSlotOperand(kBinaryOperationSmiHintIndex));
  SetAccumulator(
      __ JSAdd(GetAccumulator(), GetSmiOperand(), lazy_frame_state, feedback));
}

void BytecodeGraphBuilder::VisitWide() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitExtraWide() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitDebugBreakWide() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitDebugBreakExtraWide() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitDebugBreak0() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitDebugBreak1() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitDebugBreak2() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitDebugBreak3() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitDebugBreak4() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitDebugBreak5() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitDebugBreak6() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitLdaZero() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitLdaConstant() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitLdaContextSlot() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitLdaImmutableContextSlot() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitLdaCurrentContextSlot() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitLdaImmutableCurrentContextSlot() {
  UNIMPLEMENTED();
}
void BytecodeGraphBuilder::VisitStar() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitMov() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitPushContext() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitPopContext() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitTestReferenceEqual() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitTestUndetectable() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitTestNull() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitTestUndefined() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitTestTypeOf() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitLdaGlobal() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitLdaGlobalInsideTypeof() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitStaGlobal() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitStaContextSlot() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitStaCurrentContextSlot() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitLdaLookupSlot() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitLdaLookupContextSlot() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitLdaLookupGlobalSlot() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitLdaLookupSlotInsideTypeof() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitLdaLookupContextSlotInsideTypeof() {
  UNIMPLEMENTED();
}
void BytecodeGraphBuilder::VisitLdaLookupGlobalSlotInsideTypeof() {
  UNIMPLEMENTED();
}
void BytecodeGraphBuilder::VisitStaLookupSlot() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitGetNamedProperty() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitGetNamedPropertyFromSuper() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitGetKeyedProperty() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitLdaModuleVariable() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitStaModuleVariable() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitSetNamedProperty() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitDefineNamedOwnProperty() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitSetKeyedProperty() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitDefineKeyedOwnProperty() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitStaInArrayLiteral() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitDefineKeyedOwnPropertyInLiteral() {
  UNIMPLEMENTED();
}
void BytecodeGraphBuilder::VisitAdd() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitSub() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitMul() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitDiv() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitMod() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitExp() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitBitwiseOr() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitBitwiseXor() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitBitwiseAnd() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitShiftLeft() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitShiftRight() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitShiftRightLogical() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitSubSmi() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitMulSmi() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitDivSmi() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitModSmi() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitExpSmi() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitBitwiseOrSmi() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitBitwiseXorSmi() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitBitwiseAndSmi() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitShiftLeftSmi() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitShiftRightSmi() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitShiftRightLogicalSmi() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitInc() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitDec() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitNegate() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitBitwiseNot() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitToBooleanLogicalNot() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitLogicalNot() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitTypeOf() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitDeletePropertyStrict() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitDeletePropertySloppy() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitGetSuperConstructor() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitFindNonDefaultConstructorOrConstruct() {
  UNIMPLEMENTED();
}
void BytecodeGraphBuilder::VisitCallAnyReceiver() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitCallProperty() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitCallProperty0() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitCallProperty1() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitCallProperty2() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitCallUndefinedReceiver() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitCallUndefinedReceiver0() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitCallUndefinedReceiver1() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitCallUndefinedReceiver2() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitCallWithSpread() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitCallRuntimeForPair() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitCallJSRuntime() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitInvokeIntrinsic() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitConstruct() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitConstructWithSpread() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitTestEqual() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitTestEqualStrict() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitTestLessThan() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitTestGreaterThan() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitTestLessThanOrEqual() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitTestGreaterThanOrEqual() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitTestInstanceOf() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitTestIn() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitToName() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitToNumber() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitToNumeric() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitToObject() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitToString() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitToBoolean() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitCreateRegExpLiteral() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitCreateArrayLiteral() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitCreateArrayFromIterable() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitCreateEmptyArrayLiteral() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitCreateObjectLiteral() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitCreateEmptyObjectLiteral() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitCloneObject() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitGetTemplateObject() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitCreateClosure() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitCreateBlockContext() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitCreateCatchContext() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitCreateFunctionContext() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitCreateEvalContext() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitCreateWithContext() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitCreateMappedArguments() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitCreateUnmappedArguments() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitCreateRestParameter() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitJumpLoop() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitJump() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitJumpConstant() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitJumpIfNullConstant() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitJumpIfNotNullConstant() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitJumpIfUndefinedConstant() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitJumpIfNotUndefinedConstant() {
  UNIMPLEMENTED();
}
void BytecodeGraphBuilder::VisitJumpIfUndefinedOrNullConstant() {
  UNIMPLEMENTED();
}
void BytecodeGraphBuilder::VisitJumpIfTrueConstant() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitJumpIfFalseConstant() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitJumpIfJSReceiverConstant() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitJumpIfToBooleanTrueConstant() {
  UNIMPLEMENTED();
}
void BytecodeGraphBuilder::VisitJumpIfToBooleanFalseConstant() {
  UNIMPLEMENTED();
}
void BytecodeGraphBuilder::VisitJumpIfToBooleanTrue() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitJumpIfToBooleanFalse() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitJumpIfTrue() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitJumpIfFalse() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitJumpIfNull() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitJumpIfNotNull() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitJumpIfUndefined() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitJumpIfNotUndefined() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitJumpIfUndefinedOrNull() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitJumpIfJSReceiver() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitSwitchOnSmiNoFeedback() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitForInEnumerate() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitForInPrepare() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitForInContinue() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitForInNext() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitForInStep() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitSetPendingMessage() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitThrow() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitReThrow() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitThrowReferenceErrorIfHole() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitThrowSuperNotCalledIfHole() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitThrowSuperAlreadyCalledIfNotHole() {
  UNIMPLEMENTED();
}
void BytecodeGraphBuilder::VisitThrowIfNotSuperConstructor() {
  UNIMPLEMENTED();
}
void BytecodeGraphBuilder::VisitSwitchOnGeneratorState() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitSuspendGenerator() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitResumeGenerator() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitGetIterator() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitDebugger() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitIncBlockCounter() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitAbort() { UNIMPLEMENTED(); }
void BytecodeGraphBuilder::VisitIllegal() { UNIMPLEMENTED(); }

void BuildTurboshaftGraphFromBytecode(
    JSHeapBroker* broker, Zone* local_zone, Linkage* linkage,
    SharedFunctionInfoRef shared_info, FeedbackCellRef feedback_cell,
    BytecodeOffset osr_offset, CallFrequency const& invocation_frequency,
    SourcePositionTable* source_positions, int inlining_id, CodeKind code_kind,
    BytecodeGraphBuilderFlags flags, TickCounter* tick_counter) {
  BytecodeGraphBuilder builder(
      broker, local_zone, linkage, broker->target_native_context(), shared_info,
      feedback_cell, osr_offset, invocation_frequency, source_positions,
      inlining_id, code_kind, flags, tick_counter);
  builder.CreateGraph();
}

#include "src/compiler/turboshaft/undef-assembler-macros.inc"

}  // namespace v8::internal::compiler::turboshaft
