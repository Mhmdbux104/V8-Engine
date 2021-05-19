// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/debug/debug-evaluate.h"

#include "src/builtins/accessors.h"
#include "src/codegen/assembler-inl.h"
#include "src/codegen/compiler.h"
#include "src/common/globals.h"
#include "src/debug/debug-frames.h"
#include "src/debug/debug-scopes.h"
#include "src/debug/debug.h"
#include "src/execution/frames-inl.h"
#include "src/execution/isolate-inl.h"
#include "src/interpreter/bytecode-array-iterator.h"
#include "src/interpreter/bytecodes.h"
#include "src/objects/contexts.h"
#include "src/snapshot/snapshot.h"

#if V8_ENABLE_WEBASSEMBLY
#include "src/debug/debug-wasm-objects.h"
#endif  // V8_ENABLE_WEBASSEMBLY

namespace v8 {
namespace internal {

namespace {
static MaybeHandle<SharedFunctionInfo> GetFunctionInfo(Isolate* isolate,
                                                       Handle<String> source,
                                                       REPLMode repl_mode) {
  Compiler::ScriptDetails script_details(isolate->factory()->empty_string());
  script_details.repl_mode = repl_mode;
  ScriptOriginOptions origin_options(false, true);
  return Compiler::GetSharedFunctionInfoForScript(
      isolate, source, script_details, origin_options, nullptr, nullptr,
      ScriptCompiler::kNoCompileOptions, ScriptCompiler::kNoCacheNoReason,
      NOT_NATIVES_CODE);
}
}  // namespace

MaybeHandle<Object> DebugEvaluate::Global(Isolate* isolate,
                                          Handle<String> source,
                                          debug::EvaluateGlobalMode mode,
                                          REPLMode repl_mode) {
  Handle<SharedFunctionInfo> shared_info;
  if (!GetFunctionInfo(isolate, source, repl_mode).ToHandle(&shared_info)) {
    return MaybeHandle<Object>();
  }

  Handle<NativeContext> context = isolate->native_context();
  Handle<JSFunction> fun =
      Factory::JSFunctionBuilder{isolate, shared_info, context}.Build();

  return Global(isolate, fun, mode, repl_mode);
}

MaybeHandle<Object> DebugEvaluate::Global(Isolate* isolate,
                                          Handle<JSFunction> function,
                                          debug::EvaluateGlobalMode mode,
                                          REPLMode repl_mode) {
  // Disable breaks in side-effect free mode.
  DisableBreak disable_break_scope(
      isolate->debug(),
      mode == debug::EvaluateGlobalMode::kDisableBreaks ||
          mode ==
              debug::EvaluateGlobalMode::kDisableBreaksAndThrowOnSideEffect);

  Handle<NativeContext> context = isolate->native_context();
  CHECK_EQ(function->native_context(), *context);

  if (mode == debug::EvaluateGlobalMode::kDisableBreaksAndThrowOnSideEffect) {
    isolate->debug()->StartSideEffectCheckMode();
  }
  MaybeHandle<Object> result = Execution::Call(
      isolate, function, Handle<JSObject>(context->global_proxy(), isolate), 0,
      nullptr);
  if (mode == debug::EvaluateGlobalMode::kDisableBreaksAndThrowOnSideEffect) {
    isolate->debug()->StopSideEffectCheckMode();
  }
  return result;
}

MaybeHandle<Object> DebugEvaluate::Local(Isolate* isolate,
                                         StackFrameId frame_id,
                                         int inlined_jsframe_index,
                                         Handle<String> source,
                                         bool throw_on_side_effect) {
  // Handle the processing of break.
  DisableBreak disable_break_scope(isolate->debug());

  // Get the frame where the debugging is performed.
  StackTraceFrameIterator it(isolate, frame_id);
#if V8_ENABLE_WEBASSEMBLY
  if (it.is_wasm()) {
    WasmFrame* frame = WasmFrame::cast(it.frame());
    Handle<SharedFunctionInfo> outer_info(
        isolate->native_context()->empty_function().shared(), isolate);
    Handle<JSObject> context_extension = GetWasmDebugProxy(frame);
    Handle<ScopeInfo> scope_info =
        ScopeInfo::CreateForWithScope(isolate, Handle<ScopeInfo>::null());
    Handle<Context> context = isolate->factory()->NewWithContext(
        isolate->native_context(), scope_info, context_extension);
    return Evaluate(isolate, outer_info, context, context_extension, source,
                    throw_on_side_effect);
  }
#endif  // V8_ENABLE_WEBASSEMBLY

  CHECK(it.is_javascript());
  JavaScriptFrame* frame = it.javascript_frame();
  // This is not a lot different than DebugEvaluate::Global, except that
  // variables accessible by the function we are evaluating from are
  // materialized and included on top of the native context. Changes to
  // the materialized object are written back afterwards.
  // Note that the native context is taken from the original context chain,
  // which may not be the current native context of the isolate.
  ContextBuilder context_builder(isolate, frame, inlined_jsframe_index);
  if (isolate->has_pending_exception()) return {};

  Handle<Context> context = context_builder.evaluation_context();
  Handle<JSObject> receiver(context->global_proxy(), isolate);
  MaybeHandle<Object> maybe_result =
      Evaluate(isolate, context_builder.outer_info(), context, receiver, source,
               throw_on_side_effect);
  if (!maybe_result.is_null()) context_builder.UpdateValues();
  return maybe_result;
}

MaybeHandle<Object> DebugEvaluate::WithTopmostArguments(Isolate* isolate,
                                                        Handle<String> source) {
  // Handle the processing of break.
  DisableBreak disable_break_scope(isolate->debug());
  Factory* factory = isolate->factory();
  JavaScriptFrameIterator it(isolate);

  // Get context and receiver.
  Handle<Context> native_context(
      Context::cast(it.frame()->context()).native_context(), isolate);

  // Materialize arguments as property on an extension object.
  Handle<JSObject> materialized = factory->NewJSObjectWithNullProto();
  Handle<String> arguments_str = factory->arguments_string();
  JSObject::SetOwnPropertyIgnoreAttributes(
      materialized, arguments_str,
      Accessors::FunctionGetArguments(it.frame(), 0), NONE)
      .Check();

  // Materialize receiver.
  Handle<Object> this_value(it.frame()->receiver(), isolate);
  DCHECK_EQ(it.frame()->IsConstructor(), this_value->IsTheHole(isolate));
  if (!this_value->IsTheHole(isolate)) {
    Handle<String> this_str = factory->this_string();
    JSObject::SetOwnPropertyIgnoreAttributes(materialized, this_str, this_value,
                                             NONE)
        .Check();
  }

  // Use extension object in a debug-evaluate scope.
  Handle<ScopeInfo> scope_info =
      ScopeInfo::CreateForWithScope(isolate, Handle<ScopeInfo>::null());
  scope_info->SetIsDebugEvaluateScope();
  Handle<Context> evaluation_context =
      factory->NewDebugEvaluateContext(native_context, scope_info, materialized,
                                       Handle<Context>(), Handle<StringSet>());
  Handle<SharedFunctionInfo> outer_info(
      native_context->empty_function().shared(), isolate);
  Handle<JSObject> receiver(native_context->global_proxy(), isolate);
  const bool throw_on_side_effect = false;
  MaybeHandle<Object> maybe_result =
      Evaluate(isolate, outer_info, evaluation_context, receiver, source,
               throw_on_side_effect);
  return maybe_result;
}

// Compile and evaluate source for the given context.
MaybeHandle<Object> DebugEvaluate::Evaluate(
    Isolate* isolate, Handle<SharedFunctionInfo> outer_info,
    Handle<Context> context, Handle<Object> receiver, Handle<String> source,
    bool throw_on_side_effect) {
  Handle<JSFunction> eval_fun;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, eval_fun,
      Compiler::GetFunctionFromEval(source, outer_info, context,
                                    LanguageMode::kSloppy, NO_PARSE_RESTRICTION,
                                    kNoSourcePosition, kNoSourcePosition,
                                    kNoSourcePosition),
      Object);

