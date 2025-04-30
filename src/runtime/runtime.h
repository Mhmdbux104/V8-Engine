// Copyright 2012 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_RUNTIME_RUNTIME_H_
#define V8_RUNTIME_RUNTIME_H_

#include <memory>

#include "include/v8-maybe.h"
#include "src/base/bit-field.h"
#include "src/common/globals.h"
#include "src/handles/handles.h"
#include "src/strings/unicode.h"
#include "src/utils/allocation.h"

namespace v8 {
namespace internal {

// * Each intrinsic is exposed in JavaScript via:
//    * %#name, which is always a runtime call.
//    * (optionally) %_#name, which can be inlined or just a runtime call, the
//      compiler in question decides.
//
// * IntrinsicTypes are Runtime::RUNTIME and Runtime::INLINE, respectively.
//
// * IDs are Runtime::k##name and Runtime::kInline##name, respectively.
//
// * All intrinsics have a C++ implementation Runtime_##name.
//
// * Each compiler has an explicit list of intrinsics it supports, falling back
//   to a simple runtime call if necessary.

// Entries have the form F(name, number of arguments, number of return values):
// A variable number of arguments is specified by a -1, additional restrictions
// are specified by inline comments. To declare only the runtime version (no
// inline), use the F macro below. To declare the runtime version and the inline
// version simultaneously, use the I macro below.

#define FOR_EACH_INTRINSIC_ARRAY(F, I)   \
  F(ArrayIncludes_Slow, 3, 1, true)      \
  F(ArrayIndexOf, 3, 1, true)            \
  F(ArrayIsArray, 1, 1, true)            \
  F(ArraySpeciesConstructor, 1, 1, true) \
  F(GrowArrayElements, 2, 1, true)       \
  F(IsArray, 1, 1, true)                 \
  F(NewArray, -1 /* >= 3 */, 1, true)    \
  F(NormalizeElements, 1, 1, true)       \
  F(TransitionElementsKind, 2, 1, true)  \
  F(TransitionElementsKindWithKind, 2, 1, true)

#define FOR_EACH_INTRINSIC_ATOMICS(F, I)                             \
  F(AtomicsLoad64, 2, 1, true)                                       \
  F(AtomicsStore64, 3, 1, true)                                      \
  F(AtomicsAdd, 3, 1, true)                                          \
  F(AtomicsAnd, 3, 1, true)                                          \
  F(AtomicsCompareExchange, 4, 1, true)                              \
  F(AtomicsExchange, 3, 1, true)                                     \
  F(AtomicsNumWaitersForTesting, 2, 1, true)                         \
  F(AtomicsNumUnresolvedAsyncPromisesForTesting, 2, 1, true)         \
  F(AtomicsOr, 3, 1, true)                                           \
  F(AtomicsSub, 3, 1, true)                                          \
  F(AtomicsXor, 3, 1, true)                                          \
  F(SetAllowAtomicsWait, 1, 1, true)                                 \
  F(AtomicsLoadSharedStructOrArray, 2, 1, true)                      \
  F(AtomicsStoreSharedStructOrArray, 3, 1, true)                     \
  F(AtomicsExchangeSharedStructOrArray, 3, 1, true)                  \
  F(AtomicsCompareExchangeSharedStructOrArray, 4, 1, true)           \
  F(AtomicsSynchronizationPrimitiveNumWaitersForTesting, 1, 1, true) \
  F(AtomicsSychronizationNumAsyncWaitersInIsolateForTesting, 0, 1, true)

#define FOR_EACH_INTRINSIC_BIGINT(F, I) \
  F(BigIntCompareToNumber, 3, 1, true)  \
  F(BigIntCompareToString, 3, 1, true)  \
  F(BigIntEqualToBigInt, 2, 1, false)   \
  F(BigIntEqualToNumber, 2, 1, true)    \
  F(BigIntEqualToString, 2, 1, true)    \
  F(BigIntExponentiate, 2, 1, true)     \
  F(BigIntMaxLengthBits, 0, 1, true)    \
  F(BigIntToNumber, 1, 1, true)         \
  F(BigIntUnaryOp, 2, 1, true)          \
  F(ToBigInt, 1, 1, true)               \
  F(ToBigIntConvertNumber, 1, 1, true)

#define FOR_EACH_THROWING_INTRINSIC_CLASSES(F, I) \
  F(ThrowConstructorNonCallableError, 1, 1, true) \
  F(ThrowNotSuperConstructor, 2, 1, true)         \
  F(ThrowStaticPrototypeError, 0, 1, true)        \
  F(ThrowSuperAlreadyCalledError, 0, 1, true)     \
  F(ThrowSuperNotCalled, 0, 1, true)              \
  F(ThrowUnsupportedSuperError, 0, 1, true)

#define FOR_EACH_INTRINSIC_CLASSES(F, I)    \
  FOR_EACH_THROWING_INTRINSIC_CLASSES(F, I) \
  F(DefineClass, -1 /* >= 3 */, 1, true)    \
  F(LoadFromSuper, 3, 1, true)              \
  F(LoadKeyedFromSuper, 3, 1, true)         \
  F(StoreKeyedToSuper, 4, 1, true)          \
  F(StoreToSuper, 4, 1, true)

#define FOR_EACH_INTRINSIC_COLLECTIONS(F, I) \
  F(MapGrow, 1, 1, true)                     \
  F(MapShrink, 1, 1, true)                   \
  F(OrderedHashSetGrow, 2, 1, true)          \
  F(SetGrow, 1, 1, true)                     \
  F(SetShrink, 1, 1, true)                   \
  F(OrderedHashSetShrink, 1, 1, true)        \
  F(TheHole, 0, 1, true)                     \
  F(WeakCollectionDelete, 3, 1, true)        \
  F(WeakCollectionSet, 4, 1, true)           \
  F(OrderedHashMapGrow, 2, 1, true)

#define FOR_EACH_INTRINSIC_COMPILER_GENERIC(F, I)     \
  F(CompileOptimizedOSR, 0, 1, true)                  \
  F(CompileOptimizedOSRFromMaglev, 1, 1, true)        \
  F(CompileOptimizedOSRFromMaglevInlined, 2, 1, true) \
  F(LogOrTraceOptimizedOSREntry, 0, 1, true)          \
  F(CompileLazy, 1, 1, true)                          \
  F(CompileBaseline, 1, 1, true)                      \
  F(InstallBaselineCode, 1, 1, true)                  \
  F(InstallSFICode, 1, 1, true)                       \
  F(InstantiateAsmJs, 4, 1, true)                     \
  F(NotifyDeoptimized, 0, 1, true)                    \
  F(ObserveNode, 1, 1, true)                          \
  F(ResolvePossiblyDirectEval, 6, 1, true)            \
  F(VerifyType, 1, 1, true)                           \
  F(CheckTurboshaftTypeOf, 2, 1, true)

#ifdef V8_ENABLE_LEAPTIERING

// TODO(olivf): Unify the Maglev/TF variants into one runtime function and pass
// the optimization tier as an argument.
#define FOR_EACH_INTRINSIC_TIERING(F, I)  \
  F(FunctionLogNextExecution, 1, 1, true) \
  F(OptimizeMaglevEager, 1, 1, true)      \
  F(StartMaglevOptimizeJob, 1, 1, true)   \
  F(OptimizeTurbofanEager, 1, 1, true)    \
  F(StartTurbofanOptimizeJob, 1, 1, true) \
  F(MarkLazyDeoptimized, 2, 1, true)

#define FOR_EACH_INTRINSIC_COMPILER(F, I)   \
  FOR_EACH_INTRINSIC_COMPILER_GENERIC(F, I) \
  FOR_EACH_INTRINSIC_TIERING(F, I)

#else

#define FOR_EACH_INTRINSIC_TIERING(F, I)

#define FOR_EACH_INTRINSIC_COMPILER(F, I) \
  F(FunctionLogNextExecution, 1, 1, true) \
  F(HealOptimizedCodeSlot, 1, 1, true)    \
  F(CompileOptimized, 1, 1, true)         \
  FOR_EACH_INTRINSIC_COMPILER_GENERIC(F, I)

#endif  // V8_ENABLE_LEAPTIERING

#define FOR_EACH_INTRINSIC_DATE(F, I) F(DateCurrentTime, 0, 1, true)

#define FOR_EACH_INTRINSIC_DEBUG(F, I)                \
  F(ClearStepping, 0, 1, true)                        \
  F(CollectGarbage, 1, 1, true)                       \
  F(DebugAsyncFunctionSuspended, 3, 1, true)          \
  F(DebugBreakAtEntry, 1, 1, true)                    \
  F(DebugCollectCoverage, 0, 1, true)                 \
  F(DebugGetLoadedScriptIds, 0, 1, true)              \
  F(DebugOnFunctionCall, 2, 1, true)                  \
  F(DebugPrepareStepInSuspendedGenerator, 0, 1, true) \
  F(DebugPromiseThen, 1, 1, true)                     \
  F(DebugToggleBlockCoverage, 1, 1, true)             \
  F(DebugTogglePreciseCoverage, 1, 1, true)           \
  F(FunctionGetInferredName, 1, 1, true)              \
  F(GetBreakLocations, 1, 1, true)                    \
  F(GetGeneratorScopeCount, 1, 1, true)               \
  F(GetGeneratorScopeDetails, 2, 1, true)             \
  F(HandleDebuggerStatement, 0, 1, true)              \
  F(IsBreakOnException, 1, 1, true)                   \
  F(LiveEditPatchScript, 2, 1, true)                  \
  F(ProfileCreateSnapshotDataBlob, 0, 1, true)        \
  F(ScheduleBreak, 0, 1, true)                        \
  F(ScriptLocationFromLine2, 4, 1, true)              \
  F(SetGeneratorScopeVariableValue, 4, 1, true)       \
  I(IncBlockCounter, 2, 1, true)

#define FOR_EACH_INTRINSIC_FORIN(F, I) \
  F(ForInEnumerate, 1, 1, true)        \
  F(ForInHasProperty, 2, 1, true)

#ifdef V8_TRACE_UNOPTIMIZED
#define FOR_EACH_INTRINSIC_TRACE_UNOPTIMIZED(F, I) \
  F(TraceUnoptimizedBytecodeEntry, 3, 1, true)     \
  F(TraceUnoptimizedBytecodeExit, 3, 1, true)
#else
#define FOR_EACH_INTRINSIC_TRACE_UNOPTIMIZED(F, I)
#endif

#ifdef V8_TRACE_FEEDBACK_UPDATES
#define FOR_EACH_INTRINSIC_TRACE_FEEDBACK(F, I) \
  F(TraceUpdateFeedback, 3, 1, true)
#else
#define FOR_EACH_INTRINSIC_TRACE_FEEDBACK(F, I)
#endif

#define FOR_EACH_INTRINSIC_TRACE(F, I)       \
  FOR_EACH_INTRINSIC_TRACE_UNOPTIMIZED(F, I) \
  FOR_EACH_INTRINSIC_TRACE_FEEDBACK(F, I)

#define FOR_EACH_INTRINSIC_FUNCTION(F, I)        \
  F(Call, -1 /* >= 2 */, 1, true)                \
  F(FunctionGetScriptSource, 1, 1, true)         \
  F(FunctionGetScriptId, 1, 1, true)             \
  F(FunctionGetScriptSourcePosition, 1, 1, true) \
  F(FunctionGetSourceCode, 1, 1, true)           \
  F(FunctionIsAPIFunction, 1, 1, true)

#define FOR_EACH_INTRINSIC_GENERATOR(F, I)    \
  I(AsyncFunctionAwait, 2, 1, true)           \
  I(AsyncFunctionEnter, 2, 1, true)           \
  I(AsyncFunctionReject, 2, 1, true)          \
  I(AsyncFunctionResolve, 2, 1, true)         \
  I(AsyncGeneratorAwait, 2, 1, true)          \
  I(AsyncGeneratorReject, 2, 1, true)         \
  I(AsyncGeneratorResolve, 3, 1, true)        \
  I(AsyncGeneratorYieldWithAwait, 2, 1, true) \
  I(CreateJSGeneratorObject, 2, 1, true)      \
  I(GeneratorClose, 1, 1, true)               \
  F(GeneratorGetFunction, 1, 1, true)         \
  I(GeneratorGetResumeMode, 1, 1, true)

#ifdef V8_INTL_SUPPORT
#define FOR_EACH_INTRINSIC_INTL(F, I)    \
  F(FormatList, 2, 1, true)              \
  F(FormatListToParts, 2, 1, true)       \
  F(StringToLowerCaseIntl, 1, 1, true)   \
  F(StringToLocaleLowerCase, 2, 1, true) \
  F(StringToUpperCaseIntl, 1, 1, true)  // End of macro.
#else
#define FOR_EACH_INTRINSIC_INTL(F, I)
#endif  // V8_INTL_SUPPORT

#define FOR_EACH_THROWING_INTRINSIC_INTERNAL(F, I)  \
  F(Throw, 1, 1, true)                              \
  F(ThrowApplyNonFunction, 1, 1, true)              \
  F(ThrowCalledNonCallable, 1, 1, true)             \
  F(ThrowConstructedNonConstructable, 1, 1, true)   \
  F(ThrowConstructorReturnedNonObject, 0, 1, true)  \
  F(ThrowInvalidStringLength, 0, 1, true)           \
  F(ThrowInvalidTypedArrayAlignment, 2, 1, true)    \
  F(ThrowIteratorError, 1, 1, true)                 \
  F(ThrowSpreadArgError, 2, 1, true)                \
  F(ThrowIteratorResultNotAnObject, 1, 1, true)     \
  F(ThrowNoAccess, 0, 1, true)                      \
  F(ThrowNotConstructor, 1, 1, true)                \
  F(ThrowPatternAssignmentNonCoercible, 1, 1, true) \
  F(ThrowRangeError, -1 /* >= 1 */, 1, true)        \
  F(ThrowReferenceError, 1, 1, true)                \
  F(ThrowAccessedUninitializedVariable, 1, 1, true) \
  F(ThrowStackOverflow, 0, 1, true)                 \
  F(ThrowSymbolAsyncIteratorInvalid, 0, 1, true)    \
  F(ThrowSymbolIteratorInvalid, 0, 1, true)         \
  F(ThrowThrowMethodMissing, 0, 1, true)            \
  F(ThrowTypeError, -1 /* >= 1 */, 1, true)         \
  F(ThrowTypeErrorIfStrict, -1 /* >= 1 */, 1, true) \
  F(ReThrow, 1, 1, true)                            \
  F(ReThrowWithMessage, 2, 1, true)

#define FOR_EACH_INTRINSIC_INTERNAL(F, I)                        \
  FOR_EACH_THROWING_INTRINSIC_INTERNAL(F, I)                     \
  F(AccessCheck, 1, 1, true)                                     \
  F(AllocateByteArray, 1, 1, true)                               \
  F(AllocateInYoungGeneration, 2, 1, true)                       \
  F(AllocateInOldGeneration, 2, 1, true)                         \
  F(AllocateInSharedHeap, 2, 1, true)                            \
  F(AllowDynamicFunction, 1, 1, true)                            \
  I(CreateAsyncFromSyncIterator, 1, 1, true)                     \
  F(CreateListFromArrayLike, 1, 1, true)                         \
  F(DoubleToStringWithRadix, 2, 1, true)                         \
  F(FatalProcessOutOfMemoryInAllocateRaw, 0, 1, true)            \
  F(FatalProcessOutOfMemoryInvalidArrayLength, 0, 1, true)       \
  F(FatalInvalidSize, 0, 1, true)                                \
  F(GetAndResetRuntimeCallStats, -1 /* <= 2 */, 1, true)         \
  F(GetAndResetTurboProfilingData, 0, 1, true)                   \
  F(GetTemplateObject, 3, 1, true)                               \
  F(IncrementUseCounter, 1, 1, true)                             \
  F(InvalidateProtector, 1, 1, true)                             \
  F(BytecodeBudgetInterrupt_Ignition, 1, 1, true)                \
  F(BytecodeBudgetInterruptWithStackCheck_Ignition, 1, 1, true)  \
  F(BytecodeBudgetInterrupt_Sparkplug, 1, 1, true)               \
  F(BytecodeBudgetInterruptWithStackCheck_Sparkplug, 1, 1, true) \
  F(BytecodeBudgetInterrupt_Maglev, 1, 1, true)                  \
  F(BytecodeBudgetInterruptWithStackCheck_Maglev, 1, 1, true)    \
  F(NotifyContextCellStateWillChange, 1, 1, true)                \
  F(NewError, 2, 1, true)                                        \
  F(NewReferenceError, 2, 1, true)                               \
  F(NewTypeError, -1 /* [1, 4] */, 1, true)                      \
  F(OrdinaryHasInstance, 2, 1, true)                             \
  F(PropagateException, 0, 1, true)                              \
  F(ReportMessageFromMicrotask, 1, 1, true)                      \
  F(RunMicrotaskCallback, 2, 1, true)                            \
  F(PerformMicrotaskCheckpoint, 0, 1, true)                      \
  F(SharedValueBarrierSlow, 1, 1, true)                          \
  F(StackGuard, 0, 1, true)                                      \
  F(HandleNoHeapWritesInterrupts, 0, 1, true)                    \
  F(StackGuardWithGap, 1, 1, true)                               \
  F(TerminateExecution, 0, 1, true)                              \
  F(Typeof, 1, 1, false)                                         \
  F(UnwindAndFindExceptionHandler, 0, 1, true)                   \
  I(AddLhsIsStringConstantInternalize, 4, 1, true)

#define FOR_EACH_INTRINSIC_LITERALS(F, I) \
  F(CreateArrayLiteral, 4, 1, true)       \
  F(CreateObjectLiteral, 4, 1, true)      \
  F(CreateRegExpLiteral, 4, 1, true)

#define FOR_EACH_INTRINSIC_MODULE(F, I)          \
  F(DynamicImportCall, -1 /* [3, 4] */, 1, true) \
  I(GetImportMetaObject, 0, 1, true)             \
  F(GetModuleNamespace, 1, 1, true)              \
  F(GetModuleNamespaceExport, 2, 1, true)

#define FOR_EACH_INTRINSIC_NUMBERS(F, I)  \
  F(ArrayBufferMaxByteLength, 0, 1, true) \
  F(GetHoleNaNLower, 0, 1, true)          \
  F(GetHoleNaNUpper, 0, 1, true)          \
  F(IsSmi, 1, 1, true)                    \
  F(MaxSmi, 0, 1, true)                   \
  F(NumberToStringSlow, 1, 1, true)       \
  F(StringParseFloat, 1, 1, true)         \
  F(StringParseInt, 2, 1, true)           \
  F(StringToNumber, 1, 1, true)

#define FOR_EACH_INTRINSIC_OBJECT(F, I)                                      \
  F(AddAsyncDisposableValue, 2, 1, true)                                     \
  F(AddDictionaryProperty, 3, 1, true)                                       \
  F(AddDisposableValue, 2, 1, true)                                          \
  F(AddPrivateBrand, 4, 1, true)                                             \
  F(AllocateHeapNumber, 0, 1, true)                                          \
  F(CompleteInobjectSlackTrackingForMap, 1, 1, true)                         \
  I(CopyDataProperties, 2, 1, true)                                          \
  I(CopyDataPropertiesWithExcludedPropertiesOnStack, -1 /* >= 1 */, 1, true) \
  I(CreateDataProperty, 3, 1, true)                                          \
  I(CreateIterResultObject, 2, 1, true)                                      \
  F(CreatePrivateAccessors, 2, 1, true)                                      \
  F(DefineAccessorPropertyUnchecked, 5, 1, true)                             \
  F(DefineKeyedOwnPropertyInLiteral, 6, 1, true)                             \
  F(DefineGetterPropertyUnchecked, 4, 1, true)                               \
  F(DefineSetterPropertyUnchecked, 4, 1, true)                               \
  F(DeleteProperty, 3, 1, true)                                              \
  F(DisposeDisposableStack, 5, 1, true)                                      \
  F(GetDerivedMap, 2, 1, true)                                               \
  F(GetFunctionName, 1, 1, true)                                             \
  F(GetOwnPropertyDescriptorObject, 2, 1, true)                              \
  F(GetOwnPropertyKeys, 2, 1, true)                                          \
  F(GetPrivateMember, 2, 1, true)                                            \
  F(GetProperty, -1 /* [2, 3] */, 1, true)                                   \
  F(HandleExceptionsInDisposeDisposableStack, 3, 1, true)                    \
  F(HasFastPackedElements, 1, 1, true)                                       \
  F(HasInPrototypeChain, 2, 1, true)                                         \
  F(HasProperty, 2, 1, true)                                                 \
  F(InitializeDisposableStack, 0, 1, true)                                   \
  F(InternalSetPrototype, 2, 1, true)                                        \
  F(IsJSReceiver, 1, 1, true)                                                \
  F(JSReceiverPreventExtensionsDontThrow, 1, 1, true)                        \
  F(JSReceiverPreventExtensionsThrow, 1, 1, true)                            \
  F(JSReceiverGetPrototypeOf, 1, 1, true)                                    \
  F(JSReceiverSetPrototypeOfDontThrow, 2, 1, true)                           \
  F(JSReceiverSetPrototypeOfThrow, 2, 1, true)                               \
  F(LoadPrivateGetter, 1, 1, true)                                           \
  F(LoadPrivateSetter, 1, 1, true)                                           \
  F(NewObject, 2, 1, true)                                                   \
  F(ObjectCreate, 2, 1, true)                                                \
  F(ObjectEntries, 1, 1, true)                                               \
  F(ObjectEntriesSkipFastPath, 1, 1, true)                                   \
  F(ObjectGetOwnPropertyNames, 1, 1, true)                                   \
  F(ObjectGetOwnPropertyNamesTryFast, 1, 1, true)                            \
  F(ObjectHasOwnProperty, 2, 1, true)                                        \
  F(HasOwnConstDataProperty, 2, 1, true)                                     \
  F(ObjectIsExtensible, 1, 1, true)                                          \
  F(ObjectKeys, 1, 1, true)                                                  \
  F(ObjectValues, 1, 1, true)                                                \
  F(ObjectValuesSkipFastPath, 1, 1, true)                                    \
  F(OptimizeObjectForAddingMultipleProperties, 2, 1, true)                   \
  F(SetDataProperties, 2, 1, true)                                           \
  F(SetFunctionName, 2, 1, true)                                             \
  F(SetKeyedProperty, 3, 1, true)                                            \
  F(DefineObjectOwnProperty, 3, 1, true)                                     \
  F(SetNamedProperty, 3, 1, true)                                            \
  F(SetOwnPropertyIgnoreAttributes, 4, 1, true)                              \
  F(ShrinkNameDictionary, 1, 1, true)                                        \
  F(ShrinkSwissNameDictionary, 1, 1, true)                                   \
  F(ToFastProperties, 1, 1, true)                                            \
  F(ToLength, 1, 1, true)                                                    \
  F(ToName, 1, 1, true)                                                      \
  F(ToNumber, 1, 1, true)                                                    \
  F(ToNumeric, 1, 1, true)                                                   \
  F(ToObject, 1, 1, true)                                                    \
  F(ToString, 1, 1, true)                                                    \
  F(TryMigrateInstance, 1, 1, true)                                          \
  F(TryMigrateInstanceAndMarkMapAsMigrationTarget, 1, 1, true)               \
  F(SetPrivateMember, 3, 1, true)                                            \
  F(SwissTableAdd, 4, 1, true)                                               \
  F(SwissTableAllocate, 1, 1, true)                                          \
  F(SwissTableDelete, 2, 1, true)                                            \
  F(SwissTableDetailsAt, 2, 1, true)                                         \
  F(SwissTableElementsCount, 1, 1, true)                                     \
  F(SwissTableEquals, 2, 1, true)                                            \
  F(SwissTableFindEntry, 2, 1, true)                                         \
  F(SwissTableUpdate, 4, 1, true)                                            \
  F(SwissTableValueAt, 2, 1, true)                                           \
  F(SwissTableKeyAt, 2, 1, true)

#define FOR_EACH_INTRINSIC_OPERATORS(F, I) \
  F(Add, 2, 1, true)                       \
  F(Equal, 2, 1, true)                     \
  F(GreaterThan, 2, 1, true)               \
  F(GreaterThanOrEqual, 2, 1, true)        \
  F(LessThan, 2, 1, true)                  \
  F(LessThanOrEqual, 2, 1, true)           \
  F(NotEqual, 2, 1, true)                  \
  F(StrictEqual, 2, 1, true)               \
  F(StrictNotEqual, 2, 1, true)            \
  F(ReferenceEqual, 2, 1, true)

#define FOR_EACH_INTRINSIC_PROMISE(F, I)       \
  F(EnqueueMicrotask, 1, 1, true)              \
  F(PromiseHookAfter, 1, 1, true)              \
  F(PromiseHookBefore, 1, 1, true)             \
  F(PromiseHookInit, 2, 1, true)               \
  F(PromiseRejectEventFromStack, 2, 1, true)   \
  F(PromiseRevokeReject, 1, 1, true)           \
  F(RejectPromise, 3, 1, true)                 \
  F(ResolvePromise, 2, 1, true)                \
  F(PromiseRejectAfterResolved, 2, 1, true)    \
  F(PromiseResolveAfterResolved, 2, 1, true)   \
  F(ConstructSuppressedError, 3, 1, true)      \
  F(ConstructAggregateErrorHelper, 4, 1, true) \
  F(ConstructInternalAggregateErrorHelper, -1 /* <= 5*/, 1, true)

#define FOR_EACH_INTRINSIC_PROXY(F, I)      \
  F(CheckProxyGetSetTrapResult, 2, 1, true) \
  F(CheckProxyHasTrapResult, 2, 1, true)    \
  F(CheckProxyDeleteTrapResult, 2, 1, true) \
  F(GetPropertyWithReceiver, 3, 1, true)    \
  F(IsJSProxy, 1, 1, true)                  \
  F(JSProxyGetHandler, 1, 1, true)          \
  F(JSProxyGetTarget, 1, 1, true)           \
  F(SetPropertyWithReceiver, 4, 1, true)

#define FOR_EACH_INTRINSIC_REGEXP(F, I)                   \
  F(RegExpBuildIndices, 3, 1, true)                       \
  F(RegExpGrowRegExpMatchInfo, 2, 1, true)                \
  F(RegExpExecMultiple, 3, 1, true)                       \
  F(RegExpInitializeAndCompile, 3, 1, true)               \
  F(RegExpMatchGlobalAtom, 3, 1, true)                    \
  F(RegExpReplaceRT, 3, 1, true)                          \
  F(RegExpSplit, 3, 1, true)                              \
  F(RegExpStringFromFlags, 1, 1, true)                    \
  F(StringReplaceNonGlobalRegExpWithFunction, 3, 1, true) \
  F(StringSplit, 3, 1, true)                              \
  F(RegExpExec, 4, 1, true)                               \
  F(RegExpExperimentalOneshotExec, 4, 1, true)

#define FOR_EACH_THROWING_INTRINSIC_SCOPES(F, I) \
  F(ThrowConstAssignError, 0, 1, true)           \
  F(ThrowUsingAssignError, 0, 1, true)

#define FOR_EACH_INTRINSIC_SCOPES(F, I)                  \
  FOR_EACH_THROWING_INTRINSIC_SCOPES(F, I)               \
  F(DeclareEvalFunction, 2, 1, true)                     \
  F(DeclareEvalVar, 1, 1, true)                          \
  F(DeclareGlobals, 2, 1, true)                          \
  F(DeclareModuleExports, 2, 1, true)                    \
  F(DeleteLookupSlot, 1, 1, true)                        \
  F(LoadLookupSlot, 1, 1, true)                          \
  F(LoadLookupSlotInsideTypeof, 1, 1, true)              \
  F(LoadLookupSlotForCall_Baseline, 2, 1, true)          \
                                                         \
  F(NewClosure, 2, 1, true)                              \
  F(NewClosure_Tenured, 2, 1, true)                      \
  F(NewFunctionContext, 1, 1, true)                      \
  F(NewRestParameter, 1, 1, true)                        \
  F(NewSloppyArguments, 1, 1, true)                      \
  F(NewStrictArguments, 1, 1, true)                      \
  F(PushBlockContext, 1, 1, true)                        \
  F(PushCatchContext, 2, 1, true)                        \
  F(PushWithContext, 2, 1, true)                         \
  F(StoreGlobalNoHoleCheckForReplLetOrConst, 2, 1, true) \
  F(StoreLookupSlot_Sloppy, 2, 1, true)                  \
  F(StoreLookupSlot_SloppyHoisting, 2, 1, true)          \
  F(StoreLookupSlot_Strict, 2, 1, true)

#define FOR_EACH_INTRINSIC_SHADOW_REALM(F, I)     \
  F(ShadowRealmWrappedFunctionCreate, 2, 1, true) \
  F(ShadowRealmImportValue, 1, 1, true)           \
  F(ShadowRealmThrow, 2, 1, true)

#define FOR_EACH_INTRINSIC_STRINGS(F, I)                   \
  F(FlattenString, 1, 1, true)                             \
  F(GetSubstitution, 5, 1, true)                           \
  F(InternalizeString, 1, 1, true)                         \
  F(StringAdd, 2, 1, true)                                 \
  F(StringAdd_LhsIsStringConstant_Internalize, 4, 1, true) \
  F(StringBuilderConcat, 3, 1, true)                       \
  F(StringCharCodeAt, 2, 1, true)                          \
  F(StringCodePointAt, 2, 1, true)                         \
  F(StringCompare, 2, 1, true)                             \
  F(StringEqual, 2, 1, true)                               \
  F(StringEscapeQuotes, 1, 1, true)                        \
  F(StringGreaterThan, 2, 1, true)                         \
  F(StringGreaterThanOrEqual, 2, 1, true)                  \
  F(StringIsWellFormed, 1, 1, true)                        \
  F(StringLastIndexOf, 2, 1, true)                         \
  F(StringLessThan, 2, 1, true)                            \
  F(StringLessThanOrEqual, 2, 1, true)                     \
  F(StringMaxLength, 0, 1, true)                           \
  F(StringReplaceOneCharWithString, 3, 1, true)            \
  F(StringSubstring, 3, 1, true)                           \
  F(StringToArray, 2, 1, true)                             \
  F(StringToWellFormed, 1, 1, true)

#define FOR_EACH_INTRINSIC_SYMBOL(F, I)          \
  F(CreatePrivateNameSymbol, 1, 1, true)         \
  F(CreatePrivateBrandSymbol, 1, 1, true)        \
  F(CreatePrivateSymbol, -1 /* <= 1 */, 1, true) \
  F(SymbolDescriptiveString, 1, 1, true)         \
  F(SymbolIsPrivate, 1, 1, true)

#define FOR_EACH_INTRINSIC_TEMPORAL(F, I) \
  F(IsInvalidTemporalCalendarField, 2, 1, true)

#define FOR_EACH_INTRINSIC_TEST(F, I)               \
  F(Abort, 1, 1, false)                             \
  F(AbortCSADcheck, 1, 1, true)                     \
  F(AbortJS, 1, 1, true)                            \
  F(ActiveTierIsIgnition, 1, 1, true)               \
  F(ActiveTierIsSparkplug, 1, 1, true)              \
  F(ActiveTierIsMaglev, 1, 1, true)                 \
  F(ActiveTierIsTurbofan, 1, 1, true)               \
  F(ArrayBufferDetachForceWasm, 1, 1, true)         \
  F(ArrayIteratorProtector, 0, 1, true)             \
  F(ArraySpeciesProtector, 0, 1, true)              \
  F(BaselineOsr, -1, 1, true)                       \
  F(BenchMaglev, 2, 1, true)                        \
  F(BenchTurbofan, 2, 1, true)                      \
  F(CheckNoWriteBarrierNeeded, 2, 1, true)          \
  F(ClearFunctionFeedback, 1, 1, true)              \
  F(ClearMegamorphicStubCache, 0, 1, true)          \
  F(CompleteInobjectSlackTracking, 1, 1, true)      \
  F(ConstructConsString, 2, 1, true)                \
  F(ConstructDouble, 2, 1, true)                    \
  F(ConstructInternalizedString, 1, 1, true)        \
  F(ConstructSlicedString, 2, 1, true)              \
  F(ConstructThinString, 1, 1, true)                \
  F(CurrentFrameIsTurbofan, 0, 1, true)             \
  F(DebugPrint, -1, 1, false)                       \
  F(DebugPrintFloat, 5, 1, true)                    \
  F(DebugPrintPtr, 1, 1, true)                      \
  F(DebugPrintWord, 5, 1, true)                     \
  F(DebugTrace, 0, 1, true)                         \
  F(DeoptimizeFunction, 1, 1, true)                 \
  F(DisableOptimizationFinalization, 0, 1, true)    \
  F(DisallowCodegenFromStrings, 1, 1, true)         \
  F(DisassembleFunction, 1, 1, true)                \
  F(EnableCodeLoggingForTesting, 0, 1, true)        \
  F(EnsureFeedbackVectorForFunction, 1, 1, true)    \
  F(FinalizeOptimization, 0, 1, true)               \
  F(ForceFlush, 1, 1, true)                         \
  F(GetAbstractModuleSource, 0, 1, true)            \
  F(GetCallable, 1, 1, true)                        \
  F(GetFeedback, 1, 1, true)                        \
  F(GetFunctionForCurrentFrame, 0, 1, true)         \
  F(GetInitializerFunction, 1, 1, true)             \
  F(GetOptimizationStatus, 1, 1, true)              \
  F(GetUndetectable, 0, 1, true)                    \
  F(GetWeakCollectionSize, 1, 1, true)              \
  F(GlobalPrint, -1, 1, false)                      \
  F(HasCowElements, 1, 1, true)                     \
  F(HasDictionaryElements, 1, 1, true)              \
  F(HasDoubleElements, 1, 1, true)                  \
  F(HasElementsInALargeObjectSpace, 1, 1, true)     \
  F(HasFastElements, 1, 1, true)                    \
  F(HasFastProperties, 1, 1, true)                  \
  F(HasFixedBigInt64Elements, 1, 1, true)           \
  F(HasFixedBigUint64Elements, 1, 1, true)          \
  F(HasFixedFloat16Elements, 1, 1, true)            \
  F(HasFixedFloat32Elements, 1, 1, true)            \
  F(HasFixedFloat64Elements, 1, 1, true)            \
  F(HasFixedInt16Elements, 1, 1, true)              \
  F(HasFixedInt32Elements, 1, 1, true)              \
  F(HasFixedInt8Elements, 1, 1, true)               \
  F(HasFixedUint16Elements, 1, 1, true)             \
  F(HasFixedUint32Elements, 1, 1, true)             \
  F(HasFixedUint8ClampedElements, 1, 1, true)       \
  F(HasFixedUint8Elements, 1, 1, true)              \
  F(HasHoleyElements, 1, 1, true)                   \
  F(HasObjectElements, 1, 1, true)                  \
  F(HasPackedElements, 1, 1, true)                  \
  F(HasSloppyArgumentsElements, 1, 1, true)         \
  F(HasSmiElements, 1, 1, true)                     \
  F(HasSmiOrObjectElements, 1, 1, true)             \
  F(HaveSameMap, 2, 1, true)                        \
  F(HeapObjectVerify, 1, 1, true)                   \
  F(ICsAreEnabled, 0, 1, true)                      \
  F(InLargeObjectSpace, 1, 1, true)                 \
  F(InYoungGeneration, 1, 1, true)                  \
  F(Is64Bit, 0, 1, true)                            \
  F(IsAtomicsWaitAllowed, 0, 1, true)               \
  F(IsBeingInterpreted, 0, 1, true)                 \
  F(IsConcatSpreadableProtector, 0, 1, true)        \
  F(IsConcurrentRecompilationSupported, 0, 1, true) \
  F(IsDictPropertyConstTrackingEnabled, 0, 1, true) \
  F(IsEfficiencyModeEnabled, 0, 1, true)            \
  F(IsInPlaceInternalizableString, 1, 1, true)      \
  F(IsInternalizedString, 1, 1, true)               \
  F(StringToCString, 1, 1, true)                    \
  F(StringUtf8Value, 1, 1, true)                    \
  F(IsMaglevEnabled, 0, 1, true)                    \
  F(IsSameHeapObject, 2, 1, true)                   \
  F(IsSharedString, 1, 1, true)                     \
  F(IsInWritableSharedSpace, 1, 1, true)            \
  F(IsSparkplugEnabled, 0, 1, true)                 \
  F(IsTurbofanEnabled, 0, 1, true)                  \
  F(IsWasmTieringPredictable, 0, 1, true)           \
  F(MapIteratorProtector, 0, 1, true)               \
  F(NeverOptimizeFunction, 1, 1, true)              \
  F(NewRegExpWithBacktrackLimit, 3, 1, true)        \
  F(NoElementsProtector, 0, 1, true)                \
  F(NotifyContextDisposed, 0, 1, true)              \
  F(SetPriorityBestEffort, 0, 1, true)              \
  F(SetPriorityUserVisible, 0, 1, true)             \
  F(SetPriorityUserBlocking, 0, 1, true)            \
  F(OptimizeMaglevOnNextCall, 1, 1, true)           \
  F(OptimizeFunctionOnNextCall, -1, 1, true)        \
  F(OptimizeOsr, -1, 1, true)                       \
  F(PrepareFunctionForOptimization, -1, 1, true)    \
  F(PretenureAllocationSite, 1, 1, true)            \
  F(PrintWithNameForAssert, 2, 1, false)            \
  F(PromiseSpeciesProtector, 0, 1, true)            \
  F(RegExpSpeciesProtector, 0, 1, true)             \
  F(RegexpHasBytecode, 2, 1, true)                  \
  F(RegexpHasNativeCode, 2, 1, true)                \
  F(RegexpIsUnmodified, 1, 1, true)                 \
  F(RegexpTypeTag, 1, 1, true)                      \
  F(RunningInSimulator, 0, 1, true)                 \
  F(RuntimeEvaluateREPL, 1, 1, true)                \
  F(ScheduleGCInStackCheck, 0, 1, true)             \
  F(SerializeDeserializeNow, 0, 1, true)            \
  F(SetAllocationTimeout, -1 /* 2 || 3 */, 1, true) \
  F(SetBatterySaverMode, 1, 1, true)                \
  F(SetForceSlowPath, 1, 1, true)                   \
  F(SetIteratorProtector, 0, 1, true)               \
  F(SharedGC, 0, 1, true)                           \
  F(ShareObject, 1, 1, true)                        \
  F(SimulateNewspaceFull, 0, 1, true)               \
  F(StringIsFlat, 1, 1, true)                       \
  F(StringIteratorProtector, 0, 1, true)            \
  F(StringWrapperToPrimitiveProtector, 0, 1, true)  \
  F(SystemBreak, 0, 1, true)                        \
  F(TakeHeapSnapshot, -1, 1, true)                  \
  F(TraceEnter, 0, 1, true)                         \
  F(TraceExit, 1, 1, true)                          \
  F(TurbofanStaticAssert, 1, 1, true)               \
  F(TypedArrayLengthProtector, 0, 1, true)          \
  F(TypedArraySpeciesProtector, 0, 1, true)         \
  F(WaitForBackgroundOptimization, 0, 1, true)      \
  I(DeoptimizeNow, 0, 1, true)                      \
  F(LeakHole, 0, 1, true)

#define FOR_EACH_INTRINSIC_TYPEDARRAY(F, I)          \
  F(ArrayBufferDetach, -1, 1, true)                  \
  F(ArrayBufferSetDetachKey, 2, 1, true)             \
  F(GrowableSharedArrayBufferByteLength, 1, 1, true) \
  F(TypedArrayCopyElements, 3, 1, true)              \
  F(TypedArrayGetBuffer, 1, 1, true)                 \
  F(TypedArraySet, 2, 1, true)                       \
  F(TypedArraySortFast, 1, 1, true)

#if V8_ENABLE_DRUMBRAKE
#define FOR_EACH_INTRINSIC_WASM_DRUMBRAKE(F, I) \
  F(WasmRunInterpreter, 3, 1, true)
#else
#define FOR_EACH_INTRINSIC_WASM_DRUMBRAKE(F, I)
#endif  // V8_ENABLE_DRUMBRAKE

#define FOR_EACH_INTRINSIC_WASM(F, I)               \
  FOR_EACH_INTRINSIC_WASM_DRUMBRAKE(F, I)           \
  F(ThrowWasmSuspendError, 1, 1, true)              \
  F(ThrowWasmError, 1, 1, true)                     \
  F(TrapHandlerThrowWasmError, 0, 1, true)          \
  F(ThrowWasmStackOverflow, 0, 1, true)             \
  F(WasmI32AtomicWait, 4, 1, true)                  \
  F(WasmI64AtomicWait, 5, 1, true)                  \
  F(WasmMemoryGrow, 2, 1, true)                     \
  F(WasmStackGuard, 1, 1, true)                     \
  F(WasmThrow, 2, 1, true)                          \
  F(WasmReThrow, 1, 1, true)                        \
  F(WasmThrowJSTypeError, 0, 1, true)               \
  F(WasmThrowTypeError, 2, 1, true)                 \
  F(WasmThrowRangeError, 1, 1, true)                \
  F(WasmThrowDataViewTypeError, 2, 1, true)         \
  F(WasmThrowDataViewDetachedError, 1, 1, true)     \
  F(WasmRefFunc, 1, 1, true)                        \
  F(WasmInternalFunctionCreateExternal, 1, 1, true) \
  F(WasmFunctionTableGet, 3, 1, true)               \
  F(WasmFunctionTableSet, 4, 1, true)               \
  F(WasmTableInit, 6, 1, true)                      \
  F(WasmTableCopy, 6, 1, true)                      \
  F(WasmTableGrow, 3, 1, true)                      \
  F(WasmTableFill, 5, 1, true)                      \
  F(WasmJSToWasmObject, 2, 1, true)                 \
  F(WasmGenericJSToWasmObject, 2, 1, true)          \
  F(WasmGenericWasmToJSObject, 1, 1, true)          \
  F(WasmCompileLazy, 2, 1, true)                    \
  F(WasmAllocateFeedbackVector, 3, 1, true)         \
  F(WasmLiftoffDeoptFinish, 1, 1, true)             \
  F(TierUpJSToWasmWrapper, 1, 1, true)              \
  F(IsWasmExternalFunction, 1, 1, true)             \
  F(TierUpWasmToJSWrapper, 1, 1, true)              \
  F(WasmTriggerTierUp, 1, 1, true)                  \
  F(WasmDebugBreak, 0, 1, true)                     \
  F(WasmAllocateDescriptorStruct, 3, 1, true)       \
  F(WasmArrayCopy, 5, 1, true)                      \
  F(WasmArrayNewSegment, 5, 1, true)                \
  F(WasmArrayInitSegment, 6, 1, true)               \
  F(WasmAllocateSuspender, 0, 1, true)              \
  F(WasmCastToSpecialPrimitiveArray, 2, 1, true)    \
  F(WasmStringNewSegmentWtf8, 5, 1, true)           \
  F(WasmStringNewWtf8, 5, 1, true)                  \
  F(WasmStringNewWtf8Array, 4, 1, true)             \
  F(WasmStringNewWtf16, 4, 1, true)                 \
  F(WasmStringNewWtf16Array, 3, 1, true)            \
  F(WasmStringConst, 2, 1, true)                    \
  F(WasmStringMeasureUtf8, 1, 1, true)              \
  F(WasmStringMeasureWtf8, 1, 1, true)              \
  F(WasmStringEncodeWtf8, 5, 1, true)               \
  F(WasmStringEncodeWtf16, 6, 1, true)              \
  F(WasmStringEncodeWtf8Array, 4, 1, true)          \
  F(WasmStringToUtf8Array, 1, 1, true)              \
  F(WasmStringAsWtf8, 1, 1, true)                   \
  F(WasmStringViewWtf8Encode, 7, 1, true)           \
  F(WasmStringViewWtf8Slice, 3, 1, true)            \
  F(WasmStringFromCodePoint, 1, 1, true)            \
  F(WasmStringHash, 1, 1, true)                     \
  F(WasmSubstring, 3, 1, true)

#define FOR_EACH_INTRINSIC_WASM_TEST(F, I)                            \
  F(BuildRefTypeBitfield, 2, 1, true)                                 \
  F(CheckIsOnCentralStack, 0, 1, true)                                \
  F(CountUnoptimizedWasmToJSWrapper, 1, 1, true)                      \
  F(DeserializeWasmModule, 2, 1, true)                                \
  F(DisallowWasmCodegen, 1, 1, true)                                  \
  F(FlushLiftoffCode, 0, 1, true)                                     \
  F(WasmTriggerCodeGC, 0, 1, true)                                    \
  F(EstimateCurrentMemoryConsumption, 0, 1, true)                     \
  F(FreezeWasmLazyCompilation, 1, 1, true)                            \
  F(GetWasmExceptionTagId, 2, 1, true)                                \
  F(GetWasmExceptionValues, 1, 1, true)                               \
  F(GetWasmRecoveredTrapCount, 0, 1, true)                            \
  F(HasUnoptimizedJSToJSWrapper, 1, 1, true)                          \
  F(HasUnoptimizedWasmToJSWrapper, 1, 1, true)                        \
  F(IsAsmWasmCode, 1, 1, true)                                        \
  F(IsLiftoffFunction, 1, 1, true)                                    \
  F(IsThreadInWasm, 0, 1, true)                                       \
  F(IsTurboFanFunction, 1, 1, true)                                   \
  F(IsUncompiledWasmFunction, 1, 1, true)                             \
  F(IsWasmCode, 1, 1, true)                                           \
  F(IsWasmDebugFunction, 1, 1, true)                                  \
  F(IsWasmPartialOOBWriteNoop, 0, 1, true)                            \
  F(IsWasmTrapHandlerEnabled, 0, 1, true)                             \
  F(SerializeWasmModule, 1, 1, true)                                  \
  F(SetWasmCompileControls, 2, 1, true)                               \
  F(SetWasmImportedStringsEnabled, 1, 1, true)                        \
  F(SetWasmInstantiateControls, 0, 1, true)                           \
  F(WasmArray, 0, 1, true)                                            \
  F(WasmCompiledExportWrappersCount, 0, 1, true)                      \
  F(WasmDeoptsExecutedCount, 0, 1, true)                              \
  F(WasmDeoptsExecutedForFunction, 1, 1, true)                        \
  F(WasmEnterDebugging, 0, 1, true)                                   \
  IF_V8_WASM_RANDOM_FUZZERS(F, WasmGenerateRandomModule, -1, 1, true) \
  F(WasmGetNumberOfInstances, 1, 1, true)                             \
  F(WasmLeaveDebugging, 0, 1, true)                                   \
  F(WasmNull, 0, 1, true)                                             \
  F(WasmNumCodeSpaces, 1, 1, true)                                    \
  F(WasmStruct, 0, 1, true)                                           \
  F(WasmSwitchToTheCentralStackCount, 0, 1, true)                     \
  F(WasmTierUpFunction, 1, 1, true)                                   \
  F(WasmTraceEnter, 0, 1, true)                                       \
  F(WasmTraceExit, 1, 1, true)                                        \
  F(WasmTraceMemory, 1, 1, true)                                      \
  F(WasmTriggerTierUpForTesting, 1, 1, true)

#define FOR_EACH_INTRINSIC_WASM_DRUMBRAKE_TEST(F, I) \
  F(WasmTraceBeginExecution, 0, 1, true)             \
  F(WasmTraceEndExecution, 0, 1, true)

#define FOR_EACH_INTRINSIC_WEAKREF(F, I)                                   \
  F(JSFinalizationRegistryRegisterWeakCellWithUnregisterToken, 4, 1, true) \
  F(JSWeakRefAddToKeptObjects, 1, 1, true)

#define FOR_EACH_INTRINSIC_RETURN_PAIR_IMPL(F, I) \
  F(DebugBreakOnBytecode, 1, 2, true)             \
  F(LoadLookupSlotForCall, 1, 2, true)

// Most intrinsics are implemented in the runtime/ directory, but ICs are
// implemented in ic.cc for now.
#define FOR_EACH_INTRINSIC_IC(F, I)                \
  F(ElementsTransitionAndStoreIC_Miss, 6, 1, true) \
  F(KeyedLoadIC_Miss, 4, 1, true)                  \
  F(KeyedStoreIC_Miss, 5, 1, true)                 \
  F(DefineKeyedOwnIC_Miss, 5, 1, true)             \
  F(StoreInArrayLiteralIC_Miss, 5, 1, true)        \
  F(DefineNamedOwnIC_Slow, 3, 1, true)             \
  F(KeyedStoreIC_Slow, 3, 1, true)                 \
  F(DefineKeyedOwnIC_Slow, 3, 1, true)             \
  F(LoadElementWithInterceptor, 2, 1, true)        \
  F(LoadGlobalIC_Miss, 4, 1, true)                 \
  F(LoadGlobalIC_Slow, 3, 1, true)                 \
  F(LoadIC_Miss, 4, 1, true)                       \
  F(LoadNoFeedbackIC_Miss, 4, 1, true)             \
  F(LoadWithReceiverIC_Miss, 5, 1, true)           \
  F(LoadWithReceiverNoFeedbackIC_Miss, 3, 1, true) \
  F(LoadPropertyWithInterceptor, 5, 1, true)       \
  F(StoreCallbackProperty, 5, 1, true)             \
  F(StoreGlobalIC_Miss, 4, 1, true)                \
  F(StoreGlobalICNoFeedback_Miss, 2, 1, true)      \
  F(StoreGlobalIC_Slow, 5, 1, true)                \
  F(StoreIC_Miss, 5, 1, true)                      \
  F(DefineNamedOwnIC_Miss, 5, 1, true)             \
  F(StoreInArrayLiteralIC_Slow, 5, 1, true)        \
  F(StorePropertyWithInterceptor, 5, 1, true)      \
  F(CloneObjectIC_Slow, 2, 1, true)                \
  F(CloneObjectIC_Miss, 4, 1, true)                \
  F(KeyedHasIC_Miss, 4, 1, true)                   \
  F(HasElementWithInterceptor, 2, 1, true)         \
  F(ObjectAssignTryFastcase, 2, 1, true)

#define FOR_EACH_INTRINSIC_RETURN_OBJECT_IMPL(F, I)               \
  FOR_EACH_INTRINSIC_ARRAY(F, I)                                  \
  FOR_EACH_INTRINSIC_ATOMICS(F, I)                                \
  FOR_EACH_INTRINSIC_BIGINT(F, I)                                 \
  FOR_EACH_INTRINSIC_CLASSES(F, I)                                \
  FOR_EACH_INTRINSIC_COLLECTIONS(F, I)                            \
  FOR_EACH_INTRINSIC_COMPILER(F, I)                               \
  FOR_EACH_INTRINSIC_DATE(F, I)                                   \
  FOR_EACH_INTRINSIC_DEBUG(F, I)                                  \
  FOR_EACH_INTRINSIC_FORIN(F, I)                                  \
  FOR_EACH_INTRINSIC_FUNCTION(F, I)                               \
  FOR_EACH_INTRINSIC_GENERATOR(F, I)                              \
  FOR_EACH_INTRINSIC_IC(F, I)                                     \
  FOR_EACH_INTRINSIC_INTERNAL(F, I)                               \
  FOR_EACH_INTRINSIC_TRACE(F, I)                                  \
  FOR_EACH_INTRINSIC_INTL(F, I)                                   \
  FOR_EACH_INTRINSIC_LITERALS(F, I)                               \
  FOR_EACH_INTRINSIC_MODULE(F, I)                                 \
  FOR_EACH_INTRINSIC_NUMBERS(F, I)                                \
  FOR_EACH_INTRINSIC_OBJECT(F, I)                                 \
  FOR_EACH_INTRINSIC_OPERATORS(F, I)                              \
  FOR_EACH_INTRINSIC_PROMISE(F, I)                                \
  FOR_EACH_INTRINSIC_PROXY(F, I)                                  \
  FOR_EACH_INTRINSIC_REGEXP(F, I)                                 \
  FOR_EACH_INTRINSIC_SCOPES(F, I)                                 \
  FOR_EACH_INTRINSIC_SHADOW_REALM(F, I)                           \
  FOR_EACH_INTRINSIC_STRINGS(F, I)                                \
  FOR_EACH_INTRINSIC_SYMBOL(F, I)                                 \
  FOR_EACH_INTRINSIC_TEMPORAL(F, I)                               \
  FOR_EACH_INTRINSIC_TEST(F, I)                                   \
  FOR_EACH_INTRINSIC_TYPEDARRAY(F, I)                             \
  IF_WASM(FOR_EACH_INTRINSIC_WASM, F, I)                          \
  IF_WASM(FOR_EACH_INTRINSIC_WASM_TEST, F, I)                     \
  IF_WASM_DRUMBRAKE(FOR_EACH_INTRINSIC_WASM_DRUMBRAKE_TEST, F, I) \
  FOR_EACH_INTRINSIC_WEAKREF(F, I)

#define FOR_EACH_THROWING_INTRINSIC(F)       \
  FOR_EACH_THROWING_INTRINSIC_CLASSES(F, F)  \
  FOR_EACH_THROWING_INTRINSIC_INTERNAL(F, F) \
  FOR_EACH_THROWING_INTRINSIC_SCOPES(F, F)

// Defines the list of all intrinsics, coming in 2 flavors, either returning an
// object or a pair.
#define FOR_EACH_INTRINSIC_IMPL(F, I)       \
  FOR_EACH_INTRINSIC_RETURN_PAIR_IMPL(F, I) \
  FOR_EACH_INTRINSIC_RETURN_OBJECT_IMPL(F, I)

#define FOR_EACH_INTRINSIC_RETURN_OBJECT(F) \
  FOR_EACH_INTRINSIC_RETURN_OBJECT_IMPL(F, F)

#define FOR_EACH_INTRINSIC_RETURN_PAIR(F) \
  FOR_EACH_INTRINSIC_RETURN_PAIR_IMPL(F, F)

// The list of all intrinsics, including those that have inline versions, but
// not the inline versions themselves.
#define FOR_EACH_INTRINSIC(F) FOR_EACH_INTRINSIC_IMPL(F, F)

// The list of all inline intrinsics only.
#define FOR_EACH_INLINE_INTRINSIC(I) FOR_EACH_INTRINSIC_IMPL(NOTHING, I)

#define F(name, nargs, ressize, can_trigger_gc)                 \
  Address Runtime_##name(int args_length, Address* args_object, \
                         Isolate* isolate);
FOR_EACH_INTRINSIC_RETURN_OBJECT(F)
#undef F

//---------------------------------------------------------------------------
// Runtime provides access to all C++ runtime functions.

class Runtime : public AllStatic {
 public:
  enum FunctionId : int32_t {
#define F(name, nargs, ressize, can_trigger_gc) k##name,
#define I(name, nargs, ressize, can_trigger_gc) kInline##name,
    FOR_EACH_INTRINSIC(F) FOR_EACH_INLINE_INTRINSIC(I)
#undef I
#undef F
        kNumFunctions,
  };

