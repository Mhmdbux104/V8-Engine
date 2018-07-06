// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_CODE_STUB_ASSEMBLER_H_
#define V8_CODE_STUB_ASSEMBLER_H_

#include <functional>

#include "src/base/macros.h"
#include "src/compiler/code-assembler.h"
#include "src/globals.h"
#include "src/objects.h"
#include "src/roots.h"

namespace v8 {
namespace internal {

class CallInterfaceDescriptor;
class CodeStubArguments;
class CodeStubAssembler;
class StatsCounter;
class StubCache;

enum class PrimitiveType { kBoolean, kNumber, kString, kSymbol };

#define HEAP_MUTABLE_IMMOVABLE_OBJECT_LIST(V)                              \
  V(ArraySpeciesProtector, array_species_protector, ArraySpeciesProtector) \
  V(EmptyPropertyDictionary, empty_property_dictionary,                    \
    EmptyPropertyDictionary)                                               \
  V(PromiseSpeciesProtector, promise_species_protector,                    \
    PromiseSpeciesProtector)                                               \
  V(TypedArraySpeciesProtector, typed_array_species_protector,             \
    TypedArraySpeciesProtector)                                            \
  V(StoreHandler0Map, store_handler0_map, StoreHandler0Map)

#define HEAP_IMMUTABLE_IMMOVABLE_OBJECT_LIST(V)                             \
  V(AccessorInfoMap, accessor_info_map, AccessorInfoMap)                    \
  V(AccessorPairMap, accessor_pair_map, AccessorPairMap)                    \
  V(AllocationSiteWithWeakNextMap, allocation_site_map, AllocationSiteMap)  \
  V(AllocationSiteWithoutWeakNextMap, allocation_site_without_weaknext_map, \
    AllocationSiteWithoutWeakNextMap)                                       \
  V(BooleanMap, boolean_map, BooleanMap)                                    \
  V(CodeMap, code_map, CodeMap)                                             \
  V(EmptyFixedArray, empty_fixed_array, EmptyFixedArray)                    \
  V(EmptySlowElementDictionary, empty_slow_element_dictionary,              \
    EmptySlowElementDictionary)                                             \
  V(empty_string, empty_string, EmptyString)                                \
  V(EmptyWeakCell, empty_weak_cell, EmptyWeakCell)                          \
  V(FalseValue, false_value, False)                                         \
  V(FeedbackVectorMap, feedback_vector_map, FeedbackVectorMap)              \
  V(FixedArrayMap, fixed_array_map, FixedArrayMap)                          \
  V(FixedCOWArrayMap, fixed_cow_array_map, FixedCOWArrayMap)                \
  V(FixedDoubleArrayMap, fixed_double_array_map, FixedDoubleArrayMap)       \
  V(FunctionTemplateInfoMap, function_template_info_map,                    \
    FunctionTemplateInfoMap)                                                \
  V(GlobalPropertyCellMap, global_property_cell_map, PropertyCellMap)       \
  V(has_instance_symbol, has_instance_symbol, HasInstanceSymbol)            \
  V(HeapNumberMap, heap_number_map, HeapNumberMap)                          \
  V(iterator_symbol, iterator_symbol, IteratorSymbol)                       \
  V(length_string, length_string, LengthString)                             \
  V(ManyClosuresCellMap, many_closures_cell_map, ManyClosuresCellMap)       \
  V(MetaMap, meta_map, MetaMap)                                             \
  V(MinusZeroValue, minus_zero_value, MinusZero)                            \
  V(MutableHeapNumberMap, mutable_heap_number_map, MutableHeapNumberMap)    \
  V(NanValue, nan_value, Nan)                                               \
  V(NoClosuresCellMap, no_closures_cell_map, NoClosuresCellMap)             \
  V(NullValue, null_value, Null)                                            \
  V(OneClosureCellMap, one_closure_cell_map, OneClosureCellMap)             \
  V(prototype_string, prototype_string, PrototypeString)                    \
  V(SharedFunctionInfoMap, shared_function_info_map, SharedFunctionInfoMap) \
  V(SymbolMap, symbol_map, SymbolMap)                                       \
  V(TheHoleValue, the_hole_value, TheHole)                                  \
  V(TransitionArrayMap, transition_array_map, TransitionArrayMap)           \
  V(TrueValue, true_value, True)                                            \
  V(Tuple2Map, tuple2_map, Tuple2Map)                                       \
  V(Tuple3Map, tuple3_map, Tuple3Map)                                       \
  V(UndefinedValue, undefined_value, Undefined)                             \
  V(WeakCellMap, weak_cell_map, WeakCellMap)                                \
  V(WeakFixedArrayMap, weak_fixed_array_map, WeakFixedArrayMap)

#define HEAP_IMMOVABLE_OBJECT_LIST(V)   \
  HEAP_MUTABLE_IMMOVABLE_OBJECT_LIST(V) \
  HEAP_IMMUTABLE_IMMOVABLE_OBJECT_LIST(V)

// Returned from IteratorBuiltinsAssembler::GetIterator(). Struct is declared
// here to simplify use in other generated builtins.
struct IteratorRecord {
 public:
  // iteratorRecord.[[Iterator]]
  compiler::TobiNode<JSReceiver> object;