  Handle<Object> result;
  bool success = false;
  if (throw_on_side_effect) isolate->debug()->StartSideEffectCheckMode();
  success = Execution::Call(isolate, eval_fun, receiver, 0, nullptr)
                .ToHandle(&result);
  if (throw_on_side_effect) isolate->debug()->StopSideEffectCheckMode();
  if (!success) DCHECK(isolate->has_pending_exception());
  return success ? result : MaybeHandle<Object>();
}

Handle<SharedFunctionInfo> DebugEvaluate::ContextBuilder::outer_info() const {
  return handle(frame_inspector_.GetFunction()->shared(), isolate_);
}

DebugEvaluate::ContextBuilder::ContextBuilder(Isolate* isolate,
                                              JavaScriptFrame* frame,
                                              int inlined_jsframe_index)
    : isolate_(isolate),
      frame_inspector_(frame, inlined_jsframe_index, isolate),
      scope_iterator_(isolate, &frame_inspector_,
                      ScopeIterator::ReparseStrategy::kScript) {
  Handle<Context> outer_context(frame_inspector_.GetFunction()->context(),
                                isolate);
  evaluation_context_ = outer_context;
  Factory* factory = isolate->factory();

  if (scope_iterator_.Done()) return;

  // To evaluate as if we were running eval at the point of the debug break,
  // we reconstruct the context chain as follows:
  //  - To make stack-allocated variables visible, we materialize them and
  //    use a debug-evaluate context to wrap both the materialized object and
  //    the original context.
  //  - We also wrap all contexts on the chain between the original context
  //    and the function context.
  //  - Between the function scope and the native context, we only resolve
  //    variable names that are guaranteed to not be shadowed by stack-allocated
  //    variables. Contexts between the function context and the original
  //    context have a blocklist attached to implement that.
  // Context::Lookup has special handling for debug-evaluate contexts:
  //  - Look up in the materialized stack variables.
  //  - Check the blocklist to find out whether to abort further lookup.
  //  - Look up in the original context.
  for (; !scope_iterator_.Done(); scope_iterator_.Next()) {
    ScopeIterator::ScopeType scope_type = scope_iterator_.Type();
    if (scope_type == ScopeIterator::ScopeTypeScript) break;
    ContextChainElement context_chain_element;
    if (scope_iterator_.InInnerScope() &&
        (scope_type == ScopeIterator::ScopeTypeLocal ||
         scope_iterator_.DeclaresLocals(ScopeIterator::Mode::STACK))) {
      context_chain_element.materialized_object =
          scope_iterator_.ScopeObject(ScopeIterator::Mode::STACK);
    }
    if (scope_iterator_.HasContext()) {
      context_chain_element.wrapped_context = scope_iterator_.CurrentContext();
    }
    if (!scope_iterator_.InInnerScope()) {
      context_chain_element.blocklist = scope_iterator_.GetLocals();
    }
    context_chain_.push_back(context_chain_element);
  }

  Handle<ScopeInfo> scope_info =
      evaluation_context_->IsNativeContext()
          ? Handle<ScopeInfo>::null()
          : handle(evaluation_context_->scope_info(), isolate);
  for (auto rit = context_chain_.rbegin(); rit != context_chain_.rend();
       rit++) {
    ContextChainElement element = *rit;
    scope_info = ScopeInfo::CreateForWithScope(isolate, scope_info);
    scope_info->SetIsDebugEvaluateScope();
    evaluation_context_ = factory->NewDebugEvaluateContext(
        evaluation_context_, scope_info, element.materialized_object,
        element.wrapped_context, element.blocklist);
  }
}

void DebugEvaluate::ContextBuilder::UpdateValues() {
  scope_iterator_.Restart();
  for (ContextChainElement& element : context_chain_) {
    if (!element.materialized_object.is_null()) {
      Handle<FixedArray> keys =
          KeyAccumulator::GetKeys(element.materialized_object,
                                  KeyCollectionMode::kOwnOnly,
                                  ENUMERABLE_STRINGS)
              .ToHandleChecked();

      for (int i = 0; i < keys->length(); i++) {
        DCHECK(keys->get(i).IsString());
        Handle<String> key(String::cast(keys->get(i)), isolate_);
        Handle<Object> value =
            JSReceiver::GetDataProperty(element.materialized_object, key);
        scope_iterator_.SetVariableValue(key, value);
      }
    }
    scope_iterator_.Next();
  }
}

namespace {

bool IntrinsicHasNoSideEffect(Runtime::FunctionId id) {
// Use macro to include only the non-inlined version of an intrinsic.
#define INTRINSIC_ALLOWLIST(V)                \
  /* Conversions */                           \
  V(NumberToStringSlow)                       \
  V(ToBigInt)                                 \
  V(ToLength)                                 \
  V(ToNumber)                                 \
  V(ToObject)                                 \
  V(ToString)                                 \
  /* Type checks */                           \
  V(IsArray)                                  \
  V(IsFunction)                               \
  V(IsJSProxy)                                \
  V(IsJSReceiver)                             \
  V(IsRegExp)                                 \
  V(IsSmi)                                    \
  /* Loads */                                 \
  V(LoadLookupSlotForCall)                    \
  V(GetProperty)                              \
  /* Arrays */                                \
  V(ArraySpeciesConstructor)                  \
  V(HasFastPackedElements)                    \
  V(NewArray)                                 \
  V(NormalizeElements)                        \
  V(TypedArrayGetBuffer)                      \
  /* Errors */                                \
  V(NewTypeError)                             \
  V(ReThrow)                                  \
  V(ThrowCalledNonCallable)                   \
  V(ThrowInvalidStringLength)                 \
  V(ThrowIteratorError)                       \
  V(ThrowIteratorResultNotAnObject)           \
  V(ThrowPatternAssignmentNonCoercible)       \
  V(ThrowReferenceError)                      \
  V(ThrowSymbolIteratorInvalid)               \
  /* Strings */                               \
  V(StringReplaceOneCharWithString)           \
  V(StringSubstring)                          \
  V(StringToNumber)                           \
  /* BigInts */                               \
  V(BigIntEqualToBigInt)                      \
  V(BigIntToBoolean)                          \
  V(BigIntToNumber)                           \
  /* Literals */                              \
  V(CreateArrayLiteral)                       \
  V(CreateArrayLiteralWithoutAllocationSite)  \
  V(CreateObjectLiteral)                      \
  V(CreateObjectLiteralWithoutAllocationSite) \
  V(CreateRegExpLiteral)                      \
  V(DefineClass)                              \
  /* Called from builtins */                  \
  V(AllocateInYoungGeneration)                \
  V(AllocateInOldGeneration)                  \
  V(AllocateSeqOneByteString)                 \
  V(AllocateSeqTwoByteString)                 \
  V(ArrayIncludes_Slow)                       \
  V(ArrayIndexOf)                             \
  V(ArrayIsArray)                             \
  V(GetFunctionName)                          \
  V(GetOwnPropertyDescriptor)                 \
  V(GlobalPrint)                              \
  V(HasProperty)                              \
  V(ObjectCreate)                             \
  V(ObjectEntries)                            \
  V(ObjectEntriesSkipFastPath)                \
  V(ObjectHasOwnProperty)                     \
  V(ObjectKeys)                               \
  V(ObjectValues)                             \
  V(ObjectValuesSkipFastPath)                 \
  V(ObjectGetOwnPropertyNames)                \
  V(ObjectGetOwnPropertyNamesTryFast)         \
  V(ObjectIsExtensible)                       \
  V(RegExpInitializeAndCompile)               \
  V(StackGuard)                               \
  V(StringAdd)                                \
  V(StringCharCodeAt)                         \
  V(StringEqual)                              \
  V(StringParseFloat)                         \
  V(StringParseInt)                           \
  V(SymbolDescriptiveString)                  \
  V(ThrowRangeError)                          \
  V(ThrowTypeError)                           \
  V(ToName)                                   \
  V(TransitionElementsKind)                   \
  /* Misc. */                                 \
  V(Call)                                     \
  V(CompleteInobjectSlackTrackingForMap)      \
  V(HasInPrototypeChain)                      \
  V(IncrementUseCounter)                      \
  V(MaxSmi)                                   \
  V(NewObject)                                \
  V(StringMaxLength)                          \
  V(StringToArray)                            \
  V(AsyncFunctionEnter)                       \
  V(AsyncFunctionReject)                      \
  V(AsyncFunctionResolve)                     \
  /* Test */                                  \
  V(GetOptimizationStatus)                    \
  V(OptimizeFunctionOnNextCall)               \
  V(OptimizeOsr)                              \
  V(UnblockConcurrentRecompilation)

// Intrinsics with inline versions have to be allowlisted here a second time.
#define INLINE_INTRINSIC_ALLOWLIST(V) \
  V(Call)                             \
  V(IsJSReceiver)                     \
  V(AsyncFunctionEnter)               \
  V(AsyncFunctionReject)              \
  V(AsyncFunctionResolve)

#define CASE(Name) case Runtime::k##Name:
#define INLINE_CASE(Name) case Runtime::kInline##Name:
  switch (id) {
    INTRINSIC_ALLOWLIST(CASE)
    INLINE_INTRINSIC_ALLOWLIST(INLINE_CASE)
    return true;
    default:
      if (FLAG_trace_side_effect_free_debug_evaluate) {
        PrintF("[debug-evaluate] intrinsic %s may cause side effect.\n",
               Runtime::FunctionForId(id)->name);
      }
      return false;
  }

#undef CASE
#undef INLINE_CASE
#undef INTRINSIC_ALLOWLIST
#undef INLINE_INTRINSIC_ALLOWLIST
}

bool BytecodeHasNoSideEffect(interpreter::Bytecode bytecode) {
  using interpreter::Bytecode;
  using interpreter::Bytecodes;
  if (Bytecodes::IsWithoutExternalSideEffects(bytecode)) return true;
  if (Bytecodes::IsCallOrConstruct(bytecode)) return true;
  if (Bytecodes::IsJumpIfToBoolean(bytecode)) return true;
  if (Bytecodes::IsPrefixScalingBytecode(bytecode)) return true;
  switch (bytecode) {
    // Allowlist for bytecodes.
    // Loads.
    case Bytecode::kLdaLookupSlot:
    case Bytecode::kLdaGlobal:
    case Bytecode::kLdaNamedProperty:
    case Bytecode::kLdaNamedPropertyNoFeedback:
    case Bytecode::kLdaKeyedProperty:
    case Bytecode::kLdaGlobalInsideTypeof:
    case Bytecode::kLdaLookupSlotInsideTypeof:
    case Bytecode::kGetIterator:
    // Arithmetics.
    case Bytecode::kAdd:
    case Bytecode::kAddSmi:
    case Bytecode::kSub:
    case Bytecode::kSubSmi:
    case Bytecode::kMul:
    case Bytecode::kMulSmi:
    case Bytecode::kDiv:
    case Bytecode::kDivSmi:
    case Bytecode::kMod:
    case Bytecode::kModSmi:
    case Bytecode::kExp:
    case Bytecode::kExpSmi:
    case Bytecode::kNegate:
    case Bytecode::kBitwiseAnd:
    case Bytecode::kBitwiseAndSmi:
    case Bytecode::kBitwiseNot:
    case Bytecode::kBitwiseOr:
    case Bytecode::kBitwiseOrSmi:
    case Bytecode::kBitwiseXor:
    case Bytecode::kBitwiseXorSmi:
    case Bytecode::kShiftLeft:
    case Bytecode::kShiftLeftSmi:
    case Bytecode::kShiftRight:
    case Bytecode::kShiftRightSmi:
    case Bytecode::kShiftRightLogical:
    case Bytecode::kShiftRightLogicalSmi:
    case Bytecode::kInc:
    case Bytecode::kDec:
    case Bytecode::kLogicalNot:
    case Bytecode::kToBooleanLogicalNot:
    case Bytecode::kTypeOf:
    // Contexts.
    case Bytecode::kCreateBlockContext:
    case Bytecode::kCreateCatchContext:
    case Bytecode::kCreateFunctionContext:
    case Bytecode::kCreateEvalContext:
    case Bytecode::kCreateWithContext:
    // Literals.
    case Bytecode::kCreateArrayLiteral:
    case Bytecode::kCreateEmptyArrayLiteral:
    case Bytecode::kCreateArrayFromIterable:
    case Bytecode::kCreateObjectLiteral:
    case Bytecode::kCreateEmptyObjectLiteral:
    case Bytecode::kCreateRegExpLiteral:
    // Allocations.
    case Bytecode::kCreateClosure:
    case Bytecode::kCreateUnmappedArguments:
    case Bytecode::kCreateRestParameter:
    // Comparisons.
    case Bytecode::kTestEqual:
    case Bytecode::kTestEqualStrict:
    case Bytecode::kTestLessThan:
    case Bytecode::kTestLessThanOrEqual:
    case Bytecode::kTestGreaterThan:
    case Bytecode::kTestGreaterThanOrEqual:
    case Bytecode::kTestInstanceOf:
    case Bytecode::kTestIn:
    case Bytecode::kTestReferenceEqual:
    case Bytecode::kTestUndetectable:
    case Bytecode::kTestTypeOf:
    case Bytecode::kTestUndefined:
    case Bytecode::kTestNull:
    // Conversions.
    case Bytecode::kToObject:
    case Bytecode::kToName:
    case Bytecode::kToNumber:
    case Bytecode::kToNumeric:
    case Bytecode::kToString:
    // Misc.
    case Bytecode::kIncBlockCounter:  // Coverage counters.
    case Bytecode::kForInEnumerate:
    case Bytecode::kForInPrepare:
    case Bytecode::kForInContinue:
    case Bytecode::kForInNext:
    case Bytecode::kForInStep:
    case Bytecode::kJumpLoop:
    case Bytecode::kThrow:
    case Bytecode::kReThrow:
    case Bytecode::kThrowReferenceErrorIfHole:
    case Bytecode::kThrowSuperNotCalledIfHole:
    case Bytecode::kThrowSuperAlreadyCalledIfNotHole:
    case Bytecode::kIllegal:
    case Bytecode::kCallJSRuntime:
    case Bytecode::kReturn:
    case Bytecode::kSetPendingMessage:
      return true;
    default:
      return false;
  }
}

DebugInfo::SideEffectState BuiltinGetSideEffectState(BuiltinIndex id) {
  switch (id) {
    // Allowlist for builtins.
    // Object builtins.
    case BuiltinIndex::kObjectConstructor:
    case BuiltinIndex::kObjectCreate:
    case BuiltinIndex::kObjectEntries:
    case BuiltinIndex::kObjectGetOwnPropertyDescriptor:
    case BuiltinIndex::kObjectGetOwnPropertyDescriptors:
    case BuiltinIndex::kObjectGetOwnPropertyNames:
    case BuiltinIndex::kObjectGetOwnPropertySymbols:
    case BuiltinIndex::kObjectGetPrototypeOf:
    case BuiltinIndex::kObjectIs:
    case BuiltinIndex::kObjectIsExtensible:
    case BuiltinIndex::kObjectIsFrozen:
    case BuiltinIndex::kObjectIsSealed:
    case BuiltinIndex::kObjectKeys:
    case BuiltinIndex::kObjectPrototypeValueOf:
    case BuiltinIndex::kObjectValues:
    case BuiltinIndex::kObjectPrototypeHasOwnProperty:
    case BuiltinIndex::kObjectPrototypeIsPrototypeOf:
    case BuiltinIndex::kObjectPrototypePropertyIsEnumerable:
    case BuiltinIndex::kObjectPrototypeToString:
    case BuiltinIndex::kObjectPrototypeToLocaleString:
    // Array builtins.
    case BuiltinIndex::kArrayIsArray:
    case BuiltinIndex::kArrayConstructor:
    case BuiltinIndex::kArrayIndexOf:
    case BuiltinIndex::kArrayPrototypeValues:
    case BuiltinIndex::kArrayIncludes:
    case BuiltinIndex::kArrayPrototypeAt:
    case BuiltinIndex::kArrayPrototypeEntries:
    case BuiltinIndex::kArrayPrototypeFill:
    case BuiltinIndex::kArrayPrototypeFind:
    case BuiltinIndex::kArrayPrototypeFindIndex:
    case BuiltinIndex::kArrayPrototypeFlat:
    case BuiltinIndex::kArrayPrototypeFlatMap:
    case BuiltinIndex::kArrayPrototypeJoin:
    case BuiltinIndex::kArrayPrototypeKeys:
    case BuiltinIndex::kArrayPrototypeLastIndexOf:
    case BuiltinIndex::kArrayPrototypeSlice:
    case BuiltinIndex::kArrayPrototypeToLocaleString:
    case BuiltinIndex::kArrayPrototypeToString:
    case BuiltinIndex::kArrayForEach:
    case BuiltinIndex::kArrayEvery:
    case BuiltinIndex::kArraySome:
    case BuiltinIndex::kArrayConcat:
    case BuiltinIndex::kArrayFilter:
    case BuiltinIndex::kArrayMap:
    case BuiltinIndex::kArrayReduce:
    case BuiltinIndex::kArrayReduceRight:
    // Trace builtins.
    case BuiltinIndex::kIsTraceCategoryEnabled:
    case BuiltinIndex::kTrace:
    // TypedArray builtins.
    case BuiltinIndex::kTypedArrayConstructor:
    case BuiltinIndex::kTypedArrayOf:
    case BuiltinIndex::kTypedArrayPrototypeAt:
    case BuiltinIndex::kTypedArrayPrototypeBuffer:
    case BuiltinIndex::kTypedArrayPrototypeByteLength:
    case BuiltinIndex::kTypedArrayPrototypeByteOffset:
    case BuiltinIndex::kTypedArrayPrototypeLength:
    case BuiltinIndex::kTypedArrayPrototypeEntries:
    case BuiltinIndex::kTypedArrayPrototypeKeys:
    case BuiltinIndex::kTypedArrayPrototypeValues:
    case BuiltinIndex::kTypedArrayPrototypeFind:
    case BuiltinIndex::kTypedArrayPrototypeFindIndex:
    case BuiltinIndex::kTypedArrayPrototypeIncludes:
    case BuiltinIndex::kTypedArrayPrototypeJoin:
    case BuiltinIndex::kTypedArrayPrototypeIndexOf:
    case BuiltinIndex::kTypedArrayPrototypeLastIndexOf:
    case BuiltinIndex::kTypedArrayPrototypeSlice:
    case BuiltinIndex::kTypedArrayPrototypeSubArray:
    case BuiltinIndex::kTypedArrayPrototypeEvery:
    case BuiltinIndex::kTypedArrayPrototypeSome:
    case BuiltinIndex::kTypedArrayPrototypeToLocaleString:
    case BuiltinIndex::kTypedArrayPrototypeFilter:
    case BuiltinIndex::kTypedArrayPrototypeMap:
    case BuiltinIndex::kTypedArrayPrototypeReduce:
    case BuiltinIndex::kTypedArrayPrototypeReduceRight:
    case BuiltinIndex::kTypedArrayPrototypeForEach:
    // ArrayBuffer builtins.
    case BuiltinIndex::kArrayBufferConstructor:
    case BuiltinIndex::kArrayBufferPrototypeGetByteLength:
    case BuiltinIndex::kArrayBufferIsView:
    case BuiltinIndex::kArrayBufferPrototypeSlice:
    case BuiltinIndex::kReturnReceiver:
    // DataView builtins.
    case BuiltinIndex::kDataViewConstructor:
    case BuiltinIndex::kDataViewPrototypeGetBuffer:
    case BuiltinIndex::kDataViewPrototypeGetByteLength:
    case BuiltinIndex::kDataViewPrototypeGetByteOffset:
    case BuiltinIndex::kDataViewPrototypeGetInt8:
    case BuiltinIndex::kDataViewPrototypeGetUint8:
    case BuiltinIndex::kDataViewPrototypeGetInt16:
    case BuiltinIndex::kDataViewPrototypeGetUint16:
    case BuiltinIndex::kDataViewPrototypeGetInt32:
    case BuiltinIndex::kDataViewPrototypeGetUint32:
    case BuiltinIndex::kDataViewPrototypeGetFloat32:
    case BuiltinIndex::kDataViewPrototypeGetFloat64:
    case BuiltinIndex::kDataViewPrototypeGetBigInt64:
    case BuiltinIndex::kDataViewPrototypeGetBigUint64:
    // Boolean bulitins.
    case BuiltinIndex::kBooleanConstructor:
    case BuiltinIndex::kBooleanPrototypeToString:
    case BuiltinIndex::kBooleanPrototypeValueOf:
    // Date builtins.
    case BuiltinIndex::kDateConstructor:
    case BuiltinIndex::kDateNow:
    case BuiltinIndex::kDateParse:
    case BuiltinIndex::kDatePrototypeGetDate:
    case BuiltinIndex::kDatePrototypeGetDay:
    case BuiltinIndex::kDatePrototypeGetFullYear:
    case BuiltinIndex::kDatePrototypeGetHours:
    case BuiltinIndex::kDatePrototypeGetMilliseconds:
    case BuiltinIndex::kDatePrototypeGetMinutes:
    case BuiltinIndex::kDatePrototypeGetMonth:
    case BuiltinIndex::kDatePrototypeGetSeconds:
    case BuiltinIndex::kDatePrototypeGetTime:
    case BuiltinIndex::kDatePrototypeGetTimezoneOffset:
    case BuiltinIndex::kDatePrototypeGetUTCDate:
    case BuiltinIndex::kDatePrototypeGetUTCDay:
    case BuiltinIndex::kDatePrototypeGetUTCFullYear:
    case BuiltinIndex::kDatePrototypeGetUTCHours:
    case BuiltinIndex::kDatePrototypeGetUTCMilliseconds:
    case BuiltinIndex::kDatePrototypeGetUTCMinutes:
    case BuiltinIndex::kDatePrototypeGetUTCMonth:
    case BuiltinIndex::kDatePrototypeGetUTCSeconds:
    case BuiltinIndex::kDatePrototypeGetYear:
    case BuiltinIndex::kDatePrototypeToDateString:
    case BuiltinIndex::kDatePrototypeToISOString:
    case BuiltinIndex::kDatePrototypeToUTCString:
    case BuiltinIndex::kDatePrototypeToString:
#ifdef V8_INTL_SUPPORT
    case BuiltinIndex::kDatePrototypeToLocaleString:
    case BuiltinIndex::kDatePrototypeToLocaleDateString:
    case BuiltinIndex::kDatePrototypeToLocaleTimeString:
#endif
    case BuiltinIndex::kDatePrototypeToTimeString:
    case BuiltinIndex::kDatePrototypeToJson:
    case BuiltinIndex::kDatePrototypeToPrimitive:
    case BuiltinIndex::kDatePrototypeValueOf:
    // Map builtins.
    case BuiltinIndex::kMapConstructor:
    case BuiltinIndex::kMapPrototypeForEach:
    case BuiltinIndex::kMapPrototypeGet:
    case BuiltinIndex::kMapPrototypeHas:
    case BuiltinIndex::kMapPrototypeEntries:
    case BuiltinIndex::kMapPrototypeGetSize:
    case BuiltinIndex::kMapPrototypeKeys:
    case BuiltinIndex::kMapPrototypeValues:
    // WeakMap builtins.
    case BuiltinIndex::kWeakMapConstructor:
    case BuiltinIndex::kWeakMapGet:
    case BuiltinIndex::kWeakMapPrototypeHas:
    // Math builtins.
    case BuiltinIndex::kMathAbs:
    case BuiltinIndex::kMathAcos:
    case BuiltinIndex::kMathAcosh:
    case BuiltinIndex::kMathAsin:
    case BuiltinIndex::kMathAsinh:
    case BuiltinIndex::kMathAtan:
    case BuiltinIndex::kMathAtanh:
    case BuiltinIndex::kMathAtan2:
    case BuiltinIndex::kMathCeil:
    case BuiltinIndex::kMathCbrt:
    case BuiltinIndex::kMathExpm1:
    case BuiltinIndex::kMathClz32:
    case BuiltinIndex::kMathCos:
    case BuiltinIndex::kMathCosh:
    case BuiltinIndex::kMathExp:
    case BuiltinIndex::kMathFloor:
    case BuiltinIndex::kMathFround:
    case BuiltinIndex::kMathHypot:
    case BuiltinIndex::kMathImul:
    case BuiltinIndex::kMathLog:
    case BuiltinIndex::kMathLog1p:
    case BuiltinIndex::kMathLog2:
    case BuiltinIndex::kMathLog10:
    case BuiltinIndex::kMathMax:
    case BuiltinIndex::kMathMin:
    case BuiltinIndex::kMathPow:
    case BuiltinIndex::kMathRound:
    case BuiltinIndex::kMathSign:
    case BuiltinIndex::kMathSin:
    case BuiltinIndex::kMathSinh:
    case BuiltinIndex::kMathSqrt:
    case BuiltinIndex::kMathTan:
    case BuiltinIndex::kMathTanh:
    case BuiltinIndex::kMathTrunc:
    // Number builtins.
    case BuiltinIndex::kNumberConstructor:
    case BuiltinIndex::kNumberIsFinite:
    case BuiltinIndex::kNumberIsInteger:
    case BuiltinIndex::kNumberIsNaN:
    case BuiltinIndex::kNumberIsSafeInteger:
    case BuiltinIndex::kNumberParseFloat:
    case BuiltinIndex::kNumberParseInt:
    case BuiltinIndex::kNumberPrototypeToExponential:
    case BuiltinIndex::kNumberPrototypeToFixed:
    case BuiltinIndex::kNumberPrototypeToPrecision:
    case BuiltinIndex::kNumberPrototypeToString:
    case BuiltinIndex::kNumberPrototypeToLocaleString:
    case BuiltinIndex::kNumberPrototypeValueOf:
    // BigInt builtins.
    case BuiltinIndex::kBigIntConstructor:
    case BuiltinIndex::kBigIntAsIntN:
    case BuiltinIndex::kBigIntAsUintN:
    case BuiltinIndex::kBigIntPrototypeToString:
    case BuiltinIndex::kBigIntPrototypeValueOf:
    // Set builtins.
    case BuiltinIndex::kSetConstructor:
    case BuiltinIndex::kSetPrototypeEntries:
    case BuiltinIndex::kSetPrototypeForEach:
    case BuiltinIndex::kSetPrototypeGetSize:
    case BuiltinIndex::kSetPrototypeHas:
    case BuiltinIndex::kSetPrototypeValues:
    // WeakSet builtins.
    case BuiltinIndex::kWeakSetConstructor:
    case BuiltinIndex::kWeakSetPrototypeHas:
    // String builtins. Strings are immutable.
    case BuiltinIndex::kStringFromCharCode:
    case BuiltinIndex::kStringFromCodePoint:
    case BuiltinIndex::kStringConstructor:
    case BuiltinIndex::kStringPrototypeAnchor:
    case BuiltinIndex::kStringPrototypeAt:
    case BuiltinIndex::kStringPrototypeBig:
    case BuiltinIndex::kStringPrototypeBlink:
    case BuiltinIndex::kStringPrototypeBold:
    case BuiltinIndex::kStringPrototypeCharAt:
    case BuiltinIndex::kStringPrototypeCharCodeAt:
    case BuiltinIndex::kStringPrototypeCodePointAt:
    case BuiltinIndex::kStringPrototypeConcat:
    case BuiltinIndex::kStringPrototypeEndsWith:
    case BuiltinIndex::kStringPrototypeFixed:
    case BuiltinIndex::kStringPrototypeFontcolor:
    case BuiltinIndex::kStringPrototypeFontsize:
    case BuiltinIndex::kStringPrototypeIncludes:
    case BuiltinIndex::kStringPrototypeIndexOf:
    case BuiltinIndex::kStringPrototypeItalics:
    case BuiltinIndex::kStringPrototypeLastIndexOf:
    case BuiltinIndex::kStringPrototypeLink:
    case BuiltinIndex::kStringPrototypeMatchAll:
    case BuiltinIndex::kStringPrototypePadEnd:
    case BuiltinIndex::kStringPrototypePadStart:
    case BuiltinIndex::kStringPrototypeRepeat:
    case BuiltinIndex::kStringPrototypeSlice:
    case BuiltinIndex::kStringPrototypeSmall:
    case BuiltinIndex::kStringPrototypeStartsWith:
    case BuiltinIndex::kStringSlowFlatten:
    case BuiltinIndex::kStringPrototypeStrike:
    case BuiltinIndex::kStringPrototypeSub:
    case BuiltinIndex::kStringPrototypeSubstr:
    case BuiltinIndex::kStringPrototypeSubstring:
    case BuiltinIndex::kStringPrototypeSup:
    case BuiltinIndex::kStringPrototypeToString:
#ifndef V8_INTL_SUPPORT
    case BuiltinIndex::kStringPrototypeToLowerCase:
    case BuiltinIndex::kStringPrototypeToUpperCase:
#endif
    case BuiltinIndex::kStringPrototypeTrim:
    case BuiltinIndex::kStringPrototypeTrimEnd:
    case BuiltinIndex::kStringPrototypeTrimStart:
    case BuiltinIndex::kStringPrototypeValueOf:
    case BuiltinIndex::kStringToNumber:
    case BuiltinIndex::kStringSubstring:
    // Symbol builtins.
    case BuiltinIndex::kSymbolConstructor:
    case BuiltinIndex::kSymbolKeyFor:
    case BuiltinIndex::kSymbolPrototypeToString:
    case BuiltinIndex::kSymbolPrototypeValueOf:
    case BuiltinIndex::kSymbolPrototypeToPrimitive:
    // JSON builtins.
    case BuiltinIndex::kJsonParse:
    case BuiltinIndex::kJsonStringify:
    // Global function builtins.
    case BuiltinIndex::kGlobalDecodeURI:
    case BuiltinIndex::kGlobalDecodeURIComponent:
    case BuiltinIndex::kGlobalEncodeURI:
    case BuiltinIndex::kGlobalEncodeURIComponent:
    case BuiltinIndex::kGlobalEscape:
    case BuiltinIndex::kGlobalUnescape:
    case BuiltinIndex::kGlobalIsFinite:
    case BuiltinIndex::kGlobalIsNaN:
    // Function builtins.
    case BuiltinIndex::kFunctionPrototypeToString:
    case BuiltinIndex::kFunctionPrototypeBind:
    case BuiltinIndex::kFastFunctionPrototypeBind:
    case BuiltinIndex::kFunctionPrototypeCall:
    case BuiltinIndex::kFunctionPrototypeApply:
    // Error builtins.
    case BuiltinIndex::kErrorConstructor:
    // RegExp builtins.
    case BuiltinIndex::kRegExpConstructor:
    // Internal.
    case BuiltinIndex::kStrictPoisonPillThrower:
    case BuiltinIndex::kAllocateInYoungGeneration:
    case BuiltinIndex::kAllocateInOldGeneration:
    case BuiltinIndex::kAllocateRegularInYoungGeneration:
    case BuiltinIndex::kAllocateRegularInOldGeneration:
      return DebugInfo::kHasNoSideEffect;

    // Set builtins.
    case BuiltinIndex::kSetIteratorPrototypeNext:
    case BuiltinIndex::kSetPrototypeAdd:
    case BuiltinIndex::kSetPrototypeClear:
    case BuiltinIndex::kSetPrototypeDelete:
    // Array builtins.
    case BuiltinIndex::kArrayIteratorPrototypeNext:
    case BuiltinIndex::kArrayPrototypePop:
    case BuiltinIndex::kArrayPrototypePush:
    case BuiltinIndex::kArrayPrototypeReverse:
    case BuiltinIndex::kArrayPrototypeShift:
    case BuiltinIndex::kArrayPrototypeUnshift:
    case BuiltinIndex::kArrayPrototypeSort:
    case BuiltinIndex::kArrayPrototypeSplice:
    case BuiltinIndex::kArrayUnshift:
    // Map builtins.
    case BuiltinIndex::kMapIteratorPrototypeNext:
    case BuiltinIndex::kMapPrototypeClear:
    case BuiltinIndex::kMapPrototypeDelete:
    case BuiltinIndex::kMapPrototypeSet:
    // Date builtins.
    case BuiltinIndex::kDatePrototypeSetDate:
    case BuiltinIndex::kDatePrototypeSetFullYear:
    case BuiltinIndex::kDatePrototypeSetHours:
    case BuiltinIndex::kDatePrototypeSetMilliseconds:
    case BuiltinIndex::kDatePrototypeSetMinutes:
    case BuiltinIndex::kDatePrototypeSetMonth:
    case BuiltinIndex::kDatePrototypeSetSeconds:
    case BuiltinIndex::kDatePrototypeSetTime:
    case BuiltinIndex::kDatePrototypeSetUTCDate:
    case BuiltinIndex::kDatePrototypeSetUTCFullYear:
    case BuiltinIndex::kDatePrototypeSetUTCHours:
    case BuiltinIndex::kDatePrototypeSetUTCMilliseconds:
    case BuiltinIndex::kDatePrototypeSetUTCMinutes:
    case BuiltinIndex::kDatePrototypeSetUTCMonth:
    case BuiltinIndex::kDatePrototypeSetUTCSeconds:
    case BuiltinIndex::kDatePrototypeSetYear:
    // RegExp builtins.
    case BuiltinIndex::kRegExpPrototypeTest:
    case BuiltinIndex::kRegExpPrototypeExec:
    case BuiltinIndex::kRegExpPrototypeSplit:
    case BuiltinIndex::kRegExpPrototypeFlagsGetter:
    case BuiltinIndex::kRegExpPrototypeGlobalGetter:
    case BuiltinIndex::kRegExpPrototypeHasIndicesGetter:
    case BuiltinIndex::kRegExpPrototypeIgnoreCaseGetter:
    case BuiltinIndex::kRegExpPrototypeMatchAll:
    case BuiltinIndex::kRegExpPrototypeMultilineGetter:
    case BuiltinIndex::kRegExpPrototypeDotAllGetter:
    case BuiltinIndex::kRegExpPrototypeUnicodeGetter:
    case BuiltinIndex::kRegExpPrototypeStickyGetter:
      return DebugInfo::kRequiresRuntimeChecks;
    default:
      if (FLAG_trace_side_effect_free_debug_evaluate) {
        PrintF("[debug-evaluate] built-in %s may cause side effect.\n",
               Builtins::name(id));
      }
      return DebugInfo::kHasSideEffects;
  }
}

bool BytecodeRequiresRuntimeCheck(interpreter::Bytecode bytecode) {
  using interpreter::Bytecode;
  switch (bytecode) {
    case Bytecode::kStaNamedProperty:
    case Bytecode::kStaNamedPropertyNoFeedback:
    case Bytecode::kStaNamedOwnProperty:
    case Bytecode::kStaKeyedProperty:
    case Bytecode::kStaInArrayLiteral:
    case Bytecode::kStaDataPropertyInLiteral:
    case Bytecode::kStaCurrentContextSlot:
      return true;
    default:
      return false;
  }
}

}  // anonymous namespace

// static
DebugInfo::SideEffectState DebugEvaluate::FunctionGetSideEffectState(
    Isolate* isolate, Handle<SharedFunctionInfo> info) {
  if (FLAG_trace_side_effect_free_debug_evaluate) {
    PrintF("[debug-evaluate] Checking function %s for side effect.\n",
           info->DebugNameCStr().get());
  }

  DCHECK(info->is_compiled());
  DCHECK(!info->needs_script_context());
  if (info->HasBytecodeArray()) {
    // Check bytecodes against allowlist.
    Handle<BytecodeArray> bytecode_array(info->GetBytecodeArray(isolate),
                                         isolate);
    if (FLAG_trace_side_effect_free_debug_evaluate) {
      bytecode_array->Print();
    }
    bool requires_runtime_checks = false;
    for (interpreter::BytecodeArrayIterator it(bytecode_array); !it.done();
         it.Advance()) {
      interpreter::Bytecode bytecode = it.current_bytecode();

      if (interpreter::Bytecodes::IsCallRuntime(bytecode)) {
        Runtime::FunctionId id =
            (bytecode == interpreter::Bytecode::kInvokeIntrinsic)
                ? it.GetIntrinsicIdOperand(0)
                : it.GetRuntimeIdOperand(0);
        if (IntrinsicHasNoSideEffect(id)) continue;
        return DebugInfo::kHasSideEffects;
      }

      if (BytecodeHasNoSideEffect(bytecode)) continue;
      if (BytecodeRequiresRuntimeCheck(bytecode)) {
        requires_runtime_checks = true;
        continue;
      }

      if (FLAG_trace_side_effect_free_debug_evaluate) {
        PrintF("[debug-evaluate] bytecode %s may cause side effect.\n",
               interpreter::Bytecodes::ToString(bytecode));
      }

      // Did not match allowlist.
      return DebugInfo::kHasSideEffects;
    }
    return requires_runtime_checks ? DebugInfo::kRequiresRuntimeChecks
                                   : DebugInfo::kHasNoSideEffect;
  } else if (info->IsApiFunction()) {
    if (info->GetCode().is_builtin()) {
      return info->GetCode().builtin_index() == BuiltinIndex::kHandleApiCall
                 ? DebugInfo::kHasNoSideEffect
                 : DebugInfo::kHasSideEffects;
    }
  } else {
    // Check built-ins against allowlist.
    int builtin_index =
        info->HasBuiltinId() ? info->builtin_id() : BuiltinIndex::kNoBuiltinId;
    if (!Builtins::IsBuiltinId(builtin_index))
      return DebugInfo::kHasSideEffects;
    DebugInfo::SideEffectState state =
        BuiltinGetSideEffectState(static_cast<BuiltinIndex>(builtin_index));
    return state;
  }

  return DebugInfo::kHasSideEffects;
}

#ifdef DEBUG
static bool TransitivelyCalledBuiltinHasNoSideEffect(BuiltinIndex caller,
                                                     BuiltinIndex callee) {
  switch (callee) {
      // Transitively called Builtins:
    case BuiltinIndex::kAbort:
    case BuiltinIndex::kAbortCSAAssert:
    case BuiltinIndex::kAdaptorWithBuiltinExitFrame:
    case BuiltinIndex::kArrayConstructorImpl:
    case BuiltinIndex::kArrayEveryLoopContinuation:
    case BuiltinIndex::kArrayFilterLoopContinuation:
    case BuiltinIndex::kArrayFindIndexLoopContinuation:
    case BuiltinIndex::kArrayFindLoopContinuation:
    case BuiltinIndex::kArrayForEachLoopContinuation:
    case BuiltinIndex::kArrayIncludesHoleyDoubles:
    case BuiltinIndex::kArrayIncludesPackedDoubles:
    case BuiltinIndex::kArrayIncludesSmiOrObject:
    case BuiltinIndex::kArrayIndexOfHoleyDoubles:
    case BuiltinIndex::kArrayIndexOfPackedDoubles:
    case BuiltinIndex::kArrayIndexOfSmiOrObject:
    case BuiltinIndex::kArrayMapLoopContinuation:
    case BuiltinIndex::kArrayReduceLoopContinuation:
    case BuiltinIndex::kArrayReduceRightLoopContinuation:
    case BuiltinIndex::kArraySomeLoopContinuation:
    case BuiltinIndex::kArrayTimSort:
    case BuiltinIndex::kCall_ReceiverIsAny:
    case BuiltinIndex::kCall_ReceiverIsNotNullOrUndefined:
    case BuiltinIndex::kCall_ReceiverIsNullOrUndefined:
    case BuiltinIndex::kCallWithArrayLike:
    case BuiltinIndex::kCEntry_Return1_DontSaveFPRegs_ArgvOnStack_NoBuiltinExit:
    case BuiltinIndex::kCEntry_Return1_DontSaveFPRegs_ArgvOnStack_BuiltinExit:
    case BuiltinIndex::
        kCEntry_Return1_DontSaveFPRegs_ArgvInRegister_NoBuiltinExit:
    case BuiltinIndex::kCEntry_Return1_SaveFPRegs_ArgvOnStack_NoBuiltinExit:
    case BuiltinIndex::kCEntry_Return1_SaveFPRegs_ArgvOnStack_BuiltinExit:
    case BuiltinIndex::kCEntry_Return2_DontSaveFPRegs_ArgvOnStack_NoBuiltinExit:
    case BuiltinIndex::kCEntry_Return2_DontSaveFPRegs_ArgvOnStack_BuiltinExit:
    case BuiltinIndex::
        kCEntry_Return2_DontSaveFPRegs_ArgvInRegister_NoBuiltinExit:
    case BuiltinIndex::kCEntry_Return2_SaveFPRegs_ArgvOnStack_NoBuiltinExit:
    case BuiltinIndex::kCEntry_Return2_SaveFPRegs_ArgvOnStack_BuiltinExit:
    case BuiltinIndex::kCloneFastJSArray:
    case BuiltinIndex::kConstruct:
    case BuiltinIndex::kConvertToLocaleString:
    case BuiltinIndex::kCreateTypedArray:
    case BuiltinIndex::kDirectCEntry:
    case BuiltinIndex::kDoubleToI:
    case BuiltinIndex::kExtractFastJSArray:
    case BuiltinIndex::kFastNewObject:
    case BuiltinIndex::kFindOrderedHashMapEntry:
    case BuiltinIndex::kFlatMapIntoArray:
    case BuiltinIndex::kFlattenIntoArray:
    case BuiltinIndex::kGetProperty:
    case BuiltinIndex::kHasProperty:
    case BuiltinIndex::kCreateHTML:
    case BuiltinIndex::kNonNumberToNumber:
    case BuiltinIndex::kNonPrimitiveToPrimitive_Number:
    case BuiltinIndex::kNumberToString:
    case BuiltinIndex::kObjectToString:
    case BuiltinIndex::kOrderedHashTableHealIndex:
    case BuiltinIndex::kOrdinaryToPrimitive_Number:
    case BuiltinIndex::kOrdinaryToPrimitive_String:
    case BuiltinIndex::kParseInt:
    case BuiltinIndex::kProxyHasProperty:
    case BuiltinIndex::kProxyIsExtensible:
    case BuiltinIndex::kProxyGetPrototypeOf:
    case BuiltinIndex::kRecordWriteEmitRememberedSetSaveFP:
    case BuiltinIndex::kRecordWriteOmitRememberedSetSaveFP:
    case BuiltinIndex::kRecordWriteEmitRememberedSetIgnoreFP:
    case BuiltinIndex::kRecordWriteOmitRememberedSetIgnoreFP:
    case BuiltinIndex::kStringAdd_CheckNone:
    case BuiltinIndex::kStringEqual:
    case BuiltinIndex::kStringIndexOf:
    case BuiltinIndex::kStringRepeat:
    case BuiltinIndex::kToInteger:
    case BuiltinIndex::kToLength:
    case BuiltinIndex::kToName:
    case BuiltinIndex::kToObject:
    case BuiltinIndex::kToString:
    case BuiltinIndex::kWeakMapLookupHashIndex:
      return true;
    case BuiltinIndex::kJoinStackPop:
    case BuiltinIndex::kJoinStackPush:
      switch (caller) {
        case BuiltinIndex::kArrayPrototypeJoin:
        case BuiltinIndex::kArrayPrototypeToLocaleString:
        case BuiltinIndex::kTypedArrayPrototypeJoin:
        case BuiltinIndex::kTypedArrayPrototypeToLocaleString:
          return true;
        default:
          return false;
      }
    case BuiltinIndex::kFastCreateDataProperty:
      switch (caller) {
        case BuiltinIndex::kArrayPrototypeSlice:
        case BuiltinIndex::kArrayFilter:
          return true;
        default:
          return false;
      }
    case BuiltinIndex::kSetProperty:
      switch (caller) {
        case BuiltinIndex::kArrayPrototypeSlice:
        case BuiltinIndex::kTypedArrayPrototypeMap:
        case BuiltinIndex::kStringPrototypeMatchAll:
          return true;
        default:
          return false;
      }
    default:
      return false;
  }
}

// static
void DebugEvaluate::VerifyTransitiveBuiltins(Isolate* isolate) {
  // TODO(yangguo): also check runtime calls.
  bool failed = false;
  bool sanity_check = false;
  for (int i = 0; i < Builtins::kBuiltinCount; i++) {
    BuiltinIndex caller = static_cast<BuiltinIndex>(i);
    DebugInfo::SideEffectState state = BuiltinGetSideEffectState(caller);
    if (state != DebugInfo::kHasNoSideEffect) continue;
    Code code = isolate->builtins()->builtin(caller);
    int mode = RelocInfo::ModeMask(RelocInfo::CODE_TARGET) |
               RelocInfo::ModeMask(RelocInfo::RELATIVE_CODE_TARGET);

    for (RelocIterator it(code, mode); !it.done(); it.next()) {
      RelocInfo* rinfo = it.rinfo();
      DCHECK(RelocInfo::IsCodeTargetMode(rinfo->rmode()));
      Code callee_code = isolate->heap()->GcSafeFindCodeForInnerPointer(
          rinfo->target_address());
      if (!callee_code.is_builtin()) continue;
      BuiltinIndex callee =
          static_cast<BuiltinIndex>(callee_code.builtin_index());
      if (BuiltinGetSideEffectState(callee) == DebugInfo::kHasNoSideEffect) {
        continue;
      }
      if (TransitivelyCalledBuiltinHasNoSideEffect(caller, callee)) {
        sanity_check = true;
        continue;
      }
      PrintF("Allowlisted builtin %s calls non-allowlisted builtin %s\n",
             Builtins::name(caller), Builtins::name(callee));
      failed = true;
    }
  }
  CHECK(!failed);
#if defined(V8_TARGET_ARCH_PPC) || defined(V8_TARGET_ARCH_PPC64) || \
    defined(V8_TARGET_ARCH_MIPS64)
  // Isolate-independent builtin calls and jumps do not emit reloc infos
  // on PPC. We try to avoid using PC relative code due to performance
  // issue with especially older hardwares.
  // MIPS64 doesn't have PC relative code currently.
  // TODO(mips): Add PC relative code to MIPS64.
  USE(sanity_check);
#else
  CHECK(sanity_check);
#endif
}
#endif  // DEBUG

// static
void DebugEvaluate::ApplySideEffectChecks(
    Handle<BytecodeArray> bytecode_array) {
  for (interpreter::BytecodeArrayIterator it(bytecode_array); !it.done();
       it.Advance()) {
    interpreter::Bytecode bytecode = it.current_bytecode();
    if (BytecodeRequiresRuntimeCheck(bytecode)) it.ApplyDebugBreak();
  }
}

}  // namespace internal
}  // namespace v8
