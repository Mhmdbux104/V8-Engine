// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_WASM_RUNTIME_STUB_IDS_H_
#define V8_WASM_WASM_RUNTIME_STUB_IDS_H_

#include "src/base/macros.h"
#include "src/common/globals.h"

#if !V8_ENABLE_WEBASSEMBLY
#error This header should only be included if WebAssembly is enabled.
#endif  // !V8_ENABLE_WEBASSEMBLY

namespace v8::internal::wasm {
// Convenience macro listing all wasm runtime stubs. Note that the first few
// elements of the list coincide with {compiler::TrapId}, order matters.
#define WASM_RUNTIME_STUB_LIST(V, VTRAP) \
  FOREACH_WASM_TRAPREASON(VTRAP)         \
  V(WasmCompileLazy)                     \
  V(WasmTriggerTierUp)                   \
  V(WasmLiftoffFrameSetup)               \
  V(WasmDebugBreak)                      \
  V(WasmInt32ToHeapNumber)               \
  V(WasmTaggedNonSmiToInt32)             \
  V(WasmFloat32ToNumber)                 \
  V(WasmFloat64ToNumber)                 \
  V(WasmTaggedToFloat64)                 \
  V(WasmAllocateJSArray)                 \
  V(WasmAtomicNotify)                    \
  V(WasmI32AtomicWait)                   \
  V(WasmI64AtomicWait)                   \
  V(WasmGetOwnProperty)                  \
  V(WasmRefFunc)                         \
  V(WasmInternalFunctionCreateExternal)  \
  V(WasmMemoryGrow)                      \
  V(WasmTableInit)                       \
  V(WasmTableCopy)                       \
  V(WasmTableFill)                       \
  V(WasmTableGrow)                       \
  V(WasmTableGet)                        \
  V(WasmTableSet)                        \
  V(WasmTableGetFuncRef)                 \
  V(WasmTableSetFuncRef)                 \
  V(WasmStackGuard)                      \
  V(WasmStackOverflow)                   \
  V(WasmAllocateFixedArray)              \
  V(WasmThrow)                           \
  V(WasmRethrow)                         \
  V(WasmRethrowExplicitContext)          \
  V(WasmTraceEnter)                      \
  V(WasmTraceExit)                       \
  V(WasmTraceMemory)                     \
  V(BigIntToI32Pair)                     \
  V(BigIntToI64)                         \
  V(CallRefIC)                           \
  V(DoubleToI)                           \
  V(I32PairToBigInt)                     \
  V(I64ToBigInt)                         \
  V(RecordWriteSaveFP)                   \
  V(RecordWriteIgnoreFP)                 \
  V(ToNumber)                            \
  IF_TSAN(V, TSANRelaxedStore8IgnoreFP)  \
  IF_TSAN(V, TSANRelaxedStore8SaveFP)    \
  IF_TSAN(V, TSANRelaxedStore16IgnoreFP) \
  IF_TSAN(V, TSANRelaxedStore16SaveFP)   \
  IF_TSAN(V, TSANRelaxedStore32IgnoreFP) \
  IF_TSAN(V, TSANRelaxedStore32SaveFP)   \
  IF_TSAN(V, TSANRelaxedStore64IgnoreFP) \
  IF_TSAN(V, TSANRelaxedStore64SaveFP)   \
  IF_TSAN(V, TSANSeqCstStore8IgnoreFP)   \
  IF_TSAN(V, TSANSeqCstStore8SaveFP)     \
  IF_TSAN(V, TSANSeqCstStore16IgnoreFP)  \
  IF_TSAN(V, TSANSeqCstStore16SaveFP)    \
  IF_TSAN(V, TSANSeqCstStore32IgnoreFP)  \
  IF_TSAN(V, TSANSeqCstStore32SaveFP)    \
  IF_TSAN(V, TSANSeqCstStore64IgnoreFP)  \
  IF_TSAN(V, TSANSeqCstStore64SaveFP)    \
  IF_TSAN(V, TSANRelaxedLoad32IgnoreFP)  \
  IF_TSAN(V, TSANRelaxedLoad32SaveFP)    \
  IF_TSAN(V, TSANRelaxedLoad64IgnoreFP)  \
  IF_TSAN(V, TSANRelaxedLoad64SaveFP)    \
  V(WasmAllocateArray_Uninitialized)     \
  V(WasmArrayCopy)                       \
  V(WasmArrayCopyWithChecks)             \
  V(WasmArrayNewSegment)                 \
  V(WasmArrayInitSegment)                \
  V(WasmAllocateStructWithRtt)           \
  V(WasmOnStackReplace)                  \
  V(WasmSuspend)                         \
  V(WasmStringNewWtf8)                   \
  V(WasmStringNewWtf16)                  \
  V(WasmStringConst)                     \
  V(WasmStringMeasureUtf8)               \
  V(WasmStringMeasureWtf8)               \
  V(WasmStringEncodeWtf8)                \
  V(WasmStringEncodeWtf16)               \
  V(WasmStringConcat)                    \
  V(WasmStringEqual)                     \
  V(WasmStringIsUSVSequence)             \
  V(WasmStringAsWtf16)                   \
  V(WasmStringViewWtf16GetCodeUnit)      \
  V(WasmStringCodePointAt)               \
  V(WasmStringViewWtf16Encode)           \
  V(WasmStringViewWtf16Slice)            \
  V(WasmStringNewWtf8Array)              \
  V(WasmStringNewWtf16Array)             \
  V(WasmStringEncodeWtf8Array)           \
  V(WasmStringEncodeWtf16Array)          \
  V(WasmStringAsWtf8)                    \
  V(WasmStringViewWtf8Advance)           \
  V(WasmStringViewWtf8Encode)            \
  V(WasmStringViewWtf8Slice)             \
  V(WasmStringAsIter)                    \
  V(WasmStringViewIterNext)              \
  V(WasmStringViewIterAdvance)           \
  V(WasmStringViewIterRewind)            \
  V(WasmStringViewIterSlice)             \
  V(StringCompare)                       \
  V(WasmStringFromCodePoint)             \
  V(WasmStringHash)                      \
  V(WasmExternInternalize)               \
  V(WasmStringFromDataSegment)           \
  V(StringAdd_CheckNone)                 \
  V(DebugPrintFloat64)                   \
  V(DebugPrintWordPtr)

// Each runtime stub is identified by an id. This id is used to reference the
// stub via {RelocInfo::WASM_STUB_CALL} and gets resolved during relocation.
enum RuntimeStubId {
#define DEF_ENUM(Name) k##Name,
#define DEF_ENUM_TRAP(Name) kThrowWasm##Name,
  WASM_RUNTIME_STUB_LIST(DEF_ENUM, DEF_ENUM_TRAP)
#undef DEF_ENUM_TRAP
#undef DEF_ENUM
      kRuntimeStubCount
};

}  // namespace v8::internal::wasm
#endif  // V8_WASM_WASM_RUNTIME_STUB_IDS_H_
