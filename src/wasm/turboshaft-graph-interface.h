// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_TURBOSHAFT_GRAPH_INTERFACE_H_
#define V8_WASM_TURBOSHAFT_GRAPH_INTERFACE_H_

#if !V8_ENABLE_WEBASSEMBLY
#error This header should only be included if WebAssembly is enabled.
#endif  // !V8_ENABLE_WEBASSEMBLY

#include "src/base/macros.h"
#include "src/compiler/linkage.h"
#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/dataview-lowering-reducer.h"
#include "src/compiler/turboshaft/select-lowering-reducer.h"
#include "src/compiler/turboshaft/variable-reducer.h"
#include "src/compiler/turboshaft/wasm-assembler-helpers.h"
#include "src/objects/code-kind.h"
#include "src/wasm/decoder.h"
#include "src/wasm/function-body-decoder-impl.h"
#include "src/wasm/value-type.h"
#include "src/zone/zone-containers.h"

namespace v8::internal {
class AccountingAllocator;
struct WasmInliningPosition;

namespace compiler {
class NodeOriginTable;
namespace turboshaft {
class Graph;
class PipelineData;
}
}  // namespace compiler

namespace wasm {

#include "src/compiler/turboshaft/define-assembler-macros.inc"

class AssumptionsJournal;
struct FunctionBody;
class WasmDetectedFeatures;
struct WasmModule;
class WireBytesStorage;
class TurboshaftGraphBuildingInterface;
struct CompilationEnv;
class WasmFunctionCoverageData;

V8_EXPORT_PRIVATE void BuildTSGraph(
    compiler::turboshaft::PipelineData* data, AccountingAllocator* allocator,
    CompilationEnv* env, WasmDetectedFeatures* detected,
    compiler::turboshaft::Graph& graph, const FunctionBody& func_body,
    const WireBytesStorage* wire_bytes,
    std::unique_ptr<AssumptionsJournal>* assumptions,
    ZoneVector<WasmInliningPosition>* inlining_positions, int func_index,
    WasmFunctionCoverageData* coverage_data);

void BuildWasmWrapper(compiler::turboshaft::PipelineData* data,
                      AccountingAllocator* allocator,
                      compiler::turboshaft::Graph& graph,
                      const wasm::CanonicalSig* sig, WrapperCompilationInfo);

// Base class for the decoder graph builder interface and for the wrapper
// builder.
template <typename Assembler>
class V8_EXPORT_PRIVATE WasmGraphBuilderBase {
 public:
  template <typename T>
  using Var = compiler::turboshaft::Var<T, Assembler>;
  template <typename T>
  using ScopedVar = compiler::turboshaft::ScopedVar<T, Assembler>;
  template <typename T, typename A>
  friend class compiler::turboshaft::Var;
  template <typename T, typename A>
  friend class compiler::turboshaft::ScopedVar;

 protected:
  WasmGraphBuilderBase(Zone* zone, Assembler& assembler)
      : zone_(zone), asm_(assembler) {}

  using Any = compiler::turboshaft::Any;
  using CallDescriptor = compiler::CallDescriptor;
  using CallTarget = compiler::turboshaft::CallTarget;
  using Operator = compiler::Operator;
  using ConditionWithHint = compiler::turboshaft::ConditionWithHint;
  template <typename T>
  using ConstOrV = compiler::turboshaft::ConstOrV<T>;
  using FrameState = compiler::turboshaft::FrameState;
  using LoadOp = compiler::turboshaft::LoadOp;
  using MemoryRepresentation = compiler::turboshaft::MemoryRepresentation;
  using OpIndex = compiler::turboshaft::OpIndex;
  using OptionalOpIndex = compiler::turboshaft::OptionalOpIndex;
  template <typename T>
  using OptionalV = compiler::turboshaft::OptionalV<T>;
  using RegisterRepresentation = compiler::turboshaft::RegisterRepresentation;
  using StoreOp = compiler::turboshaft::StoreOp;
  using TSCallDescriptor = compiler::turboshaft::TSCallDescriptor;
  template <typename T>
  using V = compiler::turboshaft::V<T>;
  using Any = compiler::turboshaft::Any;
  using Word32 = compiler::turboshaft::Word32;
  using Word64 = compiler::turboshaft::Word64;
  using WordPtr = compiler::turboshaft::WordPtr;
  using WordRepresentation = compiler::turboshaft::WordRepresentation;

  OpIndex GetBuiltinPointerTarget(Builtin builtin) {
    static_assert(std::is_same_v<Smi, BuiltinPtr>, "BuiltinPtr must be Smi");
    return __ SmiConstant(Smi::FromInt(static_cast<int>(builtin)));
  }

  V<WordPtr> GetTargetForBuiltinCall(Builtin builtin, StubCallMode stub_mode) {
    return stub_mode == StubCallMode::kCallWasmRuntimeStub
               ? __ RelocatableWasmBuiltinCallTarget(builtin)
               : GetBuiltinPointerTarget(builtin);
  }

  V<BigInt> BuildChangeInt64ToBigInt(V<Word64> input, StubCallMode stub_mode);

  std::pair<V<Word32>, V<HeapObject>> BuildImportedFunctionTargetAndImplicitArg(
      ConstOrV<Word32> func_index,
      V<WasmTrustedInstanceData> trusted_instance_data);

  std::pair<V<Word32>, V<ExposedTrustedObject>>
  BuildFunctionTargetAndImplicitArg(V<WasmInternalFunction> internal_function);

  RegisterRepresentation RepresentationFor(ValueTypeBase type);

  // TODO(14108): Annotate C functions as not having side effects where
  // appropriate.
  OpIndex CallC(const MachineSignature* sig, ExternalReference ref,
                std::initializer_list<OpIndex> args) {
    return WasmGraphBuilderBase::CallC(sig, __ ExternalConstant(ref), args);
  }

  OpIndex CallC(const MachineSignature* sig, OpIndex function,
                std::initializer_list<OpIndex> args);

  OpIndex CallC(const MachineSignature* sig, ExternalReference ref,
                OpIndex arg) {
    return CallC(sig, ref, {arg});
  }

  void BuildSetNewStackLimit(V<WordPtr> old_limit, V<WordPtr> new_limit) {
    // Set the new interrupt limit and real limit. Use a compare-and-swap for
    // the interrupt limit to avoid overwriting a pending interrupt.
    __ AtomicCompareExchange(
        __ IsolateField(IsolateFieldId::kJsLimitAddress), __ UintPtrConstant(0),
        old_limit, new_limit, RegisterRepresentation::WordPtr(),
        MemoryRepresentation::UintPtr(), compiler::MemoryAccessKind::kNormal,
        RegisterRepresentation::WordPtr());
    __ Store(__ LoadRootRegister(), new_limit, StoreOp::Kind::RawAligned(),
             MemoryRepresentation::UintPtr(), compiler::kNoWriteBarrier,
             IsolateData::real_jslimit_offset());
  }

  V<WordPtr> BuildSwitchToTheCentralStack(V<WordPtr> old_limit);

  // Returns the old (secondary stack's) sp and stack limit.
  std::pair<V<WordPtr>, V<WordPtr>> BuildSwitchToTheCentralStackIfNeeded();

  void BuildSwitchBackFromCentralStack(V<WordPtr> old_sp, V<WordPtr> old_limit);

  Assembler& Asm() { return asm_; }

  Zone* zone_;
  Assembler& asm_;
};

#include "src/compiler/turboshaft/undef-assembler-macros.inc"

}  // namespace wasm
}  // namespace v8::internal

#endif  // V8_WASM_TURBOSHAFT_GRAPH_INTERFACE_H_