  static constexpr int kNumInlineFunctions =
#define COUNT(...) +1
      FOR_EACH_INLINE_INTRINSIC(COUNT);
#undef COUNT

  enum IntrinsicType { RUNTIME, INLINE };

  // Intrinsic function descriptor.
  struct Function {
    FunctionId function_id;
    IntrinsicType intrinsic_type;
    // The JS name of the function.
    const char* name;

    // For RUNTIME functions, this is the C++ entry point.
    // For INLINE functions this is the C++ entry point of the fall back.
    Address entry;

    // The number of arguments expected. nargs is -1 if the function takes
    // a variable number of arguments.
    int8_t nargs;
    // Size of result.  Most functions return a single pointer, size 1.
    int8_t result_size;
  };

  static const int kNotFound = -1;

  // Checks whether the runtime function with the given {id} depends on the
  // "current context", i.e. because it does scoped lookups, or whether it's
  // fine to just pass any context within the same "native context".
  static bool NeedsExactContext(FunctionId id);

  // Checks whether the runtime function with the given {id} never returns
  // to its caller normally, i.e. whether it'll always raise an exception.
  // More specifically: The C++ implementation returns the Heap::exception
  // sentinel, always.
  static bool IsNonReturning(FunctionId id);

  // Check if a runtime function with the given {id} may trigger a heap
  // allocation.
  static bool MayAllocate(FunctionId id);