  // iteratorRecord.[[NextMethod]]
  compiler::TobiNode<Object> next;
};

#define CSA_CHECK(csa, x)                                           \
  (csa)->Check(                                                     \
      [&]() -> compiler::Node* {                                    \
        return implicit_cast<compiler::SloppyTobiNode<Word32T>>(x); \
      },                                                            \
      #x, __FILE__, __LINE__)

#ifdef DEBUG
// Add stringified versions to the given values, except the first. That is,
// transform
//   x, a, b, c, d, e, f
// to
//   a, "a", b, "b", c, "c", d, "d", e, "e", f, "f"
//
// __VA_ARGS__  is ignored to allow the caller to pass through too many
// parameters, and the first element is ignored to support having no extra
// values without empty __VA_ARGS__ (which cause all sorts of problems with
// extra commas).
#define CSA_ASSERT_STRINGIFY_EXTRA_VALUES_5(_, v1, v2, v3, v4, v5, ...) \
  v1, #v1, v2, #v2, v3, #v3, v4, #v4, v5, #v5

// Stringify the given variable number of arguments. The arguments are trimmed
// to 5 if there are too many, and padded with nullptr if there are not enough.
#define CSA_ASSERT_STRINGIFY_EXTRA_VALUES(...)                                \
  CSA_ASSERT_STRINGIFY_EXTRA_VALUES_5(__VA_ARGS__, nullptr, nullptr, nullptr, \
                                      nullptr, nullptr)

#define CSA_ASSERT_GET_FIRST(x, ...) (x)
#define CSA_ASSERT_GET_FIRST_STR(x, ...) #x

// CSA_ASSERT(csa, <condition>, <extra values to print...>)

// We have to jump through some hoops to allow <extra values to print...> to be
// empty.
#define CSA_ASSERT(csa, ...)                                             \
  (csa)->Assert(                                                         \
      [&]() -> compiler::Node* {                                         \
        return implicit_cast<compiler::SloppyTobiNode<Word32T>>(         \
            EXPAND(CSA_ASSERT_GET_FIRST(__VA_ARGS__)));                  \
      },                                                                 \
      EXPAND(CSA_ASSERT_GET_FIRST_STR(__VA_ARGS__)), __FILE__, __LINE__, \
      CSA_ASSERT_STRINGIFY_EXTRA_VALUES(__VA_ARGS__))

// CSA_ASSERT_BRANCH(csa, [](Label* ok, Label* not_ok) {...},
//     <extra values to print...>)

#define CSA_ASSERT_BRANCH(csa, ...)                                      \
  (csa)->Assert(EXPAND(CSA_ASSERT_GET_FIRST(__VA_ARGS__)),               \
                EXPAND(CSA_ASSERT_GET_FIRST_STR(__VA_ARGS__)), __FILE__, \
                __LINE__, CSA_ASSERT_STRINGIFY_EXTRA_VALUES(__VA_ARGS__))

#define CSA_ASSERT_JS_ARGC_OP(csa, Op, op, expected)                       \
  (csa)->Assert(                                                           \
      [&]() -> compiler::Node* {                                           \
        compiler::Node* const argc =                                       \
            (csa)->Parameter(Descriptor::kJSActualArgumentsCount);         \
        return (csa)->Op(argc, (csa)->Int32Constant(expected));            \
      },                                                                   \
      "argc " #op " " #expected, __FILE__, __LINE__,                       \
      SmiFromInt32((csa)->Parameter(Descriptor::kJSActualArgumentsCount)), \
      "argc")

#define CSA_ASSERT_JS_ARGC_EQ(csa, expected) \
  CSA_ASSERT_JS_ARGC_OP(csa, Word32Equal, ==, expected)

#define CSA_DEBUG_INFO(name) \
  { #name, __FILE__, __LINE__ }
#define BIND(label) Bind(label, CSA_DEBUG_INFO(label))
#define VARIABLE(name, ...) \
  Variable name(this, CSA_DEBUG_INFO(name), __VA_ARGS__)
#define VARIABLE_CONSTRUCTOR(name, ...) \
  name(this, CSA_DEBUG_INFO(name), __VA_ARGS__)
#define TYPED_VARIABLE_DEF(type, name, ...) \
  TVariable<type> name(CSA_DEBUG_INFO(name), __VA_ARGS__)
#else  // DEBUG
#define CSA_ASSERT(csa, ...) ((void)0)
#define CSA_ASSERT_BRANCH(csa, ...) ((void)0)
#define CSA_ASSERT_JS_ARGC_EQ(csa, expected) ((void)0)
#define BIND(label) Bind(label)
#define VARIABLE(name, ...) Variable name(this, __VA_ARGS__)
#define VARIABLE_CONSTRUCTOR(name, ...) name(this, __VA_ARGS__)
#define TYPED_VARIABLE_DEF(type, name, ...) TVariable<type> name(__VA_ARGS__)
#endif  // DEBUG

#define TVARIABLE(...) EXPAND(TYPED_VARIABLE_DEF(__VA_ARGS__, this))

#ifdef ENABLE_SLOW_DCHECKS
#define CSA_SLOW_ASSERT(csa, ...) \
  if (FLAG_enable_slow_asserts) { \
    CSA_ASSERT(csa, __VA_ARGS__); \
  }
#else
#define CSA_SLOW_ASSERT(csa, ...) ((void)0)
#endif

class int31_t {
 public:
  int31_t() : value_(0) {}
  int31_t(int value) : value_(value) {  // NOLINT(runtime/explicit)
    DCHECK_EQ((value & 0x80000000) != 0, (value & 0x40000000) != 0);
  }
  int31_t& operator=(int value) {
    DCHECK_EQ((value & 0x80000000) != 0, (value & 0x40000000) != 0);
    value_ = value;
    return *this;
  }
  int32_t value() const { return value_; }
  operator int32_t() const { return value_; }

 private:
  int32_t value_;
};

// Provides JavaScript-specific "macro-assembler" functionality on top of the
// CodeAssembler. By factoring the JavaScript-isms out of the CodeAssembler,
// it's possible to add JavaScript-specific useful CodeAssembler "macros"
// without modifying files in the compiler directory (and requiring a review
// from a compiler directory OWNER).
class V8_EXPORT_PRIVATE CodeStubAssembler : public compiler::CodeAssembler {
 public:
  using Node = compiler::Node;
  template <class T>
  using TobiNode = compiler::TobiNode<T>;
  template <class T>
  using SloppyTobiNode = compiler::SloppyTobiNode<T>;

  template <typename T>
  using LazyNode = std::function<TobiNode<T>()>;

  CodeStubAssembler(compiler::CodeAssemblerState* state);

  enum AllocationFlag : uint8_t {
    kNone = 0,
    kDoubleAlignment = 1,
    kPretenured = 1 << 1,
    kAllowLargeObjectAllocation = 1 << 2,
  };

  enum SlackTrackingMode { kWithSlackTracking, kNoSlackTracking };

  typedef base::Flags<AllocationFlag> AllocationFlags;

  enum ParameterMode { SMI_PARAMETERS, INTPTR_PARAMETERS };

  // On 32-bit platforms, there is a slight performance advantage to doing all
  // of the array offset/index arithmetic with SMIs, since it's possible
  // to save a few tag/untag operations without paying an extra expense when
  // calculating array offset (the smi math can be folded away) and there are
  // fewer live ranges. Thus only convert indices to untagged value on 64-bit
  // platforms.
  ParameterMode OptimalParameterMode() const {
    return Is64() ? INTPTR_PARAMETERS : SMI_PARAMETERS;
  }

  MachineRepresentation ParameterRepresentation(ParameterMode mode) const {
    return mode == INTPTR_PARAMETERS ? MachineType::PointerRepresentation()
                                     : MachineRepresentation::kTaggedSigned;
  }

  MachineRepresentation OptimalParameterRepresentation() const {
    return ParameterRepresentation(OptimalParameterMode());
  }

  TobiNode<IntPtrT> ParameterToIntPtr(Node* value, ParameterMode mode) {
    if (mode == SMI_PARAMETERS) value = SmiUntag(value);
    return UncheckedCast<IntPtrT>(value);
  }

  Node* IntPtrToParameter(SloppyTobiNode<IntPtrT> value, ParameterMode mode) {
    if (mode == SMI_PARAMETERS) return SmiTag(value);
    return value;
  }

  Node* Int32ToParameter(SloppyTobiNode<Int32T> value, ParameterMode mode) {
    return IntPtrToParameter(ChangeInt32ToIntPtr(value), mode);
  }

  TobiNode<Smi> ParameterToTagged(Node* value, ParameterMode mode) {
    if (mode != SMI_PARAMETERS) return SmiTag(value);
    return UncheckedCast<Smi>(value);
  }

  Node* TaggedToParameter(SloppyTobiNode<Smi> value, ParameterMode mode) {
    if (mode != SMI_PARAMETERS) return SmiUntag(value);
    return value;
  }

  TobiNode<Smi> TaggedToSmi(TobiNode<Object> value, Label* fail) {
    GotoIf(TaggedIsNotSmi(value), fail);
    return UncheckedCast<Smi>(value);
  }

  TobiNode<Number> TaggedToNumber(TobiNode<Object> value, Label* fail) {
    GotoIfNot(IsNumber(value), fail);
    return UncheckedCast<Number>(value);
  }

  TobiNode<HeapObject> TaggedToHeapObject(TobiNode<Object> value, Label* fail) {
    GotoIf(TaggedIsSmi(value), fail);
    return UncheckedCast<HeapObject>(value);
  }

  TobiNode<JSArray> TaggedToJSArray(TobiNode<Object> value, Label* fail) {
    GotoIf(TaggedIsSmi(value), fail);
    TobiNode<HeapObject> heap_object = CAST(value);
    GotoIfNot(IsJSArray(heap_object), fail);
    return UncheckedCast<JSArray>(heap_object);
  }

  TobiNode<JSArray> TaggedToFastJSArray(TobiNode<Context> context,
                                        TobiNode<Object> value, Label* fail) {
    GotoIf(TaggedIsSmi(value), fail);
    TobiNode<HeapObject> heap_object = CAST(value);
    GotoIfNot(IsFastJSArray(heap_object, context), fail);
    return UncheckedCast<JSArray>(heap_object);
  }

  TobiNode<JSDataView> TaggedToJSDataView(TobiNode<Object> value, Label* fail) {
    GotoIf(TaggedIsSmi(value), fail);
    TobiNode<HeapObject> heap_object = CAST(value);
    GotoIfNot(IsJSDataView(heap_object), fail);
    return UncheckedCast<JSDataView>(heap_object);
  }

  TobiNode<JSReceiver> TaggedToCallable(TobiNode<Object> value, Label* fail) {
    GotoIf(TaggedIsSmi(value), fail);
    TobiNode<HeapObject> result = UncheckedCast<HeapObject>(value);
    GotoIfNot(IsCallable(result), fail);
    return CAST(result);
  }

  TobiNode<HeapNumber> UnsafeCastNumberToHeapNumber(TobiNode<Number> p_n) {
    return CAST(p_n);
  }

  TobiNode<FixedArray> UnsafeCastObjectToFixedArray(TobiNode<Object> p_o) {
    return CAST(p_o);
  }

  TobiNode<FixedDoubleArray> UnsafeCastObjectToFixedDoubleArray(
      TobiNode<Object> p_o) {
    return CAST(p_o);
  }

  TobiNode<HeapNumber> UnsafeCastObjectToHeapNumber(TobiNode<Object> p_o) {
    return CAST(p_o);
  }

  TobiNode<HeapObject> UnsafeCastObjectToCallable(TobiNode<Object> p_o) {
    return CAST(p_o);
  }

  TobiNode<Smi> UnsafeCastObjectToSmi(TobiNode<Object> p_o) {
    return CAST(p_o);
  }

  TobiNode<Number> UnsafeCastObjectToNumber(TobiNode<Object> p_o) {
    return CAST(p_o);
  }

  TobiNode<HeapObject> UnsafeCastObjectToHeapObject(TobiNode<Object> p_o) {
    return CAST(p_o);
  }

  TobiNode<JSArray> UnsafeCastObjectToJSArray(TobiNode<Object> p_o) {
    return CAST(p_o);
  }

  TobiNode<FixedTypedArrayBase> UnsafeCastObjectToFixedTypedArrayBase(
      TobiNode<Object> p_o) {
    return CAST(p_o);
  }

  TobiNode<Object> UnsafeCastObjectToCompareBuiltinFn(TobiNode<Object> p_o) {
    return p_o;
  }

  TobiNode<NumberDictionary> UnsafeCastObjectToNumberDictionary(
      TobiNode<Object> p_o) {
    return CAST(p_o);
  }

  TobiNode<JSReceiver> UnsafeCastObjectToJSReceiver(TobiNode<Object> p_o) {
    return CAST(p_o);
  }

  TobiNode<JSObject> UnsafeCastObjectToJSObject(TobiNode<Object> p_o) {
    return CAST(p_o);
  }

  Node* MatchesParameterMode(Node* value, ParameterMode mode);

#define PARAMETER_BINOP(OpName, IntPtrOpName, SmiOpName) \
  Node* OpName(Node* a, Node* b, ParameterMode mode) {   \
    if (mode == SMI_PARAMETERS) {                        \
      return SmiOpName(CAST(a), CAST(b));                \
    } else {                                             \
      DCHECK_EQ(INTPTR_PARAMETERS, mode);                \
      return IntPtrOpName(a, b);                         \
    }                                                    \
  }
  PARAMETER_BINOP(IntPtrOrSmiMin, IntPtrMin, SmiMin)
  PARAMETER_BINOP(IntPtrOrSmiAdd, IntPtrAdd, SmiAdd)
  PARAMETER_BINOP(IntPtrOrSmiSub, IntPtrSub, SmiSub)
  PARAMETER_BINOP(IntPtrOrSmiLessThan, IntPtrLessThan, SmiLessThan)
  PARAMETER_BINOP(IntPtrOrSmiLessThanOrEqual, IntPtrLessThanOrEqual,
                  SmiLessThanOrEqual)
  PARAMETER_BINOP(IntPtrOrSmiGreaterThan, IntPtrGreaterThan, SmiGreaterThan)
  PARAMETER_BINOP(IntPtrOrSmiGreaterThanOrEqual, IntPtrGreaterThanOrEqual,
                  SmiGreaterThanOrEqual)
  PARAMETER_BINOP(UintPtrOrSmiLessThan, UintPtrLessThan, SmiBelow)
  PARAMETER_BINOP(UintPtrOrSmiGreaterThanOrEqual, UintPtrGreaterThanOrEqual,
                  SmiAboveOrEqual)
#undef PARAMETER_BINOP

  TobiNode<Object> NoContextConstant();

#define HEAP_CONSTANT_ACCESSOR(rootIndexName, rootAccessorName, name) \
  compiler::TobiNode<std::remove_reference<decltype(                  \
      *std::declval<ReadOnlyRoots>().rootAccessorName())>::type>      \
      name##Constant();
  HEAP_IMMUTABLE_IMMOVABLE_OBJECT_LIST(HEAP_CONSTANT_ACCESSOR)
#undef HEAP_CONSTANT_ACCESSOR

#define HEAP_CONSTANT_ACCESSOR(rootIndexName, rootAccessorName, name) \
  compiler::TobiNode<std::remove_reference<decltype(                  \
      *std::declval<Heap>().rootAccessorName())>::type>               \
      name##Constant();
  HEAP_MUTABLE_IMMOVABLE_OBJECT_LIST(HEAP_CONSTANT_ACCESSOR)
#undef HEAP_CONSTANT_ACCESSOR

#define HEAP_CONSTANT_TEST(rootIndexName, rootAccessorName, name) \
  TobiNode<BoolT> Is##name(SloppyTobiNode<Object> value);         \
  TobiNode<BoolT> IsNot##name(SloppyTobiNode<Object> value);
  HEAP_IMMOVABLE_OBJECT_LIST(HEAP_CONSTANT_TEST)
#undef HEAP_CONSTANT_TEST

  TobiNode<Int32T> HashSeed();

  Node* IntPtrOrSmiConstant(int value, ParameterMode mode);
  TobiNode<Smi> LanguageModeConstant(LanguageMode mode) {
    return SmiConstant(static_cast<int>(mode));
  }

  bool IsIntPtrOrSmiConstantZero(Node* test, ParameterMode mode);
  bool TryGetIntPtrOrSmiConstantValue(Node* maybe_constant, int* value,
                                      ParameterMode mode);

  // Round the 32bits payload of the provided word up to the next power of two.
  TobiNode<IntPtrT> IntPtrRoundUpToPowerOfTwo32(TobiNode<IntPtrT> value);
  // Select the maximum of the two provided IntPtr values.
  TobiNode<IntPtrT> IntPtrMax(SloppyTobiNode<IntPtrT> left,
                              SloppyTobiNode<IntPtrT> right);
  // Select the minimum of the two provided IntPtr values.
  TobiNode<IntPtrT> IntPtrMin(SloppyTobiNode<IntPtrT> left,
                              SloppyTobiNode<IntPtrT> right);

  // Float64 operations.
  TobiNode<Float64T> Float64Ceil(SloppyTobiNode<Float64T> x);
  TobiNode<Float64T> Float64Floor(SloppyTobiNode<Float64T> x);
  TobiNode<Float64T> Float64Round(SloppyTobiNode<Float64T> x);
  TobiNode<Float64T> Float64RoundToEven(SloppyTobiNode<Float64T> x);
  TobiNode<Float64T> Float64Trunc(SloppyTobiNode<Float64T> x);
  // Select the minimum of the two provided Number values.
  TobiNode<Object> NumberMax(SloppyTobiNode<Object> left,
                             SloppyTobiNode<Object> right);
  // Select the minimum of the two provided Number values.
  TobiNode<Object> NumberMin(SloppyTobiNode<Object> left,
                             SloppyTobiNode<Object> right);

  // After converting an index to an integer, calculate a relative index: if
  // index < 0, max(length + index, 0); else min(index, length)
  TobiNode<IntPtrT> ConvertToRelativeIndex(TobiNode<Context> context,
                                           TobiNode<Object> index,
                                           TobiNode<IntPtrT> length);

  // Returns true iff the given value fits into smi range and is >= 0.
  TobiNode<BoolT> IsValidPositiveSmi(TobiNode<IntPtrT> value);

  // Tag an IntPtr as a Smi value.
  TobiNode<Smi> SmiTag(SloppyTobiNode<IntPtrT> value);
  // Untag a Smi value as an IntPtr.
  TobiNode<IntPtrT> SmiUntag(SloppyTobiNode<Smi> value);

  // Smi conversions.
  TobiNode<Float64T> SmiToFloat64(SloppyTobiNode<Smi> value);
  TobiNode<Smi> SmiFromIntPtr(SloppyTobiNode<IntPtrT> value) {
    return SmiTag(value);
  }
  TobiNode<Smi> SmiFromInt32(SloppyTobiNode<Int32T> value);
  TobiNode<IntPtrT> SmiToIntPtr(SloppyTobiNode<Smi> value) {
    return SmiUntag(value);
  }
  TobiNode<Int32T> SmiToInt32(SloppyTobiNode<Smi> value);

  // Smi operations.
#define SMI_ARITHMETIC_BINOP(SmiOpName, IntPtrOpName, Int32OpName)       \
  TobiNode<Smi> SmiOpName(TobiNode<Smi> a, TobiNode<Smi> b) {            \
    if (SmiValuesAre32Bits()) {                                          \
      return BitcastWordToTaggedSigned(                                  \
          IntPtrOpName(BitcastTaggedToWord(a), BitcastTaggedToWord(b))); \
    } else {                                                             \
      DCHECK(SmiValuesAre31Bits());                                      \
      if (kPointerSize == kInt64Size) {                                  \
        CSA_ASSERT(this, IsValidSmi(a));                                 \
        CSA_ASSERT(this, IsValidSmi(b));                                 \
      }                                                                  \
      return BitcastWordToTaggedSigned(ChangeInt32ToIntPtr(              \
          Int32OpName(TruncateIntPtrToInt32(BitcastTaggedToWord(a)),     \
                      TruncateIntPtrToInt32(BitcastTaggedToWord(b)))));  \
    }                                                                    \
  }
  SMI_ARITHMETIC_BINOP(SmiAdd, IntPtrAdd, Int32Add)
  SMI_ARITHMETIC_BINOP(SmiSub, IntPtrSub, Int32Sub)
  SMI_ARITHMETIC_BINOP(SmiAnd, WordAnd, Word32And)
  SMI_ARITHMETIC_BINOP(SmiOr, WordOr, Word32Or)
#undef SMI_ARITHMETIC_BINOP

  TobiNode<Smi> TrySmiAdd(TobiNode<Smi> a, TobiNode<Smi> b, Label* if_overflow);
  TobiNode<Smi> TrySmiSub(TobiNode<Smi> a, TobiNode<Smi> b, Label* if_overflow);

  TobiNode<Smi> SmiShl(TobiNode<Smi> a, int shift) {
    return BitcastWordToTaggedSigned(WordShl(BitcastTaggedToWord(a), shift));
  }

  TobiNode<Smi> SmiShr(TobiNode<Smi> a, int shift) {
    return BitcastWordToTaggedSigned(
        WordAnd(WordShr(BitcastTaggedToWord(a), shift),
                BitcastTaggedToWord(SmiConstant(-1))));
  }

  Node* WordOrSmiShl(Node* a, int shift, ParameterMode mode) {
    if (mode == SMI_PARAMETERS) {
      return SmiShl(CAST(a), shift);
    } else {
      DCHECK_EQ(INTPTR_PARAMETERS, mode);
      return WordShl(a, shift);
    }
  }

  Node* WordOrSmiShr(Node* a, int shift, ParameterMode mode) {
    if (mode == SMI_PARAMETERS) {
      return SmiShr(CAST(a), shift);
    } else {
      DCHECK_EQ(INTPTR_PARAMETERS, mode);
      return WordShr(a, shift);
    }
  }

#define SMI_COMPARISON_OP(SmiOpName, IntPtrOpName, Int32OpName)            \
  TobiNode<BoolT> SmiOpName(TobiNode<Smi> a, TobiNode<Smi> b) {            \
    if (SmiValuesAre32Bits()) {                                            \
      return IntPtrOpName(BitcastTaggedToWord(a), BitcastTaggedToWord(b)); \
    } else {                                                               \
      DCHECK(SmiValuesAre31Bits());                                        \
      if (kPointerSize == kInt64Size) {                                    \
        CSA_ASSERT(this, IsValidSmi(a));                                   \
        CSA_ASSERT(this, IsValidSmi(b));                                   \
      }                                                                    \
      return Int32OpName(TruncateIntPtrToInt32(BitcastTaggedToWord(a)),    \
                         TruncateIntPtrToInt32(BitcastTaggedToWord(b)));   \
    }                                                                      \
  }
  SMI_COMPARISON_OP(SmiEqual, WordEqual, Word32Equal)
  SMI_COMPARISON_OP(SmiNotEqual, WordNotEqual, Word32NotEqual)
  SMI_COMPARISON_OP(SmiAbove, UintPtrGreaterThan, Uint32GreaterThan)
  SMI_COMPARISON_OP(SmiAboveOrEqual, UintPtrGreaterThanOrEqual,
                    Uint32GreaterThanOrEqual)
  SMI_COMPARISON_OP(SmiBelow, UintPtrLessThan, Uint32LessThan)
  SMI_COMPARISON_OP(SmiLessThan, IntPtrLessThan, Int32LessThan)
  SMI_COMPARISON_OP(SmiLessThanOrEqual, IntPtrLessThanOrEqual,
                    Int32LessThanOrEqual)
  SMI_COMPARISON_OP(SmiGreaterThan, IntPtrGreaterThan, Int32GreaterThan)
  SMI_COMPARISON_OP(SmiGreaterThanOrEqual, IntPtrGreaterThanOrEqual,
                    Int32GreaterThanOrEqual)
#undef SMI_COMPARISON_OP
  TobiNode<Smi> SmiMax(TobiNode<Smi> a, TobiNode<Smi> b);
  TobiNode<Smi> SmiMin(TobiNode<Smi> a, TobiNode<Smi> b);
  // Computes a % b for Smi inputs a and b; result is not necessarily a Smi.
  TobiNode<Number> SmiMod(TobiNode<Smi> a, TobiNode<Smi> b);
  // Computes a * b for Smi inputs a and b; result is not necessarily a Smi.
  TobiNode<Number> SmiMul(TobiNode<Smi> a, TobiNode<Smi> b);
  // Tries to compute dividend / divisor for Smi inputs; branching to bailout
  // if the division needs to be performed as a floating point operation.
  TobiNode<Smi> TrySmiDiv(TobiNode<Smi> dividend, TobiNode<Smi> divisor,
                          Label* bailout);

  // Smi | HeapNumber operations.
  TobiNode<Number> NumberInc(SloppyTobiNode<Number> value);
  TobiNode<Number> NumberDec(SloppyTobiNode<Number> value);
  TobiNode<Number> NumberAdd(SloppyTobiNode<Number> a,
                             SloppyTobiNode<Number> b);
  TobiNode<Number> NumberSub(SloppyTobiNode<Number> a,
                             SloppyTobiNode<Number> b);
  void GotoIfNotNumber(Node* value, Label* is_not_number);
  void GotoIfNumber(Node* value, Label* is_number);
  TobiNode<Number> SmiToNumber(TobiNode<Smi> v) { return v; }

  TobiNode<Number> BitwiseOp(Node* left32, Node* right32, Operation bitwise_op);

  // Allocate an object of the given size.
  Node* AllocateInNewSpace(Node* size, AllocationFlags flags = kNone);
  Node* AllocateInNewSpace(int size, AllocationFlags flags = kNone);
  Node* Allocate(Node* size, AllocationFlags flags = kNone);
  Node* Allocate(int size, AllocationFlags flags = kNone);
  Node* InnerAllocate(Node* previous, int offset);
  Node* InnerAllocate(Node* previous, Node* offset);
  Node* IsRegularHeapObjectSize(Node* size);

  typedef std::function<void(Label*, Label*)> BranchGenerator;
  typedef std::function<Node*()> NodeGenerator;

  void Assert(const BranchGenerator& branch, const char* message = nullptr,
              const char* file = nullptr, int line = 0,
              Node* extra_node1 = nullptr, const char* extra_node1_name = "",
              Node* extra_node2 = nullptr, const char* extra_node2_name = "",
              Node* extra_node3 = nullptr, const char* extra_node3_name = "",
              Node* extra_node4 = nullptr, const char* extra_node4_name = "",
              Node* extra_node5 = nullptr, const char* extra_node5_name = "");
  void Assert(const NodeGenerator& condition_body,
              const char* message = nullptr, const char* file = nullptr,
              int line = 0, Node* extra_node1 = nullptr,
              const char* extra_node1_name = "", Node* extra_node2 = nullptr,
              const char* extra_node2_name = "", Node* extra_node3 = nullptr,
              const char* extra_node3_name = "", Node* extra_node4 = nullptr,
              const char* extra_node4_name = "", Node* extra_node5 = nullptr,
              const char* extra_node5_name = "");
  void Check(const BranchGenerator& branch, const char* message = nullptr,
             const char* file = nullptr, int line = 0,
             Node* extra_node1 = nullptr, const char* extra_node1_name = "",
             Node* extra_node2 = nullptr, const char* extra_node2_name = "",
             Node* extra_node3 = nullptr, const char* extra_node3_name = "",
             Node* extra_node4 = nullptr, const char* extra_node4_name = "",
             Node* extra_node5 = nullptr, const char* extra_node5_name = "");
  void Check(const NodeGenerator& condition_body, const char* message = nullptr,
             const char* file = nullptr, int line = 0,
             Node* extra_node1 = nullptr, const char* extra_node1_name = "",
             Node* extra_node2 = nullptr, const char* extra_node2_name = "",
             Node* extra_node3 = nullptr, const char* extra_node3_name = "",
             Node* extra_node4 = nullptr, const char* extra_node4_name = "",
             Node* extra_node5 = nullptr, const char* extra_node5_name = "");

  // The following Call wrappers call an object according to the semantics that
  // one finds in the EcmaScript spec, operating on an Callable (e.g. a
  // JSFunction or proxy) rather than a Code object.
  template <class... TArgs>
  TobiNode<Object> Call(TobiNode<Context> context, TobiNode<Object> callable,
                        TobiNode<JSReceiver> receiver, TArgs... args) {
    return UncheckedCast<Object>(CallJS(
        CodeFactory::Call(isolate(), ConvertReceiverMode::kNotNullOrUndefined),
        context, callable, receiver, args...));
  }
  template <class... TArgs>
  TobiNode<Object> Call(TobiNode<Context> context, TobiNode<Object> callable,
                        TobiNode<Object> receiver, TArgs... args) {
    if (IsUndefinedConstant(receiver) || IsNullConstant(receiver)) {
      return UncheckedCast<Object>(CallJS(
          CodeFactory::Call(isolate(), ConvertReceiverMode::kNullOrUndefined),
          context, callable, receiver, args...));
    }
    return UncheckedCast<Object>(CallJS(CodeFactory::Call(isolate()), context,
                                        callable, receiver, args...));
  }

  template <class A, class F, class G>
  TobiNode<A> Select(SloppyTobiNode<BoolT> condition, const F& true_body,
                     const G& false_body) {
    return UncheckedCast<A>(SelectImpl(
        condition,
        [&]() -> Node* { return implicit_cast<TobiNode<A>>(true_body()); },
        [&]() -> Node* { return implicit_cast<TobiNode<A>>(false_body()); },
        MachineRepresentationOf<A>::value));
  }

  template <class A>
  TobiNode<A> SelectConstant(TobiNode<BoolT> condition, TobiNode<A> true_value,
                             TobiNode<A> false_value) {
    return Select<A>(condition, [=] { return true_value; },
                     [=] { return false_value; });
  }

  TobiNode<Int32T> SelectInt32Constant(SloppyTobiNode<BoolT> condition,
                                       int true_value, int false_value);
  TobiNode<IntPtrT> SelectIntPtrConstant(SloppyTobiNode<BoolT> condition,
                                         int true_value, int false_value);
  TobiNode<Oddball> SelectBooleanConstant(SloppyTobiNode<BoolT> condition);
  TobiNode<Smi> SelectSmiConstant(SloppyTobiNode<BoolT> condition,
                                  Smi* true_value, Smi* false_value);
  TobiNode<Smi> SelectSmiConstant(SloppyTobiNode<BoolT> condition,
                                  int true_value, Smi* false_value) {
    return SelectSmiConstant(condition, Smi::FromInt(true_value), false_value);
  }
  TobiNode<Smi> SelectSmiConstant(SloppyTobiNode<BoolT> condition,
                                  Smi* true_value, int false_value) {
    return SelectSmiConstant(condition, true_value, Smi::FromInt(false_value));
  }
  TobiNode<Smi> SelectSmiConstant(SloppyTobiNode<BoolT> condition,
                                  int true_value, int false_value) {
    return SelectSmiConstant(condition, Smi::FromInt(true_value),
                             Smi::FromInt(false_value));
  }

  TobiNode<Int32T> TruncateIntPtrToInt32(SloppyTobiNode<IntPtrT> value);

  // Check a value for smi-ness
  TobiNode<BoolT> TaggedIsSmi(SloppyTobiNode<Object> a);
  TobiNode<BoolT> TaggedIsSmi(TobiNode<MaybeObject> a);
  TobiNode<BoolT> TaggedIsNotSmi(SloppyTobiNode<Object> a);
  // Check that the value is a non-negative smi.
  TobiNode<BoolT> TaggedIsPositiveSmi(SloppyTobiNode<Object> a);
  // Check that a word has a word-aligned address.
  TobiNode<BoolT> WordIsWordAligned(SloppyTobiNode<WordT> word);
  TobiNode<BoolT> WordIsPowerOfTwo(SloppyTobiNode<IntPtrT> value);

#if DEBUG
  void Bind(Label* label, AssemblerDebugInfo debug_info);
#else
  void Bind(Label* label);
#endif  // DEBUG

  void BranchIfSmiEqual(TobiNode<Smi> a, TobiNode<Smi> b, Label* if_true,
                        Label* if_false) {
    Branch(SmiEqual(a, b), if_true, if_false);
  }

  void BranchIfSmiLessThan(TobiNode<Smi> a, TobiNode<Smi> b, Label* if_true,
                           Label* if_false) {
    Branch(SmiLessThan(a, b), if_true, if_false);
  }

  void BranchIfSmiLessThanOrEqual(TobiNode<Smi> a, TobiNode<Smi> b,
                                  Label* if_true, Label* if_false) {
    Branch(SmiLessThanOrEqual(a, b), if_true, if_false);
  }

  void BranchIfFloat64IsNaN(Node* value, Label* if_true, Label* if_false) {
    Branch(Float64Equal(value, value), if_false, if_true);
  }

  // Branches to {if_true} if ToBoolean applied to {value} yields true,
  // otherwise goes to {if_false}.
  void BranchIfToBooleanIsTrue(Node* value, Label* if_true, Label* if_false);

  void BranchIfJSReceiver(Node* object, Label* if_true, Label* if_false);

  void BranchIfFastJSArray(Node* object, Node* context, Label* if_true,
                           Label* if_false);
  void BranchIfNotFastJSArray(Node* object, Node* context, Label* if_true,
                              Label* if_false) {
    BranchIfFastJSArray(object, context, if_false, if_true);
  }
  void BranchIfFastJSArrayForCopy(Node* object, Node* context, Label* if_true,
                                  Label* if_false);

  // Branches to {if_true} when --force-slow-path flag has been passed.
  // It's used for testing to ensure that slow path implementation behave
  // equivalent to corresponding fast paths (where applicable).
  //
  // Works only with V8_ENABLE_FORCE_SLOW_PATH compile time flag. Nop otherwise.
  void GotoIfForceSlowPath(Label* if_true);

  // Load value from current frame by given offset in bytes.
  Node* LoadFromFrame(int offset, MachineType rep = MachineType::AnyTagged());
  // Load value from current parent frame by given offset in bytes.
  Node* LoadFromParentFrame(int offset,
                            MachineType rep = MachineType::AnyTagged());

  // Load target function from the current JS frame.
  // This is an alternative way of getting the target function in addition to
  // Parameter(Descriptor::kJSTarget). The latter should be used near the
  // beginning of builtin code while the target value is still in the register
  // and the former should be used in slow paths in order to reduce register
  // pressure on the fast path.
  TobiNode<JSFunction> LoadTargetFromFrame();

  // Load an object pointer from a buffer that isn't in the heap.
  Node* LoadBufferObject(Node* buffer, int offset,
                         MachineType rep = MachineType::AnyTagged());
  // Load a field from an object on the heap.
  Node* LoadObjectField(SloppyTobiNode<HeapObject> object, int offset,
                        MachineType rep);
  template <class T,
            typename std::enable_if<
                std::is_convertible<TobiNode<T>, TobiNode<Object>>::value,
                int>::type = 0>
  TobiNode<T> LoadObjectField(TobiNode<HeapObject> object, int offset) {
    return CAST(LoadObjectField(object, offset, MachineTypeOf<T>::value));
  }
  template <class T,
            typename std::enable_if<
                std::is_convertible<TobiNode<T>, TobiNode<UntaggedT>>::value,
                int>::type = 0>
  TobiNode<T> LoadObjectField(TobiNode<HeapObject> object, int offset) {
    return UncheckedCast<T>(
        LoadObjectField(object, offset, MachineTypeOf<T>::value));
  }
  TobiNode<Object> LoadObjectField(SloppyTobiNode<HeapObject> object,
                                   int offset) {
    return UncheckedCast<Object>(
        LoadObjectField(object, offset, MachineType::AnyTagged()));
  }
  Node* LoadObjectField(SloppyTobiNode<HeapObject> object,
                        SloppyTobiNode<IntPtrT> offset, MachineType rep);
  TobiNode<Object> LoadObjectField(SloppyTobiNode<HeapObject> object,
                                   SloppyTobiNode<IntPtrT> offset) {
    return UncheckedCast<Object>(
        LoadObjectField(object, offset, MachineType::AnyTagged()));
  }
  // Load a SMI field and untag it.
  TobiNode<IntPtrT> LoadAndUntagObjectField(SloppyTobiNode<HeapObject> object,
                                            int offset);
  // Load a SMI field, untag it, and convert to Word32.
  TobiNode<Int32T> LoadAndUntagToWord32ObjectField(Node* object, int offset);
  // Load a SMI and untag it.
  TobiNode<IntPtrT> LoadAndUntagSmi(Node* base, int index);
  // Load a SMI root, untag it, and convert to Word32.
  TobiNode<Int32T> LoadAndUntagToWord32Root(Heap::RootListIndex root_index);

  TobiNode<MaybeObject> LoadMaybeWeakObjectField(
      SloppyTobiNode<HeapObject> object, int offset) {
    return UncheckedCast<MaybeObject>(
        LoadObjectField(object, offset, MachineType::AnyTagged()));
  }

  // Tag a smi and store it.
  Node* StoreAndTagSmi(Node* base, int offset, Node* value);

  // Load the floating point value of a HeapNumber.
  TobiNode<Float64T> LoadHeapNumberValue(SloppyTobiNode<HeapNumber> object);
  // Load the Map of an HeapObject.
  TobiNode<Map> LoadMap(SloppyTobiNode<HeapObject> object);
  // Load the instance type of an HeapObject.
  TobiNode<Int32T> LoadInstanceType(SloppyTobiNode<HeapObject> object);
  // Compare the instance the type of the object against the provided one.
  TobiNode<BoolT> HasInstanceType(SloppyTobiNode<HeapObject> object,
                                  InstanceType type);
  TobiNode<BoolT> DoesntHaveInstanceType(SloppyTobiNode<HeapObject> object,
                                         InstanceType type);
  TobiNode<BoolT> TaggedDoesntHaveInstanceType(
      SloppyTobiNode<HeapObject> any_tagged, InstanceType type);
  // Load the properties backing store of a JSObject.
  TobiNode<HeapObject> LoadSlowProperties(SloppyTobiNode<JSObject> object);
  TobiNode<HeapObject> LoadFastProperties(SloppyTobiNode<JSObject> object);
  // Load the elements backing store of a JSObject.
  TobiNode<FixedArrayBase> LoadElements(SloppyTobiNode<JSObject> object);
  // Load the length of a JSArray instance.
  TobiNode<Number> LoadJSArrayLength(SloppyTobiNode<JSArray> array);
  // Load the length of a fast JSArray instance. Returns a positive Smi.
  TobiNode<Smi> LoadFastJSArrayLength(SloppyTobiNode<JSArray> array);
  // Load the length of a fixed array base instance.
  TobiNode<Smi> LoadFixedArrayBaseLength(SloppyTobiNode<FixedArrayBase> array);
  // Load the length of a fixed array base instance.
  TobiNode<IntPtrT> LoadAndUntagFixedArrayBaseLength(
      SloppyTobiNode<FixedArrayBase> array);
  // Load the length of a WeakFixedArray.
  TobiNode<Smi> LoadWeakFixedArrayLength(TobiNode<WeakFixedArray> array);
  TobiNode<IntPtrT> LoadAndUntagWeakFixedArrayLength(
      SloppyTobiNode<WeakFixedArray> array);
  // Load the length of a JSTypedArray instance.
  TobiNode<Smi> LoadTypedArrayLength(TobiNode<JSTypedArray> typed_array);
  // Load the bit field of a Map.
  TobiNode<Int32T> LoadMapBitField(SloppyTobiNode<Map> map);
  // Load bit field 2 of a map.
  TobiNode<Int32T> LoadMapBitField2(SloppyTobiNode<Map> map);
  // Load bit field 3 of a map.
  TobiNode<Uint32T> LoadMapBitField3(SloppyTobiNode<Map> map);
  // Load the instance type of a map.
  TobiNode<Int32T> LoadMapInstanceType(SloppyTobiNode<Map> map);
  // Load the ElementsKind of a map.
  TobiNode<Int32T> LoadMapElementsKind(SloppyTobiNode<Map> map);
  TobiNode<Int32T> LoadElementsKind(SloppyTobiNode<HeapObject> map);
  // Load the instance descriptors of a map.
  TobiNode<DescriptorArray> LoadMapDescriptors(SloppyTobiNode<Map> map);
  // Load the prototype of a map.
  TobiNode<HeapObject> LoadMapPrototype(SloppyTobiNode<Map> map);
  // Load the prototype info of a map. The result has to be checked if it is a
  // prototype info object or not.
  TobiNode<PrototypeInfo> LoadMapPrototypeInfo(SloppyTobiNode<Map> map,
                                               Label* if_has_no_proto_info);
  // Load the instance size of a Map.
  TobiNode<IntPtrT> LoadMapInstanceSizeInWords(SloppyTobiNode<Map> map);
  // Load the inobject properties start of a Map (valid only for JSObjects).
  TobiNode<IntPtrT> LoadMapInobjectPropertiesStartInWords(
      SloppyTobiNode<Map> map);
  // Load the constructor function index of a Map (only for primitive maps).
  TobiNode<IntPtrT> LoadMapConstructorFunctionIndex(SloppyTobiNode<Map> map);
  // Load the constructor of a Map (equivalent to Map::GetConstructor()).
  TobiNode<Object> LoadMapConstructor(SloppyTobiNode<Map> map);
  // Load the EnumLength of a Map.
  Node* LoadMapEnumLength(SloppyTobiNode<Map> map);
  // Load the back-pointer of a Map.
  TobiNode<Object> LoadMapBackPointer(SloppyTobiNode<Map> map);
  // Load the identity hash of a JSRececiver.
  TobiNode<IntPtrT> LoadJSReceiverIdentityHash(SloppyTobiNode<Object> receiver,
                                               Label* if_no_hash = nullptr);

  // This is only used on a newly allocated PropertyArray which
  // doesn't have an existing hash.
  void InitializePropertyArrayLength(Node* property_array, Node* length,
                                     ParameterMode mode);

  // Check if the map is set for slow properties.
  TobiNode<BoolT> IsDictionaryMap(SloppyTobiNode<Map> map);

  // Load the hash field of a name as an uint32 value.
  TobiNode<Uint32T> LoadNameHashField(SloppyTobiNode<Name> name);
  // Load the hash value of a name as an uint32 value.
  // If {if_hash_not_computed} label is specified then it also checks if
  // hash is actually computed.
  TobiNode<Uint32T> LoadNameHash(SloppyTobiNode<Name> name,
                                 Label* if_hash_not_computed = nullptr);

  // Load length field of a String object as intptr_t value.
  TobiNode<IntPtrT> LoadStringLengthAsWord(SloppyTobiNode<String> object);
  // Load length field of a String object as Smi value.
  TobiNode<Smi> LoadStringLengthAsSmi(SloppyTobiNode<String> object);
  // Loads a pointer to the sequential String char array.
  Node* PointerToSeqStringData(Node* seq_string);
  // Load value field of a JSValue object.
  Node* LoadJSValueValue(Node* object);
  // Load value field of a WeakCell object.
  TobiNode<Object> LoadWeakCellValueUnchecked(
      SloppyTobiNode<HeapObject> weak_cell);
  TobiNode<Object> LoadWeakCellValue(SloppyTobiNode<WeakCell> weak_cell,
                                     Label* if_cleared = nullptr);

  // Figures out whether the value of maybe_object is:
  // - a SMI (jump to "if_smi", "extracted" will be the SMI value)
  // - a cleared weak reference (jump to "if_cleared", "extracted" will be
  // untouched)
  // - a weak reference (jump to "if_weak", "extracted" will be the object
  // pointed to)
  // - a strong reference (jump to "if_strong", "extracted" will be the object
  // pointed to)
  void DispatchMaybeObject(TobiNode<MaybeObject> maybe_object, Label* if_smi,
                           Label* if_cleared, Label* if_weak, Label* if_strong,
                           TVariable<Object>* extracted);
  // See MaybeObject for semantics of these functions.
  TobiNode<BoolT> IsStrongHeapObject(TobiNode<MaybeObject> value);
  // This variant is for overzealous checking.
  TobiNode<BoolT> IsStrongHeapObject(TobiNode<Object> value) {
    return IsStrongHeapObject(ReinterpretCast<MaybeObject>(value));
  }
  TobiNode<HeapObject> ToStrongHeapObject(TobiNode<MaybeObject> value,
                                          Label* if_not_strong);

  TobiNode<BoolT> IsWeakOrClearedHeapObject(TobiNode<MaybeObject> value);
  TobiNode<BoolT> IsClearedWeakHeapObject(TobiNode<MaybeObject> value);
  TobiNode<BoolT> IsNotClearedWeakHeapObject(TobiNode<MaybeObject> value);

  // Removes the weak bit + asserts it was set.
  TobiNode<HeapObject> ToWeakHeapObject(TobiNode<MaybeObject> value);

  TobiNode<HeapObject> ToWeakHeapObject(TobiNode<MaybeObject> value,
                                        Label* if_cleared);

  TobiNode<BoolT> IsWeakReferenceTo(TobiNode<MaybeObject> object,
                                    TobiNode<Object> value);
  TobiNode<BoolT> IsNotWeakReferenceTo(TobiNode<MaybeObject> object,
                                       TobiNode<Object> value);
  TobiNode<BoolT> IsStrongReferenceTo(TobiNode<MaybeObject> object,
                                      TobiNode<Object> value);

  TobiNode<MaybeObject> MakeWeak(TobiNode<HeapObject> value);

  // Load an array element from a FixedArray / WeakFixedArray / PropertyArray.
  TobiNode<MaybeObject> LoadArrayElement(
      SloppyTobiNode<HeapObject> object, int array_header_size, Node* index,
      int additional_offset = 0,
      ParameterMode parameter_mode = INTPTR_PARAMETERS,
      LoadSensitivity needs_poisoning = LoadSensitivity::kSafe);

  // Load an array element from a FixedArray.
  TobiNode<Object> LoadFixedArrayElement(
      SloppyTobiNode<HeapObject> object, Node* index, int additional_offset = 0,
      ParameterMode parameter_mode = INTPTR_PARAMETERS,
      LoadSensitivity needs_poisoning = LoadSensitivity::kSafe);

  TobiNode<Object> LoadFixedArrayElement(SloppyTobiNode<HeapObject> object,
                                         TobiNode<IntPtrT> index,
                                         LoadSensitivity needs_poisoning) {
    return LoadFixedArrayElement(object, index, 0, INTPTR_PARAMETERS,
                                 needs_poisoning);
  }

  TobiNode<Object> LoadFixedArrayElement(
      SloppyTobiNode<HeapObject> object, TobiNode<IntPtrT> index,
      int additional_offset = 0,
      LoadSensitivity needs_poisoning = LoadSensitivity::kSafe) {
    return LoadFixedArrayElement(object, index, additional_offset,
                                 INTPTR_PARAMETERS, needs_poisoning);
  }

  TobiNode<Object> LoadFixedArrayElement(
      SloppyTobiNode<HeapObject> object, int index, int additional_offset = 0,
      LoadSensitivity needs_poisoning = LoadSensitivity::kSafe) {
    return LoadFixedArrayElement(object, IntPtrConstant(index),
                                 additional_offset, INTPTR_PARAMETERS,
                                 needs_poisoning);
  }
  TobiNode<Object> LoadFixedArrayElement(TobiNode<HeapObject> object,
                                         TobiNode<Smi> index) {
    return LoadFixedArrayElement(object, index, 0, SMI_PARAMETERS);
  }

  TobiNode<Object> LoadPropertyArrayElement(
      SloppyTobiNode<PropertyArray> object, SloppyTobiNode<IntPtrT> index);

  // Load an array element from a FixedArray / WeakFixedArray, untag it and
  // return it as Word32.
  TobiNode<Int32T> LoadAndUntagToWord32ArrayElement(
      SloppyTobiNode<HeapObject> object, int array_header_size, Node* index,
      int additional_offset = 0,
      ParameterMode parameter_mode = INTPTR_PARAMETERS);

  // Load an array element from a FixedArray, untag it and return it as Word32.
  TobiNode<Int32T> LoadAndUntagToWord32FixedArrayElement(
      SloppyTobiNode<HeapObject> object, Node* index, int additional_offset = 0,
      ParameterMode parameter_mode = INTPTR_PARAMETERS);

  TobiNode<Int32T> LoadAndUntagToWord32FixedArrayElement(
      SloppyTobiNode<HeapObject> object, int index, int additional_offset = 0) {
    return LoadAndUntagToWord32FixedArrayElement(
        object, IntPtrConstant(index), additional_offset, INTPTR_PARAMETERS);
  }

  // Load an array element from a WeakFixedArray.
  TobiNode<MaybeObject> LoadWeakFixedArrayElement(
      TobiNode<WeakFixedArray> object, Node* index, int additional_offset = 0,
      ParameterMode parameter_mode = INTPTR_PARAMETERS,
      LoadSensitivity needs_poisoning = LoadSensitivity::kSafe);

  TobiNode<MaybeObject> LoadWeakFixedArrayElement(
      TobiNode<WeakFixedArray> object, int index, int additional_offset = 0,
      LoadSensitivity needs_poisoning = LoadSensitivity::kSafe) {
    return LoadWeakFixedArrayElement(object, IntPtrConstant(index),
                                     additional_offset, INTPTR_PARAMETERS,
                                     needs_poisoning);
  }

  // Load an array element from a FixedDoubleArray.
  TobiNode<Float64T> LoadFixedDoubleArrayElement(
      SloppyTobiNode<FixedDoubleArray> object, Node* index,
      MachineType machine_type, int additional_offset = 0,
      ParameterMode parameter_mode = INTPTR_PARAMETERS,
      Label* if_hole = nullptr);

  Node* LoadFixedDoubleArrayElement(TobiNode<FixedDoubleArray> object,
                                    TobiNode<Smi> index) {
    return LoadFixedDoubleArrayElement(object, index, MachineType::Float64(), 0,
                                       SMI_PARAMETERS);
  }

  // Load a feedback slot from a FeedbackVector.
  TobiNode<MaybeObject> LoadFeedbackVectorSlot(
      Node* object, Node* index, int additional_offset = 0,
      ParameterMode parameter_mode = INTPTR_PARAMETERS);

  TobiNode<IntPtrT> LoadFeedbackVectorLength(TobiNode<FeedbackVector>);
  TobiNode<Float64T> LoadDoubleWithHoleCheck(TobiNode<FixedDoubleArray> array,
                                             TobiNode<Smi> index,
                                             Label* if_hole = nullptr);

  // Load Float64 value by |base| + |offset| address. If the value is a double
  // hole then jump to |if_hole|. If |machine_type| is None then only the hole
  // check is generated.
  TobiNode<Float64T> LoadDoubleWithHoleCheck(
      SloppyTobiNode<Object> base, SloppyTobiNode<IntPtrT> offset,
      Label* if_hole, MachineType machine_type = MachineType::Float64());
  TobiNode<RawPtrT> LoadFixedTypedArrayBackingStore(
      TobiNode<FixedTypedArrayBase> typed_array);
  Node* LoadFixedTypedArrayElementAsTagged(
      Node* data_pointer, Node* index_node, ElementsKind elements_kind,
      ParameterMode parameter_mode = INTPTR_PARAMETERS);
  // Parts of the above, factored out for readability:
  Node* LoadFixedBigInt64ArrayElementAsTagged(Node* data_pointer, Node* offset);
  Node* LoadFixedBigUint64ArrayElementAsTagged(Node* data_pointer,
                                               Node* offset);

  void StoreFixedTypedArrayElementFromTagged(
      TobiNode<Context> context, TobiNode<FixedTypedArrayBase> elements,
      TobiNode<Object> index_node, TobiNode<Object> value,
      ElementsKind elements_kind, ParameterMode parameter_mode);

  // Context manipulation
  TobiNode<Object> LoadContextElement(SloppyTobiNode<Context> context,
                                      int slot_index);
  TobiNode<Object> LoadContextElement(SloppyTobiNode<Context> context,
                                      SloppyTobiNode<IntPtrT> slot_index);
  void StoreContextElement(SloppyTobiNode<Context> context, int slot_index,
                           SloppyTobiNode<Object> value);
  void StoreContextElement(SloppyTobiNode<Context> context,
                           SloppyTobiNode<IntPtrT> slot_index,
                           SloppyTobiNode<Object> value);
  void StoreContextElementNoWriteBarrier(SloppyTobiNode<Context> context,
                                         int slot_index,
                                         SloppyTobiNode<Object> value);
  TobiNode<Context> LoadNativeContext(SloppyTobiNode<Context> context);
  // Calling this is only valid if there's a module context in the chain.
  TobiNode<Context> LoadModuleContext(SloppyTobiNode<Context> context);

  void GotoIfContextElementEqual(Node* value, Node* native_context,
                                 int slot_index, Label* if_equal) {
    GotoIf(WordEqual(value, LoadContextElement(native_context, slot_index)),
           if_equal);
  }

  TobiNode<Map> LoadJSArrayElementsMap(ElementsKind kind,
                                       SloppyTobiNode<Context> native_context);
  TobiNode<Map> LoadJSArrayElementsMap(SloppyTobiNode<Int32T> kind,
                                       SloppyTobiNode<Context> native_context);

  // Load the "prototype" property of a JSFunction.
  Node* LoadJSFunctionPrototype(Node* function, Label* if_bailout);

  Node* LoadSharedFunctionInfoBytecodeArray(Node* shared);

  void StoreObjectByteNoWriteBarrier(TobiNode<HeapObject> object, int offset,
                                     TobiNode<Word32T> value);

  // Store the floating point value of a HeapNumber.
  void StoreHeapNumberValue(SloppyTobiNode<HeapNumber> object,
                            SloppyTobiNode<Float64T> value);
  void StoreMutableHeapNumberValue(SloppyTobiNode<MutableHeapNumber> object,
                                   SloppyTobiNode<Float64T> value);
  // Store a field to an object on the heap.
  Node* StoreObjectField(Node* object, int offset, Node* value);
  Node* StoreObjectField(Node* object, Node* offset, Node* value);
  Node* StoreObjectFieldNoWriteBarrier(
      Node* object, int offset, Node* value,
      MachineRepresentation rep = MachineRepresentation::kTagged);
  Node* StoreObjectFieldNoWriteBarrier(
      Node* object, Node* offset, Node* value,
      MachineRepresentation rep = MachineRepresentation::kTagged);
  // Store the Map of an HeapObject.
  Node* StoreMap(Node* object, Node* map);
  Node* StoreMapNoWriteBarrier(Node* object,
                               Heap::RootListIndex map_root_index);
  Node* StoreMapNoWriteBarrier(Node* object, Node* map);
  Node* StoreObjectFieldRoot(Node* object, int offset,
                             Heap::RootListIndex root);
  // Store an array element to a FixedArray.
  Node* StoreFixedArrayElement(
      Node* object, int index, Node* value,
      WriteBarrierMode barrier_mode = UPDATE_WRITE_BARRIER) {
    return StoreFixedArrayElement(object, IntPtrConstant(index), value,
                                  barrier_mode);
  }

  Node* StoreJSArrayLength(TobiNode<JSArray> array, TobiNode<Smi> length);
  Node* StoreElements(TobiNode<Object> object,
                      TobiNode<FixedArrayBase> elements);

  Node* StoreFixedArrayElement(
      Node* object, Node* index, Node* value,
      WriteBarrierMode barrier_mode = UPDATE_WRITE_BARRIER,
      int additional_offset = 0,
      ParameterMode parameter_mode = INTPTR_PARAMETERS);

  Node* StoreFixedArrayElementSmi(
      TobiNode<FixedArray> object, TobiNode<Smi> index, TobiNode<Object> value,
      WriteBarrierMode barrier_mode = UPDATE_WRITE_BARRIER) {
    return StoreFixedArrayElement(object, index, value, barrier_mode, 0,
                                  SMI_PARAMETERS);
  }

  Node* StoreFixedDoubleArrayElement(
      Node* object, Node* index, Node* value,
      ParameterMode parameter_mode = INTPTR_PARAMETERS);

  Node* StoreFeedbackVectorSlot(
      Node* object, Node* index, Node* value,
      WriteBarrierMode barrier_mode = UPDATE_WRITE_BARRIER,
      int additional_offset = 0,
      ParameterMode parameter_mode = INTPTR_PARAMETERS);

  void EnsureArrayLengthWritable(TobiNode<Map> map, Label* bailout);

  // EnsureArrayPushable verifies that receiver with this map is:
  //   1. Is not a prototype.
  //   2. Is not a dictionary.
  //   3. Has a writeable length property.
  // It returns ElementsKind as a node for further division into cases.
  TobiNode<Int32T> EnsureArrayPushable(TobiNode<Map> map, Label* bailout);

  void TryStoreArrayElement(ElementsKind kind, ParameterMode mode,
                            Label* bailout, Node* elements, Node* index,
                            Node* value);
  // Consumes args into the array, and returns tagged new length.
  TobiNode<Smi> BuildAppendJSArray(ElementsKind kind,
                                   SloppyTobiNode<JSArray> array,
                                   CodeStubArguments* args,
                                   TVariable<IntPtrT>* arg_index,
                                   Label* bailout);
  // Pushes value onto the end of array.
  void BuildAppendJSArray(ElementsKind kind, Node* array, Node* value,
                          Label* bailout);

  void StoreFieldsNoWriteBarrier(Node* start_address, Node* end_address,
                                 Node* value);

  Node* AllocateCellWithValue(Node* value,
                              WriteBarrierMode mode = UPDATE_WRITE_BARRIER);
  Node* AllocateSmiCell(int value = 0) {
    return AllocateCellWithValue(SmiConstant(value), SKIP_WRITE_BARRIER);
  }

  Node* LoadCellValue(Node* cell);

  Node* StoreCellValue(Node* cell, Node* value,
                       WriteBarrierMode mode = UPDATE_WRITE_BARRIER);

  // Allocate a HeapNumber without initializing its value.
  TobiNode<HeapNumber> AllocateHeapNumber();
  // Allocate a HeapNumber with a specific value.
  TobiNode<HeapNumber> AllocateHeapNumberWithValue(
      SloppyTobiNode<Float64T> value);
  TobiNode<HeapNumber> AllocateHeapNumberWithValue(double value) {
    return AllocateHeapNumberWithValue(Float64Constant(value));
  }

  // Allocate a MutableHeapNumber with a specific value.
  TobiNode<MutableHeapNumber> AllocateMutableHeapNumberWithValue(
      SloppyTobiNode<Float64T> value);

  // Allocate a BigInt with {length} digits. Sets the sign bit to {false}.
  // Does not initialize the digits.
  TobiNode<BigInt> AllocateBigInt(TobiNode<IntPtrT> length);
  // Like above, but allowing custom bitfield initialization.
  TobiNode<BigInt> AllocateRawBigInt(TobiNode<IntPtrT> length);
  void StoreBigIntBitfield(TobiNode<BigInt> bigint, TobiNode<WordT> bitfield);
  void StoreBigIntDigit(TobiNode<BigInt> bigint, int digit_index,
                        TobiNode<UintPtrT> digit);
  TobiNode<WordT> LoadBigIntBitfield(TobiNode<BigInt> bigint);
  TobiNode<UintPtrT> LoadBigIntDigit(TobiNode<BigInt> bigint, int digit_index);

  // Allocate a SeqOneByteString with the given length.
  TobiNode<String> AllocateSeqOneByteString(int length,
                                            AllocationFlags flags = kNone);
  TobiNode<String> AllocateSeqOneByteString(Node* context, TobiNode<Smi> length,
                                            AllocationFlags flags = kNone);
  // Allocate a SeqTwoByteString with the given length.
  TobiNode<String> AllocateSeqTwoByteString(int length,
                                            AllocationFlags flags = kNone);
  TobiNode<String> AllocateSeqTwoByteString(Node* context, TobiNode<Smi> length,
                                            AllocationFlags flags = kNone);

  // Allocate a SlicedOneByteString with the given length, parent and offset.
  // |length| and |offset| are expected to be tagged.

  TobiNode<String> AllocateSlicedOneByteString(TobiNode<Smi> length,
                                               TobiNode<String> parent,
                                               TobiNode<Smi> offset);
  // Allocate a SlicedTwoByteString with the given length, parent and offset.
  // |length| and |offset| are expected to be tagged.
  TobiNode<String> AllocateSlicedTwoByteString(TobiNode<Smi> length,
                                               TobiNode<String> parent,
                                               TobiNode<Smi> offset);

  // Allocate a one-byte ConsString with the given length, first and second
  // parts. |length| is expected to be tagged, and |first| and |second| are
  // expected to be one-byte strings.
  TobiNode<String> AllocateOneByteConsString(TobiNode<Smi> length,
                                             TobiNode<String> first,
                                             TobiNode<String> second,
                                             AllocationFlags flags = kNone);
  // Allocate a two-byte ConsString with the given length, first and second
  // parts. |length| is expected to be tagged, and |first| and |second| are
  // expected to be two-byte strings.
  TobiNode<String> AllocateTwoByteConsString(TobiNode<Smi> length,
                                             TobiNode<String> first,
                                             TobiNode<String> second,
                                             AllocationFlags flags = kNone);

  // Allocate an appropriate one- or two-byte ConsString with the first and
  // second parts specified by |left| and |right|.
  TobiNode<String> NewConsString(Node* context, TobiNode<Smi> length,
                                 TobiNode<String> left, TobiNode<String> right,
                                 AllocationFlags flags = kNone);

  TobiNode<NameDictionary> AllocateNameDictionary(int at_least_space_for);
  TobiNode<NameDictionary> AllocateNameDictionary(
      TobiNode<IntPtrT> at_least_space_for);
  TobiNode<NameDictionary> AllocateNameDictionaryWithCapacity(
      TobiNode<IntPtrT> capacity);
  TobiNode<NameDictionary> CopyNameDictionary(
      TobiNode<NameDictionary> dictionary, Label* large_object_fallback);

  template <typename CollectionType>
  Node* AllocateOrderedHashTable();

  // Builds code that finds OrderedHashTable entry for a key with hash code
  // {hash} with using the comparison code generated by {key_compare}. The code
  // jumps to {entry_found} if the key is found, or to {not_found} if the key
  // was not found. In the {entry_found} branch, the variable
  // entry_start_position will be bound to the index of the entry (relative to
  // OrderedHashTable::kHashTableStartIndex).
  //
  // The {CollectionType} template parameter stands for the particular instance
  // of OrderedHashTable, it should be OrderedHashMap or OrderedHashSet.
  template <typename CollectionType>
  void FindOrderedHashTableEntry(
      Node* table, Node* hash,
      std::function<void(Node*, Label*, Label*)> key_compare,
      Variable* entry_start_position, Label* entry_found, Label* not_found);

  template <typename CollectionType>
  TobiNode<CollectionType> AllocateSmallOrderedHashTable(
      TobiNode<IntPtrT> capacity);

  Node* AllocateStruct(Node* map, AllocationFlags flags = kNone);
  void InitializeStructBody(Node* object, Node* map, Node* size,
                            int start_offset = Struct::kHeaderSize);

  Node* AllocateJSObjectFromMap(
      Node* map, Node* properties = nullptr, Node* elements = nullptr,
      AllocationFlags flags = kNone,
      SlackTrackingMode slack_tracking_mode = kNoSlackTracking);

  void InitializeJSObjectFromMap(
      Node* object, Node* map, Node* instance_size, Node* properties = nullptr,
      Node* elements = nullptr,
      SlackTrackingMode slack_tracking_mode = kNoSlackTracking);

  void InitializeJSObjectBodyWithSlackTracking(Node* object, Node* map,
                                               Node* instance_size);
  void InitializeJSObjectBodyNoSlackTracking(
      Node* object, Node* map, Node* instance_size,
      int start_offset = JSObject::kHeaderSize);

  // Allocate a JSArray without elements and initialize the header fields.
  Node* AllocateUninitializedJSArrayWithoutElements(
      Node* array_map, Node* length, Node* allocation_site = nullptr);
  // Allocate and return a JSArray with initialized header fields and its
  // uninitialized elements.
  // The ParameterMode argument is only used for the capacity parameter.
  std::pair<Node*, Node*> AllocateUninitializedJSArrayWithElements(
      ElementsKind kind, Node* array_map, Node* length, Node* allocation_site,
      Node* capacity, ParameterMode capacity_mode = INTPTR_PARAMETERS);
  // Allocate a JSArray and fill elements with the hole.
  // The ParameterMode argument is only used for the capacity parameter.
  Node* AllocateJSArray(ElementsKind kind, Node* array_map, Node* capacity,
                        Node* length, Node* allocation_site = nullptr,
                        ParameterMode capacity_mode = INTPTR_PARAMETERS);

  Node* AllocateJSArray(ElementsKind kind, TobiNode<Map> array_map,
                        TobiNode<Smi> capacity, TobiNode<Smi> length) {
    return AllocateJSArray(kind, array_map, capacity, length, nullptr,
                           SMI_PARAMETERS);
  }

  Node* AllocateJSArray(ElementsKind kind, TobiNode<Map> array_map,
                        TobiNode<IntPtrT> capacity, TobiNode<Smi> length) {
    return AllocateJSArray(kind, array_map, capacity, length, nullptr,
                           INTPTR_PARAMETERS);
  }

  Node* CloneFastJSArray(Node* context, Node* array,
                         ParameterMode mode = INTPTR_PARAMETERS,
                         Node* allocation_site = nullptr);

  Node* ExtractFastJSArray(Node* context, Node* array, Node* begin, Node* count,
                           ParameterMode mode = INTPTR_PARAMETERS,
                           Node* capacity = nullptr,
                           Node* allocation_site = nullptr);

  TobiNode<FixedArray> AllocateFixedArray(
      ElementsKind kind, Node* capacity, ParameterMode mode = INTPTR_PARAMETERS,
      AllocationFlags flags = kNone,
      SloppyTobiNode<Map> fixed_array_map = nullptr);

  TobiNode<FixedArray> AllocateFixedArray(
      ElementsKind kind, TobiNode<IntPtrT> capacity, AllocationFlags flags,
      SloppyTobiNode<Map> fixed_array_map = nullptr) {
    return AllocateFixedArray(kind, capacity, INTPTR_PARAMETERS, flags,
                              fixed_array_map);
  }

  Node* AllocatePropertyArray(Node* capacity,
                              ParameterMode mode = INTPTR_PARAMETERS,
                              AllocationFlags flags = kNone);

  // Perform CreateArrayIterator (ES #sec-createarrayiterator).
  TobiNode<JSArrayIterator> CreateArrayIterator(TobiNode<Context> context,
                                                TobiNode<Object> object,
                                                IterationKind mode);

  Node* AllocateJSIteratorResult(Node* context, Node* value, Node* done);
  Node* AllocateJSIteratorResultForEntry(Node* context, Node* key, Node* value);

  Node* ArraySpeciesCreate(TobiNode<Context> context,
                           TobiNode<Object> originalArray,
                           TobiNode<Number> len);

  void FillFixedArrayWithValue(ElementsKind kind, Node* array, Node* from_index,
                               Node* to_index,
                               Heap::RootListIndex value_root_index,
                               ParameterMode mode = INTPTR_PARAMETERS);

  void FillPropertyArrayWithUndefined(Node* array, Node* from_index,
                                      Node* to_index,
                                      ParameterMode mode = INTPTR_PARAMETERS);

  void CopyPropertyArrayValues(
      Node* from_array, Node* to_array, Node* length,
      WriteBarrierMode barrier_mode = UPDATE_WRITE_BARRIER,
      ParameterMode mode = INTPTR_PARAMETERS);

  // Copies all elements from |from_array| of |length| size to
  // |to_array| of the same size respecting the elements kind.
  void CopyFixedArrayElements(
      ElementsKind kind, Node* from_array, Node* to_array, Node* length,
      WriteBarrierMode barrier_mode = UPDATE_WRITE_BARRIER,
      ParameterMode mode = INTPTR_PARAMETERS) {
    CopyFixedArrayElements(kind, from_array, kind, to_array,
                           IntPtrOrSmiConstant(0, mode), length, length,
                           barrier_mode, mode);
  }

  // Copies |element_count| elements from |from_array| starting from element
  // zero to |to_array| of |capacity| size respecting both array's elements
  // kinds.
  void CopyFixedArrayElements(
      ElementsKind from_kind, Node* from_array, ElementsKind to_kind,
      Node* to_array, Node* element_count, Node* capacity,
      WriteBarrierMode barrier_mode = UPDATE_WRITE_BARRIER,
      ParameterMode mode = INTPTR_PARAMETERS) {
    CopyFixedArrayElements(from_kind, from_array, to_kind, to_array,
                           IntPtrOrSmiConstant(0, mode), element_count,
                           capacity, barrier_mode, mode);
  }

  // Copies |element_count| elements from |from_array| starting from element
  // |first_element| to |to_array| of |capacity| size respecting both array's
  // elements kinds.
  void CopyFixedArrayElements(
      ElementsKind from_kind, Node* from_array, ElementsKind to_kind,
      Node* to_array, Node* first_element, Node* element_count, Node* capacity,
      WriteBarrierMode barrier_mode = UPDATE_WRITE_BARRIER,
      ParameterMode mode = INTPTR_PARAMETERS);

  void CopyFixedArrayElements(
      ElementsKind from_kind, TobiNode<FixedArrayBase> from_array,
      ElementsKind to_kind, TobiNode<FixedArrayBase> to_array,
      TobiNode<Smi> first_element, TobiNode<Smi> element_count,
      TobiNode<Smi> capacity,
      WriteBarrierMode barrier_mode = UPDATE_WRITE_BARRIER) {
    CopyFixedArrayElements(from_kind, from_array, to_kind, to_array,
                           first_element, element_count, capacity, barrier_mode,
                           SMI_PARAMETERS);
  }

  TobiNode<FixedArray> ConvertFixedArrayBaseToFixedArray(
      TobiNode<FixedArrayBase> base, Label* cast_fail);

  TobiNode<FixedDoubleArray> ConvertFixedArrayBaseToFixedDoubleArray(
      TobiNode<FixedArrayBase> base, Label* cast_fail) {
    GotoIf(WordNotEqual(LoadMap(base),
                        LoadRoot(Heap::kFixedDoubleArrayMapRootIndex)),
           cast_fail);
    return UncheckedCast<FixedDoubleArray>(base);
  }

  enum class ExtractFixedArrayFlag {
    kFixedArrays = 1,
    kFixedDoubleArrays = 2,
    kDontCopyCOW = 4,
    kNewSpaceAllocationOnly = 8,
    kAllFixedArrays = kFixedArrays | kFixedDoubleArrays,
    kAllFixedArraysDontCopyCOW = kAllFixedArrays | kDontCopyCOW
  };

  typedef base::Flags<ExtractFixedArrayFlag> ExtractFixedArrayFlags;

  // Copy a portion of an existing FixedArray or FixedDoubleArray into a new
  // FixedArray, including special appropriate handling for empty arrays and COW
  // arrays.
  //
  // * |source| is either a FixedArray or FixedDoubleArray from which to copy
  // elements.
  // * |first| is the starting element index to copy from, if nullptr is passed
  // then index zero is used by default.
  // * |count| is the number of elements to copy out of the source array
  // starting from and including the element indexed by |start|. If |count| is
  // nullptr, then all of the elements from |start| to the end of |source| are
  // copied.
  // * |capacity| determines the size of the allocated result array, with
  // |capacity| >= |count|. If |capacity| is nullptr, then |count| is used as
  // the destination array's capacity.
  // * |extract_flags| determines whether FixedArrays, FixedDoubleArrays or both
  // are detected and copied. Although it's always correct to pass
  // kAllFixedArrays, the generated code is more compact and efficient if the
  // caller can specify whether only FixedArrays or FixedDoubleArrays will be
  // passed as the |source| parameter.
  // * |parameter_mode| determines the parameter mode of |first|, |count| and
  // |capacity|.
  TobiNode<FixedArray> ExtractFixedArray(
      Node* source, Node* first, Node* count = nullptr,
      Node* capacity = nullptr,
      ExtractFixedArrayFlags extract_flags =
          ExtractFixedArrayFlag::kAllFixedArrays,
      ParameterMode parameter_mode = INTPTR_PARAMETERS);

  TobiNode<FixedArray> ExtractFixedArray(
      TobiNode<FixedArray> source, TobiNode<Smi> first, TobiNode<Smi> count,
      TobiNode<Smi> capacity,
      ExtractFixedArrayFlags extract_flags =
          ExtractFixedArrayFlag::kAllFixedArrays) {
    return ExtractFixedArray(source, first, count, capacity, extract_flags,
                             SMI_PARAMETERS);
  }

  // Copy the entire contents of a FixedArray or FixedDoubleArray to a new
  // array, including special appropriate handling for empty arrays and COW
  // arrays.
  //
  // * |source| is either a FixedArray or FixedDoubleArray from which to copy
  // elements.
  // * |extract_flags| determines whether FixedArrays, FixedDoubleArrays or both
  // are detected and copied. Although it's always correct to pass
  // kAllFixedArrays, the generated code is more compact and efficient if the
  // caller can specify whether only FixedArrays or FixedDoubleArrays will be
  // passed as the |source| parameter.
  Node* CloneFixedArray(Node* source,
                        ExtractFixedArrayFlags flags =
                            ExtractFixedArrayFlag::kAllFixedArraysDontCopyCOW) {
    ParameterMode mode = OptimalParameterMode();
    return ExtractFixedArray(source, IntPtrOrSmiConstant(0, mode), nullptr,
                             nullptr, flags, mode);
  }

  // Copies |character_count| elements from |from_string| to |to_string|
  // starting at the |from_index|'th character. |from_string| and |to_string|
  // can either be one-byte strings or two-byte strings, although if
  // |from_string| is two-byte, then |to_string| must be two-byte.
  // |from_index|, |to_index| and |character_count| must be intptr_ts s.t. 0 <=
  // |from_index| <= |from_index| + |character_count| <= from_string.length and
  // 0 <= |to_index| <= |to_index| + |character_count| <= to_string.length.
  void CopyStringCharacters(Node* from_string, Node* to_string,
                            TobiNode<IntPtrT> from_index,
                            TobiNode<IntPtrT> to_index,
                            TobiNode<IntPtrT> character_count,
                            String::Encoding from_encoding,
                            String::Encoding to_encoding);

  // Loads an element from |array| of |from_kind| elements by given |offset|
  // (NOTE: not index!), does a hole check if |if_hole| is provided and
  // converts the value so that it becomes ready for storing to array of
  // |to_kind| elements.
  Node* LoadElementAndPrepareForStore(Node* array, Node* offset,
                                      ElementsKind from_kind,
                                      ElementsKind to_kind, Label* if_hole);

  Node* CalculateNewElementsCapacity(Node* old_capacity,
                                     ParameterMode mode = INTPTR_PARAMETERS);

  // Tries to grow the |elements| array of given |object| to store the |key|
  // or bails out if the growing gap is too big. Returns new elements.
  Node* TryGrowElementsCapacity(Node* object, Node* elements, ElementsKind kind,
                                Node* key, Label* bailout);

  // Tries to grow the |capacity|-length |elements| array of given |object|
  // to store the |key| or bails out if the growing gap is too big. Returns
  // new elements.
  Node* TryGrowElementsCapacity(Node* object, Node* elements, ElementsKind kind,
                                Node* key, Node* capacity, ParameterMode mode,
                                Label* bailout);

  // Grows elements capacity of given object. Returns new elements.
  Node* GrowElementsCapacity(Node* object, Node* elements,
                             ElementsKind from_kind, ElementsKind to_kind,
                             Node* capacity, Node* new_capacity,
                             ParameterMode mode, Label* bailout);

  // Given a need to grow by |growth|, allocate an appropriate new capacity
  // if necessary, and return a new elements FixedArray object. Label |bailout|
  // is followed for allocation failure.
  void PossiblyGrowElementsCapacity(ParameterMode mode, ElementsKind kind,
                                    Node* array, Node* length,
                                    Variable* var_elements, Node* growth,
                                    Label* bailout);

  // Allocation site manipulation
  void InitializeAllocationMemento(Node* base_allocation,
                                   Node* base_allocation_size,
                                   Node* allocation_site);

  Node* TryTaggedToFloat64(Node* value, Label* if_valueisnotnumber);
  Node* TruncateTaggedToFloat64(Node* context, Node* value);
  Node* TruncateTaggedToWord32(Node* context, Node* value);
  void TaggedToWord32OrBigInt(Node* context, Node* value, Label* if_number,
                              Variable* var_word32, Label* if_bigint,
                              Variable* var_bigint);
  void TaggedToWord32OrBigIntWithFeedback(
      Node* context, Node* value, Label* if_number, Variable* var_word32,
      Label* if_bigint, Variable* var_bigint, Variable* var_feedback);

  // Truncate the floating point value of a HeapNumber to an Int32.
  Node* TruncateHeapNumberValueToWord32(Node* object);

  // Conversions.
  TobiNode<Number> ChangeFloat64ToTagged(SloppyTobiNode<Float64T> value);
  TobiNode<Number> ChangeInt32ToTagged(SloppyTobiNode<Int32T> value);
  TobiNode<Number> ChangeUint32ToTagged(SloppyTobiNode<Uint32T> value);
  TobiNode<Float64T> ChangeNumberToFloat64(SloppyTobiNode<Number> value);
  TobiNode<UintPtrT> ChangeNonnegativeNumberToUintPtr(TobiNode<Number> value);

  void TaggedToNumeric(Node* context, Node* value, Label* done,
                       Variable* var_numeric);
  void TaggedToNumericWithFeedback(Node* context, Node* value, Label* done,
                                   Variable* var_numeric,
                                   Variable* var_feedback);

  SloppyTobiNode<WordT> TimesPointerSize(Node* value);

  // Type conversions.
  // Throws a TypeError for {method_name} if {value} is not coercible to Object,
  // or returns the {value} converted to a String otherwise.
  TobiNode<String> ToThisString(Node* context, Node* value,
                                char const* method_name);
  // Throws a TypeError for {method_name} if {value} is neither of the given
  // {primitive_type} nor a JSValue wrapping a value of {primitive_type}, or
  // returns the {value} (or wrapped value) otherwise.
  Node* ToThisValue(Node* context, Node* value, PrimitiveType primitive_type,
                    char const* method_name);

  // Throws a TypeError for {method_name} if {value} is not of the given
  // instance type. Returns {value}'s map.
  Node* ThrowIfNotInstanceType(Node* context, Node* value,
                               InstanceType instance_type,
                               char const* method_name);
  // Throws a TypeError for {method_name} if {value} is not a JSReceiver.
  // Returns the {value}'s map.
  Node* ThrowIfNotJSReceiver(Node* context, Node* value,
                             MessageTemplate::Template msg_template,
                             const char* method_name = nullptr);

  void ThrowRangeError(Node* context, MessageTemplate::Template message,
                       Node* arg0 = nullptr, Node* arg1 = nullptr,
                       Node* arg2 = nullptr);
  void ThrowTypeError(Node* context, MessageTemplate::Template message,
                      char const* arg0 = nullptr, char const* arg1 = nullptr);
  void ThrowTypeError(Node* context, MessageTemplate::Template message,
                      Node* arg0, Node* arg1 = nullptr, Node* arg2 = nullptr);

  // Type checks.
  // Check whether the map is for an object with special properties, such as a
  // JSProxy or an object with interceptors.
  TobiNode<BoolT> InstanceTypeEqual(SloppyTobiNode<Int32T> instance_type,
                                    int type);
  TobiNode<BoolT> IsAccessorInfo(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsAccessorPair(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsAllocationSite(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsAnyHeapNumber(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsNoElementsProtectorCellInvalid();
  TobiNode<BoolT> IsBigIntInstanceType(SloppyTobiNode<Int32T> instance_type);
  TobiNode<BoolT> IsBigInt(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsBoolean(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsCallableMap(SloppyTobiNode<Map> map);
  TobiNode<BoolT> IsCallable(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> TaggedIsCallable(TobiNode<Object> object);
  TobiNode<BoolT> IsCell(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsCode(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsConsStringInstanceType(
      SloppyTobiNode<Int32T> instance_type);
  TobiNode<BoolT> IsConstructorMap(SloppyTobiNode<Map> map);
  TobiNode<BoolT> IsConstructor(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsDeprecatedMap(SloppyTobiNode<Map> map);
  TobiNode<BoolT> IsNameDictionary(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsGlobalDictionary(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsExtensibleMap(SloppyTobiNode<Map> map);
  TobiNode<BoolT> IsExternalStringInstanceType(
      SloppyTobiNode<Int32T> instance_type);
  TobiNode<BoolT> IsFastJSArray(SloppyTobiNode<Object> object,
                                SloppyTobiNode<Context> context);
  TobiNode<BoolT> IsFastJSArrayWithNoCustomIteration(
      TobiNode<Object> object, TobiNode<Context> context,
      TobiNode<Context> native_context);
  TobiNode<BoolT> IsFeedbackCell(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsFeedbackVector(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsContext(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsFixedArray(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsFixedArraySubclass(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsFixedArrayWithKind(SloppyTobiNode<HeapObject> object,
                                       ElementsKind kind);
  TobiNode<BoolT> IsFixedArrayWithKindOrEmpty(SloppyTobiNode<HeapObject> object,
                                              ElementsKind kind);
  TobiNode<BoolT> IsFixedDoubleArray(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsFixedTypedArray(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsFunctionWithPrototypeSlotMap(SloppyTobiNode<Map> map);
  TobiNode<BoolT> IsHashTable(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsEphemeronHashTable(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsHeapNumber(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsIndirectStringInstanceType(
      SloppyTobiNode<Int32T> instance_type);
  TobiNode<BoolT> IsJSArrayBuffer(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsJSDataView(TobiNode<HeapObject> object);
  TobiNode<BoolT> IsJSArrayInstanceType(SloppyTobiNode<Int32T> instance_type);
  TobiNode<BoolT> IsJSArrayMap(SloppyTobiNode<Map> map);
  TobiNode<BoolT> IsJSArray(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsJSArrayIterator(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsJSAsyncGeneratorObject(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsJSFunctionInstanceType(
      SloppyTobiNode<Int32T> instance_type);
  TobiNode<BoolT> IsAllocationSiteInstanceType(
      SloppyTobiNode<Int32T> instance_type);
  TobiNode<BoolT> IsJSFunctionMap(SloppyTobiNode<Map> map);
  TobiNode<BoolT> IsJSFunction(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsJSGeneratorObject(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsJSGlobalProxyInstanceType(
      SloppyTobiNode<Int32T> instance_type);
  TobiNode<BoolT> IsJSGlobalProxy(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsJSObjectInstanceType(SloppyTobiNode<Int32T> instance_type);
  TobiNode<BoolT> IsJSObjectMap(SloppyTobiNode<Map> map);
  TobiNode<BoolT> IsJSObject(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsJSPromiseMap(SloppyTobiNode<Map> map);
  TobiNode<BoolT> IsJSPromise(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsJSProxy(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsJSReceiverInstanceType(
      SloppyTobiNode<Int32T> instance_type);
  TobiNode<BoolT> IsJSReceiverMap(SloppyTobiNode<Map> map);
  TobiNode<BoolT> IsJSReceiver(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsJSRegExp(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsJSTypedArray(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsJSValueInstanceType(SloppyTobiNode<Int32T> instance_type);
  TobiNode<BoolT> IsJSValueMap(SloppyTobiNode<Map> map);
  TobiNode<BoolT> IsJSValue(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsMap(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsMutableHeapNumber(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsName(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsNativeContext(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsNullOrJSReceiver(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsNullOrUndefined(SloppyTobiNode<Object> object);
  TobiNode<BoolT> IsNumberDictionary(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsOneByteStringInstanceType(
      SloppyTobiNode<Int32T> instance_type);
  TobiNode<BoolT> IsPrimitiveInstanceType(SloppyTobiNode<Int32T> instance_type);
  TobiNode<BoolT> IsPrivateSymbol(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsPromiseCapability(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsPropertyArray(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsPropertyCell(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsPrototypeInitialArrayPrototype(
      SloppyTobiNode<Context> context, SloppyTobiNode<Map> map);
  TobiNode<BoolT> IsPrototypeTypedArrayPrototype(
      SloppyTobiNode<Context> context, SloppyTobiNode<Map> map);
  TobiNode<BoolT> IsSequentialStringInstanceType(
      SloppyTobiNode<Int32T> instance_type);
  TobiNode<BoolT> IsShortExternalStringInstanceType(
      SloppyTobiNode<Int32T> instance_type);
  TobiNode<BoolT> IsSpecialReceiverInstanceType(TobiNode<Int32T> instance_type);
  TobiNode<BoolT> IsCustomElementsReceiverInstanceType(
      TobiNode<Int32T> instance_type);
  TobiNode<BoolT> IsSpecialReceiverMap(SloppyTobiNode<Map> map);
  // Returns true if the map corresponds to non-special fast or dictionary
  // object.
  TobiNode<BoolT> IsSimpleObjectMap(TobiNode<Map> map);
  TobiNode<BoolT> IsStringInstanceType(SloppyTobiNode<Int32T> instance_type);
  TobiNode<BoolT> IsString(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsSymbolInstanceType(SloppyTobiNode<Int32T> instance_type);
  TobiNode<BoolT> IsSymbol(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsUndetectableMap(SloppyTobiNode<Map> map);
  TobiNode<BoolT> IsWeakCell(SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsNotWeakFixedArraySubclass(
      SloppyTobiNode<HeapObject> object);
  TobiNode<BoolT> IsZeroOrContext(SloppyTobiNode<Object> object);

  inline Node* IsSharedFunctionInfo(Node* object) {
    return IsSharedFunctionInfoMap(LoadMap(object));
  }

  TobiNode<BoolT> IsPromiseResolveProtectorCellInvalid();
  TobiNode<BoolT> IsPromiseThenProtectorCellInvalid();
  TobiNode<BoolT> IsArraySpeciesProtectorCellInvalid();
  TobiNode<BoolT> IsTypedArraySpeciesProtectorCellInvalid();
  TobiNode<BoolT> IsPromiseSpeciesProtectorCellInvalid();

  // True iff |object| is a Smi or a HeapNumber.
  TobiNode<BoolT> IsNumber(SloppyTobiNode<Object> object);
  // True iff |object| is a Smi or a HeapNumber or a BigInt.
  TobiNode<BoolT> IsNumeric(SloppyTobiNode<Object> object);

  // True iff |number| is either a Smi, or a HeapNumber whose value is not
  // within Smi range.
  TobiNode<BoolT> IsNumberNormalized(SloppyTobiNode<Number> number);
  TobiNode<BoolT> IsNumberPositive(SloppyTobiNode<Number> number);
  TobiNode<BoolT> IsHeapNumberPositive(TobiNode<HeapNumber> number);

  // True iff {number} is non-negative and less or equal than 2**53-1.
  TobiNode<BoolT> IsNumberNonNegativeSafeInteger(TobiNode<Number> number);

  // True iff {number} represents an integer value.
  TobiNode<BoolT> IsInteger(TobiNode<Object> number);
  TobiNode<BoolT> IsInteger(TobiNode<HeapNumber> number);

  // True iff abs({number}) <= 2**53 -1
  TobiNode<BoolT> IsSafeInteger(TobiNode<Object> number);
  TobiNode<BoolT> IsSafeInteger(TobiNode<HeapNumber> number);

  // True iff {number} represents a valid uint32t value.
  TobiNode<BoolT> IsHeapNumberUint32(TobiNode<HeapNumber> number);

  // True iff {number} is a positive number and a valid array index in the range
  // [0, 2^32-1).
  TobiNode<BoolT> IsNumberArrayIndex(TobiNode<Number> number);

  Node* FixedArraySizeDoesntFitInNewSpace(
      Node* element_count, int base_size = FixedArray::kHeaderSize,
      ParameterMode mode = INTPTR_PARAMETERS);

  // ElementsKind helpers:
  TobiNode<BoolT> ElementsKindEqual(TobiNode<Int32T> a, TobiNode<Int32T> b) {
    return Word32Equal(a, b);
  }
  bool ElementsKindEqual(ElementsKind a, ElementsKind b) { return a == b; }
  Node* IsFastElementsKind(Node* elements_kind);
  bool IsFastElementsKind(ElementsKind kind) {
    return v8::internal::IsFastElementsKind(kind);
  }
  TobiNode<BoolT> IsDoubleElementsKind(TobiNode<Int32T> elements_kind);
  bool IsDoubleElementsKind(ElementsKind kind) {
    return v8::internal::IsDoubleElementsKind(kind);
  }
  Node* IsFastSmiOrTaggedElementsKind(Node* elements_kind);
  Node* IsFastSmiElementsKind(Node* elements_kind);
  Node* IsHoleyFastElementsKind(Node* elements_kind);
  Node* IsElementsKindGreaterThan(Node* target_kind,
                                  ElementsKind reference_kind);

  // String helpers.
  // Load a character from a String (might flatten a ConsString).
  TobiNode<Int32T> StringCharCodeAt(SloppyTobiNode<String> string,
                                    SloppyTobiNode<IntPtrT> index);
  // Return the single character string with only {code}.
  TobiNode<String> StringFromSingleCharCode(TobiNode<Int32T> code);

  // Return a new string object which holds a substring containing the range
  // [from,to[ of string.  |from| and |to| are expected to be tagged.
  TobiNode<String> SubString(TobiNode<String> string, TobiNode<IntPtrT> from,
                             TobiNode<IntPtrT> to);

  // Return a new string object produced by concatenating |first| with |second|.
  TobiNode<String> StringAdd(Node* context, TobiNode<String> first,
                             TobiNode<String> second,
                             AllocationFlags flags = kNone);

  // Check if |string| is an indirect (thin or flat cons) string type that can
  // be dereferenced by DerefIndirectString.
  void BranchIfCanDerefIndirectString(Node* string, Node* instance_type,
                                      Label* can_deref, Label* cannot_deref);
  // Unpack an indirect (thin or flat cons) string type.
  void DerefIndirectString(Variable* var_string, Node* instance_type);
  // Check if |var_string| has an indirect (thin or flat cons) string type,
  // and unpack it if so.
  void MaybeDerefIndirectString(Variable* var_string, Node* instance_type,
                                Label* did_deref, Label* cannot_deref);
  // Check if |var_left| or |var_right| has an indirect (thin or flat cons)
  // string type, and unpack it/them if so. Fall through if nothing was done.
  void MaybeDerefIndirectStrings(Variable* var_left, Node* left_instance_type,
                                 Variable* var_right, Node* right_instance_type,
                                 Label* did_something);
  Node* DerefIndirectString(TobiNode<String> string,
                            TobiNode<Int32T> instance_type,
                            Label* cannot_deref);

  TobiNode<String> StringFromSingleCodePoint(TobiNode<Int32T> codepoint,
                                             UnicodeEncoding encoding);

  // Type conversion helpers.
  enum class BigIntHandling { kConvertToNumber, kThrow };
  // Convert a String to a Number.
  TobiNode<Number> StringToNumber(TobiNode<String> input);
  // Convert a Number to a String.
  TobiNode<String> NumberToString(TobiNode<Number> input);
  // Convert an object to a name.
  TobiNode<Name> ToName(SloppyTobiNode<Context> context,
                        SloppyTobiNode<Object> value);
  // Convert a Non-Number object to a Number.
  TobiNode<Number> NonNumberToNumber(
      SloppyTobiNode<Context> context, SloppyTobiNode<HeapObject> input,
      BigIntHandling bigint_handling = BigIntHandling::kThrow);
  // Convert a Non-Number object to a Numeric.
  TobiNode<Numeric> NonNumberToNumeric(SloppyTobiNode<Context> context,
                                       SloppyTobiNode<HeapObject> input);
  // Convert any object to a Number.
  // Conforms to ES#sec-tonumber if {bigint_handling} == kThrow.
  // With {bigint_handling} == kConvertToNumber, matches behavior of
  // tc39.github.io/proposal-bigint/#sec-number-constructor-number-value.
  TobiNode<Number> ToNumber(
      SloppyTobiNode<Context> context, SloppyTobiNode<Object> input,
      BigIntHandling bigint_handling = BigIntHandling::kThrow);
  TobiNode<Number> ToNumber_Inline(SloppyTobiNode<Context> context,
                                   SloppyTobiNode<Object> input);

  // Try to convert an object to a BigInt. Throws on failure (e.g. for Numbers).
  // https://tc39.github.io/proposal-bigint/#sec-to-bigint
  TobiNode<BigInt> ToBigInt(SloppyTobiNode<Context> context,
                            SloppyTobiNode<Object> input);

  // Converts |input| to one of 2^32 integer values in the range 0 through
  // 2^32-1, inclusive.
  // ES#sec-touint32
  TobiNode<Number> ToUint32(SloppyTobiNode<Context> context,
                            SloppyTobiNode<Object> input);

  // Convert any object to a String.
  TobiNode<String> ToString(SloppyTobiNode<Context> context,
                            SloppyTobiNode<Object> input);
  TobiNode<String> ToString_Inline(SloppyTobiNode<Context> context,
                                   SloppyTobiNode<Object> input);

  // Convert any object to a Primitive.
  Node* JSReceiverToPrimitive(Node* context, Node* input);

  TobiNode<JSReceiver> ToObject(SloppyTobiNode<Context> context,
                                SloppyTobiNode<Object> input);

  enum ToIntegerTruncationMode {
    kNoTruncation,
    kTruncateMinusZero,
  };

  // ES6 7.1.17 ToIndex, but jumps to range_error if the result is not a Smi.
  TobiNode<Smi> ToSmiIndex(TobiNode<Object> input, TobiNode<Context> context,
                           Label* range_error);

  // ES6 7.1.15 ToLength, but jumps to range_error if the result is not a Smi.
  TobiNode<Smi> ToSmiLength(TobiNode<Object> input, TobiNode<Context> context,
                            Label* range_error);

  // ES6 7.1.15 ToLength, but with inlined fast path.
  TobiNode<Number> ToLength_Inline(SloppyTobiNode<Context> context,
                                   SloppyTobiNode<Object> input);

  // ES6 7.1.4 ToInteger ( argument )
  TobiNode<Number> ToInteger_Inline(
      SloppyTobiNode<Context> context, SloppyTobiNode<Object> input,
      ToIntegerTruncationMode mode = kNoTruncation);
  TobiNode<Number> ToInteger(SloppyTobiNode<Context> context,
                             SloppyTobiNode<Object> input,
                             ToIntegerTruncationMode mode = kNoTruncation);

  // Returns a node that contains a decoded (unsigned!) value of a bit
  // field |BitField| in |word32|. Returns result as an uint32 node.
  template <typename BitField>
  TobiNode<Uint32T> DecodeWord32(SloppyTobiNode<Word32T> word32) {
    return DecodeWord32(word32, BitField::kShift, BitField::kMask);
  }

  // Returns a node that contains a decoded (unsigned!) value of a bit
  // field |BitField| in |word|. Returns result as a word-size node.
  template <typename BitField>
  TobiNode<UintPtrT> DecodeWord(SloppyTobiNode<WordT> word) {
    return DecodeWord(word, BitField::kShift, BitField::kMask);
  }

  // Returns a node that contains a decoded (unsigned!) value of a bit
  // field |BitField| in |word32|. Returns result as a word-size node.
  template <typename BitField>
  TobiNode<UintPtrT> DecodeWordFromWord32(SloppyTobiNode<Word32T> word32) {
    return DecodeWord<BitField>(ChangeUint32ToWord(word32));
  }

  // Returns a node that contains a decoded (unsigned!) value of a bit
  // field |BitField| in |word|. Returns result as an uint32 node.
  template <typename BitField>
  TobiNode<Uint32T> DecodeWord32FromWord(SloppyTobiNode<WordT> word) {
    return UncheckedCast<Uint32T>(
        TruncateIntPtrToInt32(Signed(DecodeWord<BitField>(word))));
  }

  // Decodes an unsigned (!) value from |word32| to an uint32 node.
  TobiNode<Uint32T> DecodeWord32(SloppyTobiNode<Word32T> word32, uint32_t shift,
                                 uint32_t mask);

  // Decodes an unsigned (!) value from |word| to a word-size node.
  TobiNode<UintPtrT> DecodeWord(SloppyTobiNode<WordT> word, uint32_t shift,
                                uint32_t mask);

  // Returns a node that contains the updated values of a |BitField|.
  template <typename BitField>
  TobiNode<WordT> UpdateWord(TobiNode<WordT> word, TobiNode<WordT> value) {
    return UpdateWord(word, value, BitField::kShift, BitField::kMask);
  }

  // Returns a node that contains the updated {value} inside {word} starting
  // at {shift} and fitting in {mask}.
  TobiNode<WordT> UpdateWord(TobiNode<WordT> word, TobiNode<WordT> value,
                             uint32_t shift, uint32_t mask);

  // Returns true if any of the |T|'s bits in given |word32| are set.
  template <typename T>
  TobiNode<BoolT> IsSetWord32(SloppyTobiNode<Word32T> word32) {
    return IsSetWord32(word32, T::kMask);
  }

  // Returns true if any of the mask's bits in given |word32| are set.
  TobiNode<BoolT> IsSetWord32(SloppyTobiNode<Word32T> word32, uint32_t mask) {
    return Word32NotEqual(Word32And(word32, Int32Constant(mask)),
                          Int32Constant(0));
  }

  // Returns true if none of the mask's bits in given |word32| are set.
  TobiNode<BoolT> IsNotSetWord32(SloppyTobiNode<Word32T> word32,
                                 uint32_t mask) {
    return Word32Equal(Word32And(word32, Int32Constant(mask)),
                       Int32Constant(0));
  }

  // Returns true if any of the |T|'s bits in given |word| are set.
  template <typename T>
  TobiNode<BoolT> IsSetWord(SloppyTobiNode<WordT> word) {
    return IsSetWord(word, T::kMask);
  }

  // Returns true if any of the mask's bits in given |word| are set.
  TobiNode<BoolT> IsSetWord(SloppyTobiNode<WordT> word, uint32_t mask) {
    return WordNotEqual(WordAnd(word, IntPtrConstant(mask)), IntPtrConstant(0));
  }

  // Returns true if any of the mask's bit are set in the given Smi.
  // Smi-encoding of the mask is performed implicitly!
  TobiNode<BoolT> IsSetSmi(SloppyTobiNode<Smi> smi, int untagged_mask) {
    intptr_t mask_word = bit_cast<intptr_t>(Smi::FromInt(untagged_mask));
    return WordNotEqual(
        WordAnd(BitcastTaggedToWord(smi), IntPtrConstant(mask_word)),
        IntPtrConstant(0));
  }

  // Returns true if all of the |T|'s bits in given |word32| are clear.
  template <typename T>
  TobiNode<BoolT> IsClearWord32(SloppyTobiNode<Word32T> word32) {
    return IsClearWord32(word32, T::kMask);
  }

  // Returns true if all of the mask's bits in given |word32| are clear.
  TobiNode<BoolT> IsClearWord32(SloppyTobiNode<Word32T> word32, uint32_t mask) {
    return Word32Equal(Word32And(word32, Int32Constant(mask)),
                       Int32Constant(0));
  }

  // Returns true if all of the |T|'s bits in given |word| are clear.
  template <typename T>
  TobiNode<BoolT> IsClearWord(SloppyTobiNode<WordT> word) {
    return IsClearWord(word, T::kMask);
  }

  // Returns true if all of the mask's bits in given |word| are clear.
  TobiNode<BoolT> IsClearWord(SloppyTobiNode<WordT> word, uint32_t mask) {
    return WordEqual(WordAnd(word, IntPtrConstant(mask)), IntPtrConstant(0));
  }

  void SetCounter(StatsCounter* counter, int value);
  void IncrementCounter(StatsCounter* counter, int delta);
  void DecrementCounter(StatsCounter* counter, int delta);

  void Increment(Variable* variable, int value = 1,
                 ParameterMode mode = INTPTR_PARAMETERS);
  void Decrement(Variable* variable, int value = 1,
                 ParameterMode mode = INTPTR_PARAMETERS) {
    Increment(variable, -value, mode);
  }

  // Generates "if (false) goto label" code. Useful for marking a label as
  // "live" to avoid assertion failures during graph building. In the resulting
  // code this check will be eliminated.
  void Use(Label* label);

  // Various building blocks for stubs doing property lookups.

  // |if_notinternalized| is optional; |if_bailout| will be used by default.
  void TryToName(Node* key, Label* if_keyisindex, Variable* var_index,
                 Label* if_keyisunique, Variable* var_unique, Label* if_bailout,
                 Label* if_notinternalized = nullptr);

  // Performs a hash computation and string table lookup for the given string,
  // and jumps to:
  // - |if_index| if the string is an array index like "123"; |var_index|
  //              will contain the intptr representation of that index.
  // - |if_internalized| if the string exists in the string table; the
  //                     internalized version will be in |var_internalized|.
  // - |if_not_internalized| if the string is not in the string table (but
  //                         does not add it).
  // - |if_bailout| for unsupported cases (e.g. uncachable array index).
  void TryInternalizeString(Node* string, Label* if_index, Variable* var_index,
                            Label* if_internalized, Variable* var_internalized,
                            Label* if_not_internalized, Label* if_bailout);

  // Calculates array index for given dictionary entry and entry field.
  // See Dictionary::EntryToIndex().
  template <typename Dictionary>
  TobiNode<IntPtrT> EntryToIndex(TobiNode<IntPtrT> entry, int field_index);
  template <typename Dictionary>
  TobiNode<IntPtrT> EntryToIndex(TobiNode<IntPtrT> entry) {
    return EntryToIndex<Dictionary>(entry, Dictionary::kEntryKeyIndex);
  }

  // Loads the details for the entry with the given key_index.
  // Returns an untagged int32.
  template <class ContainerType>
  TobiNode<Uint32T> LoadDetailsByKeyIndex(Node* container, Node* key_index) {
    static_assert(!std::is_same<ContainerType, DescriptorArray>::value,
                  "Use the non-templatized version for DescriptorArray");
    const int kKeyToDetailsOffset =
        (ContainerType::kEntryDetailsIndex - ContainerType::kEntryKeyIndex) *
        kPointerSize;
    return Unsigned(LoadAndUntagToWord32FixedArrayElement(container, key_index,
                                                          kKeyToDetailsOffset));
  }

  // Loads the value for the entry with the given key_index.
  // Returns a tagged value.
  template <class ContainerType>
  TobiNode<Object> LoadValueByKeyIndex(Node* container, Node* key_index) {
    static_assert(!std::is_same<ContainerType, DescriptorArray>::value,
                  "Use the non-templatized version for DescriptorArray");
    const int kKeyToValueOffset =
        (ContainerType::kEntryValueIndex - ContainerType::kEntryKeyIndex) *
        kPointerSize;
    return UncheckedCast<Object>(
        LoadFixedArrayElement(container, key_index, kKeyToValueOffset));
  }

  TobiNode<Uint32T> LoadDetailsByKeyIndex(TobiNode<DescriptorArray> container,
                                          TobiNode<IntPtrT> key_index);
  TobiNode<Object> LoadValueByKeyIndex(TobiNode<DescriptorArray> container,
                                       TobiNode<IntPtrT> key_index);
  TobiNode<MaybeObject> LoadFieldTypeByKeyIndex(
      TobiNode<DescriptorArray> container, TobiNode<IntPtrT> key_index);

  // Stores the details for the entry with the given key_index.
  // |details| must be a Smi.
  template <class ContainerType>
  void StoreDetailsByKeyIndex(Node* container, Node* key_index, Node* details) {
    const int kKeyToDetailsOffset =
        (ContainerType::kEntryDetailsIndex - ContainerType::kEntryKeyIndex) *
        kPointerSize;
    StoreFixedArrayElement(container, key_index, details, SKIP_WRITE_BARRIER,
                           kKeyToDetailsOffset);
  }

  // Stores the value for the entry with the given key_index.
  template <class ContainerType>
  void StoreValueByKeyIndex(
      Node* container, Node* key_index, Node* value,
      WriteBarrierMode write_barrier = UPDATE_WRITE_BARRIER) {
    const int kKeyToValueOffset =
        (ContainerType::kEntryValueIndex - ContainerType::kEntryKeyIndex) *
        kPointerSize;
    StoreFixedArrayElement(container, key_index, value, write_barrier,
                           kKeyToValueOffset);
  }

  // Calculate a valid size for the a hash table.
  TobiNode<IntPtrT> HashTableComputeCapacity(
      TobiNode<IntPtrT> at_least_space_for);

  template <class Dictionary>
  TobiNode<Smi> GetNumberOfElements(TobiNode<Dictionary> dictionary) {
    return CAST(
        LoadFixedArrayElement(dictionary, Dictionary::kNumberOfElementsIndex));
  }

  template <class Dictionary>
  void SetNumberOfElements(TobiNode<Dictionary> dictionary,
                           TobiNode<Smi> num_elements_smi) {
    StoreFixedArrayElement(dictionary, Dictionary::kNumberOfElementsIndex,
                           num_elements_smi, SKIP_WRITE_BARRIER);
  }

  template <class Dictionary>
  TobiNode<Smi> GetNumberOfDeletedElements(TobiNode<Dictionary> dictionary) {
    return CAST(LoadFixedArrayElement(
        dictionary, Dictionary::kNumberOfDeletedElementsIndex));
  }

  template <class Dictionary>
  void SetNumberOfDeletedElements(TobiNode<Dictionary> dictionary,
                                  TobiNode<Smi> num_deleted_smi) {
    StoreFixedArrayElement(dictionary,
                           Dictionary::kNumberOfDeletedElementsIndex,
                           num_deleted_smi, SKIP_WRITE_BARRIER);
  }

  template <class Dictionary>
  TobiNode<Smi> GetCapacity(TobiNode<Dictionary> dictionary) {
    return CAST(LoadFixedArrayElement(dictionary, Dictionary::kCapacityIndex));
  }

  template <class Dictionary>
  TobiNode<Smi> GetNextEnumerationIndex(TobiNode<Dictionary> dictionary) {
    return CAST(LoadFixedArrayElement(dictionary,
                                      Dictionary::kNextEnumerationIndexIndex));
  }

  template <class Dictionary>
  void SetNextEnumerationIndex(TobiNode<Dictionary> dictionary,
                               TobiNode<Smi> next_enum_index_smi) {
    StoreFixedArrayElement(dictionary, Dictionary::kNextEnumerationIndexIndex,
                           next_enum_index_smi, SKIP_WRITE_BARRIER);
  }

  // Looks up an entry in a NameDictionaryBase successor. If the entry is found
  // control goes to {if_found} and {var_name_index} contains an index of the
  // key field of the entry found. If the key is not found control goes to
  // {if_not_found}.
  static const int kInlinedDictionaryProbes = 4;
  enum LookupMode { kFindExisting, kFindInsertionIndex };

  template <typename Dictionary>
  TobiNode<HeapObject> LoadName(TobiNode<HeapObject> key);

  template <typename Dictionary>
  void NameDictionaryLookup(TobiNode<Dictionary> dictionary,
                            TobiNode<Name> unique_name, Label* if_found,
                            TVariable<IntPtrT>* var_name_index,
                            Label* if_not_found,
                            int inlined_probes = kInlinedDictionaryProbes,
                            LookupMode mode = kFindExisting);

  Node* ComputeIntegerHash(Node* key);
  Node* ComputeIntegerHash(Node* key, Node* seed);

  void NumberDictionaryLookup(TobiNode<NumberDictionary> dictionary,
                              TobiNode<IntPtrT> intptr_index, Label* if_found,
                              TVariable<IntPtrT>* var_entry,
                              Label* if_not_found);

  TobiNode<Object> BasicLoadNumberDictionaryElement(
      TobiNode<NumberDictionary> dictionary, TobiNode<IntPtrT> intptr_index,
      Label* not_data, Label* if_hole);
  void BasicStoreNumberDictionaryElement(TobiNode<NumberDictionary> dictionary,
                                         TobiNode<IntPtrT> intptr_index,
                                         TobiNode<Object> value,
                                         Label* not_data, Label* if_hole,
                                         Label* read_only);

  template <class Dictionary>
  void FindInsertionEntry(TobiNode<Dictionary> dictionary, TobiNode<Name> key,
                          TVariable<IntPtrT>* var_key_index);

  template <class Dictionary>
  void InsertEntry(TobiNode<Dictionary> dictionary, TobiNode<Name> key,
                   TobiNode<Object> value, TobiNode<IntPtrT> index,
                   TobiNode<Smi> enum_index);

  template <class Dictionary>
  void Add(TobiNode<Dictionary> dictionary, TobiNode<Name> key,
           TobiNode<Object> value, Label* bailout);

  // Tries to check if {object} has own {unique_name} property.
  void TryHasOwnProperty(Node* object, Node* map, Node* instance_type,
                         Node* unique_name, Label* if_found,
                         Label* if_not_found, Label* if_bailout);

  // Operating mode for TryGetOwnProperty and CallGetterIfAccessor
  // kReturnAccessorPair is used when we're only getting the property descriptor
  enum GetOwnPropertyMode { kCallJSGetter, kReturnAccessorPair };
  // Tries to get {object}'s own {unique_name} property value. If the property
  // is an accessor then it also calls a getter. If the property is a double
  // field it re-wraps value in an immutable heap number.
  void TryGetOwnProperty(Node* context, Node* receiver, Node* object, Node* map,
                         Node* instance_type, Node* unique_name,
                         Label* if_found, Variable* var_value,
                         Label* if_not_found, Label* if_bailout);
  void TryGetOwnProperty(Node* context, Node* receiver, Node* object, Node* map,
                         Node* instance_type, Node* unique_name,
                         Label* if_found, Variable* var_value,
                         Variable* var_details, Variable* var_raw_value,
                         Label* if_not_found, Label* if_bailout,
                         GetOwnPropertyMode mode);

  TobiNode<Object> GetProperty(SloppyTobiNode<Context> context,
                               SloppyTobiNode<Object> receiver,
                               Handle<Name> name) {
    return GetProperty(context, receiver, HeapConstant(name));
  }

  TobiNode<Object> GetProperty(SloppyTobiNode<Context> context,
                               SloppyTobiNode<Object> receiver,
                               SloppyTobiNode<Object> name) {
    return CallStub(Builtins::CallableFor(isolate(), Builtins::kGetProperty),
                    context, receiver, name);
  }

  Node* GetMethod(Node* context, Node* object, Handle<Name> name,
                  Label* if_null_or_undefined);

  template <class... TArgs>
  TobiNode<Object> CallBuiltin(Builtins::Name id,
                               SloppyTobiNode<Object> context, TArgs... args) {
    DCHECK_IMPLIES(Builtins::KindOf(id) == Builtins::TFJ,
                   !Builtins::IsLazy(id));
    return CallStub<Object>(Builtins::CallableFor(isolate(), id), context,
                            args...);
  }

  template <class... TArgs>
  void TailCallBuiltin(Builtins::Name id, SloppyTobiNode<Object> context,
                       TArgs... args) {
    DCHECK_IMPLIES(Builtins::KindOf(id) == Builtins::TFJ,
                   !Builtins::IsLazy(id));
    return TailCallStub(Builtins::CallableFor(isolate(), id), context, args...);
  }

  void LoadPropertyFromFastObject(Node* object, Node* map,
                                  TobiNode<DescriptorArray> descriptors,
                                  Node* name_index, Variable* var_details,
                                  Variable* var_value);

  void LoadPropertyFromFastObject(Node* object, Node* map,
                                  TobiNode<DescriptorArray> descriptors,
                                  Node* name_index, Node* details,
                                  Variable* var_value);

  void LoadPropertyFromNameDictionary(Node* dictionary, Node* entry,
                                      Variable* var_details,
                                      Variable* var_value);

  void LoadPropertyFromGlobalDictionary(Node* dictionary, Node* entry,
                                        Variable* var_details,
                                        Variable* var_value, Label* if_deleted);

  // Generic property lookup generator. If the {object} is fast and
  // {unique_name} property is found then the control goes to {if_found_fast}
  // label and {var_meta_storage} and {var_name_index} will contain
  // DescriptorArray and an index of the descriptor's name respectively.
  // If the {object} is slow or global then the control goes to {if_found_dict}
  // or {if_found_global} and the {var_meta_storage} and {var_name_index} will
  // contain a dictionary and an index of the key field of the found entry.
  // If property is not found or given lookup is not supported then
  // the control goes to {if_not_found} or {if_bailout} respectively.
  //
  // Note: this code does not check if the global dictionary points to deleted
  // entry! This has to be done by the caller.
  void TryLookupProperty(SloppyTobiNode<JSObject> object,
                         SloppyTobiNode<Map> map,
                         SloppyTobiNode<Int32T> instance_type,
                         SloppyTobiNode<Name> unique_name, Label* if_found_fast,
                         Label* if_found_dict, Label* if_found_global,
                         TVariable<HeapObject>* var_meta_storage,
                         TVariable<IntPtrT>* var_name_index,
                         Label* if_not_found, Label* if_bailout);

  // This is a building block for TryLookupProperty() above. Supports only
  // non-special fast and dictionary objects.
  void TryLookupPropertyInSimpleObject(
      TobiNode<JSObject> object, TobiNode<Map> map, TobiNode<Name> unique_name,
      Label* if_found_fast, Label* if_found_dict,
      TVariable<HeapObject>* var_meta_storage,
      TVariable<IntPtrT>* var_name_index, Label* if_not_found);

  // This method jumps to if_found if the element is known to exist. To
  // if_absent if it's known to not exist. To if_not_found if the prototype
  // chain needs to be checked. And if_bailout if the lookup is unsupported.
  void TryLookupElement(Node* object, Node* map,
                        SloppyTobiNode<Int32T> instance_type,
                        SloppyTobiNode<IntPtrT> intptr_index, Label* if_found,
                        Label* if_absent, Label* if_not_found,
                        Label* if_bailout);

  // This is a type of a lookup in holder generator function. In case of a
  // property lookup the {key} is guaranteed to be an unique name and in case of
  // element lookup the key is an Int32 index.
  typedef std::function<void(Node* receiver, Node* holder, Node* map,
                             Node* instance_type, Node* key, Label* next_holder,
                             Label* if_bailout)>
      LookupInHolder;

  // For integer indexed exotic cases, check if the given string cannot be a
  // special index. If we are not sure that the given string is not a special
  // index with a simple check, return False. Note that "False" return value
  // does not mean that the name_string is a special index in the current
  // implementation.
  void BranchIfMaybeSpecialIndex(TobiNode<String> name_string,
                                 Label* if_maybe_special_index,
                                 Label* if_not_special_index);

  // Generic property prototype chain lookup generator.
  // For properties it generates lookup using given {lookup_property_in_holder}
  // and for elements it uses {lookup_element_in_holder}.
  // Upon reaching the end of prototype chain the control goes to {if_end}.
  // If it can't handle the case {receiver}/{key} case then the control goes
  // to {if_bailout}.
  // If {if_proxy} is nullptr, proxies go to if_bailout.
  void TryPrototypeChainLookup(Node* receiver, Node* key,
                               const LookupInHolder& lookup_property_in_holder,
                               const LookupInHolder& lookup_element_in_holder,
                               Label* if_end, Label* if_bailout,
                               Label* if_proxy = nullptr);

  // Instanceof helpers.
  // Returns true if {object} has {prototype} somewhere in it's prototype
  // chain, otherwise false is returned. Might cause arbitrary side effects
  // due to [[GetPrototypeOf]] invocations.
  Node* HasInPrototypeChain(Node* context, Node* object, Node* prototype);
  // ES6 section 7.3.19 OrdinaryHasInstance (C, O)
  Node* OrdinaryHasInstance(Node* context, Node* callable, Node* object);

  // Load type feedback vector from the stub caller's frame.
  TobiNode<FeedbackVector> LoadFeedbackVectorForStub();

  // Load type feedback vector for the given closure.
  TobiNode<FeedbackVector> LoadFeedbackVector(
      SloppyTobiNode<JSFunction> closure, Label* if_undefined = nullptr);

  // Update the type feedback vector.
  void UpdateFeedback(Node* feedback, Node* feedback_vector, Node* slot_id);

  // Report that there was a feedback update, performing any tasks that should
  // be done after a feedback update.
  void ReportFeedbackUpdate(SloppyTobiNode<FeedbackVector> feedback_vector,
                            SloppyTobiNode<IntPtrT> slot_id,
                            const char* reason);

  // Combine the new feedback with the existing_feedback. Do nothing if
  // existing_feedback is nullptr.
  void CombineFeedback(Variable* existing_feedback, int feedback);
  void CombineFeedback(Variable* existing_feedback, Node* feedback);

  // Overwrite the existing feedback with new_feedback. Do nothing if
  // existing_feedback is nullptr.
  void OverwriteFeedback(Variable* existing_feedback, int new_feedback);

  // Check if a property name might require protector invalidation when it is
  // used for a property store or deletion.
  void CheckForAssociatedProtector(Node* name, Label* if_protector);

  TobiNode<Map> LoadReceiverMap(SloppyTobiNode<Object> receiver);

  // Emits keyed sloppy arguments load. Returns either the loaded value.
  Node* LoadKeyedSloppyArguments(Node* receiver, Node* key, Label* bailout) {
    return EmitKeyedSloppyArguments(receiver, key, nullptr, bailout);
  }

  // Emits keyed sloppy arguments store.
  void StoreKeyedSloppyArguments(Node* receiver, Node* key, Node* value,
                                 Label* bailout) {
    DCHECK_NOT_NULL(value);
    EmitKeyedSloppyArguments(receiver, key, value, bailout);
  }

  // Loads script context from the script context table.
  TobiNode<Context> LoadScriptContext(TobiNode<Context> context,
                                      TobiNode<IntPtrT> context_index);

  Node* Int32ToUint8Clamped(Node* int32_value);
  Node* Float64ToUint8Clamped(Node* float64_value);

  Node* PrepareValueForWriteToTypedArray(TobiNode<Object> input,
                                         ElementsKind elements_kind,
                                         TobiNode<Context> context);

  // Store value to an elements array with given elements kind.
  void StoreElement(Node* elements, ElementsKind kind, Node* index, Node* value,
                    ParameterMode mode);

  void EmitBigTypedArrayElementStore(TobiNode<JSTypedArray> object,
                                     TobiNode<FixedTypedArrayBase> elements,
                                     TobiNode<IntPtrT> intptr_key,
                                     TobiNode<Object> value,
                                     TobiNode<Context> context,
                                     Label* opt_if_neutered);
  // Part of the above, refactored out to reuse in another place
  void EmitBigTypedArrayElementStore(TobiNode<FixedTypedArrayBase> elements,
                                     TobiNode<RawPtrT> backing_store,
                                     TobiNode<IntPtrT> offset,
                                     TobiNode<BigInt> bigint_value);

  void EmitElementStore(Node* object, Node* key, Node* value, bool is_jsarray,
                        ElementsKind elements_kind,
                        KeyedAccessStoreMode store_mode, Label* bailout,
                        Node* context);

  Node* CheckForCapacityGrow(Node* object, Node* elements, ElementsKind kind,
                             KeyedAccessStoreMode store_mode, Node* length,
                             Node* key, ParameterMode mode, bool is_js_array,
                             Label* bailout);

  Node* CopyElementsOnWrite(Node* object, Node* elements, ElementsKind kind,
                            Node* length, ParameterMode mode, Label* bailout);

  void TransitionElementsKind(Node* object, Node* map, ElementsKind from_kind,
                              ElementsKind to_kind, bool is_jsarray,
                              Label* bailout);

  void TrapAllocationMemento(Node* object, Label* memento_found);

  TobiNode<IntPtrT> PageFromAddress(TobiNode<IntPtrT> address);

  // Store a weak in-place reference into the FeedbackVector.
  TobiNode<MaybeObject> StoreWeakReferenceInFeedbackVector(
      SloppyTobiNode<FeedbackVector> feedback_vector,
      SloppyTobiNode<IntPtrT> slot, TobiNode<HeapObject> value);

  // Create a new AllocationSite and install it into a feedback vector.
  TobiNode<AllocationSite> CreateAllocationSiteInFeedbackVector(
      SloppyTobiNode<FeedbackVector> feedback_vector, TobiNode<Smi> slot);

  // TODO(ishell, cbruni): Change to HasBoilerplate.
  TobiNode<BoolT> NotHasBoilerplate(TobiNode<Object> maybe_literal_site);
  TobiNode<Smi> LoadTransitionInfo(TobiNode<AllocationSite> allocation_site);
  TobiNode<JSObject> LoadBoilerplate(TobiNode<AllocationSite> allocation_site);
  TobiNode<Int32T> LoadElementsKind(TobiNode<AllocationSite> allocation_site);

  enum class IndexAdvanceMode { kPre, kPost };

  typedef std::function<void(Node* index)> FastLoopBody;

  Node* BuildFastLoop(const VariableList& var_list, Node* start_index,
                      Node* end_index, const FastLoopBody& body, int increment,
                      ParameterMode parameter_mode,
                      IndexAdvanceMode advance_mode = IndexAdvanceMode::kPre);

  Node* BuildFastLoop(Node* start_index, Node* end_index,
                      const FastLoopBody& body, int increment,
                      ParameterMode parameter_mode,
                      IndexAdvanceMode advance_mode = IndexAdvanceMode::kPre) {
    return BuildFastLoop(VariableList(0, zone()), start_index, end_index, body,
                         increment, parameter_mode, advance_mode);
  }

  enum class ForEachDirection { kForward, kReverse };

  typedef std::function<void(Node* fixed_array, Node* offset)>
      FastFixedArrayForEachBody;

  void BuildFastFixedArrayForEach(
      const CodeStubAssembler::VariableList& vars, Node* fixed_array,
      ElementsKind kind, Node* first_element_inclusive,
      Node* last_element_exclusive, const FastFixedArrayForEachBody& body,
      ParameterMode mode = INTPTR_PARAMETERS,
      ForEachDirection direction = ForEachDirection::kReverse);

  void BuildFastFixedArrayForEach(
      Node* fixed_array, ElementsKind kind, Node* first_element_inclusive,
      Node* last_element_exclusive, const FastFixedArrayForEachBody& body,
      ParameterMode mode = INTPTR_PARAMETERS,
      ForEachDirection direction = ForEachDirection::kReverse) {
    CodeStubAssembler::VariableList list(0, zone());
    BuildFastFixedArrayForEach(list, fixed_array, kind, first_element_inclusive,
                               last_element_exclusive, body, mode, direction);
  }

  TobiNode<IntPtrT> GetArrayAllocationSize(Node* element_count,
                                           ElementsKind kind,
                                           ParameterMode mode,
                                           int header_size) {
    return ElementOffsetFromIndex(element_count, kind, mode, header_size);
  }

  TobiNode<IntPtrT> GetFixedArrayAllocationSize(Node* element_count,
                                                ElementsKind kind,
                                                ParameterMode mode) {
    return GetArrayAllocationSize(element_count, kind, mode,
                                  FixedArray::kHeaderSize);
  }

  TobiNode<IntPtrT> GetPropertyArrayAllocationSize(Node* element_count,
                                                   ParameterMode mode) {
    return GetArrayAllocationSize(element_count, PACKED_ELEMENTS, mode,
                                  PropertyArray::kHeaderSize);
  }

  void GotoIfFixedArraySizeDoesntFitInNewSpace(Node* element_count,
                                               Label* doesnt_fit, int base_size,
                                               ParameterMode mode);

  void InitializeFieldsWithRoot(Node* object, Node* start_offset,
                                Node* end_offset, Heap::RootListIndex root);

  Node* RelationalComparison(Operation op, Node* left, Node* right,
                             Node* context,
                             Variable* var_type_feedback = nullptr);

  void BranchIfNumberRelationalComparison(Operation op, Node* left, Node* right,
                                          Label* if_true, Label* if_false);

  void BranchIfNumberLessThan(Node* left, Node* right, Label* if_true,
                              Label* if_false) {
    BranchIfNumberRelationalComparison(Operation::kLessThan, left, right,
                                       if_true, if_false);
  }

  void BranchIfNumberLessThanOrEqual(Node* left, Node* right, Label* if_true,
                                     Label* if_false) {
    BranchIfNumberRelationalComparison(Operation::kLessThanOrEqual, left, right,
                                       if_true, if_false);
  }

  void BranchIfNumberGreaterThan(Node* left, Node* right, Label* if_true,
                                 Label* if_false) {
    BranchIfNumberRelationalComparison(Operation::kGreaterThan, left, right,
                                       if_true, if_false);
  }

  void BranchIfNumberGreaterThanOrEqual(Node* left, Node* right, Label* if_true,
                                        Label* if_false) {
    BranchIfNumberRelationalComparison(Operation::kGreaterThanOrEqual, left,
                                       right, if_true, if_false);
  }

  void BranchIfAccessorPair(Node* value, Label* if_accessor_pair,
                            Label* if_not_accessor_pair) {
    GotoIf(TaggedIsSmi(value), if_not_accessor_pair);
    Branch(IsAccessorPair(value), if_accessor_pair, if_not_accessor_pair);
  }

  void GotoIfNumberGreaterThanOrEqual(Node* left, Node* right, Label* if_false);

  Node* Equal(Node* lhs, Node* rhs, Node* context,
              Variable* var_type_feedback = nullptr);

  Node* StrictEqual(Node* lhs, Node* rhs,
                    Variable* var_type_feedback = nullptr);

  // ECMA#sec-samevalue
  // Similar to StrictEqual except that NaNs are treated as equal and minus zero
  // differs from positive zero.
  void BranchIfSameValue(Node* lhs, Node* rhs, Label* if_true, Label* if_false);

  enum HasPropertyLookupMode { kHasProperty, kForInHasProperty };

  TobiNode<Oddball> HasProperty(SloppyTobiNode<HeapObject> object,
                                SloppyTobiNode<Object> key,
                                SloppyTobiNode<Context> context,
                                HasPropertyLookupMode mode);

  Node* Typeof(Node* value);

  TobiNode<Object> GetSuperConstructor(
      SloppyTobiNode<Context> context,
      SloppyTobiNode<JSFunction> active_function);

  TobiNode<Object> SpeciesConstructor(
      SloppyTobiNode<Context> context, SloppyTobiNode<Object> object,
      SloppyTobiNode<Object> default_constructor);

  Node* InstanceOf(Node* object, Node* callable, Node* context);

  // Debug helpers
  Node* IsDebugActive();

  // TypedArray/ArrayBuffer helpers
  Node* IsDetachedBuffer(Node* buffer);
  TobiNode<JSArrayBuffer> LoadArrayBufferViewBuffer(
      TobiNode<JSArrayBufferView> array_buffer_view);
  TobiNode<RawPtrT> LoadArrayBufferBackingStore(
      TobiNode<JSArrayBuffer> array_buffer);

  TobiNode<IntPtrT> ElementOffsetFromIndex(Node* index, ElementsKind kind,
                                           ParameterMode mode,
                                           int base_size = 0);

  // Check that a field offset is within the bounds of the an object.
  TobiNode<BoolT> IsOffsetInBounds(SloppyTobiNode<IntPtrT> offset,
                                   SloppyTobiNode<IntPtrT> length,
                                   int header_size,
                                   ElementsKind kind = HOLEY_ELEMENTS);

  // Load a builtin's code from the builtin array in the isolate.
  TobiNode<Code> LoadBuiltin(TobiNode<Smi> builtin_id);

  // Figure out the SFI's code object using its data field.
  // If |if_compile_lazy| is provided then the execution will go to the given
  // label in case of an CompileLazy code object.
  TobiNode<Code> GetSharedFunctionInfoCode(
      SloppyTobiNode<SharedFunctionInfo> shared_info,
      Label* if_compile_lazy = nullptr);

  Node* AllocateFunctionWithMapAndContext(Node* map, Node* shared_info,
                                          Node* context);

  // Promise helpers
  Node* IsPromiseHookEnabled();
  Node* HasAsyncEventDelegate();
  Node* IsPromiseHookEnabledOrHasAsyncEventDelegate();

  // Helpers for StackFrame markers.
  Node* MarkerIsFrameType(Node* marker_or_function,
                          StackFrame::Type frame_type);
  Node* MarkerIsNotFrameType(Node* marker_or_function,
                             StackFrame::Type frame_type);

  // for..in helpers
  void CheckPrototypeEnumCache(Node* receiver, Node* receiver_map,
                               Label* if_fast, Label* if_slow);
  Node* CheckEnumCache(Node* receiver, Label* if_empty, Label* if_runtime);

  TobiNode<IntPtrT> GetArgumentsLength(CodeStubArguments* args);
  TobiNode<Object> GetArgumentValue(CodeStubArguments* args,
                                    TobiNode<IntPtrT> index);

  // Support for printf-style debugging
  void Print(const char* s);
  void Print(const char* prefix, Node* tagged_value);
  inline void Print(SloppyTobiNode<Object> tagged_value) {
    return Print(nullptr, tagged_value);
  }
  inline void Print(TobiNode<MaybeObject> tagged_value) {
    return Print(nullptr, tagged_value);
  }

  template <class... TArgs>
  Node* MakeTypeError(MessageTemplate::Template message, Node* context,
                      TArgs... args) {
    STATIC_ASSERT(sizeof...(TArgs) <= 3);
    Node* const make_type_error = LoadContextElement(
        LoadNativeContext(context), Context::MAKE_TYPE_ERROR_INDEX);
    return CallJS(CodeFactory::Call(isolate()), context, make_type_error,
                  UndefinedConstant(), SmiConstant(message), args...);
  }

  void Abort(AbortReason reason) {
    CallRuntime(Runtime::kAbort, NoContextConstant(), SmiConstant(reason));
    Unreachable();
  }

  bool ConstexprBoolNot(bool value) { return !value; }

  bool ConstexprInt31Equal(int31_t a, int31_t b) { return a == b; }

  void PerformStackCheck(TobiNode<Context> context);

 protected:
  // Implements DescriptorArray::Search().
  void DescriptorLookup(SloppyTobiNode<Name> unique_name,
                        SloppyTobiNode<DescriptorArray> descriptors,
                        SloppyTobiNode<Uint32T> bitfield3, Label* if_found,
                        TVariable<IntPtrT>* var_name_index,
                        Label* if_not_found);

  // Implements TransitionArray::SearchName() - searches for first transition
  // entry with given name (note that there could be multiple entries with
  // the same name).
  void TransitionLookup(SloppyTobiNode<Name> unique_name,
                        SloppyTobiNode<TransitionArray> transitions,
                        Label* if_found, TVariable<IntPtrT>* var_name_index,
                        Label* if_not_found);

  // Implements generic search procedure like i::Search<Array>().
  template <typename Array>
  void Lookup(TobiNode<Name> unique_name, TobiNode<Array> array,
              TobiNode<Uint32T> number_of_valid_entries, Label* if_found,
              TVariable<IntPtrT>* var_name_index, Label* if_not_found);

  // Implements generic linear search procedure like i::LinearSearch<Array>().
  template <typename Array>
  void LookupLinear(TobiNode<Name> unique_name, TobiNode<Array> array,
                    TobiNode<Uint32T> number_of_valid_entries, Label* if_found,
                    TVariable<IntPtrT>* var_name_index, Label* if_not_found);

  // Implements generic binary search procedure like i::BinarySearch<Array>().
  template <typename Array>
  void LookupBinary(TobiNode<Name> unique_name, TobiNode<Array> array,
                    TobiNode<Uint32T> number_of_valid_entries, Label* if_found,
                    TVariable<IntPtrT>* var_name_index, Label* if_not_found);

  // Converts [Descriptor/Transition]Array entry number to a fixed array index.
  template <typename Array>
  TobiNode<IntPtrT> EntryIndexToIndex(TobiNode<Uint32T> entry_index);

  // Implements [Descriptor/Transition]Array::ToKeyIndex.
  template <typename Array>
  TobiNode<IntPtrT> ToKeyIndex(TobiNode<Uint32T> entry_index);

  // Implements [Descriptor/Transition]Array::GetKey.
  template <typename Array>
  TobiNode<Name> GetKey(TobiNode<Array> array, TobiNode<Uint32T> entry_index);

  // Implements DescriptorArray::GetDetails.
  TobiNode<Uint32T> DescriptorArrayGetDetails(
      TobiNode<DescriptorArray> descriptors,
      TobiNode<Uint32T> descriptor_number);

  typedef std::function<void(TobiNode<UintPtrT> descriptor_key_index)>
      ForEachDescriptorBodyFunction;

  void DescriptorArrayForEach(VariableList& variable_list,
                              TobiNode<Uint32T> start_descriptor,
                              TobiNode<Uint32T> end_descriptor,
                              const ForEachDescriptorBodyFunction& body);

  TobiNode<Object> CallGetterIfAccessor(
      Node* value, Node* details, Node* context, Node* receiver,
      Label* if_bailout, GetOwnPropertyMode mode = kCallJSGetter);

  TobiNode<IntPtrT> TryToIntptr(Node* key, Label* miss);

  void BranchIfPrototypesHaveNoElements(Node* receiver_map,
                                        Label* definitely_no_elements,
                                        Label* possibly_elements);

  void InitializeFunctionContext(Node* native_context, Node* context,
                                 int slots);

 private:
  friend class CodeStubArguments;

  void HandleBreakOnNode();

  Node* AllocateRawDoubleAligned(Node* size_in_bytes, AllocationFlags flags,
                                 Node* top_address, Node* limit_address);
  Node* AllocateRawUnaligned(Node* size_in_bytes, AllocationFlags flags,
                             Node* top_adddress, Node* limit_address);
  Node* AllocateRaw(Node* size_in_bytes, AllocationFlags flags,
                    Node* top_address, Node* limit_address);
  // Allocate and return a JSArray of given total size in bytes with header
  // fields initialized.
  Node* AllocateUninitializedJSArray(Node* array_map, Node* length,
                                     Node* allocation_site,
                                     Node* size_in_bytes);

  TobiNode<BoolT> IsValidSmi(TobiNode<Smi> smi);
  Node* SmiShiftBitsConstant();

  // Emits keyed sloppy arguments load if the |value| is nullptr or store
  // otherwise. Returns either the loaded value or |value|.
  Node* EmitKeyedSloppyArguments(Node* receiver, Node* key, Node* value,
                                 Label* bailout);

  TobiNode<String> AllocateSlicedString(Heap::RootListIndex map_root_index,
                                        TobiNode<Smi> length,
                                        TobiNode<String> parent,
                                        TobiNode<Smi> offset);

  TobiNode<String> AllocateConsString(Heap::RootListIndex map_root_index,
                                      TobiNode<Smi> length,
                                      TobiNode<String> first,
                                      TobiNode<String> second,
                                      AllocationFlags flags);

  // Allocate a MutableHeapNumber without initializing its value.
  TobiNode<MutableHeapNumber> AllocateMutableHeapNumber();

  Node* SelectImpl(TobiNode<BoolT> condition, const NodeGenerator& true_body,
                   const NodeGenerator& false_body, MachineRepresentation rep);

  // Implements [Descriptor/Transition]Array::number_of_entries.
  template <typename Array>
  TobiNode<Uint32T> NumberOfEntries(TobiNode<Array> array);

  // Implements [Descriptor/Transition]Array::GetSortedKeyIndex.
  template <typename Array>
  TobiNode<Uint32T> GetSortedKeyIndex(TobiNode<Array> descriptors,
                                      TobiNode<Uint32T> entry_index);

  TobiNode<Smi> CollectFeedbackForString(SloppyTobiNode<Int32T> instance_type);
  void GenerateEqual_Same(Node* value, Label* if_equal, Label* if_notequal,
                          Variable* var_type_feedback = nullptr);
  TobiNode<String> AllocAndCopyStringCharacters(Node* from,
                                                Node* from_instance_type,
                                                TobiNode<IntPtrT> from_index,
                                                TobiNode<Smi> character_count);

  static const int kElementLoopUnrollThreshold = 8;

  // {convert_bigint} is only meaningful when {mode} == kToNumber.
  Node* NonNumberToNumberOrNumeric(
      Node* context, Node* input, Object::Conversion mode,
      BigIntHandling bigint_handling = BigIntHandling::kThrow);

  void TaggedToNumeric(Node* context, Node* value, Label* done,
                       Variable* var_numeric, Variable* var_feedback);

  template <Object::Conversion conversion>
  void TaggedToWord32OrBigIntImpl(Node* context, Node* value, Label* if_number,
                                  Variable* var_word32,
                                  Label* if_bigint = nullptr,
                                  Variable* var_bigint = nullptr,
                                  Variable* var_feedback = nullptr);
};

class CodeStubArguments {
 public:
  typedef compiler::Node Node;
  template <class T>
  using TobiNode = compiler::TobiNode<T>;
  template <class T>
  using SloppyTobiNode = compiler::SloppyTobiNode<T>;
  enum ReceiverMode { kHasReceiver, kNoReceiver };

  // |argc| is an intptr value which specifies the number of arguments passed
  // to the builtin excluding the receiver. The arguments will include a
  // receiver iff |receiver_mode| is kHasReceiver.
  CodeStubArguments(CodeStubAssembler* assembler, Node* argc,
                    ReceiverMode receiver_mode = ReceiverMode::kHasReceiver)
      : CodeStubArguments(assembler, argc, nullptr,
                          CodeStubAssembler::INTPTR_PARAMETERS, receiver_mode) {
  }

  // |argc| is either a smi or intptr depending on |param_mode|. The arguments
  // include a receiver iff |receiver_mode| is kHasReceiver.
  CodeStubArguments(CodeStubAssembler* assembler, Node* argc, Node* fp,
                    CodeStubAssembler::ParameterMode param_mode,
                    ReceiverMode receiver_mode = ReceiverMode::kHasReceiver);

  TobiNode<Object> GetReceiver() const;
  // Replaces receiver argument on the expression stack. Should be used only
  // for manipulating arguments in trampoline builtins before tail calling
  // further with passing all the JS arguments as is.
  void SetReceiver(TobiNode<Object> object) const;

  TobiNode<RawPtr<Object>> AtIndexPtr(
      Node* index, CodeStubAssembler::ParameterMode mode =
                       CodeStubAssembler::INTPTR_PARAMETERS) const;

  // |index| is zero-based and does not include the receiver
  TobiNode<Object> AtIndex(Node* index,
                           CodeStubAssembler::ParameterMode mode =
                               CodeStubAssembler::INTPTR_PARAMETERS) const;

  TobiNode<Object> AtIndex(int index) const;

  TobiNode<Object> GetOptionalArgumentValue(int index) {
    return GetOptionalArgumentValue(index, assembler_->UndefinedConstant());
  }
  TobiNode<Object> GetOptionalArgumentValue(int index,
                                            TobiNode<Object> default_value);

  Node* GetLength(CodeStubAssembler::ParameterMode mode) const {
    DCHECK_EQ(mode, argc_mode_);
    return argc_;
  }

  TobiNode<Object> GetOptionalArgumentValue(TobiNode<IntPtrT> index) {
    return GetOptionalArgumentValue(index, assembler_->UndefinedConstant());
  }
  TobiNode<Object> GetOptionalArgumentValue(TobiNode<IntPtrT> index,
                                            TobiNode<Object> default_value);
  TobiNode<IntPtrT> GetLength() const {
    DCHECK_EQ(argc_mode_, CodeStubAssembler::INTPTR_PARAMETERS);
    return assembler_->UncheckedCast<IntPtrT>(argc_);
  }

  typedef std::function<void(Node* arg)> ForEachBodyFunction;

  // Iteration doesn't include the receiver. |first| and |last| are zero-based.
  void ForEach(const ForEachBodyFunction& body, Node* first = nullptr,
               Node* last = nullptr,
               CodeStubAssembler::ParameterMode mode =
                   CodeStubAssembler::INTPTR_PARAMETERS) {
    CodeStubAssembler::VariableList list(0, assembler_->zone());
    ForEach(list, body, first, last);
  }

  // Iteration doesn't include the receiver. |first| and |last| are zero-based.
  void ForEach(const CodeStubAssembler::VariableList& vars,
               const ForEachBodyFunction& body, Node* first = nullptr,
               Node* last = nullptr,
               CodeStubAssembler::ParameterMode mode =
                   CodeStubAssembler::INTPTR_PARAMETERS);

  void PopAndReturn(Node* value);

 private:
  Node* GetArguments();

  CodeStubAssembler* assembler_;
  CodeStubAssembler::ParameterMode argc_mode_;
  ReceiverMode receiver_mode_;
  Node* argc_;
  TobiNode<RawPtr<Object>> arguments_;
  Node* fp_;
};

class ToDirectStringAssembler : public CodeStubAssembler {
 private:
  enum StringPointerKind { PTR_TO_DATA, PTR_TO_STRING };

 public:
  enum Flag {
    kDontUnpackSlicedStrings = 1 << 0,
  };
  typedef base::Flags<Flag> Flags;

  ToDirectStringAssembler(compiler::CodeAssemblerState* state, Node* string,
                          Flags flags = Flags());

  // Converts flat cons, thin, and sliced strings and returns the direct
  // string. The result can be either a sequential or external string.
  // Jumps to if_bailout if the string if the string is indirect and cannot
  // be unpacked.
  TobiNode<String> TryToDirect(Label* if_bailout);

  // Returns a pointer to the beginning of the string data.
  // Jumps to if_bailout if the external string cannot be unpacked.
  Node* PointerToData(Label* if_bailout) {
    return TryToSequential(PTR_TO_DATA, if_bailout);
  }

  // Returns a pointer that, offset-wise, looks like a String.
  // Jumps to if_bailout if the external string cannot be unpacked.
  Node* PointerToString(Label* if_bailout) {
    return TryToSequential(PTR_TO_STRING, if_bailout);
  }

  Node* string() { return var_string_.value(); }
  Node* instance_type() { return var_instance_type_.value(); }
  TobiNode<IntPtrT> offset() {
    return UncheckedCast<IntPtrT>(var_offset_.value());
  }
  Node* is_external() { return var_is_external_.value(); }

 private:
  Node* TryToSequential(StringPointerKind ptr_kind, Label* if_bailout);

  Variable var_string_;
  Variable var_instance_type_;
  Variable var_offset_;
  Variable var_is_external_;

  const Flags flags_;
};


DEFINE_OPERATORS_FOR_FLAGS(CodeStubAssembler::AllocationFlags);

}  // namespace internal
}  // namespace v8
#endif  // V8_CODE_STUB_ASSEMBLER_H_
