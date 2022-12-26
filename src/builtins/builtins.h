// Copyright 2011 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BUILTINS_BUILTINS_H_
#define V8_BUILTINS_BUILTINS_H_

#include "src/base/flags.h"
#include "src/builtins/builtins-definitions.h"
#include "src/common/globals.h"

namespace v8 {
namespace internal {

class ByteArray;
class CallInterfaceDescriptor;
class Callable;
template <typename T>
class Handle;
class Isolate;

// Forward declarations.
class BytecodeOffset;
class RootVisitor;
enum class InterpreterPushArgsMode : unsigned;
namespace compiler {
class CodeAssemblerState;
}  // namespace compiler

template <typename T>
static constexpr T FirstFromVarArgs(T x, ...) noexcept {
  return x;
}

// Convenience macro to avoid generating named accessors for all builtins.
#define BUILTIN_CODE(isolate, name) \
  (isolate)->builtins()->code_handle(i::Builtin::k##name)

enum class Builtin : int32_t {
  kNoBuiltinId = -1,
#define DEF_ENUM(Name, ...) k##Name,
  BUILTIN_LIST(DEF_ENUM, DEF_ENUM, DEF_ENUM, DEF_ENUM, DEF_ENUM, DEF_ENUM,
               DEF_ENUM)
#undef DEF_ENUM
#define EXTRACT_NAME(Name, ...) k##Name,
  // Define kFirstBytecodeHandler,
  kFirstBytecodeHandler =
      FirstFromVarArgs(BUILTIN_LIST_BYTECODE_HANDLERS(EXTRACT_NAME) 0)
#undef EXTRACT_NAME
};

constexpr Builtin kIndexMap[] = {
    Builtin::kDeoptimizationEntry_Eager,
    Builtin::kDeoptimizationEntry_Lazy,
    Builtin::kRecordWriteSaveFP,
    Builtin::kRecordWriteIgnoreFP,
    Builtin::kEphemeronKeyBarrierSaveFP,
    Builtin::kEphemeronKeyBarrierIgnoreFP,
    Builtin::kAdaptorWithBuiltinExitFrame,
    Builtin::kBaselineOutOfLinePrologue,
    Builtin::kCallFunction_ReceiverIsNotNullOrUndefined,
    Builtin::kBaselineLeaveFrame,
    Builtin::kCallFunction_ReceiverIsNullOrUndefined,
    Builtin::kLoadICTrampoline_Megamorphic,
    Builtin::kLoadIC_Megamorphic,
    Builtin::kProxyGetProperty,
    Builtin::kLoadICBaseline,
    Builtin::kLoadIC,
    Builtin::kKeyedLoadICTrampoline_Megamorphic,
    Builtin::kKeyedLoadIC_Megamorphic,
    Builtin::kToName,
    Builtin::kStringCharAt,
    Builtin::kStrictEqual_WithFeedback,
    Builtin::kStringEqual,
    Builtin::kStringFastLocaleCompare,
    Builtin::kCall_ReceiverIsNotNullOrUndefined_Baseline_Compact,
    Builtin::kStringPrototypeMatch,
    Builtin::kRegExpMatchFast,
    Builtin::kRegExpExecAtom,
    Builtin::kStringIndexOf,
    Builtin::kStringSlowFlatten,
    Builtin::kStringAddConvertRight,
    Builtin::kStringAdd_CheckNone,
    Builtin::kNonPrimitiveToPrimitive_Default,
    Builtin::kOrdinaryToPrimitive_Number,
    Builtin::kGetProperty,
    Builtin::kAllocateRegularInYoungGeneration,
    Builtin::kAllocateInYoungGeneration,
    Builtin::kSameValueNumbersOnly,
    Builtin::kToBooleanForBaselineJump,
    Builtin::kStringConstructor,
    Builtin::kToString,
    Builtin::kNonPrimitiveToPrimitive_String,
    Builtin::kOrdinaryToPrimitive_String,
    Builtin::kLoadIC_StringWrapperLength,
    Builtin::kSortCompareUserFn,
    Builtin::kLessThan_WithFeedback,
    Builtin::kNonNumberToNumeric,
    Builtin::kNonPrimitiveToPrimitive_Number,
    Builtin::kStringPrototypeValueOf,
    Builtin::kLoadJoinElement_FastSmiOrObjectElements_0,
    Builtin::kKeyedHasIC,
    Builtin::kKeyedHasIC_Megamorphic,
    Builtin::kKeyedHasIC_PolymorphicName,
    Builtin::kKeyedLoadICBaseline,
    Builtin::kKeyedLoadIC,
    Builtin::kKeyedLoadIC_PolymorphicName,
    Builtin::kNumberToString,
    Builtin::kGreaterThan_WithFeedback,
    Builtin::kToNumeric,
    Builtin::kStoreICTrampoline,
    Builtin::kStoreIC,
    Builtin::kStoreIC_NoFeedback,
    Builtin::kStringSubstring,
    Builtin::kStrictEqual_Baseline,
    Builtin::kLoadGlobalICBaseline,
    Builtin::kLoadGlobalIC,
    Builtin::kStoreICBaseline,
    Builtin::kDatePrototypeGetHours,
    Builtin::kStringLessThan,
    Builtin::kLessThan_Baseline,
    Builtin::kRegExpPrototypeTestFast,
    Builtin::kRegExpPrototypeExec,
    Builtin::kFindOrderedHashMapEntry,
    Builtin::kAdd_Baseline,
    Builtin::kAdd,
    Builtin::kGrowFastDoubleElements,
    Builtin::kDatePrototypeGetDate,
    Builtin::kDatePrototypeGetFullYear,
    Builtin::kFastNewObject,
    Builtin::kAddSmi_Baseline,
    Builtin::kDatePrototypeGetMonth,
    Builtin::kGrowFastSmiOrObjectElements,
    Builtin::kLoadIC_StringLength,
    Builtin::kKeyedStoreICTrampoline,
    Builtin::kKeyedStoreIC,
    Builtin::kKeyedStoreIC_Megamorphic,
    Builtin::kKeyedStoreICBaseline,
    Builtin::kCall_ReceiverIsNullOrUndefined_Baseline_Compact,
    Builtin::kEqual_Baseline,
    Builtin::kLoadICTrampoline,
    Builtin::kMathRandom,
    Builtin::kStoreFastElementIC_Standard,
    Builtin::kArrayConstructorImpl,
    Builtin::kArraySingleArgumentConstructor_HoleySmi_DisableAllocationSites,
    Builtin::kArraySingleArgumentConstructor_HoleyDouble_DisableAllocationSites,
    Builtin::kArrayNoArgumentConstructor_Packed_DisableAllocationSites,
    Builtin::kArraySingleArgumentConstructor_Holey_DisableAllocationSites,
    Builtin::kArraySingleArgumentConstructor_HoleySmi_DontOverride,
    Builtin::kArrayNoArgumentConstructor_HoleySmi_DontOverride,
    Builtin::kArrayNoArgumentConstructor_PackedSmi_DontOverride,
    Builtin::kArrayNoArgumentConstructor_PackedDouble_DisableAllocationSites,
    Builtin::kArrayNoArgumentConstructor_Holey_DisableAllocationSites,
    Builtin::kArrayNoArgumentConstructor_PackedSmi_DisableAllocationSites,
    Builtin::kIncrement_Baseline,
    Builtin::kCompileLazy,
    Builtin::kStringPrototypeReplace,
    Builtin::kRegExpReplace,
    Builtin::kSubString,
    Builtin::kLoad_FastObjectElements_0,
    Builtin::kStore_FastObjectElements_0,
    Builtin::kObjectPrototypeHasOwnProperty,
    Builtin::kBitwiseOrSmi_Baseline,
    Builtin::kArrayPrototypePush,
    Builtin::kSetProperty,
    Builtin::kForInFilter,
    Builtin::kDataViewPrototypeGetByteLength,
    Builtin::kLoadIC_FunctionPrototype,
    Builtin::kObjectPrototypeValueOf,
    Builtin::kDatePrototypeGetMinutes,
    Builtin::kDatePrototypeGetSeconds,
    Builtin::kArrayPrototypeJoin,
    Builtin::kJoinStackPush,
    Builtin::kArrayPrototypeSplice,
    Builtin::kToObject,
    Builtin::kExtractFastJSArray,
    Builtin::kDatePrototypeGetDay,
    Builtin::kShiftRightSmi_Baseline,
    Builtin::kGreaterThan_Baseline,
    Builtin::kStringGreaterThan,
    Builtin::kStringToLowerCaseIntl,
    Builtin::kGeneratorPrototypeNext,
    Builtin::kCreateIterResultObject,
    Builtin::kParseInt,
    Builtin::kStringPrototypeCharAt,
    Builtin::kMultiply_Baseline,
    Builtin::kMultiply,
    Builtin::kGreaterThanOrEqual_Baseline,
    Builtin::kFindOrderedHashSetEntry,
    Builtin::kSetConstructor,
    Builtin::kStringPrototypeCharCodeAt,
    Builtin::kConstruct_Baseline,
    Builtin::kArrayPrototypeToString,
    Builtin::kLoadJoinElement_FastDoubleElements_0,
    Builtin::kInstanceOf_Baseline,
    Builtin::kFunctionPrototypeHasInstance,
    Builtin::kArrayPrototypeConcat,
    Builtin::kCloneFastJSArray,
    Builtin::kRegExpPrototypeTest,
    Builtin::kSubtract_Baseline,
    Builtin::kFastNewFunctionContextFunction,
    Builtin::kNumberPrototypeToString,
    Builtin::kFastNewClosureBaseline,
    Builtin::kFastNewClosure,
    Builtin::kMapConstructor,
    Builtin::kStoreGlobalIC,
    Builtin::kSetPrototypeAdd,
    Builtin::kTypeof,
    Builtin::kBitwiseAndSmi_Baseline,
    Builtin::kToNumeric_Baseline,
    Builtin::kSubtractSmi_Baseline,
    Builtin::kMapPrototypeSet,
    Builtin::kArrayIteratorPrototypeNext,
    Builtin::kToLength,
    Builtin::kCreateTypedArray,
    Builtin::kIterableToListMayPreserveHoles,
    Builtin::kIterableToList,
    Builtin::kObjectPrototypeToString,
    Builtin::kObjectToString,
    Builtin::kLessThanOrEqual_Baseline,
    Builtin::kForInEnumerate,
    Builtin::kDefineNamedOwnICBaseline,
    Builtin::kDefineNamedOwnIC,
    Builtin::kDefineNamedOwnIC_NoFeedback,
    Builtin::kShiftLeftSmi_Baseline,
    Builtin::kStringPrototypeSplit,
    Builtin::kRegExpSplit,
    Builtin::kRegExpExecInternal,
    Builtin::kDecrement_Baseline,
    Builtin::kEqual_WithFeedback,
    Builtin::kStringToNumber,
    Builtin::kStringLessThanOrEqual,
    Builtin::kSetIteratorPrototypeNext,
    Builtin::kStoreFastElementIC_GrowNoTransitionHandleCOW,
    Builtin::kBitwiseOr_Baseline,
    Builtin::kNewSloppyArgumentsElements,
    Builtin::kArrayPrototypeSort,
    Builtin::kArrayTimSort,
    Builtin::kMergeAt,
    Builtin::kCopy,
    Builtin::kGallopRight,
    Builtin::kGallopLeft,
    Builtin::kCanUseSameAccessor_FastObjectElements_0,
    Builtin::kWeakMapGet,
    Builtin::kWeakMapLookupHashIndex,
    Builtin::kWeakMapPrototypeHas,
    Builtin::kCallWithArrayLike,
    Builtin::kStoreInArrayLiteralICBaseline,
    Builtin::kStoreInArrayLiteralIC,
    Builtin::kCreateRegExpLiteral,
    Builtin::kArrayPrototypeValues,
    Builtin::kArrayPrototypeSlice,
    Builtin::kToInteger,
    Builtin::kGetIteratorBaseline,
    Builtin::kCallIteratorWithFeedback,
    Builtin::kCreateEmptyArrayLiteral,
    Builtin::kCreateShallowObjectLiteral,
    Builtin::kStringFromCharCode,
    Builtin::kNonNumberToNumber,
    Builtin::kArrayIndexOf,
    Builtin::kArrayIndexOfSmiOrObject,
    Builtin::kArrayIndexOfSmi,
    Builtin::kBitwiseXor_Baseline,
    Builtin::kObjectConstructor,
    Builtin::kMultiplySmi_Baseline,
    Builtin::kBitwiseAnd_Baseline,
    Builtin::kToBoolean,
    Builtin::kCallWithSpread,
    Builtin::kPromiseFulfillReactionJob,
    Builtin::kStringPrototypeToString,
    Builtin::kCreateShallowArrayLiteral,
    Builtin::kArrayIncludesSmiOrObject,
    Builtin::kStringAddConvertLeft,
    Builtin::kCopyFastSmiOrObjectElements,
    Builtin::kTypedArrayPrototypeLength,
    Builtin::kObjectKeys,
    Builtin::kFindNonDefaultConstructorOrConstruct,
    Builtin::kArrayPrototypePop,
    Builtin::kNewRestArgumentsElements,
    Builtin::kLoadGlobalIC_NoFeedback,
    Builtin::kLoadIC_NoFeedback,
    Builtin::kNumberParseFloat,
    Builtin::kHasProperty,
    Builtin::kCreateObjectWithoutProperties,
    Builtin::kDivide_Baseline,
    Builtin::kDivide,
    Builtin::kAsyncGeneratorPrototypeNext,
    Builtin::kAsyncGeneratorResumeNext,
    Builtin::kStringPrototypeSlice,
    Builtin::kInstanceOf_WithFeedback,
    Builtin::kSetPrototypeDelete,
    Builtin::kMapIteratorPrototypeNext,
    Builtin::kOrderedHashTableHealIndex,
    Builtin::kShiftRightLogicalSmi_Baseline,
    Builtin::kNegate_Baseline,
    Builtin::kArrayMap,
    Builtin::kAsyncGeneratorYieldWithAwaitResolveClosure,
    Builtin::kAsyncGeneratorResolve,
    Builtin::kFulfillPromise,
    Builtin::kAsyncGeneratorYieldWithAwait,
    Builtin::kPerformPromiseThen,
    Builtin::kEnqueueMicrotask,
    Builtin::kResolvePromise,
    Builtin::kNumberParseInt,
    Builtin::kAsyncGeneratorAwaitUncaught,
    Builtin::kAsyncGeneratorAwaitResolveClosure,
    Builtin::kForInNext,
    Builtin::kFastNewSloppyArguments,
    Builtin::kCall_ReceiverIsAny_Baseline_Compact,
    Builtin::kLoadSuperICBaseline,
    Builtin::kLoadSuperIC,
    Builtin::kDivideSmi_Baseline,
    Builtin::kBitwiseNot_Baseline,
    Builtin::kKeyedHasICBaseline,
    Builtin::kMapPrototypeGet,
    Builtin::kShiftRight_Baseline,
    Builtin::kArrayIsArray,
    Builtin::kAsyncFunctionAwaitResolveClosure,
    Builtin::kLoadIC_Noninlined,
    Builtin::kBitwiseOr_WithFeedback,
    Builtin::kStoreGlobalICBaseline,
    Builtin::kShiftLeft_Baseline,
    Builtin::kModulusSmi_Baseline,
    Builtin::kReturnReceiver,
    Builtin::kSortCompareDefault,
    Builtin::kStringPrototypeIndexOf,
    Builtin::kSetPrototypeValues,
    Builtin::kObjectCreate,
    Builtin::kGreaterThanOrEqual_WithFeedback,
    Builtin::kStringGreaterThanOrEqual,
    Builtin::kLoadGlobalICTrampoline,
    Builtin::kFastNewStrictArguments,
    Builtin::kFastNewRestArguments,
    Builtin::kDeleteProperty,
    Builtin::kArrayBufferPrototypeGetByteLength,
    Builtin::kArrayPrototypeUnshift,
    Builtin::kToNumberConvertBigInt,
    Builtin::kProxyConstructor,
    Builtin::kLookupGlobalICBaseline,
    Builtin::kMathFloor,
    Builtin::kDefineKeyedOwnIC,
    Builtin::kDefineKeyedOwnIC_Megamorphic,
    Builtin::kAsyncFunctionAwaitUncaught,
    Builtin::kCallWithSpread_Baseline,
    Builtin::kSymbolPrototypeToString,
    Builtin::kCreateEmptyLiteralObject,
    Builtin::kMathMax,
    Builtin::kAllocateRegularInOldGeneration,
    Builtin::kResumeGeneratorBaseline,
    Builtin::kLoadGlobalICInsideTypeofBaseline,
    Builtin::kLoadGlobalICInsideTypeof,
    Builtin::kSuspendGeneratorBaseline,
    Builtin::kModulus_Baseline,
    Builtin::kArrayForEach,
    Builtin::kSetPrototypeHas,
    Builtin::kObjectAssign,
    Builtin::kSetDataProperties,
    Builtin::kTypedArrayConstructor,
    Builtin::kKeyedLoadIC_SloppyArguments,
    Builtin::kObjectGetPrototypeOf,
    Builtin::kFastFunctionPrototypeBind,
    Builtin::kAsyncFunctionAwaitCaught,
    Builtin::kWasmTriggerTierUp,
    Builtin::kForInPrepare,
    Builtin::kArrayPrototypeLastIndexOf,
    Builtin::kStringPrototypeTrim,
    Builtin::kKeyedLoadICTrampoline,
    Builtin::kWeakMapPrototypeSet,
    Builtin::kWeakCollectionSet,
    Builtin::kStringPrototypeToLowerCaseIntl,
    Builtin::kStringPrototypeSubstring,
    Builtin::kTypedArrayPrototypeSubArray,
    Builtin::kMathSqrt,
    Builtin::kMathAbs,
    Builtin::kShiftRightLogical_Baseline,
    Builtin::kCreateGeneratorObject,
    Builtin::kCreateDataProperty,
    Builtin::kElementsTransitionAndStore_Standard,
    Builtin::kConstructWithSpread_Baseline,
    Builtin::kArrayConstructor,
    Builtin::kStringPrototypeSearch,
    Builtin::kRegExpSearchFast,
    Builtin::kMathMin,
    Builtin::kArrayPrototypeShift,
    Builtin::kMapPrototypeHas,
    Builtin::kArrayIncludesSmi,
    Builtin::kArrayIncludes,
    Builtin::kStringPrototypeSubstr,
    Builtin::kMathSin,
    Builtin::kMathCos,
    Builtin::kStringIteratorPrototypeNext,
    Builtin::kSetPrototypeGetSize,
    Builtin::kMapPrototypeValues,
    Builtin::kBitwiseXorSmi_Baseline,
    Builtin::kNumberPrototypeValueOf,
    Builtin::kTypedArrayPrototypeSet,
    Builtin::kArrayReduce,
    Builtin::kMathRound,
    Builtin::kArrayFilter,
    Builtin::kMathPow,
    Builtin::kStoreFastElementIC_NoTransitionHandleCOW,
    Builtin::kRegExpConstructor,
    Builtin::kToNumber_Baseline,
    Builtin::kCallProxy,
    Builtin::kNumberConstructor,
    Builtin::kStringPrototypeIterator,
    Builtin::kArrayFrom,
    Builtin::kCloneFastJSArrayFillingHoles,
    Builtin::kSetOrSetIteratorToList,
    Builtin::kMapIteratorToList,
    Builtin::kMapPrototypeEntries,
    Builtin::kTypedArrayPrototypeByteLength,
    Builtin::kBooleanConstructor,
    Builtin::kReflectHas,
    Builtin::kReflectGet,
    Builtin::kGetPropertyWithReceiver,
    Builtin::kDatePrototypeGetTime,
    Builtin::kMultiply_WithFeedback,
    Builtin::kGetIteratorWithFeedback,
    Builtin::kLookupContextBaseline,
    Builtin::kRegExpPrototypeSourceGetter,
    Builtin::kNumberIsInteger,
    Builtin::kSubtract_WithFeedback,
    Builtin::kSubtract,
    Builtin::kMathLog,
    Builtin::kAsyncFunctionEnter,
    Builtin::kAsyncFunctionResolve,
    Builtin::kStringPrototypeStartsWith,
    Builtin::kMapPrototypeGetSize,
    Builtin::kObjectSetPrototypeOf,
    Builtin::kToNumber,
    Builtin::kDataViewPrototypeGetFloat64,
    Builtin::kDataViewPrototypeSetFloat64,
    Builtin::kLoad_FastSmiElements_0,
    Builtin::kStore_FastSmiElements_0,
    Builtin::kMathSign,
    Builtin::kStringPrototypeCodePointAt,
    Builtin::kMapPrototypeDelete,
    Builtin::kIterableToListWithSymbolLookup,
    Builtin::kObjectGetOwnPropertyDescriptor,
    Builtin::kArrayEvery,
    Builtin::kStringRepeat,
    Builtin::kArrayPrototypeReverse,
    Builtin::kStringPrototypeEndsWith,
    Builtin::kModulus_WithFeedback,
    Builtin::kModulus,
    Builtin::kAdd_WithFeedback,
    Builtin::kGlobalIsNaN,
    Builtin::kWeakMapConstructor,
    Builtin::kMathCeil,
    Builtin::kMathAtan2,
    Builtin::kTypedArrayFrom,
    Builtin::kStoreGlobalICTrampoline,
    Builtin::kMathTanh,
    Builtin::kLoadGlobalICInsideTypeofTrampoline,
    Builtin::kMathExp,
    Builtin::kMapPrototypeForEach,
    Builtin::kGlobalIsFinite,
    Builtin::kElementsTransitionAndStore_GrowNoTransitionHandleCOW,
    Builtin::kArraySome,
    Builtin::kCompileLazyDeoptimizedCode,
    Builtin::kMathFround,
    Builtin::kJoinStackPop,
    Builtin::kArrayBufferIsView,
    Builtin::kMathTan,
    Builtin::kNewStrictArgumentsElements,
    Builtin::kWasmInt32ToHeapNumber,
    Builtin::kRegExpPrototypeFlagsGetter,
    Builtin::kMapPrototypeKeys,
    Builtin::kDatePrototypeValueOf,
    Builtin::kDatePrototypeToPrimitive,
    Builtin::kGeneratorPrototypeReturn,
    Builtin::kRegExpPrototypeReplace,
    Builtin::kPromiseAllResolveElementClosure,
    Builtin::kConstructWithSpread,
    Builtin::kPromiseResolveTrampoline,
    Builtin::kPromiseResolve,
    Builtin::kPromiseResolveThenableJob,
    Builtin::kFastCreateDataProperty,
    Builtin::kPromiseCapabilityDefaultResolve,
    Builtin::kNumberIsNaN,
    Builtin::kSetPrototypeForEach,
    Builtin::kMathAsin,
    Builtin::kPromiseAll,
    Builtin::kNewPromiseCapability,
    Builtin::kCanUseSameAccessor_FastSmiElements_0,
    Builtin::kStringPrototypeIncludes,
    Builtin::kPromisePrototypeThen,
    Builtin::kPromiseConstructor,
    Builtin::kExponentiate_Baseline,
    Builtin::kObjectIs,
    Builtin::kObjectGetOwnPropertyNames,
    Builtin::kRegExpPrototypeGlobalGetter,
    Builtin::kRegExpPrototypeIgnoreCaseGetter,
    Builtin::kRegExpPrototypeMultilineGetter,
    Builtin::kRegExpPrototypeHasIndicesGetter,
    Builtin::kRegExpPrototypeDotAllGetter,
    Builtin::kRegExpPrototypeStickyGetter,
    Builtin::kRegExpPrototypeUnicodeGetter,
    Builtin::kDatePrototypeGetMilliseconds,
    Builtin::kObjectIsExtensible,
    Builtin::kProxyIsExtensible,
    Builtin::kLookupGlobalICInsideTypeofBaseline,
    Builtin::kObjectPreventExtensions,
    Builtin::kProxyPreventExtensions,
    Builtin::kStringPrototypeConcat,
    Builtin::kWeakSetConstructor,
    Builtin::kWasmTaggedNonSmiToInt32,
    Builtin::kWeakSetPrototypeHas,
    Builtin::kBooleanPrototypeToString,
    Builtin::kArrayPrototypeEntries,
    Builtin::kArrayPrototypeKeys,
    Builtin::kArrayMapLoopLazyDeoptContinuation,
    Builtin::kArrayMapLoopContinuation,
    Builtin::kSetPrototypeEntries,
    Builtin::kInstantiateAsmJs,
    Builtin::kWeakSetPrototypeAdd,
    Builtin::kMathImul,
    Builtin::kWasmStackGuard,
    Builtin::kDatePrototypeGetTimezoneOffset,
    Builtin::kRunMicrotasks,
    Builtin::kElementsTransitionAndStore_NoTransitionHandleCOW,
    Builtin::kArrayPrototypeFind,
    Builtin::kPromisePrototypeCatch,
    Builtin::kArrayFilterLoopLazyDeoptContinuation,
    Builtin::kArrayFilterLoopContinuation,
    Builtin::kArrayForEachLoopLazyDeoptContinuation,
    Builtin::kArrayForEachLoopContinuation,
    Builtin::kArrayReduceLoopLazyDeoptContinuation,
    Builtin::kArrayReduceLoopContinuation,
    Builtin::kDataViewPrototypeSetUint32,
    Builtin::kCallFunction_ReceiverIsAny,
    Builtin::kCallBoundFunction,
    Builtin::kCallWrappedFunction,
    Builtin::kCall_ReceiverIsNullOrUndefined,
    Builtin::kCall_ReceiverIsNotNullOrUndefined,
    Builtin::kCall_ReceiverIsAny,
    Builtin::kCall_ReceiverIsNullOrUndefined_Baseline,
    Builtin::kCall_ReceiverIsNotNullOrUndefined_Baseline,
    Builtin::kCall_ReceiverIsAny_Baseline,
    Builtin::kCall_ReceiverIsNullOrUndefined_WithFeedback,
    Builtin::kCall_ReceiverIsNotNullOrUndefined_WithFeedback,
    Builtin::kCall_ReceiverIsAny_WithFeedback,
    Builtin::kCallVarargs,
    Builtin::kCallWithSpread_WithFeedback,
    Builtin::kCallWithArrayLike_WithFeedback,
    Builtin::kCallForwardVarargs,
    Builtin::kCallFunctionForwardVarargs,
    Builtin::kCallFunctionTemplate_CheckAccess,
    Builtin::kCallFunctionTemplate_CheckCompatibleReceiver,
    Builtin::kCallFunctionTemplate_CheckAccessAndCompatibleReceiver,
    Builtin::kConstructFunction,
    Builtin::kConstructBoundFunction,
    Builtin::kConstructedNonConstructable,
    Builtin::kConstruct,
    Builtin::kConstructVarargs,
    Builtin::kConstructWithSpread_WithFeedback,
    Builtin::kConstructWithArrayLike,
    Builtin::kConstructWithArrayLike_WithFeedback,
    Builtin::kConstructForwardVarargs,
    Builtin::kConstructFunctionForwardVarargs,
    Builtin::kConstruct_WithFeedback,
    Builtin::kJSConstructStubGeneric,
    Builtin::kJSBuiltinsConstructStub,
    Builtin::kConstructProxy,
    Builtin::kJSEntry,
    Builtin::kJSConstructEntry,
    Builtin::kJSRunMicrotasksEntry,
    Builtin::kJSEntryTrampoline,
    Builtin::kJSConstructEntryTrampoline,
    Builtin::kResumeGeneratorTrampoline,
    Builtin::kStringFromCodePointAt,
    Builtin::kInterpreterEntryTrampoline,
    Builtin::kInterpreterEntryTrampolineForProfiling,
    Builtin::kInterpreterPushArgsThenCall,
    Builtin::kInterpreterPushUndefinedAndArgsThenCall,
    Builtin::kInterpreterPushArgsThenCallWithFinalSpread,
    Builtin::kInterpreterPushArgsThenConstruct,
    Builtin::kInterpreterPushArgsThenConstructArrayFunction,
    Builtin::kInterpreterPushArgsThenConstructWithFinalSpread,
    Builtin::kInterpreterEnterAtBytecode,
    Builtin::kInterpreterEnterAtNextBytecode,
    Builtin::kInterpreterOnStackReplacement,
    Builtin::kBaselineOutOfLinePrologueDeopt,
    Builtin::kBaselineOnStackReplacement,
    Builtin::kBaselineOrInterpreterEnterAtBytecode,
    Builtin::kBaselineOrInterpreterEnterAtNextBytecode,
    Builtin::kInterpreterOnStackReplacement_ToBaseline,
    Builtin::kMaglevOnStackReplacement,
    Builtin::kMaglevOutOfLinePrologue,
    Builtin::kNotifyDeoptimized,
    Builtin::kContinueToCodeStubBuiltin,
    Builtin::kContinueToCodeStubBuiltinWithResult,
    Builtin::kContinueToJavaScriptBuiltin,
    Builtin::kContinueToJavaScriptBuiltinWithResult,
    Builtin::kCallApiCallback,
    Builtin::kCallApiGetter,
    Builtin::kHandleApiCall,
    Builtin::kHandleApiCallAsFunction,
    Builtin::kHandleApiCallAsConstructor,
    Builtin::kAllocateInOldGeneration,
    Builtin::kNewHeapNumber,
    Builtin::kDebugBreakTrampoline,
    Builtin::kRestartFrameTrampoline,
    Builtin::kPlainPrimitiveToNumber,
    Builtin::kBigIntToI64,
    Builtin::kBigIntToI32Pair,
    Builtin::kI64ToBigInt,
    Builtin::kI32PairToBigInt,
    Builtin::kToBooleanLazyDeoptContinuation,
    Builtin::kStoreGlobalIC_Slow,
    Builtin::kLoadIndexedInterceptorIC,
    Builtin::kKeyedStoreIC_SloppyArguments_Standard,
    Builtin::kKeyedStoreIC_SloppyArguments_GrowNoTransitionHandleCOW,
    Builtin::kKeyedStoreIC_SloppyArguments_NoTransitionIgnoreOOB,
    Builtin::kKeyedStoreIC_SloppyArguments_NoTransitionHandleCOW,
    Builtin::kStoreFastElementIC_NoTransitionIgnoreOOB,
    Builtin::kElementsTransitionAndStore_NoTransitionIgnoreOOB,
    Builtin::kKeyedHasIC_SloppyArguments,
    Builtin::kHasIndexedInterceptorIC,
    Builtin::kRunMicrotasksTrampoline,
    Builtin::kCopyDataProperties,
    Builtin::kCopyDataPropertiesWithExcludedPropertiesOnStack,
    Builtin::kCopyDataPropertiesWithExcludedProperties,
    Builtin::kAbort,
    Builtin::kAbortCSADcheck,
    Builtin::kEmptyFunction,
    Builtin::kIllegal,
    Builtin::kStrictPoisonPillThrower,
    Builtin::kUnsupportedThrower,
    Builtin::kArrayNoArgumentConstructor_HoleySmi_DisableAllocationSites,
    Builtin::kArrayNoArgumentConstructor_HoleyDouble_DisableAllocationSites,
    Builtin::kArraySingleArgumentConstructor_PackedSmi_DontOverride,
    Builtin::kArraySingleArgumentConstructor_PackedSmi_DisableAllocationSites,
    Builtin::kArraySingleArgumentConstructor_Packed_DisableAllocationSites,
    Builtin::
        kArraySingleArgumentConstructor_PackedDouble_DisableAllocationSites,
    Builtin::kArrayNArgumentsConstructor,
    Builtin::kArrayConcat,
    Builtin::kArrayPrototypeFill,
    Builtin::kArrayIncludesPackedDoubles,
    Builtin::kArrayIncludesHoleyDoubles,
    Builtin::kArrayIndexOfPackedDoubles,
    Builtin::kArrayIndexOfHoleyDoubles,
    Builtin::kArrayPop,
    Builtin::kArrayPrototypeGroup,
    Builtin::kArrayPrototypeGroupToMap,
    Builtin::kArrayPush,
    Builtin::kArrayShift,
    Builtin::kArrayUnshift,
    Builtin::kFlattenIntoArray,
    Builtin::kFlatMapIntoArray,
    Builtin::kArrayPrototypeFlat,
    Builtin::kArrayPrototypeFlatMap,
    Builtin::kArrayBufferConstructor,
    Builtin::kArrayBufferConstructor_DoNotInitialize,
    Builtin::kArrayBufferPrototypeSlice,
    Builtin::kArrayBufferPrototypeResize,
    Builtin::kArrayBufferPrototypeTransfer,
    Builtin::kAsyncFunctionReject,
    Builtin::kAsyncFunctionLazyDeoptContinuation,
    Builtin::kAsyncFunctionAwaitRejectClosure,
    Builtin::kBigIntConstructor,
    Builtin::kBigIntAsUintN,
    Builtin::kBigIntAsIntN,
    Builtin::kBigIntPrototypeToLocaleString,
    Builtin::kBigIntPrototypeToString,
    Builtin::kBigIntPrototypeValueOf,
    Builtin::kCallSitePrototypeGetColumnNumber,
    Builtin::kCallSitePrototypeGetEnclosingColumnNumber,
    Builtin::kCallSitePrototypeGetEnclosingLineNumber,
    Builtin::kCallSitePrototypeGetEvalOrigin,
    Builtin::kCallSitePrototypeGetFileName,
    Builtin::kCallSitePrototypeGetFunction,
    Builtin::kCallSitePrototypeGetFunctionName,
    Builtin::kCallSitePrototypeGetLineNumber,
    Builtin::kCallSitePrototypeGetMethodName,
    Builtin::kCallSitePrototypeGetPosition,
    Builtin::kCallSitePrototypeGetPromiseIndex,
    Builtin::kCallSitePrototypeGetScriptHash,
    Builtin::kCallSitePrototypeGetScriptNameOrSourceURL,
    Builtin::kCallSitePrototypeGetThis,
    Builtin::kCallSitePrototypeGetTypeName,
    Builtin::kCallSitePrototypeIsAsync,
    Builtin::kCallSitePrototypeIsConstructor,
    Builtin::kCallSitePrototypeIsEval,
    Builtin::kCallSitePrototypeIsNative,
    Builtin::kCallSitePrototypeIsPromiseAll,
    Builtin::kCallSitePrototypeIsToplevel,
    Builtin::kCallSitePrototypeToString,
    Builtin::kConsoleDebug,
    Builtin::kConsoleError,
    Builtin::kConsoleInfo,
    Builtin::kConsoleLog,
    Builtin::kConsoleWarn,
    Builtin::kConsoleDir,
    Builtin::kConsoleDirXml,
    Builtin::kConsoleTable,
    Builtin::kConsoleTrace,
    Builtin::kConsoleGroup,
    Builtin::kConsoleGroupCollapsed,
    Builtin::kConsoleGroupEnd,
    Builtin::kConsoleClear,
    Builtin::kConsoleCount,
    Builtin::kConsoleCountReset,
    Builtin::kConsoleAssert,
    Builtin::kConsoleProfile,
    Builtin::kConsoleProfileEnd,
    Builtin::kConsoleTime,
    Builtin::kConsoleTimeLog,
    Builtin::kConsoleTimeEnd,
    Builtin::kConsoleTimeStamp,
    Builtin::kConsoleContext,
    Builtin::kDataViewConstructor,
    Builtin::kDateConstructor,
    Builtin::kDatePrototypeGetUTCDate,
    Builtin::kDatePrototypeGetUTCDay,
    Builtin::kDatePrototypeGetUTCFullYear,
    Builtin::kDatePrototypeGetUTCHours,
    Builtin::kDatePrototypeGetUTCMilliseconds,
    Builtin::kDatePrototypeGetUTCMinutes,
    Builtin::kDatePrototypeGetUTCMonth,
    Builtin::kDatePrototypeGetUTCSeconds,
    Builtin::kDatePrototypeGetYear,
    Builtin::kDatePrototypeSetYear,
    Builtin::kDateNow,
    Builtin::kDateParse,
    Builtin::kDatePrototypeSetDate,
    Builtin::kDatePrototypeSetFullYear,
    Builtin::kDatePrototypeSetHours,
    Builtin::kDatePrototypeSetMilliseconds,
    Builtin::kDatePrototypeSetMinutes,
    Builtin::kDatePrototypeSetMonth,
    Builtin::kDatePrototypeSetSeconds,
    Builtin::kDatePrototypeSetTime,
    Builtin::kDatePrototypeSetUTCDate,
    Builtin::kDatePrototypeSetUTCFullYear,
    Builtin::kDatePrototypeSetUTCHours,
    Builtin::kDatePrototypeSetUTCMilliseconds,
    Builtin::kDatePrototypeSetUTCMinutes,
    Builtin::kDatePrototypeSetUTCMonth,
    Builtin::kDatePrototypeSetUTCSeconds,
    Builtin::kDatePrototypeToDateString,
    Builtin::kDatePrototypeToISOString,
    Builtin::kDatePrototypeToUTCString,
    Builtin::kDatePrototypeToString,
    Builtin::kDatePrototypeToTimeString,
    Builtin::kDatePrototypeToJson,
    Builtin::kDateUTC,
    Builtin::kErrorConstructor,
    Builtin::kErrorCaptureStackTrace,
    Builtin::kErrorPrototypeToString,
    Builtin::kFunctionConstructor,
    Builtin::kFunctionPrototypeApply,
    Builtin::kFunctionPrototypeBind,
    Builtin::kFunctionPrototypeCall,
    Builtin::kFunctionPrototypeToString,
    Builtin::kGeneratorFunctionConstructor,
    Builtin::kGeneratorPrototypeThrow,
    Builtin::kAsyncFunctionConstructor,
    Builtin::kGetIteratorWithFeedbackLazyDeoptContinuation,
    Builtin::kCallIteratorWithFeedbackLazyDeoptContinuation,
    Builtin::kGlobalDecodeURI,
    Builtin::kGlobalDecodeURIComponent,
    Builtin::kGlobalEncodeURI,
    Builtin::kGlobalEncodeURIComponent,
    Builtin::kGlobalEscape,
    Builtin::kGlobalUnescape,
    Builtin::kGlobalEval,
    Builtin::kJsonParse,
    Builtin::kJsonStringify,
    Builtin::kJsonRawJson,
    Builtin::kJsonIsRawJson,
    Builtin::kWebSnapshotSerialize,
    Builtin::kWebSnapshotDeserialize,
    Builtin::kDefineNamedOwnICTrampoline,
    Builtin::kDefineKeyedOwnICTrampoline,
    Builtin::kDefineKeyedOwnICBaseline,
    Builtin::kLookupContextTrampoline,
    Builtin::kLookupContextInsideTypeofTrampoline,
    Builtin::kLookupContextInsideTypeofBaseline,
    Builtin::kLookupGlobalICTrampoline,
    Builtin::kLookupGlobalICInsideTypeofTrampoline,
    Builtin::kCloneObjectIC,
    Builtin::kCloneObjectICBaseline,
    Builtin::kCloneObjectIC_Slow,
    Builtin::kIterableToFixedArray,
    Builtin::kIterableToFixedArrayWithSymbolLookupSlow,
    Builtin::kIterableToFixedArrayForWasm,
    Builtin::kStringListFromIterable,
    Builtin::kMapPrototypeClear,
    Builtin::kNumberPrototypeToExponential,
    Builtin::kNumberPrototypeToFixed,
    Builtin::kNumberPrototypeToLocaleString,
    Builtin::kNumberPrototypeToPrecision,
    Builtin::kSameValue,
    Builtin::kExponentiateSmi_Baseline,
    Builtin::kDivide_WithFeedback,
    Builtin::kExponentiate_WithFeedback,
    Builtin::kBitwiseAnd_WithFeedback,
    Builtin::kBitwiseXor_WithFeedback,
    Builtin::kShiftLeft_WithFeedback,
    Builtin::kShiftRight_WithFeedback,
    Builtin::kShiftRightLogical_WithFeedback,
    Builtin::kLessThanOrEqual_WithFeedback,
    Builtin::kBitwiseNot_WithFeedback,
    Builtin::kDecrement_WithFeedback,
    Builtin::kIncrement_WithFeedback,
    Builtin::kNegate_WithFeedback,
    Builtin::kObjectDefineGetter,
    Builtin::kObjectDefineProperties,
    Builtin::kObjectDefineProperty,
    Builtin::kObjectDefineSetter,
    Builtin::kObjectEntries,
    Builtin::kObjectFreeze,
    Builtin::kObjectGetOwnPropertyDescriptors,
    Builtin::kObjectGetOwnPropertySymbols,
    Builtin::kObjectHasOwn,
    Builtin::kObjectIsFrozen,
    Builtin::kObjectIsSealed,
    Builtin::kObjectLookupGetter,
    Builtin::kObjectLookupSetter,
    Builtin::kObjectPrototypeIsPrototypeOf,
    Builtin::kObjectPrototypePropertyIsEnumerable,
    Builtin::kObjectPrototypeGetProto,
    Builtin::kObjectPrototypeSetProto,
    Builtin::kObjectSeal,
    Builtin::kObjectValues,
    Builtin::kOrdinaryHasInstance,
    Builtin::kInstanceOf,
    Builtin::kReflectApply,
    Builtin::kReflectConstruct,
    Builtin::kReflectDefineProperty,
    Builtin::kReflectGetOwnPropertyDescriptor,
    Builtin::kReflectOwnKeys,
    Builtin::kReflectSet,
    Builtin::kRegExpCapture1Getter,
    Builtin::kRegExpCapture2Getter,
    Builtin::kRegExpCapture3Getter,
    Builtin::kRegExpCapture4Getter,
    Builtin::kRegExpCapture5Getter,
    Builtin::kRegExpCapture6Getter,
    Builtin::kRegExpCapture7Getter,
    Builtin::kRegExpCapture8Getter,
    Builtin::kRegExpCapture9Getter,
    Builtin::kRegExpInputGetter,
    Builtin::kRegExpInputSetter,
    Builtin::kRegExpLastMatchGetter,
    Builtin::kRegExpLastParenGetter,
    Builtin::kRegExpLeftContextGetter,
    Builtin::kRegExpPrototypeCompile,
    Builtin::kRegExpPrototypeToString,
    Builtin::kRegExpRightContextGetter,
    Builtin::kRegExpInterpreterTrampoline,
    Builtin::kRegExpExperimentalTrampoline,
    Builtin::kSetPrototypeClear,
    Builtin::kShadowRealmConstructor,
    Builtin::kShadowRealmGetWrappedValue,
    Builtin::kShadowRealmPrototypeEvaluate,
    Builtin::kShadowRealmPrototypeImportValue,
    Builtin::kShadowRealmImportValueFulfilled,
    Builtin::kShadowRealmImportValueRejected,
    Builtin::kSharedArrayBufferPrototypeGetByteLength,
    Builtin::kSharedArrayBufferPrototypeSlice,
    Builtin::kSharedArrayBufferPrototypeGrow,
    Builtin::kAtomicsLoad,
    Builtin::kAtomicsStore,
    Builtin::kAtomicsExchange,
    Builtin::kAtomicsCompareExchange,
    Builtin::kAtomicsAdd,
    Builtin::kAtomicsSub,
    Builtin::kAtomicsAnd,
    Builtin::kAtomicsOr,
    Builtin::kAtomicsXor,
    Builtin::kAtomicsNotify,
    Builtin::kAtomicsIsLockFree,
    Builtin::kAtomicsWait,
    Builtin::kAtomicsWaitAsync,
    Builtin::kStringFromCodePoint,
    Builtin::kStringPrototypeLastIndexOf,
    Builtin::kStringPrototypeMatchAll,
    Builtin::kStringPrototypeLocaleCompare,
    Builtin::kStringRaw,
    Builtin::kSymbolConstructor,
    Builtin::kSymbolFor,
    Builtin::kSymbolKeyFor,
    Builtin::kTypedArrayBaseConstructor,
    Builtin::kTypedArrayPrototypeBuffer,
    Builtin::kTypedArrayPrototypeByteOffset,
    Builtin::kTypedArrayPrototypeCopyWithin,
    Builtin::kTypedArrayPrototypeFill,
    Builtin::kTypedArrayPrototypeIncludes,
    Builtin::kTypedArrayPrototypeIndexOf,
    Builtin::kTypedArrayPrototypeLastIndexOf,
    Builtin::kTypedArrayPrototypeReverse,
    Builtin::kTypedArrayPrototypeToStringTag,
    Builtin::kTypedArrayPrototypeMap,
    Builtin::kGenericJSToWasmWrapper,
    Builtin::kWasmReturnPromiseOnSuspend,
    Builtin::kWasmSuspend,
    Builtin::kWasmResume,
    Builtin::kWasmReject,
    Builtin::kWasmCompileLazy,
    Builtin::kWasmLiftoffFrameSetup,
    Builtin::kWasmDebugBreak,
    Builtin::kWasmOnStackReplace,
    Builtin::kWasmFloat32ToNumber,
    Builtin::kWasmFloat64ToNumber,
    Builtin::kJSToWasmLazyDeoptContinuation,
    Builtin::kWeakMapPrototypeDelete,
    Builtin::kWeakSetPrototypeDelete,
    Builtin::kWeakCollectionDelete,
    Builtin::kSharedStructTypeConstructor,
    Builtin::kSharedStructConstructor,
    Builtin::kSharedArrayConstructor,
    Builtin::kAtomicsMutexConstructor,
    Builtin::kAtomicsMutexLock,
    Builtin::kAtomicsMutexTryLock,
    Builtin::kAtomicsConditionConstructor,
    Builtin::kAtomicsConditionWait,
    Builtin::kAtomicsConditionNotify,
    Builtin::kAsyncGeneratorReject,
    Builtin::kAsyncGeneratorReturn,
    Builtin::kAsyncGeneratorFunctionConstructor,
    Builtin::kAsyncGeneratorPrototypeReturn,
    Builtin::kAsyncGeneratorPrototypeThrow,
    Builtin::kAsyncGeneratorAwaitCaught,
    Builtin::kAsyncGeneratorAwaitRejectClosure,
    Builtin::kAsyncGeneratorReturnClosedResolveClosure,
    Builtin::kAsyncGeneratorReturnClosedRejectClosure,
    Builtin::kAsyncGeneratorReturnResolveClosure,
    Builtin::kAsyncFromSyncIteratorPrototypeNext,
    Builtin::kAsyncFromSyncIteratorPrototypeThrow,
    Builtin::kAsyncFromSyncIteratorPrototypeReturn,
    Builtin::kAsyncIteratorValueUnwrap,
    Builtin::kCEntry_Return1_DontSaveFPRegs_ArgvOnStack_NoBuiltinExit,
    Builtin::kCEntry_Return1_DontSaveFPRegs_ArgvOnStack_BuiltinExit,
    Builtin::kCEntry_Return1_DontSaveFPRegs_ArgvInRegister_NoBuiltinExit,
    Builtin::kCEntry_Return1_SaveFPRegs_ArgvOnStack_NoBuiltinExit,
    Builtin::kCEntry_Return1_SaveFPRegs_ArgvOnStack_BuiltinExit,
    Builtin::kCEntry_Return2_DontSaveFPRegs_ArgvOnStack_NoBuiltinExit,
    Builtin::kCEntry_Return2_DontSaveFPRegs_ArgvOnStack_BuiltinExit,
    Builtin::kCEntry_Return2_DontSaveFPRegs_ArgvInRegister_NoBuiltinExit,
    Builtin::kCEntry_Return2_SaveFPRegs_ArgvOnStack_NoBuiltinExit,
    Builtin::kCEntry_Return2_SaveFPRegs_ArgvOnStack_BuiltinExit,
    Builtin::kDirectCEntry,
    Builtin::kDoubleToI,
    Builtin::kMemCopyUint8Uint8,
    Builtin::kMemMove,
    Builtin::kIsTraceCategoryEnabled,
    Builtin::kTrace,
    Builtin::kFinalizationRegistryUnregister,
    Builtin::kAsyncModuleEvaluate,
    Builtin::kCallAsyncModuleFulfilled,
    Builtin::kCallAsyncModuleRejected,
    Builtin::kTemporalNowTimeZone,
    Builtin::kTemporalNowInstant,
    Builtin::kTemporalNowPlainDateTime,
    Builtin::kTemporalNowPlainDateTimeISO,
    Builtin::kTemporalNowZonedDateTime,
    Builtin::kTemporalNowZonedDateTimeISO,
    Builtin::kTemporalNowPlainDate,
    Builtin::kTemporalNowPlainDateISO,
    Builtin::kTemporalNowPlainTimeISO,
    Builtin::kTemporalPlainDateConstructor,
    Builtin::kTemporalPlainDateFrom,
    Builtin::kTemporalPlainDateCompare,
    Builtin::kTemporalPlainDatePrototypeCalendar,
    Builtin::kTemporalPlainDatePrototypeYear,
    Builtin::kTemporalPlainDatePrototypeMonth,
    Builtin::kTemporalPlainDatePrototypeMonthCode,
    Builtin::kTemporalPlainDatePrototypeDay,
    Builtin::kTemporalPlainDatePrototypeDayOfWeek,
    Builtin::kTemporalPlainDatePrototypeDayOfYear,
    Builtin::kTemporalPlainDatePrototypeWeekOfYear,
    Builtin::kTemporalPlainDatePrototypeDaysInWeek,
    Builtin::kTemporalPlainDatePrototypeDaysInMonth,
    Builtin::kTemporalPlainDatePrototypeDaysInYear,
    Builtin::kTemporalPlainDatePrototypeMonthsInYear,
    Builtin::kTemporalPlainDatePrototypeInLeapYear,
    Builtin::kTemporalPlainDatePrototypeToPlainYearMonth,
    Builtin::kTemporalPlainDatePrototypeToPlainMonthDay,
    Builtin::kTemporalPlainDatePrototypeGetISOFields,
    Builtin::kTemporalPlainDatePrototypeAdd,
    Builtin::kTemporalPlainDatePrototypeSubtract,
    Builtin::kTemporalPlainDatePrototypeWith,
    Builtin::kTemporalPlainDatePrototypeWithCalendar,
    Builtin::kTemporalPlainDatePrototypeUntil,
    Builtin::kTemporalPlainDatePrototypeSince,
    Builtin::kTemporalPlainDatePrototypeEquals,
    Builtin::kTemporalPlainDatePrototypeToPlainDateTime,
    Builtin::kTemporalPlainDatePrototypeToZonedDateTime,
    Builtin::kTemporalPlainDatePrototypeToString,
    Builtin::kTemporalPlainDatePrototypeToJSON,
    Builtin::kTemporalPlainDatePrototypeToLocaleString,
    Builtin::kTemporalPlainDatePrototypeValueOf,
    Builtin::kTemporalPlainTimeConstructor,
    Builtin::kTemporalPlainTimeFrom,
    Builtin::kTemporalPlainTimeCompare,
    Builtin::kTemporalPlainTimePrototypeCalendar,
    Builtin::kTemporalPlainTimePrototypeHour,
    Builtin::kTemporalPlainTimePrototypeMinute,
    Builtin::kTemporalPlainTimePrototypeSecond,
    Builtin::kTemporalPlainTimePrototypeMillisecond,
    Builtin::kTemporalPlainTimePrototypeMicrosecond,
    Builtin::kTemporalPlainTimePrototypeNanosecond,
    Builtin::kTemporalPlainTimePrototypeAdd,
    Builtin::kTemporalPlainTimePrototypeSubtract,
    Builtin::kTemporalPlainTimePrototypeWith,
    Builtin::kTemporalPlainTimePrototypeUntil,
    Builtin::kTemporalPlainTimePrototypeSince,
    Builtin::kTemporalPlainTimePrototypeRound,
    Builtin::kTemporalPlainTimePrototypeEquals,
    Builtin::kTemporalPlainTimePrototypeToPlainDateTime,
    Builtin::kTemporalPlainTimePrototypeToZonedDateTime,
    Builtin::kTemporalPlainTimePrototypeGetISOFields,
    Builtin::kTemporalPlainTimePrototypeToString,
    Builtin::kTemporalPlainTimePrototypeToJSON,
    Builtin::kTemporalPlainTimePrototypeToLocaleString,
    Builtin::kTemporalPlainTimePrototypeValueOf,
    Builtin::kTemporalPlainDateTimeConstructor,
    Builtin::kTemporalPlainDateTimeFrom,
    Builtin::kTemporalPlainDateTimeCompare,
    Builtin::kTemporalPlainDateTimePrototypeCalendar,
    Builtin::kTemporalPlainDateTimePrototypeYear,
    Builtin::kTemporalPlainDateTimePrototypeMonth,
    Builtin::kTemporalPlainDateTimePrototypeMonthCode,
    Builtin::kTemporalPlainDateTimePrototypeDay,
    Builtin::kTemporalPlainDateTimePrototypeHour,
    Builtin::kTemporalPlainDateTimePrototypeMinute,
    Builtin::kTemporalPlainDateTimePrototypeSecond,
    Builtin::kTemporalPlainDateTimePrototypeMillisecond,
    Builtin::kTemporalPlainDateTimePrototypeMicrosecond,
    Builtin::kTemporalPlainDateTimePrototypeNanosecond,
    Builtin::kTemporalPlainDateTimePrototypeDayOfWeek,
    Builtin::kTemporalPlainDateTimePrototypeDayOfYear,
    Builtin::kTemporalPlainDateTimePrototypeWeekOfYear,
    Builtin::kTemporalPlainDateTimePrototypeDaysInWeek,
    Builtin::kTemporalPlainDateTimePrototypeDaysInMonth,
    Builtin::kTemporalPlainDateTimePrototypeDaysInYear,
    Builtin::kTemporalPlainDateTimePrototypeMonthsInYear,
    Builtin::kTemporalPlainDateTimePrototypeInLeapYear,
    Builtin::kTemporalPlainDateTimePrototypeWith,
    Builtin::kTemporalPlainDateTimePrototypeWithPlainTime,
    Builtin::kTemporalPlainDateTimePrototypeWithPlainDate,
    Builtin::kTemporalPlainDateTimePrototypeWithCalendar,
    Builtin::kTemporalPlainDateTimePrototypeAdd,
    Builtin::kTemporalPlainDateTimePrototypeSubtract,
    Builtin::kTemporalPlainDateTimePrototypeUntil,
    Builtin::kTemporalPlainDateTimePrototypeSince,
    Builtin::kTemporalPlainDateTimePrototypeRound,
    Builtin::kTemporalPlainDateTimePrototypeEquals,
    Builtin::kTemporalPlainDateTimePrototypeToString,
    Builtin::kTemporalPlainDateTimePrototypeToJSON,
    Builtin::kTemporalPlainDateTimePrototypeToLocaleString,
    Builtin::kTemporalPlainDateTimePrototypeValueOf,
    Builtin::kTemporalPlainDateTimePrototypeToZonedDateTime,
    Builtin::kTemporalPlainDateTimePrototypeToPlainDate,
    Builtin::kTemporalPlainDateTimePrototypeToPlainYearMonth,
    Builtin::kTemporalPlainDateTimePrototypeToPlainMonthDay,
    Builtin::kTemporalPlainDateTimePrototypeToPlainTime,
    Builtin::kTemporalPlainDateTimePrototypeGetISOFields,
    Builtin::kTemporalZonedDateTimeConstructor,
    Builtin::kTemporalZonedDateTimeFrom,
    Builtin::kTemporalZonedDateTimeCompare,
    Builtin::kTemporalZonedDateTimePrototypeCalendar,
    Builtin::kTemporalZonedDateTimePrototypeTimeZone,
    Builtin::kTemporalZonedDateTimePrototypeYear,
    Builtin::kTemporalZonedDateTimePrototypeMonth,
    Builtin::kTemporalZonedDateTimePrototypeMonthCode,
    Builtin::kTemporalZonedDateTimePrototypeDay,
    Builtin::kTemporalZonedDateTimePrototypeHour,
    Builtin::kTemporalZonedDateTimePrototypeMinute,
    Builtin::kTemporalZonedDateTimePrototypeSecond,
    Builtin::kTemporalZonedDateTimePrototypeMillisecond,
    Builtin::kTemporalZonedDateTimePrototypeMicrosecond,
    Builtin::kTemporalZonedDateTimePrototypeNanosecond,
    Builtin::kTemporalZonedDateTimePrototypeEpochSeconds,
    Builtin::kTemporalZonedDateTimePrototypeEpochMilliseconds,
    Builtin::kTemporalZonedDateTimePrototypeEpochMicroseconds,
    Builtin::kTemporalZonedDateTimePrototypeEpochNanoseconds,
    Builtin::kTemporalZonedDateTimePrototypeDayOfWeek,
    Builtin::kTemporalZonedDateTimePrototypeDayOfYear,
    Builtin::kTemporalZonedDateTimePrototypeWeekOfYear,
    Builtin::kTemporalZonedDateTimePrototypeHoursInDay,
    Builtin::kTemporalZonedDateTimePrototypeDaysInWeek,
    Builtin::kTemporalZonedDateTimePrototypeDaysInMonth,
    Builtin::kTemporalZonedDateTimePrototypeDaysInYear,
    Builtin::kTemporalZonedDateTimePrototypeMonthsInYear,
    Builtin::kTemporalZonedDateTimePrototypeInLeapYear,
    Builtin::kTemporalZonedDateTimePrototypeOffsetNanoseconds,
    Builtin::kTemporalZonedDateTimePrototypeOffset,
    Builtin::kTemporalZonedDateTimePrototypeWith,
    Builtin::kTemporalZonedDateTimePrototypeWithPlainTime,
    Builtin::kTemporalZonedDateTimePrototypeWithPlainDate,
    Builtin::kTemporalZonedDateTimePrototypeWithTimeZone,
    Builtin::kTemporalZonedDateTimePrototypeWithCalendar,
    Builtin::kTemporalZonedDateTimePrototypeAdd,
    Builtin::kTemporalZonedDateTimePrototypeSubtract,
    Builtin::kTemporalZonedDateTimePrototypeUntil,
    Builtin::kTemporalZonedDateTimePrototypeSince,
    Builtin::kTemporalZonedDateTimePrototypeRound,
    Builtin::kTemporalZonedDateTimePrototypeEquals,
    Builtin::kTemporalZonedDateTimePrototypeToString,
    Builtin::kTemporalZonedDateTimePrototypeToJSON,
    Builtin::kTemporalZonedDateTimePrototypeToLocaleString,
    Builtin::kTemporalZonedDateTimePrototypeValueOf,
    Builtin::kTemporalZonedDateTimePrototypeStartOfDay,
    Builtin::kTemporalZonedDateTimePrototypeToInstant,
    Builtin::kTemporalZonedDateTimePrototypeToPlainDate,
    Builtin::kTemporalZonedDateTimePrototypeToPlainTime,
    Builtin::kTemporalZonedDateTimePrototypeToPlainDateTime,
    Builtin::kTemporalZonedDateTimePrototypeToPlainYearMonth,
    Builtin::kTemporalZonedDateTimePrototypeToPlainMonthDay,
    Builtin::kTemporalZonedDateTimePrototypeGetISOFields,
    Builtin::kTemporalDurationConstructor,
    Builtin::kTemporalDurationFrom,
    Builtin::kTemporalDurationCompare,
    Builtin::kTemporalDurationPrototypeYears,
    Builtin::kTemporalDurationPrototypeMonths,
    Builtin::kTemporalDurationPrototypeWeeks,
    Builtin::kTemporalDurationPrototypeDays,
    Builtin::kTemporalDurationPrototypeHours,
    Builtin::kTemporalDurationPrototypeMinutes,
    Builtin::kTemporalDurationPrototypeSeconds,
    Builtin::kTemporalDurationPrototypeMilliseconds,
    Builtin::kTemporalDurationPrototypeMicroseconds,
    Builtin::kTemporalDurationPrototypeNanoseconds,
    Builtin::kTemporalDurationPrototypeSign,
    Builtin::kTemporalDurationPrototypeBlank,
    Builtin::kTemporalDurationPrototypeWith,
    Builtin::kTemporalDurationPrototypeNegated,
    Builtin::kTemporalDurationPrototypeAbs,
    Builtin::kTemporalDurationPrototypeAdd,
    Builtin::kTemporalDurationPrototypeSubtract,
    Builtin::kTemporalDurationPrototypeRound,
    Builtin::kTemporalDurationPrototypeTotal,
    Builtin::kTemporalDurationPrototypeToString,
    Builtin::kTemporalDurationPrototypeToJSON,
    Builtin::kTemporalDurationPrototypeToLocaleString,
    Builtin::kTemporalDurationPrototypeValueOf,
    Builtin::kTemporalInstantConstructor,
    Builtin::kTemporalInstantFrom,
    Builtin::kTemporalInstantFromEpochSeconds,
    Builtin::kTemporalInstantFromEpochMilliseconds,
    Builtin::kTemporalInstantFromEpochMicroseconds,
    Builtin::kTemporalInstantFromEpochNanoseconds,
    Builtin::kTemporalInstantCompare,
    Builtin::kTemporalInstantPrototypeEpochSeconds,
    Builtin::kTemporalInstantPrototypeEpochMilliseconds,
    Builtin::kTemporalInstantPrototypeEpochMicroseconds,
    Builtin::kTemporalInstantPrototypeEpochNanoseconds,
    Builtin::kTemporalInstantPrototypeAdd,
    Builtin::kTemporalInstantPrototypeSubtract,
    Builtin::kTemporalInstantPrototypeUntil,
    Builtin::kTemporalInstantPrototypeSince,
    Builtin::kTemporalInstantPrototypeRound,
    Builtin::kTemporalInstantPrototypeEquals,
    Builtin::kTemporalInstantPrototypeToString,
    Builtin::kTemporalInstantPrototypeToJSON,
    Builtin::kTemporalInstantPrototypeToLocaleString,
    Builtin::kTemporalInstantPrototypeValueOf,
    Builtin::kTemporalInstantPrototypeToZonedDateTime,
    Builtin::kTemporalInstantPrototypeToZonedDateTimeISO,
    Builtin::kTemporalPlainYearMonthConstructor,
    Builtin::kTemporalPlainYearMonthFrom,
    Builtin::kTemporalPlainYearMonthCompare,
    Builtin::kTemporalPlainYearMonthPrototypeCalendar,
    Builtin::kTemporalPlainYearMonthPrototypeYear,
    Builtin::kTemporalPlainYearMonthPrototypeMonth,
    Builtin::kTemporalPlainYearMonthPrototypeMonthCode,
    Builtin::kTemporalPlainYearMonthPrototypeDaysInYear,
    Builtin::kTemporalPlainYearMonthPrototypeDaysInMonth,
    Builtin::kTemporalPlainYearMonthPrototypeMonthsInYear,
    Builtin::kTemporalPlainYearMonthPrototypeInLeapYear,
    Builtin::kTemporalPlainYearMonthPrototypeWith,
    Builtin::kTemporalPlainYearMonthPrototypeAdd,
    Builtin::kTemporalPlainYearMonthPrototypeSubtract,
    Builtin::kTemporalPlainYearMonthPrototypeUntil,
    Builtin::kTemporalPlainYearMonthPrototypeSince,
    Builtin::kTemporalPlainYearMonthPrototypeEquals,
    Builtin::kTemporalPlainYearMonthPrototypeToString,
    Builtin::kTemporalPlainYearMonthPrototypeToJSON,
    Builtin::kTemporalPlainYearMonthPrototypeToLocaleString,
    Builtin::kTemporalPlainYearMonthPrototypeValueOf,
    Builtin::kTemporalPlainYearMonthPrototypeToPlainDate,
    Builtin::kTemporalPlainYearMonthPrototypeGetISOFields,
    Builtin::kTemporalPlainMonthDayConstructor,
    Builtin::kTemporalPlainMonthDayFrom,
    Builtin::kTemporalPlainMonthDayPrototypeCalendar,
    Builtin::kTemporalPlainMonthDayPrototypeMonthCode,
    Builtin::kTemporalPlainMonthDayPrototypeDay,
    Builtin::kTemporalPlainMonthDayPrototypeWith,
    Builtin::kTemporalPlainMonthDayPrototypeEquals,
    Builtin::kTemporalPlainMonthDayPrototypeToString,
    Builtin::kTemporalPlainMonthDayPrototypeToJSON,
    Builtin::kTemporalPlainMonthDayPrototypeToLocaleString,
    Builtin::kTemporalPlainMonthDayPrototypeValueOf,
    Builtin::kTemporalPlainMonthDayPrototypeToPlainDate,
    Builtin::kTemporalPlainMonthDayPrototypeGetISOFields,
    Builtin::kTemporalTimeZoneConstructor,
    Builtin::kTemporalTimeZoneFrom,
    Builtin::kTemporalTimeZonePrototypeId,
    Builtin::kTemporalTimeZonePrototypeGetOffsetNanosecondsFor,
    Builtin::kTemporalTimeZonePrototypeGetOffsetStringFor,
    Builtin::kTemporalTimeZonePrototypeGetPlainDateTimeFor,
    Builtin::kTemporalTimeZonePrototypeGetInstantFor,
    Builtin::kTemporalTimeZonePrototypeGetPossibleInstantsFor,
    Builtin::kTemporalTimeZonePrototypeGetNextTransition,
    Builtin::kTemporalTimeZonePrototypeGetPreviousTransition,
    Builtin::kTemporalTimeZonePrototypeToString,
    Builtin::kTemporalTimeZonePrototypeToJSON,
    Builtin::kTemporalCalendarConstructor,
    Builtin::kTemporalCalendarFrom,
    Builtin::kTemporalCalendarPrototypeId,
    Builtin::kTemporalCalendarPrototypeDateFromFields,
    Builtin::kTemporalCalendarPrototypeYearMonthFromFields,
    Builtin::kTemporalCalendarPrototypeMonthDayFromFields,
    Builtin::kTemporalCalendarPrototypeDateAdd,
    Builtin::kTemporalCalendarPrototypeDateUntil,
    Builtin::kTemporalCalendarPrototypeYear,
    Builtin::kTemporalCalendarPrototypeMonth,
    Builtin::kTemporalCalendarPrototypeMonthCode,
    Builtin::kTemporalCalendarPrototypeDay,
    Builtin::kTemporalCalendarPrototypeDayOfWeek,
    Builtin::kTemporalCalendarPrototypeDayOfYear,
    Builtin::kTemporalCalendarPrototypeWeekOfYear,
    Builtin::kTemporalCalendarPrototypeDaysInWeek,
    Builtin::kTemporalCalendarPrototypeDaysInMonth,
    Builtin::kTemporalCalendarPrototypeDaysInYear,
    Builtin::kTemporalCalendarPrototypeMonthsInYear,
    Builtin::kTemporalCalendarPrototypeInLeapYear,
    Builtin::kTemporalCalendarPrototypeFields,
    Builtin::kTemporalCalendarPrototypeMergeFields,
    Builtin::kTemporalCalendarPrototypeToString,
    Builtin::kTemporalCalendarPrototypeToJSON,
    Builtin::kDatePrototypeToTemporalInstant,
    Builtin::kStringFixedArrayFromIterable,
    Builtin::kTemporalInstantFixedArrayFromIterable,
    Builtin::kAggregateErrorConstructor,
    Builtin::kArrayPrototypeAt,
    Builtin::kArrayPrototypeCopyWithin,
    Builtin::kArrayEveryLoopEagerDeoptContinuation,
    Builtin::kArrayEveryLoopLazyDeoptContinuation,
    Builtin::kArrayEveryLoopContinuation,
    Builtin::kArrayFilterLoopEagerDeoptContinuation,
    Builtin::kArrayFindLoopEagerDeoptContinuation,
    Builtin::kArrayFindLoopLazyDeoptContinuation,
    Builtin::kArrayFindLoopAfterCallbackLazyDeoptContinuation,
    Builtin::kArrayFindLoopContinuation,
    Builtin::kArrayFindIndexLoopEagerDeoptContinuation,
    Builtin::kArrayFindIndexLoopLazyDeoptContinuation,
    Builtin::kArrayFindIndexLoopAfterCallbackLazyDeoptContinuation,
    Builtin::kArrayFindIndexLoopContinuation,
    Builtin::kArrayPrototypeFindIndex,
    Builtin::kArrayFindLastLoopContinuation,
    Builtin::kArrayPrototypeFindLast,
    Builtin::kArrayFindLastIndexLoopContinuation,
    Builtin::kArrayPrototypeFindLastIndex,
    Builtin::kArrayForEachLoopEagerDeoptContinuation,
    Builtin::kLoadJoinElement_DictionaryElements_0,
    Builtin::kConvertToLocaleString,
    Builtin::kArrayPrototypeToLocaleString,
    Builtin::kTypedArrayPrototypeJoin,
    Builtin::kTypedArrayPrototypeToLocaleString,
    Builtin::kArrayMapPreLoopLazyDeoptContinuation,
    Builtin::kArrayMapLoopEagerDeoptContinuation,
    Builtin::kArrayOf,
    Builtin::kArrayReduceRightPreLoopEagerDeoptContinuation,
    Builtin::kArrayReduceRightLoopEagerDeoptContinuation,
    Builtin::kArrayReduceRightLoopLazyDeoptContinuation,
    Builtin::kArrayReduceRightLoopContinuation,
    Builtin::kArrayReduceRight,
    Builtin::kArrayReducePreLoopEagerDeoptContinuation,
    Builtin::kArrayReduceLoopEagerDeoptContinuation,
    Builtin::kArraySomeLoopEagerDeoptContinuation,
    Builtin::kArraySomeLoopLazyDeoptContinuation,
    Builtin::kArraySomeLoopContinuation,
    Builtin::kGenericArrayToReversed,
    Builtin::kArrayPrototypeToReversed,
    Builtin::kArrayTimSortIntoCopy,
    Builtin::kArrayPrototypeToSorted,
    Builtin::kArrayPrototypeToSpliced,
    Builtin::kGenericArrayWith,
    Builtin::kArrayPrototypeWith,
    Builtin::kArrayBufferPrototypeGetMaxByteLength,
    Builtin::kArrayBufferPrototypeGetResizable,
    Builtin::kSharedArrayBufferPrototypeGetMaxByteLength,
    Builtin::kSharedArrayBufferPrototypeGetGrowable,
    Builtin::kCheckSameObject,
    Builtin::kBooleanPrototypeValueOf,
    Builtin::kBigIntAddNoThrow,
    Builtin::kBigIntAdd,
    Builtin::kBigIntSubtractNoThrow,
    Builtin::kBigIntSubtract,
    Builtin::kBigIntMultiplyNoThrow,
    Builtin::kBigIntMultiply,
    Builtin::kBigIntDivideNoThrow,
    Builtin::kBigIntDivide,
    Builtin::kBigIntModulusNoThrow,
    Builtin::kBigIntModulus,
    Builtin::kBigIntBitwiseAndNoThrow,
    Builtin::kBigIntBitwiseAnd,
    Builtin::kBigIntBitwiseOrNoThrow,
    Builtin::kBigIntBitwiseOr,
    Builtin::kBigIntBitwiseXorNoThrow,
    Builtin::kBigIntBitwiseXor,
    Builtin::kBigIntShiftLeftNoThrow,
    Builtin::kBigIntShiftLeft,
    Builtin::kBigIntShiftRightNoThrow,
    Builtin::kBigIntShiftRight,
    Builtin::kBigIntUnaryMinus,
    Builtin::kStringToList,
    Builtin::kFastNewFunctionContextEval,
    Builtin::kGenericLazyDeoptContinuation,
    Builtin::kFastConsoleAssert,
    Builtin::kDataViewPrototypeGetBuffer,
    Builtin::kDataViewPrototypeGetByteOffset,
    Builtin::kDataViewPrototypeGetUint8,
    Builtin::kDataViewPrototypeGetInt8,
    Builtin::kDataViewPrototypeGetUint16,
    Builtin::kDataViewPrototypeGetInt16,
    Builtin::kDataViewPrototypeGetUint32,
    Builtin::kDataViewPrototypeGetInt32,
    Builtin::kDataViewPrototypeGetFloat32,
    Builtin::kDataViewPrototypeGetBigUint64,
    Builtin::kDataViewPrototypeGetBigInt64,
    Builtin::kDataViewPrototypeSetUint8,
    Builtin::kDataViewPrototypeSetInt8,
    Builtin::kDataViewPrototypeSetUint16,
    Builtin::kDataViewPrototypeSetInt16,
    Builtin::kDataViewPrototypeSetInt32,
    Builtin::kDataViewPrototypeSetFloat32,
    Builtin::kDataViewPrototypeSetBigUint64,
    Builtin::kDataViewPrototypeSetBigInt64,
    Builtin::kFinalizationRegistryConstructor,
    Builtin::kFinalizationRegistryRegister,
    Builtin::kFinalizationRegistryPrototypeCleanupSome,
    Builtin::kIncBlockCounter,
    Builtin::kGetTemplateObject,
    Builtin::kGetImportMetaObjectBaseline,
    Builtin::kCreateAsyncFromSyncIteratorBaseline,
    Builtin::kMathTrunc,
    Builtin::kMathAcos,
    Builtin::kMathAcosh,
    Builtin::kMathAsinh,
    Builtin::kMathAtan,
    Builtin::kMathAtanh,
    Builtin::kMathCbrt,
    Builtin::kMathClz32,
    Builtin::kMathCosh,
    Builtin::kMathExpm1,
    Builtin::kMathLog1p,
    Builtin::kMathLog10,
    Builtin::kMathLog2,
    Builtin::kMathSinh,
    Builtin::kMathHypot,
    Builtin::kNumberIsFinite,
    Builtin::kNumberIsSafeInteger,
    Builtin::kExponentiate,
    Builtin::kNegate,
    Builtin::kBitwiseNot,
    Builtin::kDecrement,
    Builtin::kIncrement,
    Builtin::kShiftLeft,
    Builtin::kShiftRight,
    Builtin::kShiftRightLogical,
    Builtin::kBitwiseAnd,
    Builtin::kBitwiseOr,
    Builtin::kBitwiseXor,
    Builtin::kLessThan,
    Builtin::kLessThanOrEqual,
    Builtin::kGreaterThan,
    Builtin::kGreaterThanOrEqual,
    Builtin::kEqual,
    Builtin::kStrictEqual,
    Builtin::kObjectFromEntries,
    Builtin::kObjectPrototypeToLocaleString,
    Builtin::kRejectPromise,
    Builtin::kPromiseCapabilityDefaultReject,
    Builtin::kPromiseReject,
    Builtin::kPromiseGetCapabilitiesExecutor,
    Builtin::kPromiseConstructorLazyDeoptContinuation,
    Builtin::kPromiseAllSettled,
    Builtin::kPromiseAllSettledResolveElementClosure,
    Builtin::kPromiseAllSettledRejectElementClosure,
    Builtin::kPromiseAnyRejectElementClosure,
    Builtin::kPromiseAny,
    Builtin::kPromiseValueThunkFinally,
    Builtin::kPromiseThrowerFinally,
    Builtin::kPromiseCatchFinally,
    Builtin::kPromiseThenFinally,
    Builtin::kPromisePrototypeFinally,
    Builtin::kPromiseRace,
    Builtin::kPromiseRejectReactionJob,
    Builtin::kProxyDeleteProperty,
    Builtin::kProxyGetPrototypeOf,
    Builtin::kProxyHasProperty,
    Builtin::kProxyRevocable,
    Builtin::kProxyRevoke,
    Builtin::kProxySetProperty,
    Builtin::kProxySetPrototypeOf,
    Builtin::kReflectIsExtensible,
    Builtin::kReflectPreventExtensions,
    Builtin::kReflectGetPrototypeOf,
    Builtin::kReflectSetPrototypeOf,
    Builtin::kReflectDeleteProperty,
    Builtin::kRegExpPrototypeExecSlow,
    Builtin::kRegExpPrototypeMatchAll,
    Builtin::kRegExpStringIteratorPrototypeNext,
    Builtin::kRegExpPrototypeMatch,
    Builtin::kRegExpPrototypeSearch,
    Builtin::kRegExpPrototypeSplit,
    Builtin::kRegExpPrototypeLinearGetter,
    Builtin::kRegExpPrototypeUnicodeSetsGetter,
    Builtin::kStringPrototypeAt,
    Builtin::kCreateHTML,
    Builtin::kStringPrototypeAnchor,
    Builtin::kStringPrototypeBig,
    Builtin::kStringPrototypeBlink,
    Builtin::kStringPrototypeBold,
    Builtin::kStringPrototypeFontcolor,
    Builtin::kStringPrototypeFontsize,
    Builtin::kStringPrototypeFixed,
    Builtin::kStringPrototypeItalics,
    Builtin::kStringPrototypeLink,
    Builtin::kStringPrototypeSmall,
    Builtin::kStringPrototypeStrike,
    Builtin::kStringPrototypeSub,
    Builtin::kStringPrototypeSup,
    Builtin::kStringPrototypePadStart,
    Builtin::kStringPrototypePadEnd,
    Builtin::kStringPrototypeRepeat,
    Builtin::kStringPrototypeReplaceAll,
    Builtin::kStringPrototypeTrimStart,
    Builtin::kStringPrototypeTrimEnd,
    Builtin::kSymbolPrototypeDescriptionGetter,
    Builtin::kSymbolPrototypeToPrimitive,
    Builtin::kSymbolPrototypeValueOf,
    Builtin::kTypedArrayPrototypeAt,
    Builtin::kTypedArrayPrototypeEvery,
    Builtin::kTypedArrayPrototypeEntries,
    Builtin::kTypedArrayPrototypeFilter,
    Builtin::kTypedArrayPrototypeFind,
    Builtin::kTypedArrayPrototypeFindIndex,
    Builtin::kTypedArrayPrototypeFindLast,
    Builtin::kTypedArrayPrototypeFindLastIndex,
    Builtin::kTypedArrayPrototypeForEach,
    Builtin::kTypedArrayPrototypeKeys,
    Builtin::kTypedArrayOf,
    Builtin::kTypedArrayPrototypeReduce,
    Builtin::kTypedArrayPrototypeReduceRight,
    Builtin::kTypedArrayPrototypeSlice,
    Builtin::kTypedArrayPrototypeSome,
    Builtin::kTypedArrayMergeSort,
    Builtin::kTypedArrayPrototypeSort,
    Builtin::kTypedArrayPrototypeToReversed,
    Builtin::kTypedArrayPrototypeToSorted,
    Builtin::kTypedArrayPrototypeValues,
    Builtin::kTypedArrayPrototypeWith,
    Builtin::kWeakRefConstructor,
    Builtin::kWeakRefDeref,
    Builtin::kTestTurbofanType,
    Builtin::kCheckTurbofanType,
    Builtin::kGenericBuiltinTest_JSAny_0,
    Builtin::kTestHelperPlus1,
    Builtin::kTestHelperPlus2,
    Builtin::kNewSmiBox,
    Builtin::kReturnTwoValues,
    Builtin::kLoad_FastDoubleElements_0,
    Builtin::kStore_FastDoubleElements_0,
    Builtin::kDelete_FastSmiElements_0,
    Builtin::kDelete_FastObjectElements_0,
    Builtin::kDelete_FastDoubleElements_0,
    Builtin::kCanUseSameAccessor_GenericElementsAccessor_0,
    Builtin::kWasmFuncRefToJS,
    Builtin::kWasmTaggedToFloat64,
    Builtin::kWasmMemoryGrow,
    Builtin::kWasmTableInit,
    Builtin::kWasmTableCopy,
    Builtin::kWasmTableFill,
    Builtin::kWasmTableGrow,
    Builtin::kWasmTableGet,
    Builtin::kWasmTableSet,
    Builtin::kWasmTableGetFuncRef,
    Builtin::kWasmTableSetFuncRef,
    Builtin::kWasmRefFunc,
    Builtin::kWasmAllocateFixedArray,
    Builtin::kWasmThrow,
    Builtin::kWasmRethrow,
    Builtin::kWasmRethrowExplicitContext,
    Builtin::kWasmStackOverflow,
    Builtin::kWasmTraceMemory,
    Builtin::kWasmTraceEnter,
    Builtin::kWasmTraceExit,
    Builtin::kWasmAllocateJSArray,
    Builtin::kWasmAllocateStructWithRtt,
    Builtin::kWasmAllocateArray_Uninitialized,
    Builtin::kWasmArrayNewSegment,
    Builtin::kWasmArrayCopyWithChecks,
    Builtin::kWasmArrayCopy,
    Builtin::kWasmAllocateObjectWrapper,
    Builtin::kWasmSubtypeCheck,
    Builtin::kWasmInt32ToNumber,
    Builtin::kWasmUint32ToNumber,
    Builtin::kUintPtr53ToNumber,
    Builtin::kWasmAtomicNotify,
    Builtin::kWasmI32AtomicWait,
    Builtin::kWasmI64AtomicWait,
    Builtin::kCallRefIC,
    Builtin::kWasmGetOwnProperty,
    Builtin::kWasmTrap,
    Builtin::kThrowWasmTrapUnreachable,
    Builtin::kThrowWasmTrapMemOutOfBounds,
    Builtin::kThrowWasmTrapUnalignedAccess,
    Builtin::kThrowWasmTrapDivByZero,
    Builtin::kThrowWasmTrapDivUnrepresentable,
    Builtin::kThrowWasmTrapRemByZero,
    Builtin::kThrowWasmTrapFloatUnrepresentable,
    Builtin::kThrowWasmTrapFuncSigMismatch,
    Builtin::kThrowWasmTrapDataSegmentOutOfBounds,
    Builtin::kThrowWasmTrapElementSegmentOutOfBounds,
    Builtin::kThrowWasmTrapTableOutOfBounds,
    Builtin::kThrowWasmTrapRethrowNull,
    Builtin::kThrowWasmTrapNullDereference,
    Builtin::kThrowWasmTrapIllegalCast,
    Builtin::kThrowWasmTrapArrayOutOfBounds,
    Builtin::kThrowWasmTrapArrayTooLarge,
    Builtin::kExperimentalWasmConvertArrayToString,
    Builtin::kExperimentalWasmConvertStringToArray,
    Builtin::kWasmStringNewWtf8,
    Builtin::kWasmStringNewWtf8Array,
    Builtin::kWasmStringNewWtf16,
    Builtin::kWasmStringNewWtf16Array,
    Builtin::kWasmStringConst,
    Builtin::kWasmStringMeasureUtf8,
    Builtin::kWasmStringMeasureWtf8,
    Builtin::kWasmStringEncodeWtf8,
    Builtin::kWasmStringEncodeWtf8Array,
    Builtin::kWasmStringEncodeWtf16,
    Builtin::kWasmStringEncodeWtf16Array,
    Builtin::kWasmStringConcat,
    Builtin::kWasmStringEqual,
    Builtin::kWasmStringIsUSVSequence,
    Builtin::kWasmStringAsWtf8,
    Builtin::kWasmStringViewWtf8Advance,
    Builtin::kWasmStringViewWtf8Encode,
    Builtin::kWasmStringViewWtf8Slice,
    Builtin::kWasmStringViewWtf16GetCodeUnit,
    Builtin::kWasmStringViewWtf16Encode,
    Builtin::kWasmStringViewWtf16Slice,
    Builtin::kWasmStringAsIter,
    Builtin::kWasmStringViewIterNext,
    Builtin::kWasmStringViewIterAdvance,
    Builtin::kWasmStringViewIterRewind,
    Builtin::kWasmStringViewIterSlice,
    Builtin::kWasmExternInternalize,
    Builtin::kLoadJoinElement_GenericElementsAccessor_0,
    Builtin::kLoadJoinTypedElement_Int32Elements_0,
    Builtin::kLoadJoinTypedElement_Float32Elements_0,
    Builtin::kLoadJoinTypedElement_Float64Elements_0,
    Builtin::kLoadJoinTypedElement_Uint8ClampedElements_0,
    Builtin::kLoadJoinTypedElement_BigUint64Elements_0,
    Builtin::kLoadJoinTypedElement_BigInt64Elements_0,
    Builtin::kLoadJoinTypedElement_Uint8Elements_0,
    Builtin::kLoadJoinTypedElement_Int8Elements_0,
    Builtin::kLoadJoinTypedElement_Uint16Elements_0,
    Builtin::kLoadJoinTypedElement_Int16Elements_0,
    Builtin::kLoadJoinTypedElement_Uint32Elements_0,
    Builtin::kGenericBuiltinTest_Smi_0,
    Builtin::kCanUseSameAccessor_FastDoubleElements_0,
    Builtin::kLoadNoHasPropertyCheck_GenericElementsAccessor_0,
    Builtin::kLoad_GenericElementsAccessor_0,
    Builtin::kStore_GenericElementsAccessor_0,
    Builtin::kDelete_GenericElementsAccessor_0,
    Builtin::kLoadTypedElement_Int32Elements_0,
    Builtin::kStoreTypedElementNumeric_Int32Elements_0,
    Builtin::kStoreTypedElementJSAny_Int32Elements_0,
    Builtin::kLoadTypedElement_Float32Elements_0,
    Builtin::kStoreTypedElementNumeric_Float32Elements_0,
    Builtin::kStoreTypedElementJSAny_Float32Elements_0,
    Builtin::kLoadTypedElement_Float64Elements_0,
    Builtin::kStoreTypedElementNumeric_Float64Elements_0,
    Builtin::kStoreTypedElementJSAny_Float64Elements_0,
    Builtin::kLoadTypedElement_Uint8ClampedElements_0,
    Builtin::kStoreTypedElementNumeric_Uint8ClampedElements_0,
    Builtin::kStoreTypedElementJSAny_Uint8ClampedElements_0,
    Builtin::kLoadTypedElement_BigUint64Elements_0,
    Builtin::kStoreTypedElementNumeric_BigUint64Elements_0,
    Builtin::kStoreTypedElementJSAny_BigUint64Elements_0,
    Builtin::kLoadTypedElement_BigInt64Elements_0,
    Builtin::kStoreTypedElementNumeric_BigInt64Elements_0,
    Builtin::kStoreTypedElementJSAny_BigInt64Elements_0,
    Builtin::kLoadTypedElement_Uint8Elements_0,
    Builtin::kStoreTypedElementNumeric_Uint8Elements_0,
    Builtin::kStoreTypedElementJSAny_Uint8Elements_0,
    Builtin::kLoadTypedElement_Int8Elements_0,
    Builtin::kStoreTypedElementNumeric_Int8Elements_0,
    Builtin::kStoreTypedElementJSAny_Int8Elements_0,
    Builtin::kLoadTypedElement_Uint16Elements_0,
    Builtin::kStoreTypedElementNumeric_Uint16Elements_0,
    Builtin::kStoreTypedElementJSAny_Uint16Elements_0,
    Builtin::kLoadTypedElement_Int16Elements_0,
    Builtin::kStoreTypedElementNumeric_Int16Elements_0,
    Builtin::kStoreTypedElementJSAny_Int16Elements_0,
    Builtin::kLoadTypedElement_Uint32Elements_0,
    Builtin::kStoreTypedElementNumeric_Uint32Elements_0,
    Builtin::kStoreTypedElementJSAny_Uint32Elements_0,
    Builtin::kCollatorConstructor,
    Builtin::kCollatorInternalCompare,
    Builtin::kCollatorPrototypeCompare,
    Builtin::kCollatorSupportedLocalesOf,
    Builtin::kCollatorPrototypeResolvedOptions,
    Builtin::kDatePrototypeToLocaleDateString,
    Builtin::kDatePrototypeToLocaleString,
    Builtin::kDatePrototypeToLocaleTimeString,
    Builtin::kDateTimeFormatConstructor,
    Builtin::kDateTimeFormatInternalFormat,
    Builtin::kDateTimeFormatPrototypeFormat,
    Builtin::kDateTimeFormatPrototypeFormatRange,
    Builtin::kDateTimeFormatPrototypeFormatRangeToParts,
    Builtin::kDateTimeFormatPrototypeFormatToParts,
    Builtin::kDateTimeFormatPrototypeResolvedOptions,
    Builtin::kDateTimeFormatSupportedLocalesOf,
    Builtin::kDisplayNamesConstructor,
    Builtin::kDisplayNamesPrototypeOf,
    Builtin::kDisplayNamesPrototypeResolvedOptions,
    Builtin::kDisplayNamesSupportedLocalesOf,
    Builtin::kDurationFormatConstructor,
    Builtin::kDurationFormatPrototypeFormat,
    Builtin::kDurationFormatPrototypeFormatToParts,
    Builtin::kDurationFormatPrototypeResolvedOptions,
    Builtin::kDurationFormatSupportedLocalesOf,
    Builtin::kIntlGetCanonicalLocales,
    Builtin::kIntlSupportedValuesOf,
    Builtin::kListFormatConstructor,
    Builtin::kListFormatPrototypeFormat,
    Builtin::kListFormatPrototypeFormatToParts,
    Builtin::kListFormatPrototypeResolvedOptions,
    Builtin::kListFormatSupportedLocalesOf,
    Builtin::kLocaleConstructor,
    Builtin::kLocalePrototypeBaseName,
    Builtin::kLocalePrototypeCalendar,
    Builtin::kLocalePrototypeCalendars,
    Builtin::kLocalePrototypeCaseFirst,
    Builtin::kLocalePrototypeCollation,
    Builtin::kLocalePrototypeCollations,
    Builtin::kLocalePrototypeHourCycle,
    Builtin::kLocalePrototypeHourCycles,
    Builtin::kLocalePrototypeLanguage,
    Builtin::kLocalePrototypeMaximize,
    Builtin::kLocalePrototypeMinimize,
    Builtin::kLocalePrototypeNumeric,
    Builtin::kLocalePrototypeNumberingSystem,
    Builtin::kLocalePrototypeNumberingSystems,
    Builtin::kLocalePrototypeRegion,
    Builtin::kLocalePrototypeScript,
    Builtin::kLocalePrototypeTextInfo,
    Builtin::kLocalePrototypeTimeZones,
    Builtin::kLocalePrototypeToString,
    Builtin::kLocalePrototypeWeekInfo,
    Builtin::kNumberFormatConstructor,
    Builtin::kNumberFormatInternalFormatNumber,
    Builtin::kNumberFormatPrototypeFormatNumber,
    Builtin::kNumberFormatPrototypeFormatRange,
    Builtin::kNumberFormatPrototypeFormatRangeToParts,
    Builtin::kNumberFormatPrototypeFormatToParts,
    Builtin::kNumberFormatPrototypeResolvedOptions,
    Builtin::kNumberFormatSupportedLocalesOf,
    Builtin::kPluralRulesConstructor,
    Builtin::kPluralRulesPrototypeResolvedOptions,
    Builtin::kPluralRulesPrototypeSelect,
    Builtin::kPluralRulesPrototypeSelectRange,
    Builtin::kPluralRulesSupportedLocalesOf,
    Builtin::kRelativeTimeFormatConstructor,
    Builtin::kRelativeTimeFormatPrototypeFormat,
    Builtin::kRelativeTimeFormatPrototypeFormatToParts,
    Builtin::kRelativeTimeFormatPrototypeResolvedOptions,
    Builtin::kRelativeTimeFormatSupportedLocalesOf,
    Builtin::kSegmenterConstructor,
    Builtin::kSegmenterPrototypeResolvedOptions,
    Builtin::kSegmenterPrototypeSegment,
    Builtin::kSegmenterSupportedLocalesOf,
    Builtin::kSegmentIteratorPrototypeNext,
    Builtin::kSegmentsPrototypeContaining,
    Builtin::kSegmentsPrototypeIterator,
    Builtin::kStringPrototypeNormalizeIntl,
    Builtin::kStringPrototypeToLocaleLowerCase,
    Builtin::kStringPrototypeToLocaleUpperCase,
    Builtin::kStringPrototypeToUpperCaseIntl,
    Builtin::kTemporalCalendarPrototypeEra,
    Builtin::kTemporalCalendarPrototypeEraYear,
    Builtin::kTemporalPlainDatePrototypeEra,
    Builtin::kTemporalPlainDatePrototypeEraYear,
    Builtin::kTemporalPlainDateTimePrototypeEra,
    Builtin::kTemporalPlainDateTimePrototypeEraYear,
    Builtin::kTemporalPlainYearMonthPrototypeEra,
    Builtin::kTemporalPlainYearMonthPrototypeEraYear,
    Builtin::kTemporalZonedDateTimePrototypeEra,
    Builtin::kTemporalZonedDateTimePrototypeEraYear,
    Builtin::kV8BreakIteratorConstructor,
    Builtin::kV8BreakIteratorInternalAdoptText,
    Builtin::kV8BreakIteratorInternalBreakType,
    Builtin::kV8BreakIteratorInternalCurrent,
    Builtin::kV8BreakIteratorInternalFirst,
    Builtin::kV8BreakIteratorInternalNext,
    Builtin::kV8BreakIteratorPrototypeAdoptText,
    Builtin::kV8BreakIteratorPrototypeBreakType,
    Builtin::kV8BreakIteratorPrototypeCurrent,
    Builtin::kV8BreakIteratorPrototypeFirst,
    Builtin::kV8BreakIteratorPrototypeNext,
    Builtin::kV8BreakIteratorPrototypeResolvedOptions,
    Builtin::kV8BreakIteratorSupportedLocalesOf,
    Builtin::kWideHandler,
    Builtin::kExtraWideHandler,
    Builtin::kDebugBreakWideHandler,
    Builtin::kDebugBreakExtraWideHandler,
    Builtin::kDebugBreak0Handler,
    Builtin::kDebugBreak1Handler,
    Builtin::kDebugBreak2Handler,
    Builtin::kDebugBreak3Handler,
    Builtin::kDebugBreak4Handler,
    Builtin::kDebugBreak5Handler,
    Builtin::kDebugBreak6Handler,
    Builtin::kLdarHandler,
    Builtin::kLdaZeroHandler,
    Builtin::kLdaSmiHandler,
    Builtin::kLdaUndefinedHandler,
    Builtin::kLdaNullHandler,
    Builtin::kLdaTheHoleHandler,
    Builtin::kLdaTrueHandler,
    Builtin::kLdaFalseHandler,
    Builtin::kLdaConstantHandler,
    Builtin::kLdaContextSlotHandler,
    Builtin::kLdaImmutableContextSlotHandler,
    Builtin::kLdaCurrentContextSlotHandler,
    Builtin::kLdaImmutableCurrentContextSlotHandler,
    Builtin::kStarHandler,
    Builtin::kMovHandler,
    Builtin::kPushContextHandler,
    Builtin::kPopContextHandler,
    Builtin::kTestReferenceEqualHandler,
    Builtin::kTestUndetectableHandler,
    Builtin::kTestNullHandler,
    Builtin::kTestUndefinedHandler,
    Builtin::kTestTypeOfHandler,
    Builtin::kLdaGlobalHandler,
    Builtin::kLdaGlobalInsideTypeofHandler,
    Builtin::kStaGlobalHandler,
    Builtin::kStaContextSlotHandler,
    Builtin::kStaCurrentContextSlotHandler,
    Builtin::kLdaLookupSlotHandler,
    Builtin::kLdaLookupContextSlotHandler,
    Builtin::kLdaLookupGlobalSlotHandler,
    Builtin::kLdaLookupSlotInsideTypeofHandler,
    Builtin::kLdaLookupContextSlotInsideTypeofHandler,
    Builtin::kLdaLookupGlobalSlotInsideTypeofHandler,
    Builtin::kStaLookupSlotHandler,
    Builtin::kGetNamedPropertyHandler,
    Builtin::kGetNamedPropertyFromSuperHandler,
    Builtin::kGetKeyedPropertyHandler,
    Builtin::kLdaModuleVariableHandler,
    Builtin::kStaModuleVariableHandler,
    Builtin::kSetNamedPropertyHandler,
    Builtin::kDefineNamedOwnPropertyHandler,
    Builtin::kSetKeyedPropertyHandler,
    Builtin::kDefineKeyedOwnPropertyHandler,
    Builtin::kStaInArrayLiteralHandler,
    Builtin::kDefineKeyedOwnPropertyInLiteralHandler,
    Builtin::kAddHandler,
    Builtin::kSubHandler,
    Builtin::kMulHandler,
    Builtin::kDivHandler,
    Builtin::kModHandler,
    Builtin::kExpHandler,
    Builtin::kBitwiseOrHandler,
    Builtin::kBitwiseXorHandler,
    Builtin::kBitwiseAndHandler,
    Builtin::kShiftLeftHandler,
    Builtin::kShiftRightHandler,
    Builtin::kShiftRightLogicalHandler,
    Builtin::kAddSmiHandler,
    Builtin::kSubSmiHandler,
    Builtin::kMulSmiHandler,
    Builtin::kDivSmiHandler,
    Builtin::kModSmiHandler,
    Builtin::kExpSmiHandler,
    Builtin::kBitwiseOrSmiHandler,
    Builtin::kBitwiseXorSmiHandler,
    Builtin::kBitwiseAndSmiHandler,
    Builtin::kShiftLeftSmiHandler,
    Builtin::kShiftRightSmiHandler,
    Builtin::kShiftRightLogicalSmiHandler,
    Builtin::kIncHandler,
    Builtin::kDecHandler,
    Builtin::kNegateHandler,
    Builtin::kBitwiseNotHandler,
    Builtin::kToBooleanLogicalNotHandler,
    Builtin::kLogicalNotHandler,
    Builtin::kTypeOfHandler,
    Builtin::kDeletePropertyStrictHandler,
    Builtin::kDeletePropertySloppyHandler,
    Builtin::kGetSuperConstructorHandler,
    Builtin::kFindNonDefaultConstructorOrConstructHandler,
    Builtin::kCallAnyReceiverHandler,
    Builtin::kCallPropertyHandler,
    Builtin::kCallProperty0Handler,
    Builtin::kCallProperty1Handler,
    Builtin::kCallProperty2Handler,
    Builtin::kCallUndefinedReceiverHandler,
    Builtin::kCallUndefinedReceiver0Handler,
    Builtin::kCallUndefinedReceiver1Handler,
    Builtin::kCallUndefinedReceiver2Handler,
    Builtin::kCallWithSpreadHandler,
    Builtin::kCallRuntimeHandler,
    Builtin::kCallRuntimeForPairHandler,
    Builtin::kCallJSRuntimeHandler,
    Builtin::kInvokeIntrinsicHandler,
    Builtin::kConstructHandler,
    Builtin::kConstructWithSpreadHandler,
    Builtin::kTestEqualHandler,
    Builtin::kTestEqualStrictHandler,
    Builtin::kTestLessThanHandler,
    Builtin::kTestGreaterThanHandler,
    Builtin::kTestLessThanOrEqualHandler,
    Builtin::kTestGreaterThanOrEqualHandler,
    Builtin::kTestInstanceOfHandler,
    Builtin::kTestInHandler,
    Builtin::kToNameHandler,
    Builtin::kToNumberHandler,
    Builtin::kToNumericHandler,
    Builtin::kToObjectHandler,
    Builtin::kToStringHandler,
    Builtin::kCreateRegExpLiteralHandler,
    Builtin::kCreateArrayLiteralHandler,
    Builtin::kCreateArrayFromIterableHandler,
    Builtin::kCreateEmptyArrayLiteralHandler,
    Builtin::kCreateObjectLiteralHandler,
    Builtin::kCreateEmptyObjectLiteralHandler,
    Builtin::kCloneObjectHandler,
    Builtin::kGetTemplateObjectHandler,
    Builtin::kCreateClosureHandler,
    Builtin::kCreateBlockContextHandler,
    Builtin::kCreateCatchContextHandler,
    Builtin::kCreateFunctionContextHandler,
    Builtin::kCreateEvalContextHandler,
    Builtin::kCreateWithContextHandler,
    Builtin::kCreateMappedArgumentsHandler,
    Builtin::kCreateUnmappedArgumentsHandler,
    Builtin::kCreateRestParameterHandler,
    Builtin::kJumpLoopHandler,
    Builtin::kJumpHandler,
    Builtin::kJumpConstantHandler,
    Builtin::kJumpIfNullConstantHandler,
    Builtin::kJumpIfNotNullConstantHandler,
    Builtin::kJumpIfUndefinedConstantHandler,
    Builtin::kJumpIfNotUndefinedConstantHandler,
    Builtin::kJumpIfUndefinedOrNullConstantHandler,
    Builtin::kJumpIfTrueConstantHandler,
    Builtin::kJumpIfFalseConstantHandler,
    Builtin::kJumpIfJSReceiverConstantHandler,
    Builtin::kJumpIfToBooleanTrueConstantHandler,
    Builtin::kJumpIfToBooleanFalseConstantHandler,
    Builtin::kJumpIfToBooleanTrueHandler,
    Builtin::kJumpIfToBooleanFalseHandler,
    Builtin::kJumpIfTrueHandler,
    Builtin::kJumpIfFalseHandler,
    Builtin::kJumpIfNullHandler,
    Builtin::kJumpIfNotNullHandler,
    Builtin::kJumpIfUndefinedHandler,
    Builtin::kJumpIfNotUndefinedHandler,
    Builtin::kJumpIfUndefinedOrNullHandler,
    Builtin::kJumpIfJSReceiverHandler,
    Builtin::kSwitchOnSmiNoFeedbackHandler,
    Builtin::kForInEnumerateHandler,
    Builtin::kForInPrepareHandler,
    Builtin::kForInContinueHandler,
    Builtin::kForInNextHandler,
    Builtin::kForInStepHandler,
    Builtin::kSetPendingMessageHandler,
    Builtin::kThrowHandler,
    Builtin::kReThrowHandler,
    Builtin::kReturnHandler,
    Builtin::kThrowReferenceErrorIfHoleHandler,
    Builtin::kThrowSuperNotCalledIfHoleHandler,
    Builtin::kThrowSuperAlreadyCalledIfNotHoleHandler,
    Builtin::kThrowIfNotSuperConstructorHandler,
    Builtin::kSwitchOnGeneratorStateHandler,
    Builtin::kSuspendGeneratorHandler,
    Builtin::kResumeGeneratorHandler,
    Builtin::kGetIteratorHandler,
    Builtin::kDebuggerHandler,
    Builtin::kIncBlockCounterHandler,
    Builtin::kAbortHandler,
    Builtin::kShortStarHandler,
    Builtin::kIllegalHandler,
    Builtin::kDebugBreak1WideHandler,
    Builtin::kDebugBreak2WideHandler,
    Builtin::kDebugBreak3WideHandler,
    Builtin::kDebugBreak4WideHandler,
    Builtin::kDebugBreak5WideHandler,
    Builtin::kDebugBreak6WideHandler,
    Builtin::kLdarWideHandler,
    Builtin::kLdaSmiWideHandler,
    Builtin::kLdaConstantWideHandler,
    Builtin::kLdaContextSlotWideHandler,
    Builtin::kLdaImmutableContextSlotWideHandler,
    Builtin::kLdaCurrentContextSlotWideHandler,
    Builtin::kLdaImmutableCurrentContextSlotWideHandler,
    Builtin::kStarWideHandler,
    Builtin::kMovWideHandler,
    Builtin::kPushContextWideHandler,
    Builtin::kPopContextWideHandler,
    Builtin::kTestReferenceEqualWideHandler,
    Builtin::kLdaGlobalWideHandler,
    Builtin::kLdaGlobalInsideTypeofWideHandler,
    Builtin::kStaGlobalWideHandler,
    Builtin::kStaContextSlotWideHandler,
    Builtin::kStaCurrentContextSlotWideHandler,
    Builtin::kLdaLookupSlotWideHandler,
    Builtin::kLdaLookupContextSlotWideHandler,
    Builtin::kLdaLookupGlobalSlotWideHandler,
    Builtin::kLdaLookupSlotInsideTypeofWideHandler,
    Builtin::kLdaLookupContextSlotInsideTypeofWideHandler,
    Builtin::kLdaLookupGlobalSlotInsideTypeofWideHandler,
    Builtin::kStaLookupSlotWideHandler,
    Builtin::kGetNamedPropertyWideHandler,
    Builtin::kGetNamedPropertyFromSuperWideHandler,
    Builtin::kGetKeyedPropertyWideHandler,
    Builtin::kLdaModuleVariableWideHandler,
    Builtin::kStaModuleVariableWideHandler,
    Builtin::kSetNamedPropertyWideHandler,
    Builtin::kDefineNamedOwnPropertyWideHandler,
    Builtin::kSetKeyedPropertyWideHandler,
    Builtin::kDefineKeyedOwnPropertyWideHandler,
    Builtin::kStaInArrayLiteralWideHandler,
    Builtin::kDefineKeyedOwnPropertyInLiteralWideHandler,
    Builtin::kAddWideHandler,
    Builtin::kSubWideHandler,
    Builtin::kMulWideHandler,
    Builtin::kDivWideHandler,
    Builtin::kModWideHandler,
    Builtin::kExpWideHandler,
    Builtin::kBitwiseOrWideHandler,
    Builtin::kBitwiseXorWideHandler,
    Builtin::kBitwiseAndWideHandler,
    Builtin::kShiftLeftWideHandler,
    Builtin::kShiftRightWideHandler,
    Builtin::kShiftRightLogicalWideHandler,
    Builtin::kAddSmiWideHandler,
    Builtin::kSubSmiWideHandler,
    Builtin::kMulSmiWideHandler,
    Builtin::kDivSmiWideHandler,
    Builtin::kModSmiWideHandler,
    Builtin::kExpSmiWideHandler,
    Builtin::kBitwiseOrSmiWideHandler,
    Builtin::kBitwiseXorSmiWideHandler,
    Builtin::kBitwiseAndSmiWideHandler,
    Builtin::kShiftLeftSmiWideHandler,
    Builtin::kShiftRightSmiWideHandler,
    Builtin::kShiftRightLogicalSmiWideHandler,
    Builtin::kIncWideHandler,
    Builtin::kDecWideHandler,
    Builtin::kNegateWideHandler,
    Builtin::kBitwiseNotWideHandler,
    Builtin::kDeletePropertyStrictWideHandler,
    Builtin::kDeletePropertySloppyWideHandler,
    Builtin::kGetSuperConstructorWideHandler,
    Builtin::kFindNonDefaultConstructorOrConstructWideHandler,
    Builtin::kCallAnyReceiverWideHandler,
    Builtin::kCallPropertyWideHandler,
    Builtin::kCallProperty0WideHandler,
    Builtin::kCallProperty1WideHandler,
    Builtin::kCallProperty2WideHandler,
    Builtin::kCallUndefinedReceiverWideHandler,
    Builtin::kCallUndefinedReceiver0WideHandler,
    Builtin::kCallUndefinedReceiver1WideHandler,
    Builtin::kCallUndefinedReceiver2WideHandler,
    Builtin::kCallWithSpreadWideHandler,
    Builtin::kCallRuntimeWideHandler,
    Builtin::kCallRuntimeForPairWideHandler,
    Builtin::kCallJSRuntimeWideHandler,
    Builtin::kInvokeIntrinsicWideHandler,
    Builtin::kConstructWideHandler,
    Builtin::kConstructWithSpreadWideHandler,
    Builtin::kTestEqualWideHandler,
    Builtin::kTestEqualStrictWideHandler,
    Builtin::kTestLessThanWideHandler,
    Builtin::kTestGreaterThanWideHandler,
    Builtin::kTestLessThanOrEqualWideHandler,
    Builtin::kTestGreaterThanOrEqualWideHandler,
    Builtin::kTestInstanceOfWideHandler,
    Builtin::kTestInWideHandler,
    Builtin::kToNameWideHandler,
    Builtin::kToNumberWideHandler,
    Builtin::kToNumericWideHandler,
    Builtin::kToObjectWideHandler,
    Builtin::kCreateRegExpLiteralWideHandler,
    Builtin::kCreateArrayLiteralWideHandler,
    Builtin::kCreateEmptyArrayLiteralWideHandler,
    Builtin::kCreateObjectLiteralWideHandler,
    Builtin::kCloneObjectWideHandler,
    Builtin::kGetTemplateObjectWideHandler,
    Builtin::kCreateClosureWideHandler,
    Builtin::kCreateBlockContextWideHandler,
    Builtin::kCreateCatchContextWideHandler,
    Builtin::kCreateFunctionContextWideHandler,
    Builtin::kCreateEvalContextWideHandler,
    Builtin::kCreateWithContextWideHandler,
    Builtin::kJumpLoopWideHandler,
    Builtin::kJumpWideHandler,
    Builtin::kJumpConstantWideHandler,
    Builtin::kJumpIfNullConstantWideHandler,
    Builtin::kJumpIfNotNullConstantWideHandler,
    Builtin::kJumpIfUndefinedConstantWideHandler,
    Builtin::kJumpIfNotUndefinedConstantWideHandler,
    Builtin::kJumpIfUndefinedOrNullConstantWideHandler,
    Builtin::kJumpIfTrueConstantWideHandler,
    Builtin::kJumpIfFalseConstantWideHandler,
    Builtin::kJumpIfJSReceiverConstantWideHandler,
    Builtin::kJumpIfToBooleanTrueConstantWideHandler,
    Builtin::kJumpIfToBooleanFalseConstantWideHandler,
    Builtin::kJumpIfToBooleanTrueWideHandler,
    Builtin::kJumpIfToBooleanFalseWideHandler,
    Builtin::kJumpIfTrueWideHandler,
    Builtin::kJumpIfFalseWideHandler,
    Builtin::kJumpIfNullWideHandler,
    Builtin::kJumpIfNotNullWideHandler,
    Builtin::kJumpIfUndefinedWideHandler,
    Builtin::kJumpIfNotUndefinedWideHandler,
    Builtin::kJumpIfUndefinedOrNullWideHandler,
    Builtin::kJumpIfJSReceiverWideHandler,
    Builtin::kSwitchOnSmiNoFeedbackWideHandler,
    Builtin::kForInEnumerateWideHandler,
    Builtin::kForInPrepareWideHandler,
    Builtin::kForInContinueWideHandler,
    Builtin::kForInNextWideHandler,
    Builtin::kForInStepWideHandler,
    Builtin::kThrowReferenceErrorIfHoleWideHandler,
    Builtin::kThrowIfNotSuperConstructorWideHandler,
    Builtin::kSwitchOnGeneratorStateWideHandler,
    Builtin::kSuspendGeneratorWideHandler,
    Builtin::kResumeGeneratorWideHandler,
    Builtin::kGetIteratorWideHandler,
    Builtin::kIncBlockCounterWideHandler,
    Builtin::kAbortWideHandler,
    Builtin::kDebugBreak1ExtraWideHandler,
    Builtin::kDebugBreak2ExtraWideHandler,
    Builtin::kDebugBreak3ExtraWideHandler,
    Builtin::kDebugBreak4ExtraWideHandler,
    Builtin::kDebugBreak5ExtraWideHandler,
    Builtin::kDebugBreak6ExtraWideHandler,
    Builtin::kLdarExtraWideHandler,
    Builtin::kLdaSmiExtraWideHandler,
    Builtin::kLdaConstantExtraWideHandler,
    Builtin::kLdaContextSlotExtraWideHandler,
    Builtin::kLdaImmutableContextSlotExtraWideHandler,
    Builtin::kLdaCurrentContextSlotExtraWideHandler,
    Builtin::kLdaImmutableCurrentContextSlotExtraWideHandler,
    Builtin::kStarExtraWideHandler,
    Builtin::kMovExtraWideHandler,
    Builtin::kPushContextExtraWideHandler,
    Builtin::kPopContextExtraWideHandler,
    Builtin::kTestReferenceEqualExtraWideHandler,
    Builtin::kLdaGlobalExtraWideHandler,
    Builtin::kLdaGlobalInsideTypeofExtraWideHandler,
    Builtin::kStaGlobalExtraWideHandler,
    Builtin::kStaContextSlotExtraWideHandler,
    Builtin::kStaCurrentContextSlotExtraWideHandler,
    Builtin::kLdaLookupSlotExtraWideHandler,
    Builtin::kLdaLookupContextSlotExtraWideHandler,
    Builtin::kLdaLookupGlobalSlotExtraWideHandler,
    Builtin::kLdaLookupSlotInsideTypeofExtraWideHandler,
    Builtin::kLdaLookupContextSlotInsideTypeofExtraWideHandler,
    Builtin::kLdaLookupGlobalSlotInsideTypeofExtraWideHandler,
    Builtin::kStaLookupSlotExtraWideHandler,
    Builtin::kGetNamedPropertyExtraWideHandler,
    Builtin::kGetNamedPropertyFromSuperExtraWideHandler,
    Builtin::kGetKeyedPropertyExtraWideHandler,
    Builtin::kLdaModuleVariableExtraWideHandler,
    Builtin::kStaModuleVariableExtraWideHandler,
    Builtin::kSetNamedPropertyExtraWideHandler,
    Builtin::kDefineNamedOwnPropertyExtraWideHandler,
    Builtin::kSetKeyedPropertyExtraWideHandler,
    Builtin::kDefineKeyedOwnPropertyExtraWideHandler,
    Builtin::kStaInArrayLiteralExtraWideHandler,
    Builtin::kDefineKeyedOwnPropertyInLiteralExtraWideHandler,
    Builtin::kAddExtraWideHandler,
    Builtin::kSubExtraWideHandler,
    Builtin::kMulExtraWideHandler,
    Builtin::kDivExtraWideHandler,
    Builtin::kModExtraWideHandler,
    Builtin::kExpExtraWideHandler,
    Builtin::kBitwiseOrExtraWideHandler,
    Builtin::kBitwiseXorExtraWideHandler,
    Builtin::kBitwiseAndExtraWideHandler,
    Builtin::kShiftLeftExtraWideHandler,
    Builtin::kShiftRightExtraWideHandler,
    Builtin::kShiftRightLogicalExtraWideHandler,
    Builtin::kAddSmiExtraWideHandler,
    Builtin::kSubSmiExtraWideHandler,
    Builtin::kMulSmiExtraWideHandler,
    Builtin::kDivSmiExtraWideHandler,
    Builtin::kModSmiExtraWideHandler,
    Builtin::kExpSmiExtraWideHandler,
    Builtin::kBitwiseOrSmiExtraWideHandler,
    Builtin::kBitwiseXorSmiExtraWideHandler,
    Builtin::kBitwiseAndSmiExtraWideHandler,
    Builtin::kShiftLeftSmiExtraWideHandler,
    Builtin::kShiftRightSmiExtraWideHandler,
    Builtin::kShiftRightLogicalSmiExtraWideHandler,
    Builtin::kIncExtraWideHandler,
    Builtin::kDecExtraWideHandler,
    Builtin::kNegateExtraWideHandler,
    Builtin::kBitwiseNotExtraWideHandler,
    Builtin::kDeletePropertyStrictExtraWideHandler,
    Builtin::kDeletePropertySloppyExtraWideHandler,
    Builtin::kGetSuperConstructorExtraWideHandler,
    Builtin::kFindNonDefaultConstructorOrConstructExtraWideHandler,
    Builtin::kCallAnyReceiverExtraWideHandler,
    Builtin::kCallPropertyExtraWideHandler,
    Builtin::kCallProperty0ExtraWideHandler,
    Builtin::kCallProperty1ExtraWideHandler,
    Builtin::kCallProperty2ExtraWideHandler,
    Builtin::kCallUndefinedReceiverExtraWideHandler,
    Builtin::kCallUndefinedReceiver0ExtraWideHandler,
    Builtin::kCallUndefinedReceiver1ExtraWideHandler,
    Builtin::kCallUndefinedReceiver2ExtraWideHandler,
    Builtin::kCallWithSpreadExtraWideHandler,
    Builtin::kCallRuntimeExtraWideHandler,
    Builtin::kCallRuntimeForPairExtraWideHandler,
    Builtin::kCallJSRuntimeExtraWideHandler,
    Builtin::kInvokeIntrinsicExtraWideHandler,
    Builtin::kConstructExtraWideHandler,
    Builtin::kConstructWithSpreadExtraWideHandler,
    Builtin::kTestEqualExtraWideHandler,
    Builtin::kTestEqualStrictExtraWideHandler,
    Builtin::kTestLessThanExtraWideHandler,
    Builtin::kTestGreaterThanExtraWideHandler,
    Builtin::kTestLessThanOrEqualExtraWideHandler,
    Builtin::kTestGreaterThanOrEqualExtraWideHandler,
    Builtin::kTestInstanceOfExtraWideHandler,
    Builtin::kTestInExtraWideHandler,
    Builtin::kToNameExtraWideHandler,
    Builtin::kToNumberExtraWideHandler,
    Builtin::kToNumericExtraWideHandler,
    Builtin::kToObjectExtraWideHandler,
    Builtin::kCreateRegExpLiteralExtraWideHandler,
    Builtin::kCreateArrayLiteralExtraWideHandler,
    Builtin::kCreateEmptyArrayLiteralExtraWideHandler,
    Builtin::kCreateObjectLiteralExtraWideHandler,
    Builtin::kCloneObjectExtraWideHandler,
    Builtin::kGetTemplateObjectExtraWideHandler,
    Builtin::kCreateClosureExtraWideHandler,
    Builtin::kCreateBlockContextExtraWideHandler,
    Builtin::kCreateCatchContextExtraWideHandler,
    Builtin::kCreateFunctionContextExtraWideHandler,
    Builtin::kCreateEvalContextExtraWideHandler,
    Builtin::kCreateWithContextExtraWideHandler,
    Builtin::kJumpLoopExtraWideHandler,
    Builtin::kJumpExtraWideHandler,
    Builtin::kJumpConstantExtraWideHandler,
    Builtin::kJumpIfNullConstantExtraWideHandler,
    Builtin::kJumpIfNotNullConstantExtraWideHandler,
    Builtin::kJumpIfUndefinedConstantExtraWideHandler,
    Builtin::kJumpIfNotUndefinedConstantExtraWideHandler,
    Builtin::kJumpIfUndefinedOrNullConstantExtraWideHandler,
    Builtin::kJumpIfTrueConstantExtraWideHandler,
    Builtin::kJumpIfFalseConstantExtraWideHandler,
    Builtin::kJumpIfJSReceiverConstantExtraWideHandler,
    Builtin::kJumpIfToBooleanTrueConstantExtraWideHandler,
    Builtin::kJumpIfToBooleanFalseConstantExtraWideHandler,
    Builtin::kJumpIfToBooleanTrueExtraWideHandler,
    Builtin::kJumpIfToBooleanFalseExtraWideHandler,
    Builtin::kJumpIfTrueExtraWideHandler,
    Builtin::kJumpIfFalseExtraWideHandler,
    Builtin::kJumpIfNullExtraWideHandler,
    Builtin::kJumpIfNotNullExtraWideHandler,
    Builtin::kJumpIfUndefinedExtraWideHandler,
    Builtin::kJumpIfNotUndefinedExtraWideHandler,
    Builtin::kJumpIfUndefinedOrNullExtraWideHandler,
    Builtin::kJumpIfJSReceiverExtraWideHandler,
    Builtin::kSwitchOnSmiNoFeedbackExtraWideHandler,
    Builtin::kForInEnumerateExtraWideHandler,
    Builtin::kForInPrepareExtraWideHandler,
    Builtin::kForInContinueExtraWideHandler,
    Builtin::kForInNextExtraWideHandler,
    Builtin::kForInStepExtraWideHandler,
    Builtin::kThrowReferenceErrorIfHoleExtraWideHandler,
    Builtin::kThrowIfNotSuperConstructorExtraWideHandler,
    Builtin::kSwitchOnGeneratorStateExtraWideHandler,
    Builtin::kSuspendGeneratorExtraWideHandler,
    Builtin::kResumeGeneratorExtraWideHandler,
    Builtin::kGetIteratorExtraWideHandler,
    Builtin::kIncBlockCounterExtraWideHandler,
    Builtin::kAbortExtraWideHandler,
};

constexpr Builtin MapEmbeddedIndexToBuiltinIndex(int embedded_index) {
  // STATIC_ASSERT(arraysize(kIndexMap) == EmbeddedData::kBuiltinCount);
  return kIndexMap[embedded_index];
}

constexpr int MapBuiltinIndexToEmbeddedIndex(Builtin builtin_index) {
  switch (builtin_index) {
    case Builtin::kDeoptimizationEntry_Eager:
      return 0;
    case Builtin::kDeoptimizationEntry_Lazy:
      return 1;
    case Builtin::kRecordWriteSaveFP:
      return 2;
    case Builtin::kRecordWriteIgnoreFP:
      return 3;
    case Builtin::kEphemeronKeyBarrierSaveFP:
      return 4;
    case Builtin::kEphemeronKeyBarrierIgnoreFP:
      return 5;
    case Builtin::kAdaptorWithBuiltinExitFrame:
      return 6;
    case Builtin::kBaselineOutOfLinePrologue:
      return 7;
    case Builtin::kCallFunction_ReceiverIsNotNullOrUndefined:
      return 8;
    case Builtin::kBaselineLeaveFrame:
      return 9;
    case Builtin::kCallFunction_ReceiverIsNullOrUndefined:
      return 10;
    case Builtin::kLoadICTrampoline_Megamorphic:
      return 11;
    case Builtin::kLoadIC_Megamorphic:
      return 12;
    case Builtin::kProxyGetProperty:
      return 13;
    case Builtin::kLoadICBaseline:
      return 14;
    case Builtin::kLoadIC:
      return 15;
    case Builtin::kKeyedLoadICTrampoline_Megamorphic:
      return 16;
    case Builtin::kKeyedLoadIC_Megamorphic:
      return 17;
    case Builtin::kToName:
      return 18;
    case Builtin::kStringCharAt:
      return 19;
    case Builtin::kStrictEqual_WithFeedback:
      return 20;
    case Builtin::kStringEqual:
      return 21;
    case Builtin::kStringFastLocaleCompare:
      return 22;
    case Builtin::kCall_ReceiverIsNotNullOrUndefined_Baseline_Compact:
      return 23;
    case Builtin::kStringPrototypeMatch:
      return 24;
    case Builtin::kRegExpMatchFast:
      return 25;
    case Builtin::kRegExpExecAtom:
      return 26;
    case Builtin::kStringIndexOf:
      return 27;
    case Builtin::kStringSlowFlatten:
      return 28;
    case Builtin::kStringAddConvertRight:
      return 29;
    case Builtin::kStringAdd_CheckNone:
      return 30;
    case Builtin::kNonPrimitiveToPrimitive_Default:
      return 31;
    case Builtin::kOrdinaryToPrimitive_Number:
      return 32;
    case Builtin::kGetProperty:
      return 33;
    case Builtin::kAllocateRegularInYoungGeneration:
      return 34;
    case Builtin::kAllocateInYoungGeneration:
      return 35;
    case Builtin::kSameValueNumbersOnly:
      return 36;
    case Builtin::kToBooleanForBaselineJump:
      return 37;
    case Builtin::kStringConstructor:
      return 38;
    case Builtin::kToString:
      return 39;
    case Builtin::kNonPrimitiveToPrimitive_String:
      return 40;
    case Builtin::kOrdinaryToPrimitive_String:
      return 41;
    case Builtin::kLoadIC_StringWrapperLength:
      return 42;
    case Builtin::kSortCompareUserFn:
      return 43;
    case Builtin::kLessThan_WithFeedback:
      return 44;
    case Builtin::kNonNumberToNumeric:
      return 45;
    case Builtin::kNonPrimitiveToPrimitive_Number:
      return 46;
    case Builtin::kStringPrototypeValueOf:
      return 47;
    case Builtin::kLoadJoinElement_FastSmiOrObjectElements_0:
      return 48;
    case Builtin::kKeyedHasIC:
      return 49;
    case Builtin::kKeyedHasIC_Megamorphic:
      return 50;
    case Builtin::kKeyedHasIC_PolymorphicName:
      return 51;
    case Builtin::kKeyedLoadICBaseline:
      return 52;
    case Builtin::kKeyedLoadIC:
      return 53;
    case Builtin::kKeyedLoadIC_PolymorphicName:
      return 54;
    case Builtin::kNumberToString:
      return 55;
    case Builtin::kGreaterThan_WithFeedback:
      return 56;
    case Builtin::kToNumeric:
      return 57;
    case Builtin::kStoreICTrampoline:
      return 58;
    case Builtin::kStoreIC:
      return 59;
    case Builtin::kStoreIC_NoFeedback:
      return 60;
    case Builtin::kStringSubstring:
      return 61;
    case Builtin::kStrictEqual_Baseline:
      return 62;
    case Builtin::kLoadGlobalICBaseline:
      return 63;
    case Builtin::kLoadGlobalIC:
      return 64;
    case Builtin::kStoreICBaseline:
      return 65;
    case Builtin::kDatePrototypeGetHours:
      return 66;
    case Builtin::kStringLessThan:
      return 67;
    case Builtin::kLessThan_Baseline:
      return 68;
    case Builtin::kRegExpPrototypeTestFast:
      return 69;
    case Builtin::kRegExpPrototypeExec:
      return 70;
    case Builtin::kFindOrderedHashMapEntry:
      return 71;
    case Builtin::kAdd_Baseline:
      return 72;
    case Builtin::kAdd:
      return 73;
    case Builtin::kGrowFastDoubleElements:
      return 74;
    case Builtin::kDatePrototypeGetDate:
      return 75;
    case Builtin::kDatePrototypeGetFullYear:
      return 76;
    case Builtin::kFastNewObject:
      return 77;
    case Builtin::kAddSmi_Baseline:
      return 78;
    case Builtin::kDatePrototypeGetMonth:
      return 79;
    case Builtin::kGrowFastSmiOrObjectElements:
      return 80;
    case Builtin::kLoadIC_StringLength:
      return 81;
    case Builtin::kKeyedStoreICTrampoline:
      return 82;
    case Builtin::kKeyedStoreIC:
      return 83;
    case Builtin::kKeyedStoreIC_Megamorphic:
      return 84;
    case Builtin::kKeyedStoreICBaseline:
      return 85;
    case Builtin::kCall_ReceiverIsNullOrUndefined_Baseline_Compact:
      return 86;
    case Builtin::kEqual_Baseline:
      return 87;
    case Builtin::kLoadICTrampoline:
      return 88;
    case Builtin::kMathRandom:
      return 89;
    case Builtin::kStoreFastElementIC_Standard:
      return 90;
    case Builtin::kArrayConstructorImpl:
      return 91;
    case Builtin::
        kArraySingleArgumentConstructor_HoleySmi_DisableAllocationSites:
      return 92;
    case Builtin::
        kArraySingleArgumentConstructor_HoleyDouble_DisableAllocationSites:
      return 93;
    case Builtin::kArrayNoArgumentConstructor_Packed_DisableAllocationSites:
      return 94;
    case Builtin::kArraySingleArgumentConstructor_Holey_DisableAllocationSites:
      return 95;
    case Builtin::kArraySingleArgumentConstructor_HoleySmi_DontOverride:
      return 96;
    case Builtin::kArrayNoArgumentConstructor_HoleySmi_DontOverride:
      return 97;
    case Builtin::kArrayNoArgumentConstructor_PackedSmi_DontOverride:
      return 98;
    case Builtin::
        kArrayNoArgumentConstructor_PackedDouble_DisableAllocationSites:
      return 99;
    case Builtin::kArrayNoArgumentConstructor_Holey_DisableAllocationSites:
      return 100;
    case Builtin::kArrayNoArgumentConstructor_PackedSmi_DisableAllocationSites:
      return 101;
    case Builtin::kIncrement_Baseline:
      return 102;
    case Builtin::kCompileLazy:
      return 103;
    case Builtin::kStringPrototypeReplace:
      return 104;
    case Builtin::kRegExpReplace:
      return 105;
    case Builtin::kSubString:
      return 106;
    case Builtin::kLoad_FastObjectElements_0:
      return 107;
    case Builtin::kStore_FastObjectElements_0:
      return 108;
    case Builtin::kObjectPrototypeHasOwnProperty:
      return 109;
    case Builtin::kBitwiseOrSmi_Baseline:
      return 110;
    case Builtin::kArrayPrototypePush:
      return 111;
    case Builtin::kSetProperty:
      return 112;
    case Builtin::kForInFilter:
      return 113;
    case Builtin::kDataViewPrototypeGetByteLength:
      return 114;
    case Builtin::kLoadIC_FunctionPrototype:
      return 115;
    case Builtin::kObjectPrototypeValueOf:
      return 116;
    case Builtin::kDatePrototypeGetMinutes:
      return 117;
    case Builtin::kDatePrototypeGetSeconds:
      return 118;
    case Builtin::kArrayPrototypeJoin:
      return 119;
    case Builtin::kJoinStackPush:
      return 120;
    case Builtin::kArrayPrototypeSplice:
      return 121;
    case Builtin::kToObject:
      return 122;
    case Builtin::kExtractFastJSArray:
      return 123;
    case Builtin::kDatePrototypeGetDay:
      return 124;
    case Builtin::kShiftRightSmi_Baseline:
      return 125;
    case Builtin::kGreaterThan_Baseline:
      return 126;
    case Builtin::kStringGreaterThan:
      return 127;
    case Builtin::kStringToLowerCaseIntl:
      return 128;
    case Builtin::kGeneratorPrototypeNext:
      return 129;
    case Builtin::kCreateIterResultObject:
      return 130;
    case Builtin::kParseInt:
      return 131;
    case Builtin::kStringPrototypeCharAt:
      return 132;
    case Builtin::kMultiply_Baseline:
      return 133;
    case Builtin::kMultiply:
      return 134;
    case Builtin::kGreaterThanOrEqual_Baseline:
      return 135;
    case Builtin::kFindOrderedHashSetEntry:
      return 136;
    case Builtin::kSetConstructor:
      return 137;
    case Builtin::kStringPrototypeCharCodeAt:
      return 138;
    case Builtin::kConstruct_Baseline:
      return 139;
    case Builtin::kArrayPrototypeToString:
      return 140;
    case Builtin::kLoadJoinElement_FastDoubleElements_0:
      return 141;
    case Builtin::kInstanceOf_Baseline:
      return 142;
    case Builtin::kFunctionPrototypeHasInstance:
      return 143;
    case Builtin::kArrayPrototypeConcat:
      return 144;
    case Builtin::kCloneFastJSArray:
      return 145;
    case Builtin::kRegExpPrototypeTest:
      return 146;
    case Builtin::kSubtract_Baseline:
      return 147;
    case Builtin::kFastNewFunctionContextFunction:
      return 148;
    case Builtin::kNumberPrototypeToString:
      return 149;
    case Builtin::kFastNewClosureBaseline:
      return 150;
    case Builtin::kFastNewClosure:
      return 151;
    case Builtin::kMapConstructor:
      return 152;
    case Builtin::kStoreGlobalIC:
      return 153;
    case Builtin::kSetPrototypeAdd:
      return 154;
    case Builtin::kTypeof:
      return 155;
    case Builtin::kBitwiseAndSmi_Baseline:
      return 156;
    case Builtin::kToNumeric_Baseline:
      return 157;
    case Builtin::kSubtractSmi_Baseline:
      return 158;
    case Builtin::kMapPrototypeSet:
      return 159;
    case Builtin::kArrayIteratorPrototypeNext:
      return 160;
    case Builtin::kToLength:
      return 161;
    case Builtin::kCreateTypedArray:
      return 162;
    case Builtin::kIterableToListMayPreserveHoles:
      return 163;
    case Builtin::kIterableToList:
      return 164;
    case Builtin::kObjectPrototypeToString:
      return 165;
    case Builtin::kObjectToString:
      return 166;
    case Builtin::kLessThanOrEqual_Baseline:
      return 167;
    case Builtin::kForInEnumerate:
      return 168;
    case Builtin::kDefineNamedOwnICBaseline:
      return 169;
    case Builtin::kDefineNamedOwnIC:
      return 170;
    case Builtin::kDefineNamedOwnIC_NoFeedback:
      return 171;
    case Builtin::kShiftLeftSmi_Baseline:
      return 172;
    case Builtin::kStringPrototypeSplit:
      return 173;
    case Builtin::kRegExpSplit:
      return 174;
    case Builtin::kRegExpExecInternal:
      return 175;
    case Builtin::kDecrement_Baseline:
      return 176;
    case Builtin::kEqual_WithFeedback:
      return 177;
    case Builtin::kStringToNumber:
      return 178;
    case Builtin::kStringLessThanOrEqual:
      return 179;
    case Builtin::kSetIteratorPrototypeNext:
      return 180;
    case Builtin::kStoreFastElementIC_GrowNoTransitionHandleCOW:
      return 181;
    case Builtin::kBitwiseOr_Baseline:
      return 182;
    case Builtin::kNewSloppyArgumentsElements:
      return 183;
    case Builtin::kArrayPrototypeSort:
      return 184;
    case Builtin::kArrayTimSort:
      return 185;
    case Builtin::kMergeAt:
      return 186;
    case Builtin::kCopy:
      return 187;
    case Builtin::kGallopRight:
      return 188;
    case Builtin::kGallopLeft:
      return 189;
    case Builtin::kCanUseSameAccessor_FastObjectElements_0:
      return 190;
    case Builtin::kWeakMapGet:
      return 191;
    case Builtin::kWeakMapLookupHashIndex:
      return 192;
    case Builtin::kWeakMapPrototypeHas:
      return 193;
    case Builtin::kCallWithArrayLike:
      return 194;
    case Builtin::kStoreInArrayLiteralICBaseline:
      return 195;
    case Builtin::kStoreInArrayLiteralIC:
      return 196;
    case Builtin::kCreateRegExpLiteral:
      return 197;
    case Builtin::kArrayPrototypeValues:
      return 198;
    case Builtin::kArrayPrototypeSlice:
      return 199;
    case Builtin::kToInteger:
      return 200;
    case Builtin::kGetIteratorBaseline:
      return 201;
    case Builtin::kCallIteratorWithFeedback:
      return 202;
    case Builtin::kCreateEmptyArrayLiteral:
      return 203;
    case Builtin::kCreateShallowObjectLiteral:
      return 204;
    case Builtin::kStringFromCharCode:
      return 205;
    case Builtin::kNonNumberToNumber:
      return 206;
    case Builtin::kArrayIndexOf:
      return 207;
    case Builtin::kArrayIndexOfSmiOrObject:
      return 208;
    case Builtin::kArrayIndexOfSmi:
      return 209;
    case Builtin::kBitwiseXor_Baseline:
      return 210;
    case Builtin::kObjectConstructor:
      return 211;
    case Builtin::kMultiplySmi_Baseline:
      return 212;
    case Builtin::kBitwiseAnd_Baseline:
      return 213;
    case Builtin::kToBoolean:
      return 214;
    case Builtin::kCallWithSpread:
      return 215;
    case Builtin::kPromiseFulfillReactionJob:
      return 216;
    case Builtin::kStringPrototypeToString:
      return 217;
    case Builtin::kCreateShallowArrayLiteral:
      return 218;
    case Builtin::kArrayIncludesSmiOrObject:
      return 219;
    case Builtin::kStringAddConvertLeft:
      return 220;
    case Builtin::kCopyFastSmiOrObjectElements:
      return 221;
    case Builtin::kTypedArrayPrototypeLength:
      return 222;
    case Builtin::kObjectKeys:
      return 223;
    case Builtin::kFindNonDefaultConstructorOrConstruct:
      return 224;
    case Builtin::kArrayPrototypePop:
      return 225;
    case Builtin::kNewRestArgumentsElements:
      return 226;
    case Builtin::kLoadGlobalIC_NoFeedback:
      return 227;
    case Builtin::kLoadIC_NoFeedback:
      return 228;
    case Builtin::kNumberParseFloat:
      return 229;
    case Builtin::kHasProperty:
      return 230;
    case Builtin::kCreateObjectWithoutProperties:
      return 231;
    case Builtin::kDivide_Baseline:
      return 232;
    case Builtin::kDivide:
      return 233;
    case Builtin::kAsyncGeneratorPrototypeNext:
      return 234;
    case Builtin::kAsyncGeneratorResumeNext:
      return 235;
    case Builtin::kStringPrototypeSlice:
      return 236;
    case Builtin::kInstanceOf_WithFeedback:
      return 237;
    case Builtin::kSetPrototypeDelete:
      return 238;
    case Builtin::kMapIteratorPrototypeNext:
      return 239;
    case Builtin::kOrderedHashTableHealIndex:
      return 240;
    case Builtin::kShiftRightLogicalSmi_Baseline:
      return 241;
    case Builtin::kNegate_Baseline:
      return 242;
    case Builtin::kArrayMap:
      return 243;
    case Builtin::kAsyncGeneratorYieldWithAwaitResolveClosure:
      return 244;
    case Builtin::kAsyncGeneratorResolve:
      return 245;
    case Builtin::kFulfillPromise:
      return 246;
    case Builtin::kAsyncGeneratorYieldWithAwait:
      return 247;
    case Builtin::kPerformPromiseThen:
      return 248;
    case Builtin::kEnqueueMicrotask:
      return 249;
    case Builtin::kResolvePromise:
      return 250;
    case Builtin::kNumberParseInt:
      return 251;
    case Builtin::kAsyncGeneratorAwaitUncaught:
      return 252;
    case Builtin::kAsyncGeneratorAwaitResolveClosure:
      return 253;
    case Builtin::kForInNext:
      return 254;
    case Builtin::kFastNewSloppyArguments:
      return 255;
    case Builtin::kCall_ReceiverIsAny_Baseline_Compact:
      return 256;
    case Builtin::kLoadSuperICBaseline:
      return 257;
    case Builtin::kLoadSuperIC:
      return 258;
    case Builtin::kDivideSmi_Baseline:
      return 259;
    case Builtin::kBitwiseNot_Baseline:
      return 260;
    case Builtin::kKeyedHasICBaseline:
      return 261;
    case Builtin::kMapPrototypeGet:
      return 262;
    case Builtin::kShiftRight_Baseline:
      return 263;
    case Builtin::kArrayIsArray:
      return 264;
    case Builtin::kAsyncFunctionAwaitResolveClosure:
      return 265;
    case Builtin::kLoadIC_Noninlined:
      return 266;
    case Builtin::kBitwiseOr_WithFeedback:
      return 267;
    case Builtin::kStoreGlobalICBaseline:
      return 268;
    case Builtin::kShiftLeft_Baseline:
      return 269;
    case Builtin::kModulusSmi_Baseline:
      return 270;
    case Builtin::kReturnReceiver:
      return 271;
    case Builtin::kSortCompareDefault:
      return 272;
    case Builtin::kStringPrototypeIndexOf:
      return 273;
    case Builtin::kSetPrototypeValues:
      return 274;
    case Builtin::kObjectCreate:
      return 275;
    case Builtin::kGreaterThanOrEqual_WithFeedback:
      return 276;
    case Builtin::kStringGreaterThanOrEqual:
      return 277;
    case Builtin::kLoadGlobalICTrampoline:
      return 278;
    case Builtin::kFastNewStrictArguments:
      return 279;
    case Builtin::kFastNewRestArguments:
      return 280;
    case Builtin::kDeleteProperty:
      return 281;
    case Builtin::kArrayBufferPrototypeGetByteLength:
      return 282;
    case Builtin::kArrayPrototypeUnshift:
      return 283;
    case Builtin::kToNumberConvertBigInt:
      return 284;
    case Builtin::kProxyConstructor:
      return 285;
    case Builtin::kLookupGlobalICBaseline:
      return 286;
    case Builtin::kMathFloor:
      return 287;
    case Builtin::kDefineKeyedOwnIC:
      return 288;
    case Builtin::kDefineKeyedOwnIC_Megamorphic:
      return 289;
    case Builtin::kAsyncFunctionAwaitUncaught:
      return 290;
    case Builtin::kCallWithSpread_Baseline:
      return 291;
    case Builtin::kSymbolPrototypeToString:
      return 292;
    case Builtin::kCreateEmptyLiteralObject:
      return 293;
    case Builtin::kMathMax:
      return 294;
    case Builtin::kAllocateRegularInOldGeneration:
      return 295;
    case Builtin::kResumeGeneratorBaseline:
      return 296;
    case Builtin::kLoadGlobalICInsideTypeofBaseline:
      return 297;
    case Builtin::kLoadGlobalICInsideTypeof:
      return 298;
    case Builtin::kSuspendGeneratorBaseline:
      return 299;
    case Builtin::kModulus_Baseline:
      return 300;
    case Builtin::kArrayForEach:
      return 301;
    case Builtin::kSetPrototypeHas:
      return 302;
    case Builtin::kObjectAssign:
      return 303;
    case Builtin::kSetDataProperties:
      return 304;
    case Builtin::kTypedArrayConstructor:
      return 305;
    case Builtin::kKeyedLoadIC_SloppyArguments:
      return 306;
    case Builtin::kObjectGetPrototypeOf:
      return 307;
    case Builtin::kFastFunctionPrototypeBind:
      return 308;
    case Builtin::kAsyncFunctionAwaitCaught:
      return 309;
    case Builtin::kWasmTriggerTierUp:
      return 310;
    case Builtin::kForInPrepare:
      return 311;
    case Builtin::kArrayPrototypeLastIndexOf:
      return 312;
    case Builtin::kStringPrototypeTrim:
      return 313;
    case Builtin::kKeyedLoadICTrampoline:
      return 314;
    case Builtin::kWeakMapPrototypeSet:
      return 315;
    case Builtin::kWeakCollectionSet:
      return 316;
    case Builtin::kStringPrototypeToLowerCaseIntl:
      return 317;
    case Builtin::kStringPrototypeSubstring:
      return 318;
    case Builtin::kTypedArrayPrototypeSubArray:
      return 319;
    case Builtin::kMathSqrt:
      return 320;
    case Builtin::kMathAbs:
      return 321;
    case Builtin::kShiftRightLogical_Baseline:
      return 322;
    case Builtin::kCreateGeneratorObject:
      return 323;
    case Builtin::kCreateDataProperty:
      return 324;
    case Builtin::kElementsTransitionAndStore_Standard:
      return 325;
    case Builtin::kConstructWithSpread_Baseline:
      return 326;
    case Builtin::kArrayConstructor:
      return 327;
    case Builtin::kStringPrototypeSearch:
      return 328;
    case Builtin::kRegExpSearchFast:
      return 329;
    case Builtin::kMathMin:
      return 330;
    case Builtin::kArrayPrototypeShift:
      return 331;
    case Builtin::kMapPrototypeHas:
      return 332;
    case Builtin::kArrayIncludesSmi:
      return 333;
    case Builtin::kArrayIncludes:
      return 334;
    case Builtin::kStringPrototypeSubstr:
      return 335;
    case Builtin::kMathSin:
      return 336;
    case Builtin::kMathCos:
      return 337;
    case Builtin::kStringIteratorPrototypeNext:
      return 338;
    case Builtin::kSetPrototypeGetSize:
      return 339;
    case Builtin::kMapPrototypeValues:
      return 340;
    case Builtin::kBitwiseXorSmi_Baseline:
      return 341;
    case Builtin::kNumberPrototypeValueOf:
      return 342;
    case Builtin::kTypedArrayPrototypeSet:
      return 343;
    case Builtin::kArrayReduce:
      return 344;
    case Builtin::kMathRound:
      return 345;
    case Builtin::kArrayFilter:
      return 346;
    case Builtin::kMathPow:
      return 347;
    case Builtin::kStoreFastElementIC_NoTransitionHandleCOW:
      return 348;
    case Builtin::kRegExpConstructor:
      return 349;
    case Builtin::kToNumber_Baseline:
      return 350;
    case Builtin::kCallProxy:
      return 351;
    case Builtin::kNumberConstructor:
      return 352;
    case Builtin::kStringPrototypeIterator:
      return 353;
    case Builtin::kArrayFrom:
      return 354;
    case Builtin::kCloneFastJSArrayFillingHoles:
      return 355;
    case Builtin::kSetOrSetIteratorToList:
      return 356;
    case Builtin::kMapIteratorToList:
      return 357;
    case Builtin::kMapPrototypeEntries:
      return 358;
    case Builtin::kTypedArrayPrototypeByteLength:
      return 359;
    case Builtin::kBooleanConstructor:
      return 360;
    case Builtin::kReflectHas:
      return 361;
    case Builtin::kReflectGet:
      return 362;
    case Builtin::kGetPropertyWithReceiver:
      return 363;
    case Builtin::kDatePrototypeGetTime:
      return 364;
    case Builtin::kMultiply_WithFeedback:
      return 365;
    case Builtin::kGetIteratorWithFeedback:
      return 366;
    case Builtin::kLookupContextBaseline:
      return 367;
    case Builtin::kRegExpPrototypeSourceGetter:
      return 368;
    case Builtin::kNumberIsInteger:
      return 369;
    case Builtin::kSubtract_WithFeedback:
      return 370;
    case Builtin::kSubtract:
      return 371;
    case Builtin::kMathLog:
      return 372;
    case Builtin::kAsyncFunctionEnter:
      return 373;
    case Builtin::kAsyncFunctionResolve:
      return 374;
    case Builtin::kStringPrototypeStartsWith:
      return 375;
    case Builtin::kMapPrototypeGetSize:
      return 376;
    case Builtin::kObjectSetPrototypeOf:
      return 377;
    case Builtin::kToNumber:
      return 378;
    case Builtin::kDataViewPrototypeGetFloat64:
      return 379;
    case Builtin::kDataViewPrototypeSetFloat64:
      return 380;
    case Builtin::kLoad_FastSmiElements_0:
      return 381;
    case Builtin::kStore_FastSmiElements_0:
      return 382;
    case Builtin::kMathSign:
      return 383;
    case Builtin::kStringPrototypeCodePointAt:
      return 384;
    case Builtin::kMapPrototypeDelete:
      return 385;
    case Builtin::kIterableToListWithSymbolLookup:
      return 386;
    case Builtin::kObjectGetOwnPropertyDescriptor:
      return 387;
    case Builtin::kArrayEvery:
      return 388;
    case Builtin::kStringRepeat:
      return 389;
    case Builtin::kArrayPrototypeReverse:
      return 390;
    case Builtin::kStringPrototypeEndsWith:
      return 391;
    case Builtin::kModulus_WithFeedback:
      return 392;
    case Builtin::kModulus:
      return 393;
    case Builtin::kAdd_WithFeedback:
      return 394;
    case Builtin::kGlobalIsNaN:
      return 395;
    case Builtin::kWeakMapConstructor:
      return 396;
    case Builtin::kMathCeil:
      return 397;
    case Builtin::kMathAtan2:
      return 398;
    case Builtin::kTypedArrayFrom:
      return 399;
    case Builtin::kStoreGlobalICTrampoline:
      return 400;
    case Builtin::kMathTanh:
      return 401;
    case Builtin::kLoadGlobalICInsideTypeofTrampoline:
      return 402;
    case Builtin::kMathExp:
      return 403;
    case Builtin::kMapPrototypeForEach:
      return 404;
    case Builtin::kGlobalIsFinite:
      return 405;
    case Builtin::kElementsTransitionAndStore_GrowNoTransitionHandleCOW:
      return 406;
    case Builtin::kArraySome:
      return 407;
    case Builtin::kCompileLazyDeoptimizedCode:
      return 408;
    case Builtin::kMathFround:
      return 409;
    case Builtin::kJoinStackPop:
      return 410;
    case Builtin::kArrayBufferIsView:
      return 411;
    case Builtin::kMathTan:
      return 412;
    case Builtin::kNewStrictArgumentsElements:
      return 413;
    case Builtin::kWasmInt32ToHeapNumber:
      return 414;
    case Builtin::kRegExpPrototypeFlagsGetter:
      return 415;
    case Builtin::kMapPrototypeKeys:
      return 416;
    case Builtin::kDatePrototypeValueOf:
      return 417;
    case Builtin::kDatePrototypeToPrimitive:
      return 418;
    case Builtin::kGeneratorPrototypeReturn:
      return 419;
    case Builtin::kRegExpPrototypeReplace:
      return 420;
    case Builtin::kPromiseAllResolveElementClosure:
      return 421;
    case Builtin::kConstructWithSpread:
      return 422;
    case Builtin::kPromiseResolveTrampoline:
      return 423;
    case Builtin::kPromiseResolve:
      return 424;
    case Builtin::kPromiseResolveThenableJob:
      return 425;
    case Builtin::kFastCreateDataProperty:
      return 426;
    case Builtin::kPromiseCapabilityDefaultResolve:
      return 427;
    case Builtin::kNumberIsNaN:
      return 428;
    case Builtin::kSetPrototypeForEach:
      return 429;
    case Builtin::kMathAsin:
      return 430;
    case Builtin::kPromiseAll:
      return 431;
    case Builtin::kNewPromiseCapability:
      return 432;
    case Builtin::kCanUseSameAccessor_FastSmiElements_0:
      return 433;
    case Builtin::kStringPrototypeIncludes:
      return 434;
    case Builtin::kPromisePrototypeThen:
      return 435;
    case Builtin::kPromiseConstructor:
      return 436;
    case Builtin::kExponentiate_Baseline:
      return 437;
    case Builtin::kObjectIs:
      return 438;
    case Builtin::kObjectGetOwnPropertyNames:
      return 439;
    case Builtin::kRegExpPrototypeGlobalGetter:
      return 440;
    case Builtin::kRegExpPrototypeIgnoreCaseGetter:
      return 441;
    case Builtin::kRegExpPrototypeMultilineGetter:
      return 442;
    case Builtin::kRegExpPrototypeHasIndicesGetter:
      return 443;
    case Builtin::kRegExpPrototypeDotAllGetter:
      return 444;
    case Builtin::kRegExpPrototypeStickyGetter:
      return 445;
    case Builtin::kRegExpPrototypeUnicodeGetter:
      return 446;
    case Builtin::kDatePrototypeGetMilliseconds:
      return 447;
    case Builtin::kObjectIsExtensible:
      return 448;
    case Builtin::kProxyIsExtensible:
      return 449;
    case Builtin::kLookupGlobalICInsideTypeofBaseline:
      return 450;
    case Builtin::kObjectPreventExtensions:
      return 451;
    case Builtin::kProxyPreventExtensions:
      return 452;
    case Builtin::kStringPrototypeConcat:
      return 453;
    case Builtin::kWeakSetConstructor:
      return 454;
    case Builtin::kWasmTaggedNonSmiToInt32:
      return 455;
    case Builtin::kWeakSetPrototypeHas:
      return 456;
    case Builtin::kBooleanPrototypeToString:
      return 457;
    case Builtin::kArrayPrototypeEntries:
      return 458;
    case Builtin::kArrayPrototypeKeys:
      return 459;
    case Builtin::kArrayMapLoopLazyDeoptContinuation:
      return 460;
    case Builtin::kArrayMapLoopContinuation:
      return 461;
    case Builtin::kSetPrototypeEntries:
      return 462;
    case Builtin::kInstantiateAsmJs:
      return 463;
    case Builtin::kWeakSetPrototypeAdd:
      return 464;
    case Builtin::kMathImul:
      return 465;
    case Builtin::kWasmStackGuard:
      return 466;
    case Builtin::kDatePrototypeGetTimezoneOffset:
      return 467;
    case Builtin::kRunMicrotasks:
      return 468;
    case Builtin::kElementsTransitionAndStore_NoTransitionHandleCOW:
      return 469;
    case Builtin::kArrayPrototypeFind:
      return 470;
    case Builtin::kPromisePrototypeCatch:
      return 471;
    case Builtin::kArrayFilterLoopLazyDeoptContinuation:
      return 472;
    case Builtin::kArrayFilterLoopContinuation:
      return 473;
    case Builtin::kArrayForEachLoopLazyDeoptContinuation:
      return 474;
    case Builtin::kArrayForEachLoopContinuation:
      return 475;
    case Builtin::kArrayReduceLoopLazyDeoptContinuation:
      return 476;
    case Builtin::kArrayReduceLoopContinuation:
      return 477;
    case Builtin::kDataViewPrototypeSetUint32:
      return 478;
    case Builtin::kCallFunction_ReceiverIsAny:
      return 479;
    case Builtin::kCallBoundFunction:
      return 480;
    case Builtin::kCallWrappedFunction:
      return 481;
    case Builtin::kCall_ReceiverIsNullOrUndefined:
      return 482;
    case Builtin::kCall_ReceiverIsNotNullOrUndefined:
      return 483;
    case Builtin::kCall_ReceiverIsAny:
      return 484;
    case Builtin::kCall_ReceiverIsNullOrUndefined_Baseline:
      return 485;
    case Builtin::kCall_ReceiverIsNotNullOrUndefined_Baseline:
      return 486;
    case Builtin::kCall_ReceiverIsAny_Baseline:
      return 487;
    case Builtin::kCall_ReceiverIsNullOrUndefined_WithFeedback:
      return 488;
    case Builtin::kCall_ReceiverIsNotNullOrUndefined_WithFeedback:
      return 489;
    case Builtin::kCall_ReceiverIsAny_WithFeedback:
      return 490;
    case Builtin::kCallVarargs:
      return 491;
    case Builtin::kCallWithSpread_WithFeedback:
      return 492;
    case Builtin::kCallWithArrayLike_WithFeedback:
      return 493;
    case Builtin::kCallForwardVarargs:
      return 494;
    case Builtin::kCallFunctionForwardVarargs:
      return 495;
    case Builtin::kCallFunctionTemplate_CheckAccess:
      return 496;
    case Builtin::kCallFunctionTemplate_CheckCompatibleReceiver:
      return 497;
    case Builtin::kCallFunctionTemplate_CheckAccessAndCompatibleReceiver:
      return 498;
    case Builtin::kConstructFunction:
      return 499;
    case Builtin::kConstructBoundFunction:
      return 500;
    case Builtin::kConstructedNonConstructable:
      return 501;
    case Builtin::kConstruct:
      return 502;
    case Builtin::kConstructVarargs:
      return 503;
    case Builtin::kConstructWithSpread_WithFeedback:
      return 504;
    case Builtin::kConstructWithArrayLike:
      return 505;
    case Builtin::kConstructWithArrayLike_WithFeedback:
      return 506;
    case Builtin::kConstructForwardVarargs:
      return 507;
    case Builtin::kConstructFunctionForwardVarargs:
      return 508;
    case Builtin::kConstruct_WithFeedback:
      return 509;
    case Builtin::kJSConstructStubGeneric:
      return 510;
    case Builtin::kJSBuiltinsConstructStub:
      return 511;
    case Builtin::kConstructProxy:
      return 512;
    case Builtin::kJSEntry:
      return 513;
    case Builtin::kJSConstructEntry:
      return 514;
    case Builtin::kJSRunMicrotasksEntry:
      return 515;
    case Builtin::kJSEntryTrampoline:
      return 516;
    case Builtin::kJSConstructEntryTrampoline:
      return 517;
    case Builtin::kResumeGeneratorTrampoline:
      return 518;
    case Builtin::kStringFromCodePointAt:
      return 519;
    case Builtin::kInterpreterEntryTrampoline:
      return 520;
    case Builtin::kInterpreterEntryTrampolineForProfiling:
      return 521;
    case Builtin::kInterpreterPushArgsThenCall:
      return 522;
    case Builtin::kInterpreterPushUndefinedAndArgsThenCall:
      return 523;
    case Builtin::kInterpreterPushArgsThenCallWithFinalSpread:
      return 524;
    case Builtin::kInterpreterPushArgsThenConstruct:
      return 525;
    case Builtin::kInterpreterPushArgsThenConstructArrayFunction:
      return 526;
    case Builtin::kInterpreterPushArgsThenConstructWithFinalSpread:
      return 527;
    case Builtin::kInterpreterEnterAtBytecode:
      return 528;
    case Builtin::kInterpreterEnterAtNextBytecode:
      return 529;
    case Builtin::kInterpreterOnStackReplacement:
      return 530;
    case Builtin::kBaselineOutOfLinePrologueDeopt:
      return 531;
    case Builtin::kBaselineOnStackReplacement:
      return 532;
    case Builtin::kBaselineOrInterpreterEnterAtBytecode:
      return 533;
    case Builtin::kBaselineOrInterpreterEnterAtNextBytecode:
      return 534;
    case Builtin::kInterpreterOnStackReplacement_ToBaseline:
      return 535;
    case Builtin::kMaglevOnStackReplacement:
      return 536;
    case Builtin::kMaglevOutOfLinePrologue:
      return 537;
    case Builtin::kNotifyDeoptimized:
      return 538;
    case Builtin::kContinueToCodeStubBuiltin:
      return 539;
    case Builtin::kContinueToCodeStubBuiltinWithResult:
      return 540;
    case Builtin::kContinueToJavaScriptBuiltin:
      return 541;
    case Builtin::kContinueToJavaScriptBuiltinWithResult:
      return 542;
    case Builtin::kCallApiCallback:
      return 543;
    case Builtin::kCallApiGetter:
      return 544;
    case Builtin::kHandleApiCall:
      return 545;
    case Builtin::kHandleApiCallAsFunction:
      return 546;
    case Builtin::kHandleApiCallAsConstructor:
      return 547;
    case Builtin::kAllocateInOldGeneration:
      return 548;
    case Builtin::kNewHeapNumber:
      return 549;
    case Builtin::kDebugBreakTrampoline:
      return 550;
    case Builtin::kRestartFrameTrampoline:
      return 551;
    case Builtin::kPlainPrimitiveToNumber:
      return 552;
    case Builtin::kBigIntToI64:
      return 553;
    case Builtin::kBigIntToI32Pair:
      return 554;
    case Builtin::kI64ToBigInt:
      return 555;
    case Builtin::kI32PairToBigInt:
      return 556;
    case Builtin::kToBooleanLazyDeoptContinuation:
      return 557;
    case Builtin::kStoreGlobalIC_Slow:
      return 558;
    case Builtin::kLoadIndexedInterceptorIC:
      return 559;
    case Builtin::kKeyedStoreIC_SloppyArguments_Standard:
      return 560;
    case Builtin::kKeyedStoreIC_SloppyArguments_GrowNoTransitionHandleCOW:
      return 561;
    case Builtin::kKeyedStoreIC_SloppyArguments_NoTransitionIgnoreOOB:
      return 562;
    case Builtin::kKeyedStoreIC_SloppyArguments_NoTransitionHandleCOW:
      return 563;
    case Builtin::kStoreFastElementIC_NoTransitionIgnoreOOB:
      return 564;
    case Builtin::kElementsTransitionAndStore_NoTransitionIgnoreOOB:
      return 565;
    case Builtin::kKeyedHasIC_SloppyArguments:
      return 566;
    case Builtin::kHasIndexedInterceptorIC:
      return 567;
    case Builtin::kRunMicrotasksTrampoline:
      return 568;
    case Builtin::kCopyDataProperties:
      return 569;
    case Builtin::kCopyDataPropertiesWithExcludedPropertiesOnStack:
      return 570;
    case Builtin::kCopyDataPropertiesWithExcludedProperties:
      return 571;
    case Builtin::kAbort:
      return 572;
    case Builtin::kAbortCSADcheck:
      return 573;
    case Builtin::kEmptyFunction:
      return 574;
    case Builtin::kIllegal:
      return 575;
    case Builtin::kStrictPoisonPillThrower:
      return 576;
    case Builtin::kUnsupportedThrower:
      return 577;
    case Builtin::kArrayNoArgumentConstructor_HoleySmi_DisableAllocationSites:
      return 578;
    case Builtin::
        kArrayNoArgumentConstructor_HoleyDouble_DisableAllocationSites:
      return 579;
    case Builtin::kArraySingleArgumentConstructor_PackedSmi_DontOverride:
      return 580;
    case Builtin::
        kArraySingleArgumentConstructor_PackedSmi_DisableAllocationSites:
      return 581;
    case Builtin::kArraySingleArgumentConstructor_Packed_DisableAllocationSites:
      return 582;
    case Builtin::
        kArraySingleArgumentConstructor_PackedDouble_DisableAllocationSites:
      return 583;
    case Builtin::kArrayNArgumentsConstructor:
      return 584;
    case Builtin::kArrayConcat:
      return 585;
    case Builtin::kArrayPrototypeFill:
      return 586;
    case Builtin::kArrayIncludesPackedDoubles:
      return 587;
    case Builtin::kArrayIncludesHoleyDoubles:
      return 588;
    case Builtin::kArrayIndexOfPackedDoubles:
      return 589;
    case Builtin::kArrayIndexOfHoleyDoubles:
      return 590;
    case Builtin::kArrayPop:
      return 591;
    case Builtin::kArrayPrototypeGroup:
      return 592;
    case Builtin::kArrayPrototypeGroupToMap:
      return 593;
    case Builtin::kArrayPush:
      return 594;
    case Builtin::kArrayShift:
      return 595;
    case Builtin::kArrayUnshift:
      return 596;
    case Builtin::kFlattenIntoArray:
      return 597;
    case Builtin::kFlatMapIntoArray:
      return 598;
    case Builtin::kArrayPrototypeFlat:
      return 599;
    case Builtin::kArrayPrototypeFlatMap:
      return 600;
    case Builtin::kArrayBufferConstructor:
      return 601;
    case Builtin::kArrayBufferConstructor_DoNotInitialize:
      return 602;
    case Builtin::kArrayBufferPrototypeSlice:
      return 603;
    case Builtin::kArrayBufferPrototypeResize:
      return 604;
    case Builtin::kArrayBufferPrototypeTransfer:
      return 605;
    case Builtin::kAsyncFunctionReject:
      return 606;
    case Builtin::kAsyncFunctionLazyDeoptContinuation:
      return 607;
    case Builtin::kAsyncFunctionAwaitRejectClosure:
      return 608;
    case Builtin::kBigIntConstructor:
      return 609;
    case Builtin::kBigIntAsUintN:
      return 610;
    case Builtin::kBigIntAsIntN:
      return 611;
    case Builtin::kBigIntPrototypeToLocaleString:
      return 612;
    case Builtin::kBigIntPrototypeToString:
      return 613;
    case Builtin::kBigIntPrototypeValueOf:
      return 614;
    case Builtin::kCallSitePrototypeGetColumnNumber:
      return 615;
    case Builtin::kCallSitePrototypeGetEnclosingColumnNumber:
      return 616;
    case Builtin::kCallSitePrototypeGetEnclosingLineNumber:
      return 617;
    case Builtin::kCallSitePrototypeGetEvalOrigin:
      return 618;
    case Builtin::kCallSitePrototypeGetFileName:
      return 619;
    case Builtin::kCallSitePrototypeGetFunction:
      return 620;
    case Builtin::kCallSitePrototypeGetFunctionName:
      return 621;
    case Builtin::kCallSitePrototypeGetLineNumber:
      return 622;
    case Builtin::kCallSitePrototypeGetMethodName:
      return 623;
    case Builtin::kCallSitePrototypeGetPosition:
      return 624;
    case Builtin::kCallSitePrototypeGetPromiseIndex:
      return 625;
    case Builtin::kCallSitePrototypeGetScriptHash:
      return 626;
    case Builtin::kCallSitePrototypeGetScriptNameOrSourceURL:
      return 627;
    case Builtin::kCallSitePrototypeGetThis:
      return 628;
    case Builtin::kCallSitePrototypeGetTypeName:
      return 629;
    case Builtin::kCallSitePrototypeIsAsync:
      return 630;
    case Builtin::kCallSitePrototypeIsConstructor:
      return 631;
    case Builtin::kCallSitePrototypeIsEval:
      return 632;
    case Builtin::kCallSitePrototypeIsNative:
      return 633;
    case Builtin::kCallSitePrototypeIsPromiseAll:
      return 634;
    case Builtin::kCallSitePrototypeIsToplevel:
      return 635;
    case Builtin::kCallSitePrototypeToString:
      return 636;
    case Builtin::kConsoleDebug:
      return 637;
    case Builtin::kConsoleError:
      return 638;
    case Builtin::kConsoleInfo:
      return 639;
    case Builtin::kConsoleLog:
      return 640;
    case Builtin::kConsoleWarn:
      return 641;
    case Builtin::kConsoleDir:
      return 642;
    case Builtin::kConsoleDirXml:
      return 643;
    case Builtin::kConsoleTable:
      return 644;
    case Builtin::kConsoleTrace:
      return 645;
    case Builtin::kConsoleGroup:
      return 646;
    case Builtin::kConsoleGroupCollapsed:
      return 647;
    case Builtin::kConsoleGroupEnd:
      return 648;
    case Builtin::kConsoleClear:
      return 649;
    case Builtin::kConsoleCount:
      return 650;
    case Builtin::kConsoleCountReset:
      return 651;
    case Builtin::kConsoleAssert:
      return 652;
    case Builtin::kConsoleProfile:
      return 653;
    case Builtin::kConsoleProfileEnd:
      return 654;
    case Builtin::kConsoleTime:
      return 655;
    case Builtin::kConsoleTimeLog:
      return 656;
    case Builtin::kConsoleTimeEnd:
      return 657;
    case Builtin::kConsoleTimeStamp:
      return 658;
    case Builtin::kConsoleContext:
      return 659;
    case Builtin::kDataViewConstructor:
      return 660;
    case Builtin::kDateConstructor:
      return 661;
    case Builtin::kDatePrototypeGetUTCDate:
      return 662;
    case Builtin::kDatePrototypeGetUTCDay:
      return 663;
    case Builtin::kDatePrototypeGetUTCFullYear:
      return 664;
    case Builtin::kDatePrototypeGetUTCHours:
      return 665;
    case Builtin::kDatePrototypeGetUTCMilliseconds:
      return 666;
    case Builtin::kDatePrototypeGetUTCMinutes:
      return 667;
    case Builtin::kDatePrototypeGetUTCMonth:
      return 668;
    case Builtin::kDatePrototypeGetUTCSeconds:
      return 669;
    case Builtin::kDatePrototypeGetYear:
      return 670;
    case Builtin::kDatePrototypeSetYear:
      return 671;
    case Builtin::kDateNow:
      return 672;
    case Builtin::kDateParse:
      return 673;
    case Builtin::kDatePrototypeSetDate:
      return 674;
    case Builtin::kDatePrototypeSetFullYear:
      return 675;
    case Builtin::kDatePrototypeSetHours:
      return 676;
    case Builtin::kDatePrototypeSetMilliseconds:
      return 677;
    case Builtin::kDatePrototypeSetMinutes:
      return 678;
    case Builtin::kDatePrototypeSetMonth:
      return 679;
    case Builtin::kDatePrototypeSetSeconds:
      return 680;
    case Builtin::kDatePrototypeSetTime:
      return 681;
    case Builtin::kDatePrototypeSetUTCDate:
      return 682;
    case Builtin::kDatePrototypeSetUTCFullYear:
      return 683;
    case Builtin::kDatePrototypeSetUTCHours:
      return 684;
    case Builtin::kDatePrototypeSetUTCMilliseconds:
      return 685;
    case Builtin::kDatePrototypeSetUTCMinutes:
      return 686;
    case Builtin::kDatePrototypeSetUTCMonth:
      return 687;
    case Builtin::kDatePrototypeSetUTCSeconds:
      return 688;
    case Builtin::kDatePrototypeToDateString:
      return 689;
    case Builtin::kDatePrototypeToISOString:
      return 690;
    case Builtin::kDatePrototypeToUTCString:
      return 691;
    case Builtin::kDatePrototypeToString:
      return 692;
    case Builtin::kDatePrototypeToTimeString:
      return 693;
    case Builtin::kDatePrototypeToJson:
      return 694;
    case Builtin::kDateUTC:
      return 695;
    case Builtin::kErrorConstructor:
      return 696;
    case Builtin::kErrorCaptureStackTrace:
      return 697;
    case Builtin::kErrorPrototypeToString:
      return 698;
    case Builtin::kFunctionConstructor:
      return 699;
    case Builtin::kFunctionPrototypeApply:
      return 700;
    case Builtin::kFunctionPrototypeBind:
      return 701;
    case Builtin::kFunctionPrototypeCall:
      return 702;
    case Builtin::kFunctionPrototypeToString:
      return 703;
    case Builtin::kGeneratorFunctionConstructor:
      return 704;
    case Builtin::kGeneratorPrototypeThrow:
      return 705;
    case Builtin::kAsyncFunctionConstructor:
      return 706;
    case Builtin::kGetIteratorWithFeedbackLazyDeoptContinuation:
      return 707;
    case Builtin::kCallIteratorWithFeedbackLazyDeoptContinuation:
      return 708;
    case Builtin::kGlobalDecodeURI:
      return 709;
    case Builtin::kGlobalDecodeURIComponent:
      return 710;
    case Builtin::kGlobalEncodeURI:
      return 711;
    case Builtin::kGlobalEncodeURIComponent:
      return 712;
    case Builtin::kGlobalEscape:
      return 713;
    case Builtin::kGlobalUnescape:
      return 714;
    case Builtin::kGlobalEval:
      return 715;
    case Builtin::kJsonParse:
      return 716;
    case Builtin::kJsonStringify:
      return 717;
    case Builtin::kJsonRawJson:
      return 718;
    case Builtin::kJsonIsRawJson:
      return 719;
    case Builtin::kWebSnapshotSerialize:
      return 720;
    case Builtin::kWebSnapshotDeserialize:
      return 721;
    case Builtin::kDefineNamedOwnICTrampoline:
      return 722;
    case Builtin::kDefineKeyedOwnICTrampoline:
      return 723;
    case Builtin::kDefineKeyedOwnICBaseline:
      return 724;
    case Builtin::kLookupContextTrampoline:
      return 725;
    case Builtin::kLookupContextInsideTypeofTrampoline:
      return 726;
    case Builtin::kLookupContextInsideTypeofBaseline:
      return 727;
    case Builtin::kLookupGlobalICTrampoline:
      return 728;
    case Builtin::kLookupGlobalICInsideTypeofTrampoline:
      return 729;
    case Builtin::kCloneObjectIC:
      return 730;
    case Builtin::kCloneObjectICBaseline:
      return 731;
    case Builtin::kCloneObjectIC_Slow:
      return 732;
    case Builtin::kIterableToFixedArray:
      return 733;
    case Builtin::kIterableToFixedArrayWithSymbolLookupSlow:
      return 734;
    case Builtin::kIterableToFixedArrayForWasm:
      return 735;
    case Builtin::kStringListFromIterable:
      return 736;
    case Builtin::kMapPrototypeClear:
      return 737;
    case Builtin::kNumberPrototypeToExponential:
      return 738;
    case Builtin::kNumberPrototypeToFixed:
      return 739;
    case Builtin::kNumberPrototypeToLocaleString:
      return 740;
    case Builtin::kNumberPrototypeToPrecision:
      return 741;
    case Builtin::kSameValue:
      return 742;
    case Builtin::kExponentiateSmi_Baseline:
      return 743;
    case Builtin::kDivide_WithFeedback:
      return 744;
    case Builtin::kExponentiate_WithFeedback:
      return 745;
    case Builtin::kBitwiseAnd_WithFeedback:
      return 746;
    case Builtin::kBitwiseXor_WithFeedback:
      return 747;
    case Builtin::kShiftLeft_WithFeedback:
      return 748;
    case Builtin::kShiftRight_WithFeedback:
      return 749;
    case Builtin::kShiftRightLogical_WithFeedback:
      return 750;
    case Builtin::kLessThanOrEqual_WithFeedback:
      return 751;
    case Builtin::kBitwiseNot_WithFeedback:
      return 752;
    case Builtin::kDecrement_WithFeedback:
      return 753;
    case Builtin::kIncrement_WithFeedback:
      return 754;
    case Builtin::kNegate_WithFeedback:
      return 755;
    case Builtin::kObjectDefineGetter:
      return 756;
    case Builtin::kObjectDefineProperties:
      return 757;
    case Builtin::kObjectDefineProperty:
      return 758;
    case Builtin::kObjectDefineSetter:
      return 759;
    case Builtin::kObjectEntries:
      return 760;
    case Builtin::kObjectFreeze:
      return 761;
    case Builtin::kObjectGetOwnPropertyDescriptors:
      return 762;
    case Builtin::kObjectGetOwnPropertySymbols:
      return 763;
    case Builtin::kObjectHasOwn:
      return 764;
    case Builtin::kObjectIsFrozen:
      return 765;
    case Builtin::kObjectIsSealed:
      return 766;
    case Builtin::kObjectLookupGetter:
      return 767;
    case Builtin::kObjectLookupSetter:
      return 768;
    case Builtin::kObjectPrototypeIsPrototypeOf:
      return 769;
    case Builtin::kObjectPrototypePropertyIsEnumerable:
      return 770;
    case Builtin::kObjectPrototypeGetProto:
      return 771;
    case Builtin::kObjectPrototypeSetProto:
      return 772;
    case Builtin::kObjectSeal:
      return 773;
    case Builtin::kObjectValues:
      return 774;
    case Builtin::kOrdinaryHasInstance:
      return 775;
    case Builtin::kInstanceOf:
      return 776;
    case Builtin::kReflectApply:
      return 777;
    case Builtin::kReflectConstruct:
      return 778;
    case Builtin::kReflectDefineProperty:
      return 779;
    case Builtin::kReflectGetOwnPropertyDescriptor:
      return 780;
    case Builtin::kReflectOwnKeys:
      return 781;
    case Builtin::kReflectSet:
      return 782;
    case Builtin::kRegExpCapture1Getter:
      return 783;
    case Builtin::kRegExpCapture2Getter:
      return 784;
    case Builtin::kRegExpCapture3Getter:
      return 785;
    case Builtin::kRegExpCapture4Getter:
      return 786;
    case Builtin::kRegExpCapture5Getter:
      return 787;
    case Builtin::kRegExpCapture6Getter:
      return 788;
    case Builtin::kRegExpCapture7Getter:
      return 789;
    case Builtin::kRegExpCapture8Getter:
      return 790;
    case Builtin::kRegExpCapture9Getter:
      return 791;
    case Builtin::kRegExpInputGetter:
      return 792;
    case Builtin::kRegExpInputSetter:
      return 793;
    case Builtin::kRegExpLastMatchGetter:
      return 794;
    case Builtin::kRegExpLastParenGetter:
      return 795;
    case Builtin::kRegExpLeftContextGetter:
      return 796;
    case Builtin::kRegExpPrototypeCompile:
      return 797;
    case Builtin::kRegExpPrototypeToString:
      return 798;
    case Builtin::kRegExpRightContextGetter:
      return 799;
    case Builtin::kRegExpInterpreterTrampoline:
      return 800;
    case Builtin::kRegExpExperimentalTrampoline:
      return 801;
    case Builtin::kSetPrototypeClear:
      return 802;
    case Builtin::kShadowRealmConstructor:
      return 803;
    case Builtin::kShadowRealmGetWrappedValue:
      return 804;
    case Builtin::kShadowRealmPrototypeEvaluate:
      return 805;
    case Builtin::kShadowRealmPrototypeImportValue:
      return 806;
    case Builtin::kShadowRealmImportValueFulfilled:
      return 807;
    case Builtin::kShadowRealmImportValueRejected:
      return 808;
    case Builtin::kSharedArrayBufferPrototypeGetByteLength:
      return 809;
    case Builtin::kSharedArrayBufferPrototypeSlice:
      return 810;
    case Builtin::kSharedArrayBufferPrototypeGrow:
      return 811;
    case Builtin::kAtomicsLoad:
      return 812;
    case Builtin::kAtomicsStore:
      return 813;
    case Builtin::kAtomicsExchange:
      return 814;
    case Builtin::kAtomicsCompareExchange:
      return 815;
    case Builtin::kAtomicsAdd:
      return 816;
    case Builtin::kAtomicsSub:
      return 817;
    case Builtin::kAtomicsAnd:
      return 818;
    case Builtin::kAtomicsOr:
      return 819;
    case Builtin::kAtomicsXor:
      return 820;
    case Builtin::kAtomicsNotify:
      return 821;
    case Builtin::kAtomicsIsLockFree:
      return 822;
    case Builtin::kAtomicsWait:
      return 823;
    case Builtin::kAtomicsWaitAsync:
      return 824;
    case Builtin::kStringFromCodePoint:
      return 825;
    case Builtin::kStringPrototypeLastIndexOf:
      return 826;
    case Builtin::kStringPrototypeMatchAll:
      return 827;
    case Builtin::kStringPrototypeLocaleCompare:
      return 828;
    case Builtin::kStringRaw:
      return 829;
    case Builtin::kSymbolConstructor:
      return 830;
    case Builtin::kSymbolFor:
      return 831;
    case Builtin::kSymbolKeyFor:
      return 832;
    case Builtin::kTypedArrayBaseConstructor:
      return 833;
    case Builtin::kTypedArrayPrototypeBuffer:
      return 834;
    case Builtin::kTypedArrayPrototypeByteOffset:
      return 835;
    case Builtin::kTypedArrayPrototypeCopyWithin:
      return 836;
    case Builtin::kTypedArrayPrototypeFill:
      return 837;
    case Builtin::kTypedArrayPrototypeIncludes:
      return 838;
    case Builtin::kTypedArrayPrototypeIndexOf:
      return 839;
    case Builtin::kTypedArrayPrototypeLastIndexOf:
      return 840;
    case Builtin::kTypedArrayPrototypeReverse:
      return 841;
    case Builtin::kTypedArrayPrototypeToStringTag:
      return 842;
    case Builtin::kTypedArrayPrototypeMap:
      return 843;
    case Builtin::kGenericJSToWasmWrapper:
      return 844;
    case Builtin::kWasmReturnPromiseOnSuspend:
      return 845;
    case Builtin::kWasmSuspend:
      return 846;
    case Builtin::kWasmResume:
      return 847;
    case Builtin::kWasmReject:
      return 848;
    case Builtin::kWasmCompileLazy:
      return 849;
    case Builtin::kWasmLiftoffFrameSetup:
      return 850;
    case Builtin::kWasmDebugBreak:
      return 851;
    case Builtin::kWasmOnStackReplace:
      return 852;
    case Builtin::kWasmFloat32ToNumber:
      return 853;
    case Builtin::kWasmFloat64ToNumber:
      return 854;
    case Builtin::kJSToWasmLazyDeoptContinuation:
      return 855;
    case Builtin::kWeakMapPrototypeDelete:
      return 856;
    case Builtin::kWeakSetPrototypeDelete:
      return 857;
    case Builtin::kWeakCollectionDelete:
      return 858;
    case Builtin::kSharedStructTypeConstructor:
      return 859;
    case Builtin::kSharedStructConstructor:
      return 860;
    case Builtin::kSharedArrayConstructor:
      return 861;
    case Builtin::kAtomicsMutexConstructor:
      return 862;
    case Builtin::kAtomicsMutexLock:
      return 863;
    case Builtin::kAtomicsMutexTryLock:
      return 864;
    case Builtin::kAtomicsConditionConstructor:
      return 865;
    case Builtin::kAtomicsConditionWait:
      return 866;
    case Builtin::kAtomicsConditionNotify:
      return 867;
    case Builtin::kAsyncGeneratorReject:
      return 868;
    case Builtin::kAsyncGeneratorReturn:
      return 869;
    case Builtin::kAsyncGeneratorFunctionConstructor:
      return 870;
    case Builtin::kAsyncGeneratorPrototypeReturn:
      return 871;
    case Builtin::kAsyncGeneratorPrototypeThrow:
      return 872;
    case Builtin::kAsyncGeneratorAwaitCaught:
      return 873;
    case Builtin::kAsyncGeneratorAwaitRejectClosure:
      return 874;
    case Builtin::kAsyncGeneratorReturnClosedResolveClosure:
      return 875;
    case Builtin::kAsyncGeneratorReturnClosedRejectClosure:
      return 876;
    case Builtin::kAsyncGeneratorReturnResolveClosure:
      return 877;
    case Builtin::kAsyncFromSyncIteratorPrototypeNext:
      return 878;
    case Builtin::kAsyncFromSyncIteratorPrototypeThrow:
      return 879;
    case Builtin::kAsyncFromSyncIteratorPrototypeReturn:
      return 880;
    case Builtin::kAsyncIteratorValueUnwrap:
      return 881;
    case Builtin::kCEntry_Return1_DontSaveFPRegs_ArgvOnStack_NoBuiltinExit:
      return 882;
    case Builtin::kCEntry_Return1_DontSaveFPRegs_ArgvOnStack_BuiltinExit:
      return 883;
    case Builtin::kCEntry_Return1_DontSaveFPRegs_ArgvInRegister_NoBuiltinExit:
      return 884;
    case Builtin::kCEntry_Return1_SaveFPRegs_ArgvOnStack_NoBuiltinExit:
      return 885;
    case Builtin::kCEntry_Return1_SaveFPRegs_ArgvOnStack_BuiltinExit:
      return 886;
    case Builtin::kCEntry_Return2_DontSaveFPRegs_ArgvOnStack_NoBuiltinExit:
      return 887;
    case Builtin::kCEntry_Return2_DontSaveFPRegs_ArgvOnStack_BuiltinExit:
      return 888;
    case Builtin::kCEntry_Return2_DontSaveFPRegs_ArgvInRegister_NoBuiltinExit:
      return 889;
    case Builtin::kCEntry_Return2_SaveFPRegs_ArgvOnStack_NoBuiltinExit:
      return 890;
    case Builtin::kCEntry_Return2_SaveFPRegs_ArgvOnStack_BuiltinExit:
      return 891;
    case Builtin::kDirectCEntry:
      return 892;
    case Builtin::kDoubleToI:
      return 893;
    case Builtin::kMemCopyUint8Uint8:
      return 894;
    case Builtin::kMemMove:
      return 895;
    case Builtin::kIsTraceCategoryEnabled:
      return 896;
    case Builtin::kTrace:
      return 897;
    case Builtin::kFinalizationRegistryUnregister:
      return 898;
    case Builtin::kAsyncModuleEvaluate:
      return 899;
    case Builtin::kCallAsyncModuleFulfilled:
      return 900;
    case Builtin::kCallAsyncModuleRejected:
      return 901;
    case Builtin::kTemporalNowTimeZone:
      return 902;
    case Builtin::kTemporalNowInstant:
      return 903;
    case Builtin::kTemporalNowPlainDateTime:
      return 904;
    case Builtin::kTemporalNowPlainDateTimeISO:
      return 905;
    case Builtin::kTemporalNowZonedDateTime:
      return 906;
    case Builtin::kTemporalNowZonedDateTimeISO:
      return 907;
    case Builtin::kTemporalNowPlainDate:
      return 908;
    case Builtin::kTemporalNowPlainDateISO:
      return 909;
    case Builtin::kTemporalNowPlainTimeISO:
      return 910;
    case Builtin::kTemporalPlainDateConstructor:
      return 911;
    case Builtin::kTemporalPlainDateFrom:
      return 912;
    case Builtin::kTemporalPlainDateCompare:
      return 913;
    case Builtin::kTemporalPlainDatePrototypeCalendar:
      return 914;
    case Builtin::kTemporalPlainDatePrototypeYear:
      return 915;
    case Builtin::kTemporalPlainDatePrototypeMonth:
      return 916;
    case Builtin::kTemporalPlainDatePrototypeMonthCode:
      return 917;
    case Builtin::kTemporalPlainDatePrototypeDay:
      return 918;
    case Builtin::kTemporalPlainDatePrototypeDayOfWeek:
      return 919;
    case Builtin::kTemporalPlainDatePrototypeDayOfYear:
      return 920;
    case Builtin::kTemporalPlainDatePrototypeWeekOfYear:
      return 921;
    case Builtin::kTemporalPlainDatePrototypeDaysInWeek:
      return 922;
    case Builtin::kTemporalPlainDatePrototypeDaysInMonth:
      return 923;
    case Builtin::kTemporalPlainDatePrototypeDaysInYear:
      return 924;
    case Builtin::kTemporalPlainDatePrototypeMonthsInYear:
      return 925;
    case Builtin::kTemporalPlainDatePrototypeInLeapYear:
      return 926;
    case Builtin::kTemporalPlainDatePrototypeToPlainYearMonth:
      return 927;
    case Builtin::kTemporalPlainDatePrototypeToPlainMonthDay:
      return 928;
    case Builtin::kTemporalPlainDatePrototypeGetISOFields:
      return 929;
    case Builtin::kTemporalPlainDatePrototypeAdd:
      return 930;
    case Builtin::kTemporalPlainDatePrototypeSubtract:
      return 931;
    case Builtin::kTemporalPlainDatePrototypeWith:
      return 932;
    case Builtin::kTemporalPlainDatePrototypeWithCalendar:
      return 933;
    case Builtin::kTemporalPlainDatePrototypeUntil:
      return 934;
    case Builtin::kTemporalPlainDatePrototypeSince:
      return 935;
    case Builtin::kTemporalPlainDatePrototypeEquals:
      return 936;
    case Builtin::kTemporalPlainDatePrototypeToPlainDateTime:
      return 937;
    case Builtin::kTemporalPlainDatePrototypeToZonedDateTime:
      return 938;
    case Builtin::kTemporalPlainDatePrototypeToString:
      return 939;
    case Builtin::kTemporalPlainDatePrototypeToJSON:
      return 940;
    case Builtin::kTemporalPlainDatePrototypeToLocaleString:
      return 941;
    case Builtin::kTemporalPlainDatePrototypeValueOf:
      return 942;
    case Builtin::kTemporalPlainTimeConstructor:
      return 943;
    case Builtin::kTemporalPlainTimeFrom:
      return 944;
    case Builtin::kTemporalPlainTimeCompare:
      return 945;
    case Builtin::kTemporalPlainTimePrototypeCalendar:
      return 946;
    case Builtin::kTemporalPlainTimePrototypeHour:
      return 947;
    case Builtin::kTemporalPlainTimePrototypeMinute:
      return 948;
    case Builtin::kTemporalPlainTimePrototypeSecond:
      return 949;
    case Builtin::kTemporalPlainTimePrototypeMillisecond:
      return 950;
    case Builtin::kTemporalPlainTimePrototypeMicrosecond:
      return 951;
    case Builtin::kTemporalPlainTimePrototypeNanosecond:
      return 952;
    case Builtin::kTemporalPlainTimePrototypeAdd:
      return 953;
    case Builtin::kTemporalPlainTimePrototypeSubtract:
      return 954;
    case Builtin::kTemporalPlainTimePrototypeWith:
      return 955;
    case Builtin::kTemporalPlainTimePrototypeUntil:
      return 956;
    case Builtin::kTemporalPlainTimePrototypeSince:
      return 957;
    case Builtin::kTemporalPlainTimePrototypeRound:
      return 958;
    case Builtin::kTemporalPlainTimePrototypeEquals:
      return 959;
    case Builtin::kTemporalPlainTimePrototypeToPlainDateTime:
      return 960;
    case Builtin::kTemporalPlainTimePrototypeToZonedDateTime:
      return 961;
    case Builtin::kTemporalPlainTimePrototypeGetISOFields:
      return 962;
    case Builtin::kTemporalPlainTimePrototypeToString:
      return 963;
    case Builtin::kTemporalPlainTimePrototypeToJSON:
      return 964;
    case Builtin::kTemporalPlainTimePrototypeToLocaleString:
      return 965;
    case Builtin::kTemporalPlainTimePrototypeValueOf:
      return 966;
    case Builtin::kTemporalPlainDateTimeConstructor:
      return 967;
    case Builtin::kTemporalPlainDateTimeFrom:
      return 968;
    case Builtin::kTemporalPlainDateTimeCompare:
      return 969;
    case Builtin::kTemporalPlainDateTimePrototypeCalendar:
      return 970;
    case Builtin::kTemporalPlainDateTimePrototypeYear:
      return 971;
    case Builtin::kTemporalPlainDateTimePrototypeMonth:
      return 972;
    case Builtin::kTemporalPlainDateTimePrototypeMonthCode:
      return 973;
    case Builtin::kTemporalPlainDateTimePrototypeDay:
      return 974;
    case Builtin::kTemporalPlainDateTimePrototypeHour:
      return 975;
    case Builtin::kTemporalPlainDateTimePrototypeMinute:
      return 976;
    case Builtin::kTemporalPlainDateTimePrototypeSecond:
      return 977;
    case Builtin::kTemporalPlainDateTimePrototypeMillisecond:
      return 978;
    case Builtin::kTemporalPlainDateTimePrototypeMicrosecond:
      return 979;
    case Builtin::kTemporalPlainDateTimePrototypeNanosecond:
      return 980;
    case Builtin::kTemporalPlainDateTimePrototypeDayOfWeek:
      return 981;
    case Builtin::kTemporalPlainDateTimePrototypeDayOfYear:
      return 982;
    case Builtin::kTemporalPlainDateTimePrototypeWeekOfYear:
      return 983;
    case Builtin::kTemporalPlainDateTimePrototypeDaysInWeek:
      return 984;
    case Builtin::kTemporalPlainDateTimePrototypeDaysInMonth:
      return 985;
    case Builtin::kTemporalPlainDateTimePrototypeDaysInYear:
      return 986;
    case Builtin::kTemporalPlainDateTimePrototypeMonthsInYear:
      return 987;
    case Builtin::kTemporalPlainDateTimePrototypeInLeapYear:
      return 988;
    case Builtin::kTemporalPlainDateTimePrototypeWith:
      return 989;
    case Builtin::kTemporalPlainDateTimePrototypeWithPlainTime:
      return 990;
    case Builtin::kTemporalPlainDateTimePrototypeWithPlainDate:
      return 991;
    case Builtin::kTemporalPlainDateTimePrototypeWithCalendar:
      return 992;
    case Builtin::kTemporalPlainDateTimePrototypeAdd:
      return 993;
    case Builtin::kTemporalPlainDateTimePrototypeSubtract:
      return 994;
    case Builtin::kTemporalPlainDateTimePrototypeUntil:
      return 995;
    case Builtin::kTemporalPlainDateTimePrototypeSince:
      return 996;
    case Builtin::kTemporalPlainDateTimePrototypeRound:
      return 997;
    case Builtin::kTemporalPlainDateTimePrototypeEquals:
      return 998;
    case Builtin::kTemporalPlainDateTimePrototypeToString:
      return 999;
    case Builtin::kTemporalPlainDateTimePrototypeToJSON:
      return 1000;
    case Builtin::kTemporalPlainDateTimePrototypeToLocaleString:
      return 1001;
    case Builtin::kTemporalPlainDateTimePrototypeValueOf:
      return 1002;
    case Builtin::kTemporalPlainDateTimePrototypeToZonedDateTime:
      return 1003;
    case Builtin::kTemporalPlainDateTimePrototypeToPlainDate:
      return 1004;
    case Builtin::kTemporalPlainDateTimePrototypeToPlainYearMonth:
      return 1005;
    case Builtin::kTemporalPlainDateTimePrototypeToPlainMonthDay:
      return 1006;
    case Builtin::kTemporalPlainDateTimePrototypeToPlainTime:
      return 1007;
    case Builtin::kTemporalPlainDateTimePrototypeGetISOFields:
      return 1008;
    case Builtin::kTemporalZonedDateTimeConstructor:
      return 1009;
    case Builtin::kTemporalZonedDateTimeFrom:
      return 1010;
    case Builtin::kTemporalZonedDateTimeCompare:
      return 1011;
    case Builtin::kTemporalZonedDateTimePrototypeCalendar:
      return 1012;
    case Builtin::kTemporalZonedDateTimePrototypeTimeZone:
      return 1013;
    case Builtin::kTemporalZonedDateTimePrototypeYear:
      return 1014;
    case Builtin::kTemporalZonedDateTimePrototypeMonth:
      return 1015;
    case Builtin::kTemporalZonedDateTimePrototypeMonthCode:
      return 1016;
    case Builtin::kTemporalZonedDateTimePrototypeDay:
      return 1017;
    case Builtin::kTemporalZonedDateTimePrototypeHour:
      return 1018;
    case Builtin::kTemporalZonedDateTimePrototypeMinute:
      return 1019;
    case Builtin::kTemporalZonedDateTimePrototypeSecond:
      return 1020;
    case Builtin::kTemporalZonedDateTimePrototypeMillisecond:
      return 1021;
    case Builtin::kTemporalZonedDateTimePrototypeMicrosecond:
      return 1022;
    case Builtin::kTemporalZonedDateTimePrototypeNanosecond:
      return 1023;
    case Builtin::kTemporalZonedDateTimePrototypeEpochSeconds:
      return 1024;
    case Builtin::kTemporalZonedDateTimePrototypeEpochMilliseconds:
      return 1025;
    case Builtin::kTemporalZonedDateTimePrototypeEpochMicroseconds:
      return 1026;
    case Builtin::kTemporalZonedDateTimePrototypeEpochNanoseconds:
      return 1027;
    case Builtin::kTemporalZonedDateTimePrototypeDayOfWeek:
      return 1028;
    case Builtin::kTemporalZonedDateTimePrototypeDayOfYear:
      return 1029;
    case Builtin::kTemporalZonedDateTimePrototypeWeekOfYear:
      return 1030;
    case Builtin::kTemporalZonedDateTimePrototypeHoursInDay:
      return 1031;
    case Builtin::kTemporalZonedDateTimePrototypeDaysInWeek:
      return 1032;
    case Builtin::kTemporalZonedDateTimePrototypeDaysInMonth:
      return 1033;
    case Builtin::kTemporalZonedDateTimePrototypeDaysInYear:
      return 1034;
    case Builtin::kTemporalZonedDateTimePrototypeMonthsInYear:
      return 1035;
    case Builtin::kTemporalZonedDateTimePrototypeInLeapYear:
      return 1036;
    case Builtin::kTemporalZonedDateTimePrototypeOffsetNanoseconds:
      return 1037;
    case Builtin::kTemporalZonedDateTimePrototypeOffset:
      return 1038;
    case Builtin::kTemporalZonedDateTimePrototypeWith:
      return 1039;
    case Builtin::kTemporalZonedDateTimePrototypeWithPlainTime:
      return 1040;
    case Builtin::kTemporalZonedDateTimePrototypeWithPlainDate:
      return 1041;
    case Builtin::kTemporalZonedDateTimePrototypeWithTimeZone:
      return 1042;
    case Builtin::kTemporalZonedDateTimePrototypeWithCalendar:
      return 1043;
    case Builtin::kTemporalZonedDateTimePrototypeAdd:
      return 1044;
    case Builtin::kTemporalZonedDateTimePrototypeSubtract:
      return 1045;
    case Builtin::kTemporalZonedDateTimePrototypeUntil:
      return 1046;
    case Builtin::kTemporalZonedDateTimePrototypeSince:
      return 1047;
    case Builtin::kTemporalZonedDateTimePrototypeRound:
      return 1048;
    case Builtin::kTemporalZonedDateTimePrototypeEquals:
      return 1049;
    case Builtin::kTemporalZonedDateTimePrototypeToString:
      return 1050;
    case Builtin::kTemporalZonedDateTimePrototypeToJSON:
      return 1051;
    case Builtin::kTemporalZonedDateTimePrototypeToLocaleString:
      return 1052;
    case Builtin::kTemporalZonedDateTimePrototypeValueOf:
      return 1053;
    case Builtin::kTemporalZonedDateTimePrototypeStartOfDay:
      return 1054;
    case Builtin::kTemporalZonedDateTimePrototypeToInstant:
      return 1055;
    case Builtin::kTemporalZonedDateTimePrototypeToPlainDate:
      return 1056;
    case Builtin::kTemporalZonedDateTimePrototypeToPlainTime:
      return 1057;
    case Builtin::kTemporalZonedDateTimePrototypeToPlainDateTime:
      return 1058;
    case Builtin::kTemporalZonedDateTimePrototypeToPlainYearMonth:
      return 1059;
    case Builtin::kTemporalZonedDateTimePrototypeToPlainMonthDay:
      return 1060;
    case Builtin::kTemporalZonedDateTimePrototypeGetISOFields:
      return 1061;
    case Builtin::kTemporalDurationConstructor:
      return 1062;
    case Builtin::kTemporalDurationFrom:
      return 1063;
    case Builtin::kTemporalDurationCompare:
      return 1064;
    case Builtin::kTemporalDurationPrototypeYears:
      return 1065;
    case Builtin::kTemporalDurationPrototypeMonths:
      return 1066;
    case Builtin::kTemporalDurationPrototypeWeeks:
      return 1067;
    case Builtin::kTemporalDurationPrototypeDays:
      return 1068;
    case Builtin::kTemporalDurationPrototypeHours:
      return 1069;
    case Builtin::kTemporalDurationPrototypeMinutes:
      return 1070;
    case Builtin::kTemporalDurationPrototypeSeconds:
      return 1071;
    case Builtin::kTemporalDurationPrototypeMilliseconds:
      return 1072;
    case Builtin::kTemporalDurationPrototypeMicroseconds:
      return 1073;
    case Builtin::kTemporalDurationPrototypeNanoseconds:
      return 1074;
    case Builtin::kTemporalDurationPrototypeSign:
      return 1075;
    case Builtin::kTemporalDurationPrototypeBlank:
      return 1076;
    case Builtin::kTemporalDurationPrototypeWith:
      return 1077;
    case Builtin::kTemporalDurationPrototypeNegated:
      return 1078;
    case Builtin::kTemporalDurationPrototypeAbs:
      return 1079;
    case Builtin::kTemporalDurationPrototypeAdd:
      return 1080;
    case Builtin::kTemporalDurationPrototypeSubtract:
      return 1081;
    case Builtin::kTemporalDurationPrototypeRound:
      return 1082;
    case Builtin::kTemporalDurationPrototypeTotal:
      return 1083;
    case Builtin::kTemporalDurationPrototypeToString:
      return 1084;
    case Builtin::kTemporalDurationPrototypeToJSON:
      return 1085;
    case Builtin::kTemporalDurationPrototypeToLocaleString:
      return 1086;
    case Builtin::kTemporalDurationPrototypeValueOf:
      return 1087;
    case Builtin::kTemporalInstantConstructor:
      return 1088;
    case Builtin::kTemporalInstantFrom:
      return 1089;
    case Builtin::kTemporalInstantFromEpochSeconds:
      return 1090;
    case Builtin::kTemporalInstantFromEpochMilliseconds:
      return 1091;
    case Builtin::kTemporalInstantFromEpochMicroseconds:
      return 1092;
    case Builtin::kTemporalInstantFromEpochNanoseconds:
      return 1093;
    case Builtin::kTemporalInstantCompare:
      return 1094;
    case Builtin::kTemporalInstantPrototypeEpochSeconds:
      return 1095;
    case Builtin::kTemporalInstantPrototypeEpochMilliseconds:
      return 1096;
    case Builtin::kTemporalInstantPrototypeEpochMicroseconds:
      return 1097;
    case Builtin::kTemporalInstantPrototypeEpochNanoseconds:
      return 1098;
    case Builtin::kTemporalInstantPrototypeAdd:
      return 1099;
    case Builtin::kTemporalInstantPrototypeSubtract:
      return 1100;
    case Builtin::kTemporalInstantPrototypeUntil:
      return 1101;
    case Builtin::kTemporalInstantPrototypeSince:
      return 1102;
    case Builtin::kTemporalInstantPrototypeRound:
      return 1103;
    case Builtin::kTemporalInstantPrototypeEquals:
      return 1104;
    case Builtin::kTemporalInstantPrototypeToString:
      return 1105;
    case Builtin::kTemporalInstantPrototypeToJSON:
      return 1106;
    case Builtin::kTemporalInstantPrototypeToLocaleString:
      return 1107;
    case Builtin::kTemporalInstantPrototypeValueOf:
      return 1108;
    case Builtin::kTemporalInstantPrototypeToZonedDateTime:
      return 1109;
    case Builtin::kTemporalInstantPrototypeToZonedDateTimeISO:
      return 1110;
    case Builtin::kTemporalPlainYearMonthConstructor:
      return 1111;
    case Builtin::kTemporalPlainYearMonthFrom:
      return 1112;
    case Builtin::kTemporalPlainYearMonthCompare:
      return 1113;
    case Builtin::kTemporalPlainYearMonthPrototypeCalendar:
      return 1114;
    case Builtin::kTemporalPlainYearMonthPrototypeYear:
      return 1115;
    case Builtin::kTemporalPlainYearMonthPrototypeMonth:
      return 1116;
    case Builtin::kTemporalPlainYearMonthPrototypeMonthCode:
      return 1117;
    case Builtin::kTemporalPlainYearMonthPrototypeDaysInYear:
      return 1118;
    case Builtin::kTemporalPlainYearMonthPrototypeDaysInMonth:
      return 1119;
    case Builtin::kTemporalPlainYearMonthPrototypeMonthsInYear:
      return 1120;
    case Builtin::kTemporalPlainYearMonthPrototypeInLeapYear:
      return 1121;
    case Builtin::kTemporalPlainYearMonthPrototypeWith:
      return 1122;
    case Builtin::kTemporalPlainYearMonthPrototypeAdd:
      return 1123;
    case Builtin::kTemporalPlainYearMonthPrototypeSubtract:
      return 1124;
    case Builtin::kTemporalPlainYearMonthPrototypeUntil:
      return 1125;
    case Builtin::kTemporalPlainYearMonthPrototypeSince:
      return 1126;
    case Builtin::kTemporalPlainYearMonthPrototypeEquals:
      return 1127;
    case Builtin::kTemporalPlainYearMonthPrototypeToString:
      return 1128;
    case Builtin::kTemporalPlainYearMonthPrototypeToJSON:
      return 1129;
    case Builtin::kTemporalPlainYearMonthPrototypeToLocaleString:
      return 1130;
    case Builtin::kTemporalPlainYearMonthPrototypeValueOf:
      return 1131;
    case Builtin::kTemporalPlainYearMonthPrototypeToPlainDate:
      return 1132;
    case Builtin::kTemporalPlainYearMonthPrototypeGetISOFields:
      return 1133;
    case Builtin::kTemporalPlainMonthDayConstructor:
      return 1134;
    case Builtin::kTemporalPlainMonthDayFrom:
      return 1135;
    case Builtin::kTemporalPlainMonthDayPrototypeCalendar:
      return 1136;
    case Builtin::kTemporalPlainMonthDayPrototypeMonthCode:
      return 1137;
    case Builtin::kTemporalPlainMonthDayPrototypeDay:
      return 1138;
    case Builtin::kTemporalPlainMonthDayPrototypeWith:
      return 1139;
    case Builtin::kTemporalPlainMonthDayPrototypeEquals:
      return 1140;
    case Builtin::kTemporalPlainMonthDayPrototypeToString:
      return 1141;
    case Builtin::kTemporalPlainMonthDayPrototypeToJSON:
      return 1142;
    case Builtin::kTemporalPlainMonthDayPrototypeToLocaleString:
      return 1143;
    case Builtin::kTemporalPlainMonthDayPrototypeValueOf:
      return 1144;
    case Builtin::kTemporalPlainMonthDayPrototypeToPlainDate:
      return 1145;
    case Builtin::kTemporalPlainMonthDayPrototypeGetISOFields:
      return 1146;
    case Builtin::kTemporalTimeZoneConstructor:
      return 1147;
    case Builtin::kTemporalTimeZoneFrom:
      return 1148;
    case Builtin::kTemporalTimeZonePrototypeId:
      return 1149;
    case Builtin::kTemporalTimeZonePrototypeGetOffsetNanosecondsFor:
      return 1150;
    case Builtin::kTemporalTimeZonePrototypeGetOffsetStringFor:
      return 1151;
    case Builtin::kTemporalTimeZonePrototypeGetPlainDateTimeFor:
      return 1152;
    case Builtin::kTemporalTimeZonePrototypeGetInstantFor:
      return 1153;
    case Builtin::kTemporalTimeZonePrototypeGetPossibleInstantsFor:
      return 1154;
    case Builtin::kTemporalTimeZonePrototypeGetNextTransition:
      return 1155;
    case Builtin::kTemporalTimeZonePrototypeGetPreviousTransition:
      return 1156;
    case Builtin::kTemporalTimeZonePrototypeToString:
      return 1157;
    case Builtin::kTemporalTimeZonePrototypeToJSON:
      return 1158;
    case Builtin::kTemporalCalendarConstructor:
      return 1159;
    case Builtin::kTemporalCalendarFrom:
      return 1160;
    case Builtin::kTemporalCalendarPrototypeId:
      return 1161;
    case Builtin::kTemporalCalendarPrototypeDateFromFields:
      return 1162;
    case Builtin::kTemporalCalendarPrototypeYearMonthFromFields:
      return 1163;
    case Builtin::kTemporalCalendarPrototypeMonthDayFromFields:
      return 1164;
    case Builtin::kTemporalCalendarPrototypeDateAdd:
      return 1165;
    case Builtin::kTemporalCalendarPrototypeDateUntil:
      return 1166;
    case Builtin::kTemporalCalendarPrototypeYear:
      return 1167;
    case Builtin::kTemporalCalendarPrototypeMonth:
      return 1168;
    case Builtin::kTemporalCalendarPrototypeMonthCode:
      return 1169;
    case Builtin::kTemporalCalendarPrototypeDay:
      return 1170;
    case Builtin::kTemporalCalendarPrototypeDayOfWeek:
      return 1171;
    case Builtin::kTemporalCalendarPrototypeDayOfYear:
      return 1172;
    case Builtin::kTemporalCalendarPrototypeWeekOfYear:
      return 1173;
    case Builtin::kTemporalCalendarPrototypeDaysInWeek:
      return 1174;
    case Builtin::kTemporalCalendarPrototypeDaysInMonth:
      return 1175;
    case Builtin::kTemporalCalendarPrototypeDaysInYear:
      return 1176;
    case Builtin::kTemporalCalendarPrototypeMonthsInYear:
      return 1177;
    case Builtin::kTemporalCalendarPrototypeInLeapYear:
      return 1178;
    case Builtin::kTemporalCalendarPrototypeFields:
      return 1179;
    case Builtin::kTemporalCalendarPrototypeMergeFields:
      return 1180;
    case Builtin::kTemporalCalendarPrototypeToString:
      return 1181;
    case Builtin::kTemporalCalendarPrototypeToJSON:
      return 1182;
    case Builtin::kDatePrototypeToTemporalInstant:
      return 1183;
    case Builtin::kStringFixedArrayFromIterable:
      return 1184;
    case Builtin::kTemporalInstantFixedArrayFromIterable:
      return 1185;
    case Builtin::kAggregateErrorConstructor:
      return 1186;
    case Builtin::kArrayPrototypeAt:
      return 1187;
    case Builtin::kArrayPrototypeCopyWithin:
      return 1188;
    case Builtin::kArrayEveryLoopEagerDeoptContinuation:
      return 1189;
    case Builtin::kArrayEveryLoopLazyDeoptContinuation:
      return 1190;
    case Builtin::kArrayEveryLoopContinuation:
      return 1191;
    case Builtin::kArrayFilterLoopEagerDeoptContinuation:
      return 1192;
    case Builtin::kArrayFindLoopEagerDeoptContinuation:
      return 1193;
    case Builtin::kArrayFindLoopLazyDeoptContinuation:
      return 1194;
    case Builtin::kArrayFindLoopAfterCallbackLazyDeoptContinuation:
      return 1195;
    case Builtin::kArrayFindLoopContinuation:
      return 1196;
    case Builtin::kArrayFindIndexLoopEagerDeoptContinuation:
      return 1197;
    case Builtin::kArrayFindIndexLoopLazyDeoptContinuation:
      return 1198;
    case Builtin::kArrayFindIndexLoopAfterCallbackLazyDeoptContinuation:
      return 1199;
    case Builtin::kArrayFindIndexLoopContinuation:
      return 1200;
    case Builtin::kArrayPrototypeFindIndex:
      return 1201;
    case Builtin::kArrayFindLastLoopContinuation:
      return 1202;
    case Builtin::kArrayPrototypeFindLast:
      return 1203;
    case Builtin::kArrayFindLastIndexLoopContinuation:
      return 1204;
    case Builtin::kArrayPrototypeFindLastIndex:
      return 1205;
    case Builtin::kArrayForEachLoopEagerDeoptContinuation:
      return 1206;
    case Builtin::kLoadJoinElement_DictionaryElements_0:
      return 1207;
    case Builtin::kConvertToLocaleString:
      return 1208;
    case Builtin::kArrayPrototypeToLocaleString:
      return 1209;
    case Builtin::kTypedArrayPrototypeJoin:
      return 1210;
    case Builtin::kTypedArrayPrototypeToLocaleString:
      return 1211;
    case Builtin::kArrayMapPreLoopLazyDeoptContinuation:
      return 1212;
    case Builtin::kArrayMapLoopEagerDeoptContinuation:
      return 1213;
    case Builtin::kArrayOf:
      return 1214;
    case Builtin::kArrayReduceRightPreLoopEagerDeoptContinuation:
      return 1215;
    case Builtin::kArrayReduceRightLoopEagerDeoptContinuation:
      return 1216;
    case Builtin::kArrayReduceRightLoopLazyDeoptContinuation:
      return 1217;
    case Builtin::kArrayReduceRightLoopContinuation:
      return 1218;
    case Builtin::kArrayReduceRight:
      return 1219;
    case Builtin::kArrayReducePreLoopEagerDeoptContinuation:
      return 1220;
    case Builtin::kArrayReduceLoopEagerDeoptContinuation:
      return 1221;
    case Builtin::kArraySomeLoopEagerDeoptContinuation:
      return 1222;
    case Builtin::kArraySomeLoopLazyDeoptContinuation:
      return 1223;
    case Builtin::kArraySomeLoopContinuation:
      return 1224;
    case Builtin::kGenericArrayToReversed:
      return 1225;
    case Builtin::kArrayPrototypeToReversed:
      return 1226;
    case Builtin::kArrayTimSortIntoCopy:
      return 1227;
    case Builtin::kArrayPrototypeToSorted:
      return 1228;
    case Builtin::kArrayPrototypeToSpliced:
      return 1229;
    case Builtin::kGenericArrayWith:
      return 1230;
    case Builtin::kArrayPrototypeWith:
      return 1231;
    case Builtin::kArrayBufferPrototypeGetMaxByteLength:
      return 1232;
    case Builtin::kArrayBufferPrototypeGetResizable:
      return 1233;
    case Builtin::kSharedArrayBufferPrototypeGetMaxByteLength:
      return 1234;
    case Builtin::kSharedArrayBufferPrototypeGetGrowable:
      return 1235;
    case Builtin::kCheckSameObject:
      return 1236;
    case Builtin::kBooleanPrototypeValueOf:
      return 1237;
    case Builtin::kBigIntAddNoThrow:
      return 1238;
    case Builtin::kBigIntAdd:
      return 1239;
    case Builtin::kBigIntSubtractNoThrow:
      return 1240;
    case Builtin::kBigIntSubtract:
      return 1241;
    case Builtin::kBigIntMultiplyNoThrow:
      return 1242;
    case Builtin::kBigIntMultiply:
      return 1243;
    case Builtin::kBigIntDivideNoThrow:
      return 1244;
    case Builtin::kBigIntDivide:
      return 1245;
    case Builtin::kBigIntModulusNoThrow:
      return 1246;
    case Builtin::kBigIntModulus:
      return 1247;
    case Builtin::kBigIntBitwiseAndNoThrow:
      return 1248;
    case Builtin::kBigIntBitwiseAnd:
      return 1249;
    case Builtin::kBigIntBitwiseOrNoThrow:
      return 1250;
    case Builtin::kBigIntBitwiseOr:
      return 1251;
    case Builtin::kBigIntBitwiseXorNoThrow:
      return 1252;
    case Builtin::kBigIntBitwiseXor:
      return 1253;
    case Builtin::kBigIntShiftLeftNoThrow:
      return 1254;
    case Builtin::kBigIntShiftLeft:
      return 1255;
    case Builtin::kBigIntShiftRightNoThrow:
      return 1256;
    case Builtin::kBigIntShiftRight:
      return 1257;
    case Builtin::kBigIntUnaryMinus:
      return 1258;
    case Builtin::kStringToList:
      return 1259;
    case Builtin::kFastNewFunctionContextEval:
      return 1260;
    case Builtin::kGenericLazyDeoptContinuation:
      return 1261;
    case Builtin::kFastConsoleAssert:
      return 1262;
    case Builtin::kDataViewPrototypeGetBuffer:
      return 1263;
    case Builtin::kDataViewPrototypeGetByteOffset:
      return 1264;
    case Builtin::kDataViewPrototypeGetUint8:
      return 1265;
    case Builtin::kDataViewPrototypeGetInt8:
      return 1266;
    case Builtin::kDataViewPrototypeGetUint16:
      return 1267;
    case Builtin::kDataViewPrototypeGetInt16:
      return 1268;
    case Builtin::kDataViewPrototypeGetUint32:
      return 1269;
    case Builtin::kDataViewPrototypeGetInt32:
      return 1270;
    case Builtin::kDataViewPrototypeGetFloat32:
      return 1271;
    case Builtin::kDataViewPrototypeGetBigUint64:
      return 1272;
    case Builtin::kDataViewPrototypeGetBigInt64:
      return 1273;
    case Builtin::kDataViewPrototypeSetUint8:
      return 1274;
    case Builtin::kDataViewPrototypeSetInt8:
      return 1275;
    case Builtin::kDataViewPrototypeSetUint16:
      return 1276;
    case Builtin::kDataViewPrototypeSetInt16:
      return 1277;
    case Builtin::kDataViewPrototypeSetInt32:
      return 1278;
    case Builtin::kDataViewPrototypeSetFloat32:
      return 1279;
    case Builtin::kDataViewPrototypeSetBigUint64:
      return 1280;
    case Builtin::kDataViewPrototypeSetBigInt64:
      return 1281;
    case Builtin::kFinalizationRegistryConstructor:
      return 1282;
    case Builtin::kFinalizationRegistryRegister:
      return 1283;
    case Builtin::kFinalizationRegistryPrototypeCleanupSome:
      return 1284;
    case Builtin::kIncBlockCounter:
      return 1285;
    case Builtin::kGetTemplateObject:
      return 1286;
    case Builtin::kGetImportMetaObjectBaseline:
      return 1287;
    case Builtin::kCreateAsyncFromSyncIteratorBaseline:
      return 1288;
    case Builtin::kMathTrunc:
      return 1289;
    case Builtin::kMathAcos:
      return 1290;
    case Builtin::kMathAcosh:
      return 1291;
    case Builtin::kMathAsinh:
      return 1292;
    case Builtin::kMathAtan:
      return 1293;
    case Builtin::kMathAtanh:
      return 1294;
    case Builtin::kMathCbrt:
      return 1295;
    case Builtin::kMathClz32:
      return 1296;
    case Builtin::kMathCosh:
      return 1297;
    case Builtin::kMathExpm1:
      return 1298;
    case Builtin::kMathLog1p:
      return 1299;
    case Builtin::kMathLog10:
      return 1300;
    case Builtin::kMathLog2:
      return 1301;
    case Builtin::kMathSinh:
      return 1302;
    case Builtin::kMathHypot:
      return 1303;
    case Builtin::kNumberIsFinite:
      return 1304;
    case Builtin::kNumberIsSafeInteger:
      return 1305;
    case Builtin::kExponentiate:
      return 1306;
    case Builtin::kNegate:
      return 1307;
    case Builtin::kBitwiseNot:
      return 1308;
    case Builtin::kDecrement:
      return 1309;
    case Builtin::kIncrement:
      return 1310;
    case Builtin::kShiftLeft:
      return 1311;
    case Builtin::kShiftRight:
      return 1312;
    case Builtin::kShiftRightLogical:
      return 1313;
    case Builtin::kBitwiseAnd:
      return 1314;
    case Builtin::kBitwiseOr:
      return 1315;
    case Builtin::kBitwiseXor:
      return 1316;
    case Builtin::kLessThan:
      return 1317;
    case Builtin::kLessThanOrEqual:
      return 1318;
    case Builtin::kGreaterThan:
      return 1319;
    case Builtin::kGreaterThanOrEqual:
      return 1320;
    case Builtin::kEqual:
      return 1321;
    case Builtin::kStrictEqual:
      return 1322;
    case Builtin::kObjectFromEntries:
      return 1323;
    case Builtin::kObjectPrototypeToLocaleString:
      return 1324;
    case Builtin::kRejectPromise:
      return 1325;
    case Builtin::kPromiseCapabilityDefaultReject:
      return 1326;
    case Builtin::kPromiseReject:
      return 1327;
    case Builtin::kPromiseGetCapabilitiesExecutor:
      return 1328;
    case Builtin::kPromiseConstructorLazyDeoptContinuation:
      return 1329;
    case Builtin::kPromiseAllSettled:
      return 1330;
    case Builtin::kPromiseAllSettledResolveElementClosure:
      return 1331;
    case Builtin::kPromiseAllSettledRejectElementClosure:
      return 1332;
    case Builtin::kPromiseAnyRejectElementClosure:
      return 1333;
    case Builtin::kPromiseAny:
      return 1334;
    case Builtin::kPromiseValueThunkFinally:
      return 1335;
    case Builtin::kPromiseThrowerFinally:
      return 1336;
    case Builtin::kPromiseCatchFinally:
      return 1337;
    case Builtin::kPromiseThenFinally:
      return 1338;
    case Builtin::kPromisePrototypeFinally:
      return 1339;
    case Builtin::kPromiseRace:
      return 1340;
    case Builtin::kPromiseRejectReactionJob:
      return 1341;
    case Builtin::kProxyDeleteProperty:
      return 1342;
    case Builtin::kProxyGetPrototypeOf:
      return 1343;
    case Builtin::kProxyHasProperty:
      return 1344;
    case Builtin::kProxyRevocable:
      return 1345;
    case Builtin::kProxyRevoke:
      return 1346;
    case Builtin::kProxySetProperty:
      return 1347;
    case Builtin::kProxySetPrototypeOf:
      return 1348;
    case Builtin::kReflectIsExtensible:
      return 1349;
    case Builtin::kReflectPreventExtensions:
      return 1350;
    case Builtin::kReflectGetPrototypeOf:
      return 1351;
    case Builtin::kReflectSetPrototypeOf:
      return 1352;
    case Builtin::kReflectDeleteProperty:
      return 1353;
    case Builtin::kRegExpPrototypeExecSlow:
      return 1354;
    case Builtin::kRegExpPrototypeMatchAll:
      return 1355;
    case Builtin::kRegExpStringIteratorPrototypeNext:
      return 1356;
    case Builtin::kRegExpPrototypeMatch:
      return 1357;
    case Builtin::kRegExpPrototypeSearch:
      return 1358;
    case Builtin::kRegExpPrototypeSplit:
      return 1359;
    case Builtin::kRegExpPrototypeLinearGetter:
      return 1360;
    case Builtin::kRegExpPrototypeUnicodeSetsGetter:
      return 1361;
    case Builtin::kStringPrototypeAt:
      return 1362;
    case Builtin::kCreateHTML:
      return 1363;
    case Builtin::kStringPrototypeAnchor:
      return 1364;
    case Builtin::kStringPrototypeBig:
      return 1365;
    case Builtin::kStringPrototypeBlink:
      return 1366;
    case Builtin::kStringPrototypeBold:
      return 1367;
    case Builtin::kStringPrototypeFontcolor:
      return 1368;
    case Builtin::kStringPrototypeFontsize:
      return 1369;
    case Builtin::kStringPrototypeFixed:
      return 1370;
    case Builtin::kStringPrototypeItalics:
      return 1371;
    case Builtin::kStringPrototypeLink:
      return 1372;
    case Builtin::kStringPrototypeSmall:
      return 1373;
    case Builtin::kStringPrototypeStrike:
      return 1374;
    case Builtin::kStringPrototypeSub:
      return 1375;
    case Builtin::kStringPrototypeSup:
      return 1376;
    case Builtin::kStringPrototypePadStart:
      return 1377;
    case Builtin::kStringPrototypePadEnd:
      return 1378;
    case Builtin::kStringPrototypeRepeat:
      return 1379;
    case Builtin::kStringPrototypeReplaceAll:
      return 1380;
    case Builtin::kStringPrototypeTrimStart:
      return 1381;
    case Builtin::kStringPrototypeTrimEnd:
      return 1382;
    case Builtin::kSymbolPrototypeDescriptionGetter:
      return 1383;
    case Builtin::kSymbolPrototypeToPrimitive:
      return 1384;
    case Builtin::kSymbolPrototypeValueOf:
      return 1385;
    case Builtin::kTypedArrayPrototypeAt:
      return 1386;
    case Builtin::kTypedArrayPrototypeEvery:
      return 1387;
    case Builtin::kTypedArrayPrototypeEntries:
      return 1388;
    case Builtin::kTypedArrayPrototypeFilter:
      return 1389;
    case Builtin::kTypedArrayPrototypeFind:
      return 1390;
    case Builtin::kTypedArrayPrototypeFindIndex:
      return 1391;
    case Builtin::kTypedArrayPrototypeFindLast:
      return 1392;
    case Builtin::kTypedArrayPrototypeFindLastIndex:
      return 1393;
    case Builtin::kTypedArrayPrototypeForEach:
      return 1394;
    case Builtin::kTypedArrayPrototypeKeys:
      return 1395;
    case Builtin::kTypedArrayOf:
      return 1396;
    case Builtin::kTypedArrayPrototypeReduce:
      return 1397;
    case Builtin::kTypedArrayPrototypeReduceRight:
      return 1398;
    case Builtin::kTypedArrayPrototypeSlice:
      return 1399;
    case Builtin::kTypedArrayPrototypeSome:
      return 1400;
    case Builtin::kTypedArrayMergeSort:
      return 1401;
    case Builtin::kTypedArrayPrototypeSort:
      return 1402;
    case Builtin::kTypedArrayPrototypeToReversed:
      return 1403;
    case Builtin::kTypedArrayPrototypeToSorted:
      return 1404;
    case Builtin::kTypedArrayPrototypeValues:
      return 1405;
    case Builtin::kTypedArrayPrototypeWith:
      return 1406;
    case Builtin::kWeakRefConstructor:
      return 1407;
    case Builtin::kWeakRefDeref:
      return 1408;
    case Builtin::kTestTurbofanType:
      return 1409;
    case Builtin::kCheckTurbofanType:
      return 1410;
    case Builtin::kGenericBuiltinTest_JSAny_0:
      return 1411;
    case Builtin::kTestHelperPlus1:
      return 1412;
    case Builtin::kTestHelperPlus2:
      return 1413;
    case Builtin::kNewSmiBox:
      return 1414;
    case Builtin::kReturnTwoValues:
      return 1415;
    case Builtin::kLoad_FastDoubleElements_0:
      return 1416;
    case Builtin::kStore_FastDoubleElements_0:
      return 1417;
    case Builtin::kDelete_FastSmiElements_0:
      return 1418;
    case Builtin::kDelete_FastObjectElements_0:
      return 1419;
    case Builtin::kDelete_FastDoubleElements_0:
      return 1420;
    case Builtin::kCanUseSameAccessor_GenericElementsAccessor_0:
      return 1421;
    case Builtin::kWasmFuncRefToJS:
      return 1422;
    case Builtin::kWasmTaggedToFloat64:
      return 1423;
    case Builtin::kWasmMemoryGrow:
      return 1424;
    case Builtin::kWasmTableInit:
      return 1425;
    case Builtin::kWasmTableCopy:
      return 1426;
    case Builtin::kWasmTableFill:
      return 1427;
    case Builtin::kWasmTableGrow:
      return 1428;
    case Builtin::kWasmTableGet:
      return 1429;
    case Builtin::kWasmTableSet:
      return 1430;
    case Builtin::kWasmTableGetFuncRef:
      return 1431;
    case Builtin::kWasmTableSetFuncRef:
      return 1432;
    case Builtin::kWasmRefFunc:
      return 1433;
    case Builtin::kWasmAllocateFixedArray:
      return 1434;
    case Builtin::kWasmThrow:
      return 1435;
    case Builtin::kWasmRethrow:
      return 1436;
    case Builtin::kWasmRethrowExplicitContext:
      return 1437;
    case Builtin::kWasmStackOverflow:
      return 1438;
    case Builtin::kWasmTraceMemory:
      return 1439;
    case Builtin::kWasmTraceEnter:
      return 1440;
    case Builtin::kWasmTraceExit:
      return 1441;
    case Builtin::kWasmAllocateJSArray:
      return 1442;
    case Builtin::kWasmAllocateStructWithRtt:
      return 1443;
    case Builtin::kWasmAllocateArray_Uninitialized:
      return 1444;
    case Builtin::kWasmArrayNewSegment:
      return 1445;
    case Builtin::kWasmArrayCopyWithChecks:
      return 1446;
    case Builtin::kWasmArrayCopy:
      return 1447;
    case Builtin::kWasmAllocateObjectWrapper:
      return 1448;
    case Builtin::kWasmSubtypeCheck:
      return 1449;
    case Builtin::kWasmInt32ToNumber:
      return 1450;
    case Builtin::kWasmUint32ToNumber:
      return 1451;
    case Builtin::kUintPtr53ToNumber:
      return 1452;
    case Builtin::kWasmAtomicNotify:
      return 1453;
    case Builtin::kWasmI32AtomicWait:
      return 1454;
    case Builtin::kWasmI64AtomicWait:
      return 1455;
    case Builtin::kCallRefIC:
      return 1456;
    case Builtin::kWasmGetOwnProperty:
      return 1457;
    case Builtin::kWasmTrap:
      return 1458;
    case Builtin::kThrowWasmTrapUnreachable:
      return 1459;
    case Builtin::kThrowWasmTrapMemOutOfBounds:
      return 1460;
    case Builtin::kThrowWasmTrapUnalignedAccess:
      return 1461;
    case Builtin::kThrowWasmTrapDivByZero:
      return 1462;
    case Builtin::kThrowWasmTrapDivUnrepresentable:
      return 1463;
    case Builtin::kThrowWasmTrapRemByZero:
      return 1464;
    case Builtin::kThrowWasmTrapFloatUnrepresentable:
      return 1465;
    case Builtin::kThrowWasmTrapFuncSigMismatch:
      return 1466;
    case Builtin::kThrowWasmTrapDataSegmentOutOfBounds:
      return 1467;
    case Builtin::kThrowWasmTrapElementSegmentOutOfBounds:
      return 1468;
    case Builtin::kThrowWasmTrapTableOutOfBounds:
      return 1469;
    case Builtin::kThrowWasmTrapRethrowNull:
      return 1470;
    case Builtin::kThrowWasmTrapNullDereference:
      return 1471;
    case Builtin::kThrowWasmTrapIllegalCast:
      return 1472;
    case Builtin::kThrowWasmTrapArrayOutOfBounds:
      return 1473;
    case Builtin::kThrowWasmTrapArrayTooLarge:
      return 1474;
    case Builtin::kExperimentalWasmConvertArrayToString:
      return 1475;
    case Builtin::kExperimentalWasmConvertStringToArray:
      return 1476;
    case Builtin::kWasmStringNewWtf8:
      return 1477;
    case Builtin::kWasmStringNewWtf8Array:
      return 1478;
    case Builtin::kWasmStringNewWtf16:
      return 1479;
    case Builtin::kWasmStringNewWtf16Array:
      return 1480;
    case Builtin::kWasmStringConst:
      return 1481;
    case Builtin::kWasmStringMeasureUtf8:
      return 1482;
    case Builtin::kWasmStringMeasureWtf8:
      return 1483;
    case Builtin::kWasmStringEncodeWtf8:
      return 1484;
    case Builtin::kWasmStringEncodeWtf8Array:
      return 1485;
    case Builtin::kWasmStringEncodeWtf16:
      return 1486;
    case Builtin::kWasmStringEncodeWtf16Array:
      return 1487;
    case Builtin::kWasmStringConcat:
      return 1488;
    case Builtin::kWasmStringEqual:
      return 1489;
    case Builtin::kWasmStringIsUSVSequence:
      return 1490;
    case Builtin::kWasmStringAsWtf8:
      return 1491;
    case Builtin::kWasmStringViewWtf8Advance:
      return 1492;
    case Builtin::kWasmStringViewWtf8Encode:
      return 1493;
    case Builtin::kWasmStringViewWtf8Slice:
      return 1494;
    case Builtin::kWasmStringViewWtf16GetCodeUnit:
      return 1495;
    case Builtin::kWasmStringViewWtf16Encode:
      return 1496;
    case Builtin::kWasmStringViewWtf16Slice:
      return 1497;
    case Builtin::kWasmStringAsIter:
      return 1498;
    case Builtin::kWasmStringViewIterNext:
      return 1499;
    case Builtin::kWasmStringViewIterAdvance:
      return 1500;
    case Builtin::kWasmStringViewIterRewind:
      return 1501;
    case Builtin::kWasmStringViewIterSlice:
      return 1502;
    case Builtin::kWasmExternInternalize:
      return 1503;
    case Builtin::kLoadJoinElement_GenericElementsAccessor_0:
      return 1504;
    case Builtin::kLoadJoinTypedElement_Int32Elements_0:
      return 1505;
    case Builtin::kLoadJoinTypedElement_Float32Elements_0:
      return 1506;
    case Builtin::kLoadJoinTypedElement_Float64Elements_0:
      return 1507;
    case Builtin::kLoadJoinTypedElement_Uint8ClampedElements_0:
      return 1508;
    case Builtin::kLoadJoinTypedElement_BigUint64Elements_0:
      return 1509;
    case Builtin::kLoadJoinTypedElement_BigInt64Elements_0:
      return 1510;
    case Builtin::kLoadJoinTypedElement_Uint8Elements_0:
      return 1511;
    case Builtin::kLoadJoinTypedElement_Int8Elements_0:
      return 1512;
    case Builtin::kLoadJoinTypedElement_Uint16Elements_0:
      return 1513;
    case Builtin::kLoadJoinTypedElement_Int16Elements_0:
      return 1514;
    case Builtin::kLoadJoinTypedElement_Uint32Elements_0:
      return 1515;
    case Builtin::kGenericBuiltinTest_Smi_0:
      return 1516;
    case Builtin::kCanUseSameAccessor_FastDoubleElements_0:
      return 1517;
    case Builtin::kLoadNoHasPropertyCheck_GenericElementsAccessor_0:
      return 1518;
    case Builtin::kLoad_GenericElementsAccessor_0:
      return 1519;
    case Builtin::kStore_GenericElementsAccessor_0:
      return 1520;
    case Builtin::kDelete_GenericElementsAccessor_0:
      return 1521;
    case Builtin::kLoadTypedElement_Int32Elements_0:
      return 1522;
    case Builtin::kStoreTypedElementNumeric_Int32Elements_0:
      return 1523;
    case Builtin::kStoreTypedElementJSAny_Int32Elements_0:
      return 1524;
    case Builtin::kLoadTypedElement_Float32Elements_0:
      return 1525;
    case Builtin::kStoreTypedElementNumeric_Float32Elements_0:
      return 1526;
    case Builtin::kStoreTypedElementJSAny_Float32Elements_0:
      return 1527;
    case Builtin::kLoadTypedElement_Float64Elements_0:
      return 1528;
    case Builtin::kStoreTypedElementNumeric_Float64Elements_0:
      return 1529;
    case Builtin::kStoreTypedElementJSAny_Float64Elements_0:
      return 1530;
    case Builtin::kLoadTypedElement_Uint8ClampedElements_0:
      return 1531;
    case Builtin::kStoreTypedElementNumeric_Uint8ClampedElements_0:
      return 1532;
    case Builtin::kStoreTypedElementJSAny_Uint8ClampedElements_0:
      return 1533;
    case Builtin::kLoadTypedElement_BigUint64Elements_0:
      return 1534;
    case Builtin::kStoreTypedElementNumeric_BigUint64Elements_0:
      return 1535;
    case Builtin::kStoreTypedElementJSAny_BigUint64Elements_0:
      return 1536;
    case Builtin::kLoadTypedElement_BigInt64Elements_0:
      return 1537;
    case Builtin::kStoreTypedElementNumeric_BigInt64Elements_0:
      return 1538;
    case Builtin::kStoreTypedElementJSAny_BigInt64Elements_0:
      return 1539;
    case Builtin::kLoadTypedElement_Uint8Elements_0:
      return 1540;
    case Builtin::kStoreTypedElementNumeric_Uint8Elements_0:
      return 1541;
    case Builtin::kStoreTypedElementJSAny_Uint8Elements_0:
      return 1542;
    case Builtin::kLoadTypedElement_Int8Elements_0:
      return 1543;
    case Builtin::kStoreTypedElementNumeric_Int8Elements_0:
      return 1544;
    case Builtin::kStoreTypedElementJSAny_Int8Elements_0:
      return 1545;
    case Builtin::kLoadTypedElement_Uint16Elements_0:
      return 1546;
    case Builtin::kStoreTypedElementNumeric_Uint16Elements_0:
      return 1547;
    case Builtin::kStoreTypedElementJSAny_Uint16Elements_0:
      return 1548;
    case Builtin::kLoadTypedElement_Int16Elements_0:
      return 1549;
    case Builtin::kStoreTypedElementNumeric_Int16Elements_0:
      return 1550;
    case Builtin::kStoreTypedElementJSAny_Int16Elements_0:
      return 1551;
    case Builtin::kLoadTypedElement_Uint32Elements_0:
      return 1552;
    case Builtin::kStoreTypedElementNumeric_Uint32Elements_0:
      return 1553;
    case Builtin::kStoreTypedElementJSAny_Uint32Elements_0:
      return 1554;
    case Builtin::kCollatorConstructor:
      return 1555;
    case Builtin::kCollatorInternalCompare:
      return 1556;
    case Builtin::kCollatorPrototypeCompare:
      return 1557;
    case Builtin::kCollatorSupportedLocalesOf:
      return 1558;
    case Builtin::kCollatorPrototypeResolvedOptions:
      return 1559;
    case Builtin::kDatePrototypeToLocaleDateString:
      return 1560;
    case Builtin::kDatePrototypeToLocaleString:
      return 1561;
    case Builtin::kDatePrototypeToLocaleTimeString:
      return 1562;
    case Builtin::kDateTimeFormatConstructor:
      return 1563;
    case Builtin::kDateTimeFormatInternalFormat:
      return 1564;
    case Builtin::kDateTimeFormatPrototypeFormat:
      return 1565;
    case Builtin::kDateTimeFormatPrototypeFormatRange:
      return 1566;
    case Builtin::kDateTimeFormatPrototypeFormatRangeToParts:
      return 1567;
    case Builtin::kDateTimeFormatPrototypeFormatToParts:
      return 1568;
    case Builtin::kDateTimeFormatPrototypeResolvedOptions:
      return 1569;
    case Builtin::kDateTimeFormatSupportedLocalesOf:
      return 1570;
    case Builtin::kDisplayNamesConstructor:
      return 1571;
    case Builtin::kDisplayNamesPrototypeOf:
      return 1572;
    case Builtin::kDisplayNamesPrototypeResolvedOptions:
      return 1573;
    case Builtin::kDisplayNamesSupportedLocalesOf:
      return 1574;
    case Builtin::kDurationFormatConstructor:
      return 1575;
    case Builtin::kDurationFormatPrototypeFormat:
      return 1576;
    case Builtin::kDurationFormatPrototypeFormatToParts:
      return 1577;
    case Builtin::kDurationFormatPrototypeResolvedOptions:
      return 1578;
    case Builtin::kDurationFormatSupportedLocalesOf:
      return 1579;
    case Builtin::kIntlGetCanonicalLocales:
      return 1580;
    case Builtin::kIntlSupportedValuesOf:
      return 1581;
    case Builtin::kListFormatConstructor:
      return 1582;
    case Builtin::kListFormatPrototypeFormat:
      return 1583;
    case Builtin::kListFormatPrototypeFormatToParts:
      return 1584;
    case Builtin::kListFormatPrototypeResolvedOptions:
      return 1585;
    case Builtin::kListFormatSupportedLocalesOf:
      return 1586;
    case Builtin::kLocaleConstructor:
      return 1587;
    case Builtin::kLocalePrototypeBaseName:
      return 1588;
    case Builtin::kLocalePrototypeCalendar:
      return 1589;
    case Builtin::kLocalePrototypeCalendars:
      return 1590;
    case Builtin::kLocalePrototypeCaseFirst:
      return 1591;
    case Builtin::kLocalePrototypeCollation:
      return 1592;
    case Builtin::kLocalePrototypeCollations:
      return 1593;
    case Builtin::kLocalePrototypeHourCycle:
      return 1594;
    case Builtin::kLocalePrototypeHourCycles:
      return 1595;
    case Builtin::kLocalePrototypeLanguage:
      return 1596;
    case Builtin::kLocalePrototypeMaximize:
      return 1597;
    case Builtin::kLocalePrototypeMinimize:
      return 1598;
    case Builtin::kLocalePrototypeNumeric:
      return 1599;
    case Builtin::kLocalePrototypeNumberingSystem:
      return 1600;
    case Builtin::kLocalePrototypeNumberingSystems:
      return 1601;
    case Builtin::kLocalePrototypeRegion:
      return 1602;
    case Builtin::kLocalePrototypeScript:
      return 1603;
    case Builtin::kLocalePrototypeTextInfo:
      return 1604;
    case Builtin::kLocalePrototypeTimeZones:
      return 1605;
    case Builtin::kLocalePrototypeToString:
      return 1606;
    case Builtin::kLocalePrototypeWeekInfo:
      return 1607;
    case Builtin::kNumberFormatConstructor:
      return 1608;
    case Builtin::kNumberFormatInternalFormatNumber:
      return 1609;
    case Builtin::kNumberFormatPrototypeFormatNumber:
      return 1610;
    case Builtin::kNumberFormatPrototypeFormatRange:
      return 1611;
    case Builtin::kNumberFormatPrototypeFormatRangeToParts:
      return 1612;
    case Builtin::kNumberFormatPrototypeFormatToParts:
      return 1613;
    case Builtin::kNumberFormatPrototypeResolvedOptions:
      return 1614;
    case Builtin::kNumberFormatSupportedLocalesOf:
      return 1615;
    case Builtin::kPluralRulesConstructor:
      return 1616;
    case Builtin::kPluralRulesPrototypeResolvedOptions:
      return 1617;
    case Builtin::kPluralRulesPrototypeSelect:
      return 1618;
    case Builtin::kPluralRulesPrototypeSelectRange:
      return 1619;
    case Builtin::kPluralRulesSupportedLocalesOf:
      return 1620;
    case Builtin::kRelativeTimeFormatConstructor:
      return 1621;
    case Builtin::kRelativeTimeFormatPrototypeFormat:
      return 1622;
    case Builtin::kRelativeTimeFormatPrototypeFormatToParts:
      return 1623;
    case Builtin::kRelativeTimeFormatPrototypeResolvedOptions:
      return 1624;
    case Builtin::kRelativeTimeFormatSupportedLocalesOf:
      return 1625;
    case Builtin::kSegmenterConstructor:
      return 1626;
    case Builtin::kSegmenterPrototypeResolvedOptions:
      return 1627;
    case Builtin::kSegmenterPrototypeSegment:
      return 1628;
    case Builtin::kSegmenterSupportedLocalesOf:
      return 1629;
    case Builtin::kSegmentIteratorPrototypeNext:
      return 1630;
    case Builtin::kSegmentsPrototypeContaining:
      return 1631;
    case Builtin::kSegmentsPrototypeIterator:
      return 1632;
    case Builtin::kStringPrototypeNormalizeIntl:
      return 1633;
    case Builtin::kStringPrototypeToLocaleLowerCase:
      return 1634;
    case Builtin::kStringPrototypeToLocaleUpperCase:
      return 1635;
    case Builtin::kStringPrototypeToUpperCaseIntl:
      return 1636;
    case Builtin::kTemporalCalendarPrototypeEra:
      return 1637;
    case Builtin::kTemporalCalendarPrototypeEraYear:
      return 1638;
    case Builtin::kTemporalPlainDatePrototypeEra:
      return 1639;
    case Builtin::kTemporalPlainDatePrototypeEraYear:
      return 1640;
    case Builtin::kTemporalPlainDateTimePrototypeEra:
      return 1641;
    case Builtin::kTemporalPlainDateTimePrototypeEraYear:
      return 1642;
    case Builtin::kTemporalPlainYearMonthPrototypeEra:
      return 1643;
    case Builtin::kTemporalPlainYearMonthPrototypeEraYear:
      return 1644;
    case Builtin::kTemporalZonedDateTimePrototypeEra:
      return 1645;
    case Builtin::kTemporalZonedDateTimePrototypeEraYear:
      return 1646;
    case Builtin::kV8BreakIteratorConstructor:
      return 1647;
    case Builtin::kV8BreakIteratorInternalAdoptText:
      return 1648;
    case Builtin::kV8BreakIteratorInternalBreakType:
      return 1649;
    case Builtin::kV8BreakIteratorInternalCurrent:
      return 1650;
    case Builtin::kV8BreakIteratorInternalFirst:
      return 1651;
    case Builtin::kV8BreakIteratorInternalNext:
      return 1652;
    case Builtin::kV8BreakIteratorPrototypeAdoptText:
      return 1653;
    case Builtin::kV8BreakIteratorPrototypeBreakType:
      return 1654;
    case Builtin::kV8BreakIteratorPrototypeCurrent:
      return 1655;
    case Builtin::kV8BreakIteratorPrototypeFirst:
      return 1656;
    case Builtin::kV8BreakIteratorPrototypeNext:
      return 1657;
    case Builtin::kV8BreakIteratorPrototypeResolvedOptions:
      return 1658;
    case Builtin::kV8BreakIteratorSupportedLocalesOf:
      return 1659;
    case Builtin::kWideHandler:
      return 1660;
    case Builtin::kExtraWideHandler:
      return 1661;
    case Builtin::kDebugBreakWideHandler:
      return 1662;
    case Builtin::kDebugBreakExtraWideHandler:
      return 1663;
    case Builtin::kDebugBreak0Handler:
      return 1664;
    case Builtin::kDebugBreak1Handler:
      return 1665;
    case Builtin::kDebugBreak2Handler:
      return 1666;
    case Builtin::kDebugBreak3Handler:
      return 1667;
    case Builtin::kDebugBreak4Handler:
      return 1668;
    case Builtin::kDebugBreak5Handler:
      return 1669;
    case Builtin::kDebugBreak6Handler:
      return 1670;
    case Builtin::kLdarHandler:
      return 1671;
    case Builtin::kLdaZeroHandler:
      return 1672;
    case Builtin::kLdaSmiHandler:
      return 1673;
    case Builtin::kLdaUndefinedHandler:
      return 1674;
    case Builtin::kLdaNullHandler:
      return 1675;
    case Builtin::kLdaTheHoleHandler:
      return 1676;
    case Builtin::kLdaTrueHandler:
      return 1677;
    case Builtin::kLdaFalseHandler:
      return 1678;
    case Builtin::kLdaConstantHandler:
      return 1679;
    case Builtin::kLdaContextSlotHandler:
      return 1680;
    case Builtin::kLdaImmutableContextSlotHandler:
      return 1681;
    case Builtin::kLdaCurrentContextSlotHandler:
      return 1682;
    case Builtin::kLdaImmutableCurrentContextSlotHandler:
      return 1683;
    case Builtin::kStarHandler:
      return 1684;
    case Builtin::kMovHandler:
      return 1685;
    case Builtin::kPushContextHandler:
      return 1686;
    case Builtin::kPopContextHandler:
      return 1687;
    case Builtin::kTestReferenceEqualHandler:
      return 1688;
    case Builtin::kTestUndetectableHandler:
      return 1689;
    case Builtin::kTestNullHandler:
      return 1690;
    case Builtin::kTestUndefinedHandler:
      return 1691;
    case Builtin::kTestTypeOfHandler:
      return 1692;
    case Builtin::kLdaGlobalHandler:
      return 1693;
    case Builtin::kLdaGlobalInsideTypeofHandler:
      return 1694;
    case Builtin::kStaGlobalHandler:
      return 1695;
    case Builtin::kStaContextSlotHandler:
      return 1696;
    case Builtin::kStaCurrentContextSlotHandler:
      return 1697;
    case Builtin::kLdaLookupSlotHandler:
      return 1698;
    case Builtin::kLdaLookupContextSlotHandler:
      return 1699;
    case Builtin::kLdaLookupGlobalSlotHandler:
      return 1700;
    case Builtin::kLdaLookupSlotInsideTypeofHandler:
      return 1701;
    case Builtin::kLdaLookupContextSlotInsideTypeofHandler:
      return 1702;
    case Builtin::kLdaLookupGlobalSlotInsideTypeofHandler:
      return 1703;
    case Builtin::kStaLookupSlotHandler:
      return 1704;
    case Builtin::kGetNamedPropertyHandler:
      return 1705;
    case Builtin::kGetNamedPropertyFromSuperHandler:
      return 1706;
    case Builtin::kGetKeyedPropertyHandler:
      return 1707;
    case Builtin::kLdaModuleVariableHandler:
      return 1708;
    case Builtin::kStaModuleVariableHandler:
      return 1709;
    case Builtin::kSetNamedPropertyHandler:
      return 1710;
    case Builtin::kDefineNamedOwnPropertyHandler:
      return 1711;
    case Builtin::kSetKeyedPropertyHandler:
      return 1712;
    case Builtin::kDefineKeyedOwnPropertyHandler:
      return 1713;
    case Builtin::kStaInArrayLiteralHandler:
      return 1714;
    case Builtin::kDefineKeyedOwnPropertyInLiteralHandler:
      return 1715;
    case Builtin::kAddHandler:
      return 1716;
    case Builtin::kSubHandler:
      return 1717;
    case Builtin::kMulHandler:
      return 1718;
    case Builtin::kDivHandler:
      return 1719;
    case Builtin::kModHandler:
      return 1720;
    case Builtin::kExpHandler:
      return 1721;
    case Builtin::kBitwiseOrHandler:
      return 1722;
    case Builtin::kBitwiseXorHandler:
      return 1723;
    case Builtin::kBitwiseAndHandler:
      return 1724;
    case Builtin::kShiftLeftHandler:
      return 1725;
    case Builtin::kShiftRightHandler:
      return 1726;
    case Builtin::kShiftRightLogicalHandler:
      return 1727;
    case Builtin::kAddSmiHandler:
      return 1728;
    case Builtin::kSubSmiHandler:
      return 1729;
    case Builtin::kMulSmiHandler:
      return 1730;
    case Builtin::kDivSmiHandler:
      return 1731;
    case Builtin::kModSmiHandler:
      return 1732;
    case Builtin::kExpSmiHandler:
      return 1733;
    case Builtin::kBitwiseOrSmiHandler:
      return 1734;
    case Builtin::kBitwiseXorSmiHandler:
      return 1735;
    case Builtin::kBitwiseAndSmiHandler:
      return 1736;
    case Builtin::kShiftLeftSmiHandler:
      return 1737;
    case Builtin::kShiftRightSmiHandler:
      return 1738;
    case Builtin::kShiftRightLogicalSmiHandler:
      return 1739;
    case Builtin::kIncHandler:
      return 1740;
    case Builtin::kDecHandler:
      return 1741;
    case Builtin::kNegateHandler:
      return 1742;
    case Builtin::kBitwiseNotHandler:
      return 1743;
    case Builtin::kToBooleanLogicalNotHandler:
      return 1744;
    case Builtin::kLogicalNotHandler:
      return 1745;
    case Builtin::kTypeOfHandler:
      return 1746;
    case Builtin::kDeletePropertyStrictHandler:
      return 1747;
    case Builtin::kDeletePropertySloppyHandler:
      return 1748;
    case Builtin::kGetSuperConstructorHandler:
      return 1749;
    case Builtin::kFindNonDefaultConstructorOrConstructHandler:
      return 1750;
    case Builtin::kCallAnyReceiverHandler:
      return 1751;
    case Builtin::kCallPropertyHandler:
      return 1752;
    case Builtin::kCallProperty0Handler:
      return 1753;
    case Builtin::kCallProperty1Handler:
      return 1754;
    case Builtin::kCallProperty2Handler:
      return 1755;
    case Builtin::kCallUndefinedReceiverHandler:
      return 1756;
    case Builtin::kCallUndefinedReceiver0Handler:
      return 1757;
    case Builtin::kCallUndefinedReceiver1Handler:
      return 1758;
    case Builtin::kCallUndefinedReceiver2Handler:
      return 1759;
    case Builtin::kCallWithSpreadHandler:
      return 1760;
    case Builtin::kCallRuntimeHandler:
      return 1761;
    case Builtin::kCallRuntimeForPairHandler:
      return 1762;
    case Builtin::kCallJSRuntimeHandler:
      return 1763;
    case Builtin::kInvokeIntrinsicHandler:
      return 1764;
    case Builtin::kConstructHandler:
      return 1765;
    case Builtin::kConstructWithSpreadHandler:
      return 1766;
    case Builtin::kTestEqualHandler:
      return 1767;
    case Builtin::kTestEqualStrictHandler:
      return 1768;
    case Builtin::kTestLessThanHandler:
      return 1769;
    case Builtin::kTestGreaterThanHandler:
      return 1770;
    case Builtin::kTestLessThanOrEqualHandler:
      return 1771;
    case Builtin::kTestGreaterThanOrEqualHandler:
      return 1772;
    case Builtin::kTestInstanceOfHandler:
      return 1773;
    case Builtin::kTestInHandler:
      return 1774;
    case Builtin::kToNameHandler:
      return 1775;
    case Builtin::kToNumberHandler:
      return 1776;
    case Builtin::kToNumericHandler:
      return 1777;
    case Builtin::kToObjectHandler:
      return 1778;
    case Builtin::kToStringHandler:
      return 1779;
    case Builtin::kCreateRegExpLiteralHandler:
      return 1780;
    case Builtin::kCreateArrayLiteralHandler:
      return 1781;
    case Builtin::kCreateArrayFromIterableHandler:
      return 1782;
    case Builtin::kCreateEmptyArrayLiteralHandler:
      return 1783;
    case Builtin::kCreateObjectLiteralHandler:
      return 1784;
    case Builtin::kCreateEmptyObjectLiteralHandler:
      return 1785;
    case Builtin::kCloneObjectHandler:
      return 1786;
    case Builtin::kGetTemplateObjectHandler:
      return 1787;
    case Builtin::kCreateClosureHandler:
      return 1788;
    case Builtin::kCreateBlockContextHandler:
      return 1789;
    case Builtin::kCreateCatchContextHandler:
      return 1790;
    case Builtin::kCreateFunctionContextHandler:
      return 1791;
    case Builtin::kCreateEvalContextHandler:
      return 1792;
    case Builtin::kCreateWithContextHandler:
      return 1793;
    case Builtin::kCreateMappedArgumentsHandler:
      return 1794;
    case Builtin::kCreateUnmappedArgumentsHandler:
      return 1795;
    case Builtin::kCreateRestParameterHandler:
      return 1796;
    case Builtin::kJumpLoopHandler:
      return 1797;
    case Builtin::kJumpHandler:
      return 1798;
    case Builtin::kJumpConstantHandler:
      return 1799;
    case Builtin::kJumpIfNullConstantHandler:
      return 1800;
    case Builtin::kJumpIfNotNullConstantHandler:
      return 1801;
    case Builtin::kJumpIfUndefinedConstantHandler:
      return 1802;
    case Builtin::kJumpIfNotUndefinedConstantHandler:
      return 1803;
    case Builtin::kJumpIfUndefinedOrNullConstantHandler:
      return 1804;
    case Builtin::kJumpIfTrueConstantHandler:
      return 1805;
    case Builtin::kJumpIfFalseConstantHandler:
      return 1806;
    case Builtin::kJumpIfJSReceiverConstantHandler:
      return 1807;
    case Builtin::kJumpIfToBooleanTrueConstantHandler:
      return 1808;
    case Builtin::kJumpIfToBooleanFalseConstantHandler:
      return 1809;
    case Builtin::kJumpIfToBooleanTrueHandler:
      return 1810;
    case Builtin::kJumpIfToBooleanFalseHandler:
      return 1811;
    case Builtin::kJumpIfTrueHandler:
      return 1812;
    case Builtin::kJumpIfFalseHandler:
      return 1813;
    case Builtin::kJumpIfNullHandler:
      return 1814;
    case Builtin::kJumpIfNotNullHandler:
      return 1815;
    case Builtin::kJumpIfUndefinedHandler:
      return 1816;
    case Builtin::kJumpIfNotUndefinedHandler:
      return 1817;
    case Builtin::kJumpIfUndefinedOrNullHandler:
      return 1818;
    case Builtin::kJumpIfJSReceiverHandler:
      return 1819;
    case Builtin::kSwitchOnSmiNoFeedbackHandler:
      return 1820;
    case Builtin::kForInEnumerateHandler:
      return 1821;
    case Builtin::kForInPrepareHandler:
      return 1822;
    case Builtin::kForInContinueHandler:
      return 1823;
    case Builtin::kForInNextHandler:
      return 1824;
    case Builtin::kForInStepHandler:
      return 1825;
    case Builtin::kSetPendingMessageHandler:
      return 1826;
    case Builtin::kThrowHandler:
      return 1827;
    case Builtin::kReThrowHandler:
      return 1828;
    case Builtin::kReturnHandler:
      return 1829;
    case Builtin::kThrowReferenceErrorIfHoleHandler:
      return 1830;
    case Builtin::kThrowSuperNotCalledIfHoleHandler:
      return 1831;
    case Builtin::kThrowSuperAlreadyCalledIfNotHoleHandler:
      return 1832;
    case Builtin::kThrowIfNotSuperConstructorHandler:
      return 1833;
    case Builtin::kSwitchOnGeneratorStateHandler:
      return 1834;
    case Builtin::kSuspendGeneratorHandler:
      return 1835;
    case Builtin::kResumeGeneratorHandler:
      return 1836;
    case Builtin::kGetIteratorHandler:
      return 1837;
    case Builtin::kDebuggerHandler:
      return 1838;
    case Builtin::kIncBlockCounterHandler:
      return 1839;
    case Builtin::kAbortHandler:
      return 1840;
    case Builtin::kShortStarHandler:
      return 1841;
    case Builtin::kIllegalHandler:
      return 1842;
    case Builtin::kDebugBreak1WideHandler:
      return 1843;
    case Builtin::kDebugBreak2WideHandler:
      return 1844;
    case Builtin::kDebugBreak3WideHandler:
      return 1845;
    case Builtin::kDebugBreak4WideHandler:
      return 1846;
    case Builtin::kDebugBreak5WideHandler:
      return 1847;
    case Builtin::kDebugBreak6WideHandler:
      return 1848;
    case Builtin::kLdarWideHandler:
      return 1849;
    case Builtin::kLdaSmiWideHandler:
      return 1850;
    case Builtin::kLdaConstantWideHandler:
      return 1851;
    case Builtin::kLdaContextSlotWideHandler:
      return 1852;
    case Builtin::kLdaImmutableContextSlotWideHandler:
      return 1853;
    case Builtin::kLdaCurrentContextSlotWideHandler:
      return 1854;
    case Builtin::kLdaImmutableCurrentContextSlotWideHandler:
      return 1855;
    case Builtin::kStarWideHandler:
      return 1856;
    case Builtin::kMovWideHandler:
      return 1857;
    case Builtin::kPushContextWideHandler:
      return 1858;
    case Builtin::kPopContextWideHandler:
      return 1859;
    case Builtin::kTestReferenceEqualWideHandler:
      return 1860;
    case Builtin::kLdaGlobalWideHandler:
      return 1861;
    case Builtin::kLdaGlobalInsideTypeofWideHandler:
      return 1862;
    case Builtin::kStaGlobalWideHandler:
      return 1863;
    case Builtin::kStaContextSlotWideHandler:
      return 1864;
    case Builtin::kStaCurrentContextSlotWideHandler:
      return 1865;
    case Builtin::kLdaLookupSlotWideHandler:
      return 1866;
    case Builtin::kLdaLookupContextSlotWideHandler:
      return 1867;
    case Builtin::kLdaLookupGlobalSlotWideHandler:
      return 1868;
    case Builtin::kLdaLookupSlotInsideTypeofWideHandler:
      return 1869;
    case Builtin::kLdaLookupContextSlotInsideTypeofWideHandler:
      return 1870;
    case Builtin::kLdaLookupGlobalSlotInsideTypeofWideHandler:
      return 1871;
    case Builtin::kStaLookupSlotWideHandler:
      return 1872;
    case Builtin::kGetNamedPropertyWideHandler:
      return 1873;
    case Builtin::kGetNamedPropertyFromSuperWideHandler:
      return 1874;
    case Builtin::kGetKeyedPropertyWideHandler:
      return 1875;
    case Builtin::kLdaModuleVariableWideHandler:
      return 1876;
    case Builtin::kStaModuleVariableWideHandler:
      return 1877;
    case Builtin::kSetNamedPropertyWideHandler:
      return 1878;
    case Builtin::kDefineNamedOwnPropertyWideHandler:
      return 1879;
    case Builtin::kSetKeyedPropertyWideHandler:
      return 1880;
    case Builtin::kDefineKeyedOwnPropertyWideHandler:
      return 1881;
    case Builtin::kStaInArrayLiteralWideHandler:
      return 1882;
    case Builtin::kDefineKeyedOwnPropertyInLiteralWideHandler:
      return 1883;
    case Builtin::kAddWideHandler:
      return 1884;
    case Builtin::kSubWideHandler:
      return 1885;
    case Builtin::kMulWideHandler:
      return 1886;
    case Builtin::kDivWideHandler:
      return 1887;
    case Builtin::kModWideHandler:
      return 1888;
    case Builtin::kExpWideHandler:
      return 1889;
    case Builtin::kBitwiseOrWideHandler:
      return 1890;
    case Builtin::kBitwiseXorWideHandler:
      return 1891;
    case Builtin::kBitwiseAndWideHandler:
      return 1892;
    case Builtin::kShiftLeftWideHandler:
      return 1893;
    case Builtin::kShiftRightWideHandler:
      return 1894;
    case Builtin::kShiftRightLogicalWideHandler:
      return 1895;
    case Builtin::kAddSmiWideHandler:
      return 1896;
    case Builtin::kSubSmiWideHandler:
      return 1897;
    case Builtin::kMulSmiWideHandler:
      return 1898;
    case Builtin::kDivSmiWideHandler:
      return 1899;
    case Builtin::kModSmiWideHandler:
      return 1900;
    case Builtin::kExpSmiWideHandler:
      return 1901;
    case Builtin::kBitwiseOrSmiWideHandler:
      return 1902;
    case Builtin::kBitwiseXorSmiWideHandler:
      return 1903;
    case Builtin::kBitwiseAndSmiWideHandler:
      return 1904;
    case Builtin::kShiftLeftSmiWideHandler:
      return 1905;
    case Builtin::kShiftRightSmiWideHandler:
      return 1906;
    case Builtin::kShiftRightLogicalSmiWideHandler:
      return 1907;
    case Builtin::kIncWideHandler:
      return 1908;
    case Builtin::kDecWideHandler:
      return 1909;
    case Builtin::kNegateWideHandler:
      return 1910;
    case Builtin::kBitwiseNotWideHandler:
      return 1911;
    case Builtin::kDeletePropertyStrictWideHandler:
      return 1912;
    case Builtin::kDeletePropertySloppyWideHandler:
      return 1913;
    case Builtin::kGetSuperConstructorWideHandler:
      return 1914;
    case Builtin::kFindNonDefaultConstructorOrConstructWideHandler:
      return 1915;
    case Builtin::kCallAnyReceiverWideHandler:
      return 1916;
    case Builtin::kCallPropertyWideHandler:
      return 1917;
    case Builtin::kCallProperty0WideHandler:
      return 1918;
    case Builtin::kCallProperty1WideHandler:
      return 1919;
    case Builtin::kCallProperty2WideHandler:
      return 1920;
    case Builtin::kCallUndefinedReceiverWideHandler:
      return 1921;
    case Builtin::kCallUndefinedReceiver0WideHandler:
      return 1922;
    case Builtin::kCallUndefinedReceiver1WideHandler:
      return 1923;
    case Builtin::kCallUndefinedReceiver2WideHandler:
      return 1924;
    case Builtin::kCallWithSpreadWideHandler:
      return 1925;
    case Builtin::kCallRuntimeWideHandler:
      return 1926;
    case Builtin::kCallRuntimeForPairWideHandler:
      return 1927;
    case Builtin::kCallJSRuntimeWideHandler:
      return 1928;
    case Builtin::kInvokeIntrinsicWideHandler:
      return 1929;
    case Builtin::kConstructWideHandler:
      return 1930;
    case Builtin::kConstructWithSpreadWideHandler:
      return 1931;
    case Builtin::kTestEqualWideHandler:
      return 1932;
    case Builtin::kTestEqualStrictWideHandler:
      return 1933;
    case Builtin::kTestLessThanWideHandler:
      return 1934;
    case Builtin::kTestGreaterThanWideHandler:
      return 1935;
    case Builtin::kTestLessThanOrEqualWideHandler:
      return 1936;
    case Builtin::kTestGreaterThanOrEqualWideHandler:
      return 1937;
    case Builtin::kTestInstanceOfWideHandler:
      return 1938;
    case Builtin::kTestInWideHandler:
      return 1939;
    case Builtin::kToNameWideHandler:
      return 1940;
    case Builtin::kToNumberWideHandler:
      return 1941;
    case Builtin::kToNumericWideHandler:
      return 1942;
    case Builtin::kToObjectWideHandler:
      return 1943;
    case Builtin::kCreateRegExpLiteralWideHandler:
      return 1944;
    case Builtin::kCreateArrayLiteralWideHandler:
      return 1945;
    case Builtin::kCreateEmptyArrayLiteralWideHandler:
      return 1946;
    case Builtin::kCreateObjectLiteralWideHandler:
      return 1947;
    case Builtin::kCloneObjectWideHandler:
      return 1948;
    case Builtin::kGetTemplateObjectWideHandler:
      return 1949;
    case Builtin::kCreateClosureWideHandler:
      return 1950;
    case Builtin::kCreateBlockContextWideHandler:
      return 1951;
    case Builtin::kCreateCatchContextWideHandler:
      return 1952;
    case Builtin::kCreateFunctionContextWideHandler:
      return 1953;
    case Builtin::kCreateEvalContextWideHandler:
      return 1954;
    case Builtin::kCreateWithContextWideHandler:
      return 1955;
    case Builtin::kJumpLoopWideHandler:
      return 1956;
    case Builtin::kJumpWideHandler:
      return 1957;
    case Builtin::kJumpConstantWideHandler:
      return 1958;
    case Builtin::kJumpIfNullConstantWideHandler:
      return 1959;
    case Builtin::kJumpIfNotNullConstantWideHandler:
      return 1960;
    case Builtin::kJumpIfUndefinedConstantWideHandler:
      return 1961;
    case Builtin::kJumpIfNotUndefinedConstantWideHandler:
      return 1962;
    case Builtin::kJumpIfUndefinedOrNullConstantWideHandler:
      return 1963;
    case Builtin::kJumpIfTrueConstantWideHandler:
      return 1964;
    case Builtin::kJumpIfFalseConstantWideHandler:
      return 1965;
    case Builtin::kJumpIfJSReceiverConstantWideHandler:
      return 1966;
    case Builtin::kJumpIfToBooleanTrueConstantWideHandler:
      return 1967;
    case Builtin::kJumpIfToBooleanFalseConstantWideHandler:
      return 1968;
    case Builtin::kJumpIfToBooleanTrueWideHandler:
      return 1969;
    case Builtin::kJumpIfToBooleanFalseWideHandler:
      return 1970;
    case Builtin::kJumpIfTrueWideHandler:
      return 1971;
    case Builtin::kJumpIfFalseWideHandler:
      return 1972;
    case Builtin::kJumpIfNullWideHandler:
      return 1973;
    case Builtin::kJumpIfNotNullWideHandler:
      return 1974;
    case Builtin::kJumpIfUndefinedWideHandler:
      return 1975;
    case Builtin::kJumpIfNotUndefinedWideHandler:
      return 1976;
    case Builtin::kJumpIfUndefinedOrNullWideHandler:
      return 1977;
    case Builtin::kJumpIfJSReceiverWideHandler:
      return 1978;
    case Builtin::kSwitchOnSmiNoFeedbackWideHandler:
      return 1979;
    case Builtin::kForInEnumerateWideHandler:
      return 1980;
    case Builtin::kForInPrepareWideHandler:
      return 1981;
    case Builtin::kForInContinueWideHandler:
      return 1982;
    case Builtin::kForInNextWideHandler:
      return 1983;
    case Builtin::kForInStepWideHandler:
      return 1984;
    case Builtin::kThrowReferenceErrorIfHoleWideHandler:
      return 1985;
    case Builtin::kThrowIfNotSuperConstructorWideHandler:
      return 1986;
    case Builtin::kSwitchOnGeneratorStateWideHandler:
      return 1987;
    case Builtin::kSuspendGeneratorWideHandler:
      return 1988;
    case Builtin::kResumeGeneratorWideHandler:
      return 1989;
    case Builtin::kGetIteratorWideHandler:
      return 1990;
    case Builtin::kIncBlockCounterWideHandler:
      return 1991;
    case Builtin::kAbortWideHandler:
      return 1992;
    case Builtin::kDebugBreak1ExtraWideHandler:
      return 1993;
    case Builtin::kDebugBreak2ExtraWideHandler:
      return 1994;
    case Builtin::kDebugBreak3ExtraWideHandler:
      return 1995;
    case Builtin::kDebugBreak4ExtraWideHandler:
      return 1996;
    case Builtin::kDebugBreak5ExtraWideHandler:
      return 1997;
    case Builtin::kDebugBreak6ExtraWideHandler:
      return 1998;
    case Builtin::kLdarExtraWideHandler:
      return 1999;
    case Builtin::kLdaSmiExtraWideHandler:
      return 2000;
    case Builtin::kLdaConstantExtraWideHandler:
      return 2001;
    case Builtin::kLdaContextSlotExtraWideHandler:
      return 2002;
    case Builtin::kLdaImmutableContextSlotExtraWideHandler:
      return 2003;
    case Builtin::kLdaCurrentContextSlotExtraWideHandler:
      return 2004;
    case Builtin::kLdaImmutableCurrentContextSlotExtraWideHandler:
      return 2005;
    case Builtin::kStarExtraWideHandler:
      return 2006;
    case Builtin::kMovExtraWideHandler:
      return 2007;
    case Builtin::kPushContextExtraWideHandler:
      return 2008;
    case Builtin::kPopContextExtraWideHandler:
      return 2009;
    case Builtin::kTestReferenceEqualExtraWideHandler:
      return 2010;
    case Builtin::kLdaGlobalExtraWideHandler:
      return 2011;
    case Builtin::kLdaGlobalInsideTypeofExtraWideHandler:
      return 2012;
    case Builtin::kStaGlobalExtraWideHandler:
      return 2013;
    case Builtin::kStaContextSlotExtraWideHandler:
      return 2014;
    case Builtin::kStaCurrentContextSlotExtraWideHandler:
      return 2015;
    case Builtin::kLdaLookupSlotExtraWideHandler:
      return 2016;
    case Builtin::kLdaLookupContextSlotExtraWideHandler:
      return 2017;
    case Builtin::kLdaLookupGlobalSlotExtraWideHandler:
      return 2018;
    case Builtin::kLdaLookupSlotInsideTypeofExtraWideHandler:
      return 2019;
    case Builtin::kLdaLookupContextSlotInsideTypeofExtraWideHandler:
      return 2020;
    case Builtin::kLdaLookupGlobalSlotInsideTypeofExtraWideHandler:
      return 2021;
    case Builtin::kStaLookupSlotExtraWideHandler:
      return 2022;
    case Builtin::kGetNamedPropertyExtraWideHandler:
      return 2023;
    case Builtin::kGetNamedPropertyFromSuperExtraWideHandler:
      return 2024;
    case Builtin::kGetKeyedPropertyExtraWideHandler:
      return 2025;
    case Builtin::kLdaModuleVariableExtraWideHandler:
      return 2026;
    case Builtin::kStaModuleVariableExtraWideHandler:
      return 2027;
    case Builtin::kSetNamedPropertyExtraWideHandler:
      return 2028;
    case Builtin::kDefineNamedOwnPropertyExtraWideHandler:
      return 2029;
    case Builtin::kSetKeyedPropertyExtraWideHandler:
      return 2030;
    case Builtin::kDefineKeyedOwnPropertyExtraWideHandler:
      return 2031;
    case Builtin::kStaInArrayLiteralExtraWideHandler:
      return 2032;
    case Builtin::kDefineKeyedOwnPropertyInLiteralExtraWideHandler:
      return 2033;
    case Builtin::kAddExtraWideHandler:
      return 2034;
    case Builtin::kSubExtraWideHandler:
      return 2035;
    case Builtin::kMulExtraWideHandler:
      return 2036;
    case Builtin::kDivExtraWideHandler:
      return 2037;
    case Builtin::kModExtraWideHandler:
      return 2038;
    case Builtin::kExpExtraWideHandler:
      return 2039;
    case Builtin::kBitwiseOrExtraWideHandler:
      return 2040;
    case Builtin::kBitwiseXorExtraWideHandler:
      return 2041;
    case Builtin::kBitwiseAndExtraWideHandler:
      return 2042;
    case Builtin::kShiftLeftExtraWideHandler:
      return 2043;
    case Builtin::kShiftRightExtraWideHandler:
      return 2044;
    case Builtin::kShiftRightLogicalExtraWideHandler:
      return 2045;
    case Builtin::kAddSmiExtraWideHandler:
      return 2046;
    case Builtin::kSubSmiExtraWideHandler:
      return 2047;
    case Builtin::kMulSmiExtraWideHandler:
      return 2048;
    case Builtin::kDivSmiExtraWideHandler:
      return 2049;
    case Builtin::kModSmiExtraWideHandler:
      return 2050;
    case Builtin::kExpSmiExtraWideHandler:
      return 2051;
    case Builtin::kBitwiseOrSmiExtraWideHandler:
      return 2052;
    case Builtin::kBitwiseXorSmiExtraWideHandler:
      return 2053;
    case Builtin::kBitwiseAndSmiExtraWideHandler:
      return 2054;
    case Builtin::kShiftLeftSmiExtraWideHandler:
      return 2055;
    case Builtin::kShiftRightSmiExtraWideHandler:
      return 2056;
    case Builtin::kShiftRightLogicalSmiExtraWideHandler:
      return 2057;
    case Builtin::kIncExtraWideHandler:
      return 2058;
    case Builtin::kDecExtraWideHandler:
      return 2059;
    case Builtin::kNegateExtraWideHandler:
      return 2060;
    case Builtin::kBitwiseNotExtraWideHandler:
      return 2061;
    case Builtin::kDeletePropertyStrictExtraWideHandler:
      return 2062;
    case Builtin::kDeletePropertySloppyExtraWideHandler:
      return 2063;
    case Builtin::kGetSuperConstructorExtraWideHandler:
      return 2064;
    case Builtin::kFindNonDefaultConstructorOrConstructExtraWideHandler:
      return 2065;
    case Builtin::kCallAnyReceiverExtraWideHandler:
      return 2066;
    case Builtin::kCallPropertyExtraWideHandler:
      return 2067;
    case Builtin::kCallProperty0ExtraWideHandler:
      return 2068;
    case Builtin::kCallProperty1ExtraWideHandler:
      return 2069;
    case Builtin::kCallProperty2ExtraWideHandler:
      return 2070;
    case Builtin::kCallUndefinedReceiverExtraWideHandler:
      return 2071;
    case Builtin::kCallUndefinedReceiver0ExtraWideHandler:
      return 2072;
    case Builtin::kCallUndefinedReceiver1ExtraWideHandler:
      return 2073;
    case Builtin::kCallUndefinedReceiver2ExtraWideHandler:
      return 2074;
    case Builtin::kCallWithSpreadExtraWideHandler:
      return 2075;
    case Builtin::kCallRuntimeExtraWideHandler:
      return 2076;
    case Builtin::kCallRuntimeForPairExtraWideHandler:
      return 2077;
    case Builtin::kCallJSRuntimeExtraWideHandler:
      return 2078;
    case Builtin::kInvokeIntrinsicExtraWideHandler:
      return 2079;
    case Builtin::kConstructExtraWideHandler:
      return 2080;
    case Builtin::kConstructWithSpreadExtraWideHandler:
      return 2081;
    case Builtin::kTestEqualExtraWideHandler:
      return 2082;
    case Builtin::kTestEqualStrictExtraWideHandler:
      return 2083;
    case Builtin::kTestLessThanExtraWideHandler:
      return 2084;
    case Builtin::kTestGreaterThanExtraWideHandler:
      return 2085;
    case Builtin::kTestLessThanOrEqualExtraWideHandler:
      return 2086;
    case Builtin::kTestGreaterThanOrEqualExtraWideHandler:
      return 2087;
    case Builtin::kTestInstanceOfExtraWideHandler:
      return 2088;
    case Builtin::kTestInExtraWideHandler:
      return 2089;
    case Builtin::kToNameExtraWideHandler:
      return 2090;
    case Builtin::kToNumberExtraWideHandler:
      return 2091;
    case Builtin::kToNumericExtraWideHandler:
      return 2092;
    case Builtin::kToObjectExtraWideHandler:
      return 2093;
    case Builtin::kCreateRegExpLiteralExtraWideHandler:
      return 2094;
    case Builtin::kCreateArrayLiteralExtraWideHandler:
      return 2095;
    case Builtin::kCreateEmptyArrayLiteralExtraWideHandler:
      return 2096;
    case Builtin::kCreateObjectLiteralExtraWideHandler:
      return 2097;
    case Builtin::kCloneObjectExtraWideHandler:
      return 2098;
    case Builtin::kGetTemplateObjectExtraWideHandler:
      return 2099;
    case Builtin::kCreateClosureExtraWideHandler:
      return 2100;
    case Builtin::kCreateBlockContextExtraWideHandler:
      return 2101;
    case Builtin::kCreateCatchContextExtraWideHandler:
      return 2102;
    case Builtin::kCreateFunctionContextExtraWideHandler:
      return 2103;
    case Builtin::kCreateEvalContextExtraWideHandler:
      return 2104;
    case Builtin::kCreateWithContextExtraWideHandler:
      return 2105;
    case Builtin::kJumpLoopExtraWideHandler:
      return 2106;
    case Builtin::kJumpExtraWideHandler:
      return 2107;
    case Builtin::kJumpConstantExtraWideHandler:
      return 2108;
    case Builtin::kJumpIfNullConstantExtraWideHandler:
      return 2109;
    case Builtin::kJumpIfNotNullConstantExtraWideHandler:
      return 2110;
    case Builtin::kJumpIfUndefinedConstantExtraWideHandler:
      return 2111;
    case Builtin::kJumpIfNotUndefinedConstantExtraWideHandler:
      return 2112;
    case Builtin::kJumpIfUndefinedOrNullConstantExtraWideHandler:
      return 2113;
    case Builtin::kJumpIfTrueConstantExtraWideHandler:
      return 2114;
    case Builtin::kJumpIfFalseConstantExtraWideHandler:
      return 2115;
    case Builtin::kJumpIfJSReceiverConstantExtraWideHandler:
      return 2116;
    case Builtin::kJumpIfToBooleanTrueConstantExtraWideHandler:
      return 2117;
    case Builtin::kJumpIfToBooleanFalseConstantExtraWideHandler:
      return 2118;
    case Builtin::kJumpIfToBooleanTrueExtraWideHandler:
      return 2119;
    case Builtin::kJumpIfToBooleanFalseExtraWideHandler:
      return 2120;
    case Builtin::kJumpIfTrueExtraWideHandler:
      return 2121;
    case Builtin::kJumpIfFalseExtraWideHandler:
      return 2122;
    case Builtin::kJumpIfNullExtraWideHandler:
      return 2123;
    case Builtin::kJumpIfNotNullExtraWideHandler:
      return 2124;
    case Builtin::kJumpIfUndefinedExtraWideHandler:
      return 2125;
    case Builtin::kJumpIfNotUndefinedExtraWideHandler:
      return 2126;
    case Builtin::kJumpIfUndefinedOrNullExtraWideHandler:
      return 2127;
    case Builtin::kJumpIfJSReceiverExtraWideHandler:
      return 2128;
    case Builtin::kSwitchOnSmiNoFeedbackExtraWideHandler:
      return 2129;
    case Builtin::kForInEnumerateExtraWideHandler:
      return 2130;
    case Builtin::kForInPrepareExtraWideHandler:
      return 2131;
    case Builtin::kForInContinueExtraWideHandler:
      return 2132;
    case Builtin::kForInNextExtraWideHandler:
      return 2133;
    case Builtin::kForInStepExtraWideHandler:
      return 2134;
    case Builtin::kThrowReferenceErrorIfHoleExtraWideHandler:
      return 2135;
    case Builtin::kThrowIfNotSuperConstructorExtraWideHandler:
      return 2136;
    case Builtin::kSwitchOnGeneratorStateExtraWideHandler:
      return 2137;
    case Builtin::kSuspendGeneratorExtraWideHandler:
      return 2138;
    case Builtin::kResumeGeneratorExtraWideHandler:
      return 2139;
    case Builtin::kGetIteratorExtraWideHandler:
      return 2140;
    case Builtin::kIncBlockCounterExtraWideHandler:
      return 2141;
    case Builtin::kAbortExtraWideHandler:
      return 2142;

    case Builtin::kNoBuiltinId:
      return -1;
  }
  UNREACHABLE();
}

V8_INLINE constexpr bool operator<(Builtin a, Builtin b) {
  using type = typename std::underlying_type<Builtin>::type;
  return static_cast<type>(a) < static_cast<type>(b);
}

V8_INLINE Builtin operator++(Builtin& builtin) {
  using type = typename std::underlying_type<Builtin>::type;
  return builtin = static_cast<Builtin>(static_cast<type>(builtin) + 1);
}

class Builtins {
 public:
  explicit Builtins(Isolate* isolate) : isolate_(isolate) {}

  Builtins(const Builtins&) = delete;
  Builtins& operator=(const Builtins&) = delete;

  void TearDown();

  // Disassembler support.
  const char* Lookup(Address pc);

#define ADD_ONE(Name, ...) +1
  static constexpr int kBuiltinCount = 0 BUILTIN_LIST(
      ADD_ONE, ADD_ONE, ADD_ONE, ADD_ONE, ADD_ONE, ADD_ONE, ADD_ONE);
  static constexpr int kBuiltinTier0Count = 0 BUILTIN_LIST_TIER0(
      ADD_ONE, ADD_ONE, ADD_ONE, ADD_ONE, ADD_ONE, ADD_ONE, ADD_ONE);
#undef ADD_ONE

  static constexpr Builtin kFirst = static_cast<Builtin>(0);
  static constexpr Builtin kLast = static_cast<Builtin>(kBuiltinCount - 1);
  static constexpr Builtin kLastTier0 =
      static_cast<Builtin>(kBuiltinTier0Count - 1);

  static constexpr int kFirstWideBytecodeHandler =
      static_cast<int>(Builtin::kFirstBytecodeHandler) +
      kNumberOfBytecodeHandlers;
  static constexpr int kFirstExtraWideBytecodeHandler =
      kFirstWideBytecodeHandler + kNumberOfWideBytecodeHandlers;
  static constexpr int kLastBytecodeHandlerPlusOne =
      kFirstExtraWideBytecodeHandler + kNumberOfWideBytecodeHandlers;
  static_assert(kLastBytecodeHandlerPlusOne == kBuiltinCount);

  static constexpr bool IsBuiltinId(Builtin builtin) {
    return builtin != Builtin::kNoBuiltinId;
  }
  static constexpr bool IsBuiltinId(int maybe_id) {
    static_assert(static_cast<int>(Builtin::kNoBuiltinId) == -1);
    return static_cast<uint32_t>(maybe_id) <
           static_cast<uint32_t>(kBuiltinCount);
  }
  static constexpr bool IsTier0(Builtin builtin) {
    return builtin <= kLastTier0 && IsBuiltinId(builtin);
  }

  static constexpr Builtin FromInt(int id) {
    DCHECK(IsBuiltinId(id));
    // return MapEmbeddedIndexToBuiltinIndex(id);
    return static_cast<Builtin>(id);
  }
  static constexpr int ToInt(Builtin id) {
    DCHECK(IsBuiltinId(id));
    // return MapBuiltinIndexToEmbeddedIndex(id);
    return static_cast<int>(id);
  }

  // The different builtin kinds are documented in builtins-definitions.h.
  enum Kind { CPP, TFJ, TFC, TFS, TFH, BCH, ASM };

  static BytecodeOffset GetContinuationBytecodeOffset(Builtin builtin);
  static Builtin GetBuiltinFromBytecodeOffset(BytecodeOffset);

  static constexpr Builtin GetRecordWriteStub(SaveFPRegsMode fp_mode) {
    switch (fp_mode) {
      case SaveFPRegsMode::kIgnore:
        return Builtin::kRecordWriteIgnoreFP;
      case SaveFPRegsMode::kSave:
        return Builtin::kRecordWriteSaveFP;
    }
  }

  static constexpr Builtin GetEphemeronKeyBarrierStub(SaveFPRegsMode fp_mode) {
    switch (fp_mode) {
      case SaveFPRegsMode::kIgnore:
        return Builtin::kEphemeronKeyBarrierIgnoreFP;
      case SaveFPRegsMode::kSave:
        return Builtin::kEphemeronKeyBarrierSaveFP;
    }
  }

  // Convenience wrappers.
  Handle<CodeT> CallFunction(ConvertReceiverMode = ConvertReceiverMode::kAny);
  Handle<CodeT> Call(ConvertReceiverMode = ConvertReceiverMode::kAny);
  Handle<CodeT> NonPrimitiveToPrimitive(
      ToPrimitiveHint hint = ToPrimitiveHint::kDefault);
  Handle<CodeT> OrdinaryToPrimitive(OrdinaryToPrimitiveHint hint);

  // Used by CreateOffHeapTrampolines in isolate.cc.
  void set_code(Builtin builtin, CodeT code);

  V8_EXPORT_PRIVATE CodeT code(Builtin builtin);
  V8_EXPORT_PRIVATE Handle<CodeT> code_handle(Builtin builtin);

  static CallInterfaceDescriptor CallInterfaceDescriptorFor(Builtin builtin);
  V8_EXPORT_PRIVATE static Callable CallableFor(Isolate* isolate,
                                                Builtin builtin);
  static bool HasJSLinkage(Builtin builtin);

  static int GetStackParameterCount(Builtin builtin);

  V8_EXPORT_PRIVATE static const char* name(Builtin builtin);

  // Support for --print-builtin-size and --print-builtin-code.
  void PrintBuiltinCode();
  void PrintBuiltinSize();

  // Returns the C++ entry point for builtins implemented in C++, and the null
  // Address otherwise.
  static Address CppEntryOf(Builtin builtin);

  static Kind KindOf(Builtin builtin);
  static const char* KindNameOf(Builtin builtin);

  static bool IsCpp(Builtin builtin);

  // True, iff the given code object is a builtin. Note that this does not
  // necessarily mean that its kind is Code::BUILTIN.
  static bool IsBuiltin(const Code code);

  // As above, but safe to access off the main thread since the check is done
  // by handle location. Similar to Heap::IsRootHandle.
  bool IsBuiltinHandle(Handle<HeapObject> maybe_code, Builtin* index) const;

  // True, iff the given builtin contains no isolate-specific code and can be
  // embedded into the binary.
  static constexpr bool kAllBuiltinsAreIsolateIndependent = true;
  static constexpr bool AllBuiltinsAreIsolateIndependent() {
    return kAllBuiltinsAreIsolateIndependent;
  }
  static constexpr bool IsIsolateIndependent(Builtin builtin) {
    static_assert(kAllBuiltinsAreIsolateIndependent);
    return kAllBuiltinsAreIsolateIndependent;
  }

  // True, iff the given code object is a builtin with off-heap embedded code.
  template <typename CodeOrCodeT>
  static bool IsIsolateIndependentBuiltin(CodeOrCodeT code) {
    Builtin builtin = code.builtin_id();
    return Builtins::IsBuiltinId(builtin) &&
           Builtins::IsIsolateIndependent(builtin);
  }

  static void InitializeIsolateDataTables(Isolate* isolate);

  // Emits a CodeCreateEvent for every builtin.
  static void EmitCodeCreateEvents(Isolate* isolate);

  bool is_initialized() const { return initialized_; }

  // Used by SetupIsolateDelegate and Deserializer.
  void MarkInitialized() {
    DCHECK(!initialized_);
    initialized_ = true;
  }

  V8_WARN_UNUSED_RESULT static MaybeHandle<Object> InvokeApiFunction(
      Isolate* isolate, bool is_construct,
      Handle<FunctionTemplateInfo> function, Handle<Object> receiver, int argc,
      Handle<Object> args[], Handle<HeapObject> new_target);

  static void Generate_Adaptor(MacroAssembler* masm, Address builtin_address);

  static void Generate_CEntry(MacroAssembler* masm, int result_size,
                              SaveFPRegsMode save_doubles, ArgvMode argv_mode,
                              bool builtin_exit_frame);

  static bool AllowDynamicFunction(Isolate* isolate, Handle<JSFunction> target,
                                   Handle<JSObject> target_global_proxy);

  // Creates a trampoline code object that jumps to the given off-heap entry.
  // The result should not be used directly, but only from the related Factory
  // function.
  // TODO(delphick): Come up with a better name since it may not generate an
  // executable trampoline.
  static Handle<Code> GenerateOffHeapTrampolineFor(
      Isolate* isolate, Address off_heap_entry, int32_t kind_specific_flags,
      bool generate_jump_to_instruction_stream);

  // Generate the RelocInfo ByteArray that would be generated for an offheap
  // trampoline.
  static Handle<ByteArray> GenerateOffHeapTrampolineRelocInfo(Isolate* isolate);

  // Creates a copy of InterpreterEntryTrampolineForProfiling in the code space.
  static Handle<Code> CreateInterpreterEntryTrampolineForProfiling(
      Isolate* isolate);

  // Only builtins with JS linkage should ever need to be called via their
  // trampoline Code object. The remaining builtins have non-executable Code
  // objects.
  static bool CodeObjectIsExecutable(Builtin builtin);

  static bool IsJSEntryVariant(Builtin builtin) {
    switch (builtin) {
      case Builtin::kJSEntry:
      case Builtin::kJSConstructEntry:
      case Builtin::kJSRunMicrotasksEntry:
        return true;
      default:
        return false;
    }
    UNREACHABLE();
  }

  int js_entry_handler_offset() const {
    DCHECK_NE(js_entry_handler_offset_, 0);
    return js_entry_handler_offset_;
  }

  void SetJSEntryHandlerOffset(int offset) {
    // Check the stored offset is either uninitialized or unchanged (we
    // generate multiple variants of this builtin but they should all have the
    // same handler offset).
    CHECK(js_entry_handler_offset_ == 0 || js_entry_handler_offset_ == offset);
    js_entry_handler_offset_ = offset;
  }

  // Returns given builtin's slot in the main builtin table.
  FullObjectSlot builtin_slot(Builtin builtin);
  // Returns given builtin's slot in the tier0 builtin table.
  FullObjectSlot builtin_tier0_slot(Builtin builtin);

 private:
  static void Generate_CallFunction(MacroAssembler* masm,
                                    ConvertReceiverMode mode);

  static void Generate_CallBoundFunctionImpl(MacroAssembler* masm);

  static void Generate_Call(MacroAssembler* masm, ConvertReceiverMode mode);

  enum class CallOrConstructMode { kCall, kConstruct };
  static void Generate_CallOrConstructVarargs(MacroAssembler* masm,
                                              Handle<CodeT> code);
  static void Generate_CallOrConstructForwardVarargs(MacroAssembler* masm,
                                                     CallOrConstructMode mode,
                                                     Handle<CodeT> code);

  enum class InterpreterEntryTrampolineMode {
    // The version of InterpreterEntryTrampoline used by default.
    kDefault,
    // The position independent version of InterpreterEntryTrampoline used as
    // a template to create copies of the builtin at runtime. The copies are
    // used to create better profiling information for ticks in bytecode
    // execution. See v8_flags.interpreted_frames_native_stack for details.
    kForProfiling
  };
  static void Generate_InterpreterEntryTrampoline(
      MacroAssembler* masm, InterpreterEntryTrampolineMode mode);

  static void Generate_InterpreterPushArgsThenCallImpl(
      MacroAssembler* masm, ConvertReceiverMode receiver_mode,
      InterpreterPushArgsMode mode);

  static void Generate_InterpreterPushArgsThenConstructImpl(
      MacroAssembler* masm, InterpreterPushArgsMode mode);

#define DECLARE_ASM(Name, ...) \
  static void Generate_##Name(MacroAssembler* masm);
#define DECLARE_TF(Name, ...) \
  static void Generate_##Name(compiler::CodeAssemblerState* state);

  BUILTIN_LIST(IGNORE_BUILTIN, DECLARE_TF, DECLARE_TF, DECLARE_TF, DECLARE_TF,
               IGNORE_BUILTIN, DECLARE_ASM)

#undef DECLARE_ASM
#undef DECLARE_TF

  Isolate* isolate_;
  bool initialized_ = false;

  // Stores the offset of exception handler entry point (the handler_entry
  // label) in JSEntry and its variants. It's used to generate the handler table
  // during codegen (mksnapshot-only).
  int js_entry_handler_offset_ = 0;

  friend class SetupIsolateDelegate;
};

V8_INLINE constexpr bool IsInterpreterTrampolineBuiltin(Builtin builtin_id) {
  // Check for kNoBuiltinId first to abort early when the current Code object
  // is not a builtin.
  return builtin_id != Builtin::kNoBuiltinId &&
         (builtin_id == Builtin::kInterpreterEntryTrampoline ||
          builtin_id == Builtin::kInterpreterEnterAtBytecode ||
          builtin_id == Builtin::kInterpreterEnterAtNextBytecode);
}

V8_INLINE constexpr bool IsBaselineTrampolineBuiltin(Builtin builtin_id) {
  // Check for kNoBuiltinId first to abort early when the current Code object
  // is not a builtin.
  return builtin_id != Builtin::kNoBuiltinId &&
         (builtin_id == Builtin::kBaselineOutOfLinePrologue ||
          builtin_id == Builtin::kBaselineOutOfLinePrologueDeopt ||
          builtin_id == Builtin::kBaselineOrInterpreterEnterAtBytecode ||
          builtin_id == Builtin::kBaselineOrInterpreterEnterAtNextBytecode);
}

Builtin ExampleBuiltinForTorqueFunctionPointerType(
    size_t function_pointer_type_id);

}  // namespace internal
}  // namespace v8

#endif  // V8_BUILTINS_BUILTINS_H_