  // Check if a runtime function with the given {id} is enabled for fuzzing.
  static bool IsEnabledForFuzzing(FunctionId id);

  // Get the intrinsic function with the given name.
  static const Function* FunctionForName(const unsigned char* name, int length);

  // Get the intrinsic function with the given FunctionId.
  V8_EXPORT_PRIVATE static const Function* FunctionForId(FunctionId id);

  // Get the intrinsic function with the given function entry address.
  static const Function* FunctionForEntry(Address ref);

  // Get the runtime intrinsic function table.
  static const Function* RuntimeFunctionTable(Isolate* isolate);

  V8_EXPORT_PRIVATE V8_WARN_UNUSED_RESULT static Maybe<bool>
  DeleteObjectProperty(Isolate* isolate, DirectHandle<JSReceiver> receiver,
                       DirectHandle<Object> key, LanguageMode language_mode);

  // Perform a property store on object. If the key is a private name (i.e. this
  // is a private field assignment), this method throws if the private field
  // does not exist on object.
  V8_EXPORT_PRIVATE V8_WARN_UNUSED_RESULT static MaybeDirectHandle<Object>
  SetObjectProperty(Isolate* isolate, DirectHandle<JSAny> object,
                    DirectHandle<Object> key, DirectHandle<Object> value,
                    MaybeDirectHandle<JSAny> receiver, StoreOrigin store_origin,
                    Maybe<ShouldThrow> should_throw = Nothing<ShouldThrow>());
  V8_EXPORT_PRIVATE V8_WARN_UNUSED_RESULT static MaybeDirectHandle<Object>
  SetObjectProperty(Isolate* isolate, DirectHandle<JSAny> object,
                    DirectHandle<Object> key, DirectHandle<Object> value,
                    StoreOrigin store_origin,
                    Maybe<ShouldThrow> should_throw = Nothing<ShouldThrow>());

  // Defines a property on object. If the key is a private name (i.e. this is a
  // private field definition), this method throws if the field already exists
  // on object.
  V8_EXPORT_PRIVATE V8_WARN_UNUSED_RESULT static MaybeDirectHandle<Object>
  DefineObjectOwnProperty(Isolate* isolate, DirectHandle<JSAny> object,
                          DirectHandle<Object> key, DirectHandle<Object> value,
                          StoreOrigin store_origin);

  // When "receiver" is not passed, it defaults to "lookup_start_object".
  V8_EXPORT_PRIVATE V8_WARN_UNUSED_RESULT static MaybeDirectHandle<Object>
  GetObjectProperty(Isolate* isolate, DirectHandle<JSAny> lookup_start_object,
                    DirectHandle<Object> key, DirectHandle<JSAny> receiver = {},
                    bool* is_found = nullptr);

  // Look up for a private member with a name matching "desc" and return its
  // value. "desc" should be a #-prefixed string, in the case of private fields,
  // it should match the description of the private name symbol. Throw an error
  // if the found private member is an accessor without a getter, or there is no
  // matching private member, or there are more than one matching private member
  // (which would be ambiguous). If the found private member is an accessor with
  // a getter, the getter will be called to set the value.
  V8_EXPORT_PRIVATE V8_WARN_UNUSED_RESULT static MaybeDirectHandle<Object>
  GetPrivateMember(Isolate* isolate, DirectHandle<JSReceiver> receiver,
                   DirectHandle<String> desc);

  // Look up for a private member with a name matching "desc" and set it to
  // "value". "desc" should be a #-prefixed string, in the case of private
  // fields, it should match the description of the private name symbol. Throw
  // an error if the found private member is a private method, or an accessor
  // without a setter, or there is no matching private member, or there are more
  // than one matching private member (which would be ambiguous).
  // If the found private member is an accessor with a setter, the setter will
  // be called to set the value.
  V8_EXPORT_PRIVATE V8_WARN_UNUSED_RESULT static MaybeDirectHandle<Object>
  SetPrivateMember(Isolate* isolate, DirectHandle<JSReceiver> receiver,
                   DirectHandle<String> desc, DirectHandle<Object> value);

  V8_WARN_UNUSED_RESULT static MaybeDirectHandle<Object> HasProperty(
      Isolate* isolate, DirectHandle<Object> object, DirectHandle<Object> key);

  V8_EXPORT_PRIVATE V8_WARN_UNUSED_RESULT static MaybeHandle<JSArray>
  GetInternalProperties(Isolate* isolate, DirectHandle<Object>);

  V8_WARN_UNUSED_RESULT static MaybeDirectHandle<Object> ThrowIteratorError(
      Isolate* isolate, DirectHandle<Object> object);

  // We don't put `can_trigger_gc` in Function, because we need to have static
  // access to this information in the RUNTIME_FUNCTION macro.
  static constexpr bool kCanTriggerGC[] = {
#define F(name, nargs, ressize, can_trigger_gc) can_trigger_gc,
      FOR_EACH_INTRINSIC(F) FOR_EACH_INLINE_INTRINSIC(F)};
#undef F
};

class RuntimeState {
 public:
  RuntimeState(const RuntimeState&) = delete;
  RuntimeState& operator=(const RuntimeState&) = delete;
#ifndef V8_INTL_SUPPORT
  unibrow::Mapping<unibrow::ToUppercase, 128>* to_upper_mapping() {
    return &to_upper_mapping_;
  }
  unibrow::Mapping<unibrow::ToLowercase, 128>* to_lower_mapping() {
    return &to_lower_mapping_;
  }
#endif

  Runtime::Function* redirected_intrinsic_functions() {
    return redirected_intrinsic_functions_.get();
  }

  void set_redirected_intrinsic_functions(
      Runtime::Function* redirected_intrinsic_functions) {
    redirected_intrinsic_functions_.reset(redirected_intrinsic_functions);
  }

 private:
  RuntimeState() = default;
#ifndef V8_INTL_SUPPORT
  unibrow::Mapping<unibrow::ToUppercase, 128> to_upper_mapping_;
  unibrow::Mapping<unibrow::ToLowercase, 128> to_lower_mapping_;
#endif

  std::unique_ptr<Runtime::Function[]> redirected_intrinsic_functions_;

  friend class Isolate;
  friend class Runtime;
};

V8_EXPORT_PRIVATE std::ostream& operator<<(std::ostream&, Runtime::FunctionId);

//---------------------------------------------------------------------------
// Constants used by interface to runtime functions.

using AllocateDoubleAlignFlag = base::BitField<bool, 0, 1>;

// A set of bits returned by Runtime_GetOptimizationStatus.
// These bits must be in sync with bits defined in test/mjsunit/mjsunit.js
enum class OptimizationStatus {
  kIsFunction = 1 << 0,
  kNeverOptimize = 1 << 1,
  kAlwaysOptimize = 1 << 2,
  kMaybeDeopted = 1 << 3,
  kOptimized = 1 << 4,
  kMaglevved = 1 << 5,
  kTurboFanned = 1 << 6,
  kInterpreted = 1 << 7,
  kMarkedForOptimization = 1 << 8,
  kMarkedForConcurrentOptimization = 1 << 9,
  kOptimizingConcurrently = 1 << 10,
  kIsExecuting = 1 << 11,
  kTopmostFrameIsTurboFanned = 1 << 12,
  kLiteMode = 1 << 13,
  kMarkedForDeoptimization = 1 << 14,
  kBaseline = 1 << 15,
  kTopmostFrameIsInterpreted = 1 << 16,
  kTopmostFrameIsBaseline = 1 << 17,
  kIsLazy = 1 << 18,
  kTopmostFrameIsMaglev = 1 << 19,
  kOptimizeOnNextCallOptimizesToMaglev = 1 << 20,
  kOptimizeMaglevOptimizesToTurbofan = 1 << 21,
  kMarkedForMaglevOptimization = 1 << 22,
  kMarkedForConcurrentMaglevOptimization = 1 << 23,
};

// The number of isolates used for testing in d8.
V8_EXPORT_PRIVATE extern int g_num_isolates_for_testing;

}  // namespace internal
}  // namespace v8

#endif  // V8_RUNTIME_RUNTIME_H_
