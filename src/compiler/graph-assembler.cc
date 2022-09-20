// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/graph-assembler.h"

#include "src/base/container-utils.h"
#include "src/codegen/callable.h"
#include "src/codegen/tnode.h"
#include "src/common/globals.h"
#include "src/compiler/access-builder.h"
#include "src/compiler/common-operator.h"
#include "src/compiler/graph-reducer.h"
#include "src/compiler/linkage.h"
#include "src/compiler/type-cache.h"
// For TNode types.
#include "src/objects/elements-kind.h"
#include "src/objects/heap-number.h"
#include "src/objects/js-array-buffer.h"
#include "src/objects/oddball.h"
#include "src/objects/string.h"

namespace v8 {
namespace internal {
namespace compiler {

class V8_NODISCARD GraphAssembler::BlockInlineReduction {
 public:
  explicit BlockInlineReduction(GraphAssembler* gasm) : gasm_(gasm) {
    DCHECK(!gasm_->inline_reductions_blocked_);
    gasm_->inline_reductions_blocked_ = true;
  }
  ~BlockInlineReduction() {
    DCHECK(gasm_->inline_reductions_blocked_);
    gasm_->inline_reductions_blocked_ = false;
  }

 private:
  GraphAssembler* gasm_;
};

GraphAssembler::GraphAssembler(
    MachineGraph* mcgraph, Zone* zone, BranchSemantics default_branch_semantics,
    base::Optional<NodeChangedCallback> node_changed_callback,
    bool mark_loop_exits)
    : temp_zone_(zone),
      mcgraph_(mcgraph),
      default_branch_semantics_(default_branch_semantics),
      effect_(nullptr),
      control_(nullptr),
      node_changed_callback_(node_changed_callback),
      inline_reducers_(zone),
      inline_reductions_blocked_(false),
      loop_headers_(zone),
      mark_loop_exits_(mark_loop_exits) {
  DCHECK_NE(default_branch_semantics_, BranchSemantics::kUnspecified);
}

GraphAssembler::~GraphAssembler() { DCHECK_EQ(loop_nesting_level_, 0); }

Node* GraphAssembler::IntPtrConstant(intptr_t value) {
  return AddClonedNode(mcgraph()->IntPtrConstant(value));
}

TNode<UintPtrT> GraphAssembler::UintPtrConstant(uintptr_t value) {
  return TNode<UintPtrT>::UncheckedCast(mcgraph()->UintPtrConstant(value));
}

Node* GraphAssembler::Int32Constant(int32_t value) {
  return AddClonedNode(mcgraph()->Int32Constant(value));
}

TNode<Uint32T> GraphAssembler::Uint32Constant(uint32_t value) {
  return TNode<Uint32T>::UncheckedCast(mcgraph()->Uint32Constant(value));
}

Node* GraphAssembler::Int64Constant(int64_t value) {
  return AddClonedNode(mcgraph()->Int64Constant(value));
}

Node* GraphAssembler::Uint64Constant(uint64_t value) {
  return AddClonedNode(mcgraph()->Uint64Constant(value));
}

Node* GraphAssembler::UniqueIntPtrConstant(intptr_t value) {
  return AddNode(graph()->NewNode(
      machine()->Is64()
          ? common()->Int64Constant(value)
          : common()->Int32Constant(static_cast<int32_t>(value))));
}

Node* JSGraphAssembler::SmiConstant(int32_t value) {
  return AddClonedNode(jsgraph()->SmiConstant(value));
}

Node* GraphAssembler::Float64Constant(double value) {
  return AddClonedNode(mcgraph()->Float64Constant(value));
}

TNode<HeapObject> JSGraphAssembler::HeapConstant(Handle<HeapObject> object) {
  return TNode<HeapObject>::UncheckedCast(
      AddClonedNode(jsgraph()->HeapConstant(object)));
}

TNode<Object> JSGraphAssembler::Constant(const ObjectRef& ref) {
  return TNode<Object>::UncheckedCast(AddClonedNode(jsgraph()->Constant(ref)));
}

TNode<Number> JSGraphAssembler::NumberConstant(double value) {
  return TNode<Number>::UncheckedCast(
      AddClonedNode(jsgraph()->Constant(value)));
}

Node* GraphAssembler::ExternalConstant(ExternalReference ref) {
  return AddClonedNode(mcgraph()->ExternalConstant(ref));
}

Node* GraphAssembler::Parameter(int index) {
  return AddNode(
      graph()->NewNode(common()->Parameter(index), graph()->start()));
}

Node* JSGraphAssembler::CEntryStubConstant(int result_size) {
  return AddClonedNode(jsgraph()->CEntryStubConstant(result_size));
}

Node* GraphAssembler::LoadFramePointer() {
  return AddNode(graph()->NewNode(machine()->LoadFramePointer()));
}

Node* GraphAssembler::LoadHeapNumberValue(Node* heap_number) {
  return Load(MachineType::Float64(), heap_number,
              IntPtrConstant(HeapNumber::kValueOffset - kHeapObjectTag));
}

#define SINGLETON_CONST_DEF(Name, Type)              \
  TNode<Type> JSGraphAssembler::Name##Constant() {   \
    return TNode<Type>::UncheckedCast(               \
        AddClonedNode(jsgraph()->Name##Constant())); \
  }
JSGRAPH_SINGLETON_CONSTANT_LIST(SINGLETON_CONST_DEF)
#undef SINGLETON_CONST_DEF

#define SINGLETON_CONST_TEST_DEF(Name, ...)                        \
  TNode<Boolean> JSGraphAssembler::Is##Name(TNode<Object> value) { \
    return TNode<Boolean>::UncheckedCast(                          \
        ReferenceEqual(value, Name##Constant()));                  \
  }
JSGRAPH_SINGLETON_CONSTANT_LIST(SINGLETON_CONST_TEST_DEF)
#undef SINGLETON_CONST_TEST_DEF

#define PURE_UNOP_DEF(Name)                                     \
  Node* GraphAssembler::Name(Node* input) {                     \
    return AddNode(graph()->NewNode(machine()->Name(), input)); \
  }
PURE_ASSEMBLER_MACH_UNOP_LIST(PURE_UNOP_DEF)
#undef PURE_UNOP_DEF

#define PURE_BINOP_DEF(Name)                                          \
  Node* GraphAssembler::Name(Node* left, Node* right) {               \
    return AddNode(graph()->NewNode(machine()->Name(), left, right)); \
  }
#define PURE_BINOP_DEF_TNODE(Name, Result, Left, Right)                       \
  TNode<Result> GraphAssembler::Name(SloppyTNode<Left> left,                  \
                                     SloppyTNode<Right> right) {              \
    return AddNode<Result>(graph()->NewNode(machine()->Name(), left, right)); \
  }
PURE_ASSEMBLER_MACH_BINOP_LIST(PURE_BINOP_DEF, PURE_BINOP_DEF_TNODE)
#undef PURE_BINOP_DEF
#undef PURE_BINOP_DEF_TNODE

TNode<BoolT> GraphAssembler::UintPtrLessThanOrEqual(
    SloppyTNode<UintPtrT> left, SloppyTNode<UintPtrT> right) {
  return kSystemPointerSize == 8
             ? Uint64LessThanOrEqual(TNode<Uint64T>::UncheckedCast(left),
                                     TNode<Uint64T>::UncheckedCast(right))
             : Uint32LessThanOrEqual(TNode<Uint32T>::UncheckedCast(left),
                                     TNode<Uint32T>::UncheckedCast(right));
}

TNode<UintPtrT> GraphAssembler::UintPtrAdd(TNode<UintPtrT> left,
                                           TNode<UintPtrT> right) {
  return kSystemPointerSize == 8
             ? TNode<UintPtrT>::UncheckedCast(Int64Add(left, right))
             : TNode<UintPtrT>::UncheckedCast(Int32Add(left, right));
}
TNode<UintPtrT> GraphAssembler::UintPtrSub(TNode<UintPtrT> left,
                                           TNode<UintPtrT> right) {
  return kSystemPointerSize == 8
             ? TNode<UintPtrT>::UncheckedCast(Int64Sub(left, right))
             : TNode<UintPtrT>::UncheckedCast(Int32Sub(left, right));
}

TNode<UintPtrT> GraphAssembler::UintPtrDiv(TNode<UintPtrT> left,
                                           TNode<UintPtrT> right) {
  return kSystemPointerSize == 8
             ? TNode<UintPtrT>::UncheckedCast(Uint64Div(left, right))
             : TNode<UintPtrT>::UncheckedCast(Uint32Div(left, right));
}

#if 0
#if 0
TNode<Int32T> GraphAssembler::TruncateIntPtrToInt32(TNode<IntPtrT> value) {
  if(Is64()) {
    return TruncateInt64ToInt32(value);
  }
  return TNode<Int32T>::UncheckedCast(value);
}

TNode<BoolT> GraphAssembler::TaggedIsSmi(TNode<MaybeObject> maybe_object) {
  static_assert(kSmiTagMask < kMaxUInt32);
  return Word32Equal(
    Word32And(TruncateIntPtrToInt32(BitcastTaggedToWordForTagAndSmiBits(maybe_object)),
    Int32Constant(kSmiTagMask)), Int32Constant(0));
}
#endif

TNode<UintPtrT> GraphAssembler::ChangeUintPtrNumberToUintPtr(
    TNode<TaggedT> uintptr_number) {
  if (Is64()) {
    return TNode<UintPtrT>::UncheckedCast(ChangeTaggedToInt64(uintptr_number));
  } else {
    return TNode<UintPtrT>::UncheckedCast(ChangeTaggedToUint32(uintptr_number));
  }
#if 0
  return MachineSelectIf<UintPtrT>(TaggedIsSmi(uintptr_number))
    .Then([&]() {
      TNode<IntPtrT> raw_bits = BitcastTaggedToWordForTagAndSmiBits(uintptr_number);
      if(COMPRESS_POINTERS_BOOL) {
        // Clear the upper half using sign-extension.
        raw_bits = ChangeInt32ToIntPtr(TruncateIntPtrToInt32(raw_bits));
      }
      return Signed(WordSarShiftOutZeros(raw_bits, SmiShiftBitsConstant()));
    })
    .Else([&]() {
      TNode<Float64T> valueDouble = ;
      return ChangeFloat64ToUintPtr(valueDouble);

    }).Value();
#endif
}

TNode<Int64T> GraphAssembler::ChangeTaggedToInt64(TNode<TaggedT> tagged) {
  return AddNode<Int64T>(
      graph()->NewNode(simplified()->ChangeTaggedToInt64(), tagged));
}

TNode<Uint32T> GraphAssembler::ChangeTaggedToUint32(TNode<TaggedT> tagged) {
  return AddNode<Uint32T>(
      graph()->NewNode(simplified()->ChangeTaggedToUint32(), tagged));
}
#endif

#define CHECKED_BINOP_DEF(Name)                                       \
  Node* GraphAssembler::Name(Node* left, Node* right) {               \
    return AddNode(                                                   \
        graph()->NewNode(machine()->Name(), left, right, control())); \
  }
CHECKED_ASSEMBLER_MACH_BINOP_LIST(CHECKED_BINOP_DEF)
#undef CHECKED_BINOP_DEF

Node* GraphAssembler::IntPtrEqual(Node* left, Node* right) {
  return WordEqual(left, right);
}

Node* GraphAssembler::TaggedEqual(Node* left, Node* right) {
  if (COMPRESS_POINTERS_BOOL) {
    return Word32Equal(left, right);
  } else {
    return WordEqual(left, right);
  }
}

Node* GraphAssembler::SmiSub(Node* left, Node* right) {
  if (COMPRESS_POINTERS_BOOL) {
    return Int32Sub(left, right);
  } else {
    return IntSub(left, right);
  }
}

Node* GraphAssembler::SmiLessThan(Node* left, Node* right) {
  if (COMPRESS_POINTERS_BOOL) {
    return Int32LessThan(left, right);
  } else {
    return IntLessThan(left, right);
  }
}

Node* GraphAssembler::Float64RoundDown(Node* value) {
  CHECK(machine()->Float64RoundDown().IsSupported());
  return AddNode(graph()->NewNode(machine()->Float64RoundDown().op(), value));
}

Node* GraphAssembler::Float64RoundTruncate(Node* value) {
  CHECK(machine()->Float64RoundTruncate().IsSupported());
  return AddNode(
      graph()->NewNode(machine()->Float64RoundTruncate().op(), value));
}

Node* GraphAssembler::TruncateFloat64ToInt64(Node* value, TruncateKind kind) {
  return AddNode(
      graph()->NewNode(machine()->TruncateFloat64ToInt64(kind), value));
}

Node* GraphAssembler::Projection(int index, Node* value) {
  return AddNode(
      graph()->NewNode(common()->Projection(index), value, control()));
}

Node* JSGraphAssembler::Allocate(AllocationType allocation, Node* size) {
  return AddNode(
      graph()->NewNode(simplified()->AllocateRaw(Type::Any(), allocation), size,
                       effect(), control()));
}

Node* JSGraphAssembler::LoadField(FieldAccess const& access, Node* object) {
  Node* value = AddNode(graph()->NewNode(simplified()->LoadField(access),
                                         object, effect(), control()));
  return value;
}

Node* JSGraphAssembler::LoadElement(ElementAccess const& access, Node* object,
                                    Node* index) {
  Node* value = AddNode(graph()->NewNode(simplified()->LoadElement(access),
                                         object, index, effect(), control()));
  return value;
}

Node* JSGraphAssembler::StoreField(FieldAccess const& access, Node* object,
                                   Node* value) {
  return AddNode(graph()->NewNode(simplified()->StoreField(access), object,
                                  value, effect(), control()));
}

#ifdef V8_MAP_PACKING
TNode<Map> GraphAssembler::UnpackMapWord(Node* map_word) {
  map_word = BitcastTaggedToWordForTagAndSmiBits(map_word);
  // TODO(wenyuzhao): Clear header metadata.
  Node* map = WordXor(map_word, IntPtrConstant(Internals::kMapWordXorMask));
  return TNode<Map>::UncheckedCast(BitcastWordToTagged(map));
}

Node* GraphAssembler::PackMapWord(TNode<Map> map) {
  Node* map_word = BitcastTaggedToWordForTagAndSmiBits(map);
  Node* packed = WordXor(map_word, IntPtrConstant(Internals::kMapWordXorMask));
  return BitcastWordToTaggedSigned(packed);
}
#endif

TNode<Map> GraphAssembler::LoadMap(Node* object) {
  Node* map_word = Load(MachineType::TaggedPointer(), object,
                        HeapObject::kMapOffset - kHeapObjectTag);
#ifdef V8_MAP_PACKING
  return UnpackMapWord(map_word);
#else
  return TNode<Map>::UncheckedCast(map_word);
#endif
}

Node* JSGraphAssembler::StoreElement(ElementAccess const& access, Node* object,
                                     Node* index, Node* value) {
  return AddNode(graph()->NewNode(simplified()->StoreElement(access), object,
                                  index, value, effect(), control()));
}

void JSGraphAssembler::TransitionAndStoreElement(MapRef double_map,
                                                 MapRef fast_map,
                                                 TNode<HeapObject> object,
                                                 TNode<Number> index,
                                                 TNode<Object> value) {
  AddNode(graph()->NewNode(simplified()->TransitionAndStoreElement(
                               double_map.object(), fast_map.object()),
                           object, index, value, effect(), control()));
}

TNode<Number> JSGraphAssembler::StringLength(TNode<String> string) {
  return AddNode<Number>(
      graph()->NewNode(simplified()->StringLength(), string));
}

TNode<Boolean> JSGraphAssembler::ReferenceEqual(TNode<Object> lhs,
                                                TNode<Object> rhs) {
  return AddNode<Boolean>(
      graph()->NewNode(simplified()->ReferenceEqual(), lhs, rhs));
}

TNode<Boolean> JSGraphAssembler::NumberEqual(TNode<Number> lhs,
                                             TNode<Number> rhs) {
  return AddNode<Boolean>(
      graph()->NewNode(simplified()->NumberEqual(), lhs, rhs));
}

TNode<Number> JSGraphAssembler::NumberMin(TNode<Number> lhs,
                                          TNode<Number> rhs) {
  return AddNode<Number>(graph()->NewNode(simplified()->NumberMin(), lhs, rhs));
}

TNode<Number> JSGraphAssembler::NumberMax(TNode<Number> lhs,
                                          TNode<Number> rhs) {
  return AddNode<Number>(graph()->NewNode(simplified()->NumberMax(), lhs, rhs));
}

TNode<Number> JSGraphAssembler::NumberAdd(TNode<Number> lhs,
                                          TNode<Number> rhs) {
  return AddNode<Number>(graph()->NewNode(simplified()->NumberAdd(), lhs, rhs));
}

TNode<Number> JSGraphAssembler::NumberSubtract(TNode<Number> lhs,
                                               TNode<Number> rhs) {
  return AddNode<Number>(
      graph()->NewNode(simplified()->NumberSubtract(), lhs, rhs));
}

TNode<Number> JSGraphAssembler::NumberDivide(TNode<Number> lhs,
                                             TNode<Number> rhs) {
  return AddNode<Number>(
      graph()->NewNode(simplified()->NumberDivide(), lhs, rhs));
}

TNode<Number> JSGraphAssembler::NumberFloor(TNode<Number> value) {
  return AddNode<Number>(graph()->NewNode(simplified()->NumberFloor(), value));
}

TNode<Boolean> JSGraphAssembler::NumberLessThan(TNode<Number> lhs,
                                                TNode<Number> rhs) {
  return AddNode<Boolean>(
      graph()->NewNode(simplified()->NumberLessThan(), lhs, rhs));
}

TNode<Boolean> JSGraphAssembler::NumberLessThanOrEqual(TNode<Number> lhs,
                                                       TNode<Number> rhs) {
  return AddNode<Boolean>(
      graph()->NewNode(simplified()->NumberLessThanOrEqual(), lhs, rhs));
}

TNode<String> JSGraphAssembler::StringSubstring(TNode<String> string,
                                                TNode<Number> from,
                                                TNode<Number> to) {
  return AddNode<String>(graph()->NewNode(
      simplified()->StringSubstring(), string, from, to, effect(), control()));
}

TNode<Boolean> JSGraphAssembler::ObjectIsCallable(TNode<Object> value) {
  return AddNode<Boolean>(
      graph()->NewNode(simplified()->ObjectIsCallable(), value));
}

TNode<Boolean> JSGraphAssembler::ObjectIsUndetectable(TNode<Object> value) {
  return AddNode<Boolean>(
      graph()->NewNode(simplified()->ObjectIsUndetectable(), value));
}

Node* JSGraphAssembler::CheckIf(Node* cond, DeoptimizeReason reason) {
  return AddNode(graph()->NewNode(simplified()->CheckIf(reason), cond, effect(),
                                  control()));
}

TNode<Boolean> JSGraphAssembler::NumberIsFloat64Hole(TNode<Number> value) {
  return AddNode<Boolean>(
      graph()->NewNode(simplified()->NumberIsFloat64Hole(), value));
}

TNode<Boolean> JSGraphAssembler::ToBoolean(TNode<Object> value) {
  return AddNode<Boolean>(graph()->NewNode(simplified()->ToBoolean(), value));
}

TNode<Object> JSGraphAssembler::ConvertTaggedHoleToUndefined(
    TNode<Object> value) {
  return AddNode<Object>(
      graph()->NewNode(simplified()->ConvertTaggedHoleToUndefined(), value));
}

TNode<FixedArrayBase> JSGraphAssembler::MaybeGrowFastElements(
    ElementsKind kind, const FeedbackSource& feedback, TNode<JSArray> array,
    TNode<FixedArrayBase> elements, TNode<Number> new_length,
    TNode<Number> old_length) {
  GrowFastElementsMode mode = IsDoubleElementsKind(kind)
                                  ? GrowFastElementsMode::kDoubleElements
                                  : GrowFastElementsMode::kSmiOrObjectElements;
  return AddNode<FixedArrayBase>(graph()->NewNode(
      simplified()->MaybeGrowFastElements(mode, feedback), array, elements,
      new_length, old_length, effect(), control()));
}

Node* JSGraphAssembler::StringCharCodeAt(TNode<String> string,
                                         TNode<Number> position) {
  return AddNode(graph()->NewNode(simplified()->StringCharCodeAt(), string,
                                  position, effect(), control()));
}

class ArrayBufferViewAccessBuilder {
 public:
  explicit ArrayBufferViewAccessBuilder(JSGraphAssembler* assembler,
                                        InstanceType instance_type,
                                        std::vector<ElementsKind> candidates)
      : assembler_(assembler),
        instance_type_(instance_type),
        candidates_(std::move(candidates)) {
    DCHECK_NOT_NULL(assembler_);
    DCHECK_EQ(instance_type_ == JS_DATA_VIEW_TYPE, candidates_.empty());
  }

  //  bool has_non_rab_gsab() const {
  //    const size_t rab_gsab_count =
  //        base::count_if(candidates_, IsRabGsabTypedArrayElementsKind);
  //    return rab_gsab_count < candidates_.size();
  //  }
  //
  //  bool all_candidates_same_size() const {
  //    return std::all_of(candidates_.begin(), candidates_.end(), [&](auto e) {
  //      return ElementsKindToByteSize(e) ==
  //             ElementsKindToByteSize(candidates_[0]);
  //    });
  //  }

  enum Tristate {
    No,
    Yes,
    Maybe,
  };

  //  Tristate is_resizeable() const { UNIMPLEMENTED(); }

  //  Tristate is_length_tracking() const {
  //    if (instance_type_ == JS_DATA_VIEW_TYPE) return Maybe;
  //    for (auto c : candidates_) {
  //      if (IsRabGsabTypedArrayElementsKind(c)) return Maybe;
  //    }
  //    return No;
  //  }
  //  Tristate is_backed_by_rab() const {
  //    if (instance_type_ == JS_DATA_VIEW_TYPE) return Maybe;
  //    for (auto c : candidates_) {
  //      if (IsRabGsabTypedArrayElementsKind(c)) return Maybe;
  //    }
  //    return No;
  //  }

  TNode<UintPtrT> BuildLength(TNode<JSArrayBufferView> typed_array,
                              TNode<Context> context) {
    auto& a = *assembler_;

    TNode<Word32T> bitfield = a.EnterMachineGraph<Word32T>(
        a.LoadField<Word32T>(AccessBuilder::ForJSArrayBufferViewBitField(),
                             typed_array),
        UseInfo::TruncatingWord32());
    TNode<Word32T> length_tracking_bit = a.Word32And(
        bitfield, a.Uint32Constant(JSArrayBufferView::kIsLengthTracking));

    // Load the underlying buffer.
    TNode<HeapObject> array_buffer = a.LoadField<HeapObject>(
        AccessBuilder::ForJSArrayBufferViewBuffer(), typed_array);
    TNode<Word32T> backed_by_rab_bit = a.Word32And(
        bitfield, a.Uint32Constant(JSArrayBufferView::kIsBackedByRab));

    // LENGTH ONLY
    TNode<Map> typed_array_map = a.LoadField<Map>(
        AccessBuilder::ForMap(WriteBarrierKind::kNoWriteBarrier), typed_array);
    TNode<Uint8T> bit_field2 = a.EnterMachineGraph<Uint8T>(
        a.LoadField<Uint8T>(AccessBuilder::ForMapBitField2(), typed_array_map),
        UseInfo::TruncatingWord32());
    TNode<Uint32T> elements_kind = TNode<Uint32T>::UncheckedCast(
        a.Word32Shr(TNode<Word32T>::UncheckedCast(bit_field2),
                    a.Uint32Constant(Map::Bits2::ElementsKindBits::kShift)));
    TNode<UintPtrT> element_size = TNode<UintPtrT>::UncheckedCast(
        a.SelectByteSizeForElementsKind(elements_kind, candidates_));
    // END LENGTH ONLY

    // 1) Normal (backed by AB/SAB) or non-length tracking backed by GSAB (can't
    // go oob once constructed)
    auto GsabFixedOrNormal = [&]() {
      //      byte_lengths_[Case::GsabFixedOrNormal] =
      //      a.MachineLoadField<UintPtrT>(
      //          AccessBuilder::ForJSArrayBufferViewByteLength(), typed_array,
      //          UseInfo::Word());
      return a.MachineLoadField<UintPtrT>(
          AccessBuilder::ForJSTypedArrayLength(), typed_array, UseInfo::Word());
    };

    // 2) Fixed length backed by RAB (can go oob once constructed)
    auto RabFixed = [&]() {
      TNode<UintPtrT> unchecked_byte_length =
          a.MachineLoadField<UintPtrT>(  // 3
              AccessBuilder::ForJSArrayBufferViewByteLength(), typed_array,
              UseInfo::Word());
      TNode<UintPtrT> underlying_byte_length =
          a.MachineLoadField<UintPtrT>(  // 10
              AccessBuilder::ForJSArrayBufferByteLength(), array_buffer,
              UseInfo::Word());
      TNode<UintPtrT> byte_offset = a.MachineLoadField<UintPtrT>(  // 8
          AccessBuilder::ForJSArrayBufferViewByteOffset(), typed_array,
          UseInfo::Word());
      // (3 <= (10 - 8)) ? 3 : 0
      TNode<UintPtrT> byte_length =
          a
              .MachineSelectIf<UintPtrT>(a.UintPtrLessThanOrEqual(
                  a.UintPtrAdd(byte_offset, unchecked_byte_length),
                  underlying_byte_length))
              .Then([&]() { return unchecked_byte_length; })
              .Else([&]() { return a.UintPtrConstant(0); })
              .Value();
      return a.UintPtrDiv(byte_length, element_size);
    };

    // 3) Length-tracking backed by RAB (JSArrayBuffer stores the length)
    auto RabTracking = [&]() {
      TNode<UintPtrT> byte_length = a.MachineLoadField<UintPtrT>(
          AccessBuilder::ForJSArrayBufferByteLength(), array_buffer,
          UseInfo::Word());

      // TODO: CHECK IF THIS IS CORRECT THAT THE OFFSET IS NOT PROCESSED FOR
      // byte length
      TNode<UintPtrT> byte_offset = a.MachineLoadField<UintPtrT>(
          AccessBuilder::ForJSArrayBufferViewByteOffset(), typed_array,
          UseInfo::Word());

      return a
          .MachineSelectIf<UintPtrT>(
              a.UintPtrLessThanOrEqual(byte_offset, byte_length))
          .Then([&]() {
            // length = floor((byte_length - byte_offset) / element_size)
            return a.UintPtrDiv(a.UintPtrSub(byte_length, byte_offset),
                                element_size);
          })
          .Else([&]() { return a.UintPtrConstant(0); })
          .ExpectTrue()
          .Value();
    };

    // 4) Length-tracking backed by GSAB (BackingStore stores the length)
    auto GsabTracking = [&]() {
      TNode<Number> temp = TNode<Number>::UncheckedCast(a.TypeGuard(
          TypeCache::Get()->kJSArrayBufferViewByteLengthType,
          a.JSCallRuntime1(Runtime::kGrowableSharedArrayBufferByteLength,
                           array_buffer, context, base::nullopt,
                           Operator::kNoWrite)));
      TNode<UintPtrT> byte_length =
          a.EnterMachineGraph<UintPtrT>(temp, UseInfo::Word());

      TNode<UintPtrT> byte_offset = a.MachineLoadField<UintPtrT>(
          AccessBuilder::ForJSArrayBufferViewByteOffset(), typed_array,
          UseInfo::Word());

      return a.UintPtrDiv(a.UintPtrSub(byte_length, byte_offset), element_size);
    };

    return a
        .MachineSelectIf<UintPtrT>(
            TNode<BoolT>::UncheckedCast(length_tracking_bit))
        .Then([&]() {
          return a
              .MachineSelectIf<UintPtrT>(
                  TNode<BoolT>::UncheckedCast(backed_by_rab_bit))
              .Then(RabTracking)
              .Else(GsabTracking)
              .Value();
        })
        .Else([&]() {
          return a
              .MachineSelectIf<UintPtrT>(
                  TNode<BoolT>::UncheckedCast(backed_by_rab_bit))
              .Then(RabFixed)
              .Else(GsabFixedOrNormal)
              .Value();
        })
        .Value();
  }

  TNode<UintPtrT> BuildByteLength(TNode<JSArrayBufferView> typed_array,
                                  TNode<Context> context) {
    auto& a = *assembler_;

    TNode<Word32T> bitfield = a.EnterMachineGraph<Word32T>(
        a.LoadField<Word32T>(AccessBuilder::ForJSArrayBufferViewBitField(),
                             typed_array),
        UseInfo::TruncatingWord32());
    TNode<Word32T> length_tracking_bit = a.Word32And(
        bitfield, a.Uint32Constant(JSArrayBufferView::kIsLengthTracking));

    // Load the underlying buffer.
    TNode<HeapObject> array_buffer = a.LoadField<HeapObject>(
        AccessBuilder::ForJSArrayBufferViewBuffer(), typed_array);
    TNode<Word32T> backed_by_rab_bit = a.Word32And(
        bitfield, a.Uint32Constant(JSArrayBufferView::kIsBackedByRab));

    // 1) Normal (backed by AB/SAB) or non-length tracking backed by GSAB (can't
    // go oob once constructed)
    auto GsabFixedOrNormal = [&]() {
      return a.MachineLoadField<UintPtrT>(
          AccessBuilder::ForJSArrayBufferViewByteLength(), typed_array,
          UseInfo::Word());
    };

    // 2) Fixed length backed by RAB (can go oob once constructed)
    auto RabFixed = [&]() {
      TNode<UintPtrT> unchecked_byte_length = a.MachineLoadField<UintPtrT>(
          AccessBuilder::ForJSArrayBufferViewByteLength(), typed_array,
          UseInfo::Word());
      TNode<UintPtrT> underlying_byte_length = a.MachineLoadField<UintPtrT>(
          AccessBuilder::ForJSArrayBufferByteLength(), array_buffer,
          UseInfo::Word());

      return a
          .MachineSelectIf<UintPtrT>(a.UintPtrLessThanOrEqual(
              unchecked_byte_length, underlying_byte_length))
          .Then([&]() { return unchecked_byte_length; })
          .Else([&]() { return a.UintPtrConstant(0); })
          .Value();
    };

    // 3) Length-tracking backed by RAB (JSArrayBuffer stores the length)
    auto RabTracking = [&]() {
      return a.MachineLoadField<UintPtrT>(
          AccessBuilder::ForJSArrayBufferByteLength(), array_buffer,
          UseInfo::Word());
    };

    // 4) Length-tracking backed by GSAB (BackingStore stores the length)
    auto GsabTracking = [&]() {
      TNode<Number> temp = TNode<Number>::UncheckedCast(a.TypeGuard(
          TypeCache::Get()->kJSArrayBufferViewByteLengthType,
          a.JSCallRuntime1(Runtime::kGrowableSharedArrayBufferByteLength,
                           array_buffer, context, base::nullopt,
                           Operator::kNoWrite)));
      return a.EnterMachineGraph<UintPtrT>(temp, UseInfo::Word());
    };

    return a
        .MachineSelectIf<UintPtrT>(
            TNode<BoolT>::UncheckedCast(length_tracking_bit))
        .Then([&]() {
          return a
              .MachineSelectIf<UintPtrT>(
                  TNode<BoolT>::UncheckedCast(backed_by_rab_bit))
              .Then(RabTracking)
              .Else(GsabTracking)
              .Value();
        })
        .Else([&]() {
          return a
              .MachineSelectIf<UintPtrT>(
                  TNode<BoolT>::UncheckedCast(backed_by_rab_bit))
              .Then(RabFixed)
              .Else(GsabFixedOrNormal)
              .Value();
        })
        .Value();
  }

 private:
  JSGraphAssembler* assembler_;
  InstanceType instance_type_;
  std::vector<ElementsKind> candidates_;
};

TNode<Number> JSGraphAssembler::ArrayBufferViewByteLength(
    TNode<JSArrayBufferView> array_buffer_view, InstanceType instance_type,
    std::vector<ElementsKind> elements_kinds, TNode<Context> context) {
  ArrayBufferViewAccessBuilder builder(this, instance_type,
                                       std::move(elements_kinds));

  return ExitMachineGraph<Number>(
      builder.BuildByteLength(array_buffer_view, context),
      MachineRepresentation::kWord64, Type::Number());
}

TNode<Number> JSGraphAssembler::TypedArrayLength(
    TNode<JSTypedArray> typed_array, std::vector<ElementsKind> elements_kinds,
    TNode<Context> context) {
  if (!elements_kinds.empty()) {
    ArrayBufferViewAccessBuilder builder(
        this, InstanceType::JS_TYPED_ARRAY_TYPE, elements_kinds);

    return ExitMachineGraph<Number>(builder.BuildLength(typed_array, context),
                                    MachineRepresentation::kWord64,
                                    TypeCache::Get()->kJSTypedArrayLengthType);
  }

  CHECK_EQ(true, false);
  TNode<Number> element_size;
  TNode<Uint32T> elements_kind;

  //  if (!all_of_same_size || contains_non_rab_gsab_elements_kinds) {
  TNode<Map> typed_array_map = LoadField<Map>(
      AccessBuilder::ForMap(WriteBarrierKind::kNoWriteBarrier), typed_array);
  TNode<Uint8T> bit_field2 = EnterMachineGraph<Uint8T>(
      LoadField<Uint8T>(AccessBuilder::ForMapBitField2(), typed_array_map),
      UseInfo::TruncatingWord32());
  elements_kind = TNode<Uint32T>::UncheckedCast(
      Word32Shr(TNode<Word32T>::UncheckedCast(bit_field2),
                Uint32Constant(Map::Bits2::ElementsKindBits::kShift)));
  //  }

  // If all elements kinds have the same byte size anyway, we just use it.
  //  if (all_of_same_size) {
  //    element_size =
  //    NumberConstant(ElementsKindToByteSize(elements_kinds[0]));
  //  } else {
  // Otherwise we generate runtime code to compute it.
  DCHECK_NE(static_cast<Node*>(elements_kind), nullptr);
  element_size = ExitMachineGraph<Number>(
      SelectByteSizeForElementsKind(elements_kind, elements_kinds),
      MachineRepresentation::kWord32, Type::Unsigned32());
  //  }

  TNode<Word32T> bitfield = EnterMachineGraph<Word32T>(
      LoadField<Word32T>(AccessBuilder::ForJSArrayBufferViewBitField(),
                         typed_array),
      UseInfo::TruncatingWord32());
  TNode<Word32T> length_tracking_bit =
      Word32And(bitfield, Uint32Constant(JSArrayBufferView::kIsLengthTracking));
  TNode<Word32T> backed_by_rab_bit =
      Word32And(bitfield, Uint32Constant(JSArrayBufferView::kIsBackedByRab));

  // Load the underlying buffer.
  TNode<HeapObject> array_buffer = LoadField<HeapObject>(
      AccessBuilder::ForJSArrayBufferViewBuffer(), typed_array);
  //    DCHECK_EQ(is_backed_by_rab(), Maybe);
  TNode<Number> byte_offset = LoadField<Number>(
      AccessBuilder::ForJSArrayBufferViewByteOffset(), typed_array);

  auto rabFixed = [&]() {
    // 2) Non-length tracking backed by RAB (can go oob once
    // constructed)
    TNode<Number> underlying_byte_length = LoadField<Number>(
        AccessBuilder::ForJSArrayBufferByteLength(), array_buffer);

    TNode<Number> unchecked_byte_length = LoadField<Number>(
        AccessBuilder::ForJSArrayBufferViewByteLength(), typed_array);
    // If byte_length < (byte_offset + view_byte_length), the OOB.
    return SelectIf<Number>(
               NumberLessThan(underlying_byte_length,
                              NumberAdd(byte_offset, unchecked_byte_length)))
        .Then([&]() { return NumberConstant(0); })
        .Else([&]() {
          // Load the length (byte_length * element_size).
          return LoadField<Number>(AccessBuilder::ForJSTypedArrayLength(),
                                   typed_array);
        })
        .Value();
  };
  auto rabTracking = [&]() {
    // 3) Length-tracking backed by RAB (JSArrayBuffer
    // stores the length)
    TNode<Number> byte_length = LoadField<Number>(
        AccessBuilder::ForJSArrayBufferByteLength(), array_buffer);

    // Check that {offset} <= {byte_length}, otherwise return 0.
    return SelectIf<Number>(NumberLessThanOrEqual(byte_offset, byte_length))
        .Then([&]() {
          // length = floor((byte_length - byte_offset) /
          // element_size).
          return NumberFloor(NumberDivide(
              NumberSubtract(byte_length, byte_offset), element_size));
        })
        .Else([&]() { return NumberConstant(0); })
        .ExpectTrue()
        .Value();
  };

  auto gsabTracking = [&]() {
    // 4) Length-tracking backed by GSAB (BackingStore
    // stores the length)
    TNode<Number> byte_length = TNode<Number>::UncheckedCast(
        TypeGuard(Type::Number(),
                  JSCallRuntime1(Runtime::kGrowableSharedArrayBufferByteLength,
                                 array_buffer, context, base::nullopt,
                                 Operator::kNoWrite)));
    // We don't need to check for {offset} <= {byte_length} here,
    // because TA constructor would throw if this happend and
    // {byte_length} can never shrink for GSABs.
    return NumberFloor(
        NumberDivide(NumberSubtract(byte_length, byte_offset), element_size));
  };

  auto GsabFixedOrNormal = [&]() {
    // 1) Normal (backed by AB/SAB) or non-length tracking
    // backed by GSAB (can't go oob once constructed)
    TNode<Number> unchecked_byte_length =
        LoadField<Number>(AccessBuilder::ForJSTypedArrayLength(), typed_array);

    return unchecked_byte_length;
  };

  TNode<Number> length =
      MachineSelectIf<Number>(TNode<BoolT>::UncheckedCast(length_tracking_bit))
          .Then([&]() {
            return MachineSelectIf<Number>(
                       TNode<BoolT>::UncheckedCast(backed_by_rab_bit))
                .Then(rabTracking)
                .Else(gsabTracking)
                .Value();
          })
          .Else([&]() {
            return MachineSelectIf<Number>(
                       TNode<BoolT>::UncheckedCast(backed_by_rab_bit))
                .Then(rabFixed)
                .Else(GsabFixedOrNormal)
                .Value();
          })
          .Value();

#if 0
  TNode<Number> length =
        MachineSelectIf<Number>(TNode<BoolT>::UncheckedCast(backed_by_rab_bit))
          .Then([&]() {
               return MachineSelectIf<Number>(
                       TNode<BoolT>::UncheckedCast(length_tracking_bit))
                .Then(rabTracking)
                .Else(rabFixed)
                .Value();
          })
          .Else([&]() {
            return MachineSelectIf<Number>(
                       TNode<BoolT>::UncheckedCast(length_tracking_bit))
                .Then(gsabTracking)
                .Else(GsabFixedOrNormal)
                .Value();
          }).Value();
#endif
  return TypeGuard(TypeCache::Get()->kJSTypedArrayLengthType, length);
}

#if 0
TNode<Number> JSGraphAssembler::TypedArrayLength(
    TNode<JSTypedArray> typed_array, std::vector<ElementsKind> elements_kinds,
    TNode<Context> context) {
  const size_t rab_gsab_count =
      base::count_if(elements_kinds, IsRabGsabTypedArrayElementsKind);

  const bool contains_non_rab_gsab_elements_kinds =
      rab_gsab_count < elements_kinds.size();

  // Load buffer and offset from the typed array.
  TNode<HeapObject> array_buffer = LoadField<HeapObject>(
      AccessBuilder::ForJSArrayBufferViewBuffer(), typed_array);
  TNode<Number> byte_offset = LoadField<Number>(
      AccessBuilder::ForJSArrayBufferViewByteOffset(), typed_array);

  // Load the array buffer bitfield and check the shared bit.
  TNode<Word32T> bitfield = EnterMachineGraph<Word32T>(
      LoadField<Word32T>(AccessBuilder::ForJSArrayBufferBitField(),
                         array_buffer),
      UseInfo::TruncatingWord32());
  TNode<Word32T> shared_bit =
      Word32And(bitfield, Uint32Constant(JSArrayBuffer::kIsShared));
  TNode<BoolT> is_not_gsab = Word32Equal(shared_bit, Uint32Constant(0));

  const bool all_of_same_size =
      std::all_of(elements_kinds.begin(), elements_kinds.end(), [&](auto e) {
        return ElementsKindToByteSize(e) ==
               ElementsKindToByteSize(elements_kinds[0]);
      });

  TNode<Number> element_size;
  TNode<Uint32T> elements_kind;

  // If we have to distinguish elements kinds, we have to load them.
  if (!all_of_same_size || contains_non_rab_gsab_elements_kinds) {
    TNode<Map> typed_array_map = LoadField<Map>(
        AccessBuilder::ForMap(WriteBarrierKind::kNoWriteBarrier), typed_array);
    TNode<Uint8T> bit_field2 = EnterMachineGraph<Uint8T>(
        LoadField<Uint8T>(AccessBuilder::ForMapBitField2(), typed_array_map),
        UseInfo::TruncatingWord32());
    elements_kind = TNode<Uint32T>::UncheckedCast(
        Word32Shr(TNode<Word32T>::UncheckedCast(bit_field2),
                  Uint32Constant(Map::Bits2::ElementsKindBits::kShift)));
  }

  // If all elements kinds have the same byte size anyway, we just use it.
  if (all_of_same_size) {
    element_size = NumberConstant(ElementsKindToByteSize(elements_kinds[0]));
  } else {
    // Otherwise we generate runtime code to compute it.
    DCHECK_NE(static_cast<Node*>(elements_kind), nullptr);
    element_size = ExitMachineGraph<Number>(
        SelectByteSizeForElementsKind(elements_kind, elements_kinds),
        MachineRepresentation::kWord32, Type::Unsigned32());
  }

  auto RabGsabLengthAccessBuilder =
      MachineSelectIf<Number>(is_not_gsab)
          .Then([&]() {  // Case: RAB
            // Load the byte length from the array buffer.
            TNode<Number> byte_length = LoadField<Number>(
                AccessBuilder::ForJSArrayBufferByteLength(), array_buffer);

            // Load the typed array bitfield and check the length tracking bit.
            TNode<Word32T> bitfield = EnterMachineGraph<Word32T>(
                LoadField<Word32T>(
                    AccessBuilder::ForJSArrayBufferViewBitField(), typed_array),
                UseInfo::TruncatingWord32());
            TNode<Word32T> length_tracking_bit = Word32And(
                bitfield,
                Uint32Constant(JSArrayBufferView::kIsLengthTracking));
            TNode<BoolT> is_fixed_length =
                Word32Equal(length_tracking_bit, Uint32Constant(0));

            return MachineSelectIf<Number>(is_fixed_length)
                .Then([&]() {  // Case: Fixed-length RAB
                  TNode<Number> view_byte_length = LoadField<Number>(
                      AccessBuilder::ForJSArrayBufferViewByteLength(),
                      typed_array);
                  // If byte_length < (byte_offset + view_byte_length), the OOB.
                  return SelectIf<Number>(
                             NumberLessThan(
                                 byte_length,
                                 NumberAdd(byte_offset, view_byte_length)))
                      .Then([&]() { return NumberConstant(0); })
                      .Else([&]() {
                        // Load the length (byte_length * element_size).
                        return LoadField<Number>(
                            AccessBuilder::ForJSTypedArrayLength(),
                            typed_array);
                      })
                      .Value();
                })
                .Else([&]() {  // Case: Length-tracking RAB
                  // Check that {offset} <= {byte_length}, otherwise return 0.
                  return SelectIf<Number>(
                             NumberLessThanOrEqual(byte_offset, byte_length))
                      .Then([&]() {
                        // length = floor((byte_length - byte_offset) /
                        // element_size).
                        return NumberFloor(NumberDivide(
                            NumberSubtract(byte_length, byte_offset),
                            element_size));
                      })
                      .Else([&]() { return NumberConstant(0); })
                      .ExpectTrue()
                      .Value();
                })
                .Value();
          })
          .Else([&]() {  // Case: Length-tracking GSAB
            // Note that we don't get here for fixed-length GSABs because they
            // do have the normal ElementsKinds.
            TNode<Number> byte_length = TNode<Number>::UncheckedCast(TypeGuard(
                Type::Number(),
                JSCallRuntime1(Runtime::kGrowableSharedArrayBufferByteLength,
                               array_buffer, context, base::nullopt,
                               Operator::kNoWrite)));
            // We don't need to check for {offset} <= {byte_length} here,
            // because TA constructor would throw if this happend and
            // {byte_length} can never shrink for GSABs.
            return NumberFloor(NumberDivide(
                NumberSubtract(byte_length, byte_offset), element_size));
          });

  TNode<Number> length;
  if (contains_non_rab_gsab_elements_kinds) {
    DCHECK_NE(static_cast<Node*>(elements_kind), nullptr);

    TNode<BoolT> is_not_resizeable = TNode<BoolT>::UncheckedCast(Word32Or(
        Uint32LessThan(elements_kind,
                       Uint32Constant(
                           FIRST_RAB_GSAB_FIXED_TYPED_ARRAY_ELEMENTS_KIND)),
        Uint32LessThan(Uint32Constant(
                           LAST_RAB_GSAB_FIXED_TYPED_ARRAY_ELEMENTS_KIND),
                       elements_kind)));

    length = MachineSelectIf<Number>(is_not_resizeable)
                 .Then([&]() {  // Case: normal AB
                   // Load the length from the TA directly.
                   return LoadField<Number>(
                       AccessBuilder::ForJSTypedArrayLength(), typed_array);
                 })
                 .Else([&]() { return RabGsabLengthAccessBuilder.Value(); })
                 .Value();
  } else {
    length = RabGsabLengthAccessBuilder.Value();
  }

  return TypeGuard(TypeCache::Get()->kJSTypedArrayLengthType, length);
}
#endif

// This function generates the graph to compute the byte size of {elements_kind}
// for a given list of {candidates}. It tries to minimize branching by grouping
// and reordering candidates, roughly following this scheme:
//
// 1.) if all candidates have the same byte size, generate:
//    return size(candidates[0])
// 2.) if there are exactly two candidates, generate:
//    if (elements_kind == candidates[0]) return size(candidates[0])
//    else return size(candidates[1])
// 3.) otherwise, partition the n candidates such that the most common size
//    with k occurrences is at the front to build a shared "else" clause:
//    if (elements_kind == candidates[n-1]) return size(candidates[n-1])
//    else if (elements_kind == candidates[n-2]) return size(candidates[n-2])
//    ...
//    else if (elements_kind == candidates[k]) return size(candidates[k])
//    else return size(candidates[0])
//
TNode<Uint32T> JSGraphAssembler::SelectByteSizeForElementsKind(
    TNode<Uint32T> elements_kind, std::vector<ElementsKind> candidates) {
  DCHECK(!candidates.empty());
  const int first_size = ElementsKindToByteSize(candidates[0]);
  if (base::all_of(candidates, [&](auto e) {
        return ElementsKindToByteSize(e) == first_size;
      })) {
    return Uint32Constant(first_size);
  }

  TNode<Uint32T> index = TNode<Uint32T>::UncheckedCast(Int32Sub(
      elements_kind, Uint32Constant(FIRST_FIXED_TYPED_ARRAY_ELEMENTS_KIND)));
  TNode<RawPtrT> size_table = TNode<RawPtrT>::UncheckedCast(ExternalConstant(
      ExternalReference::
          typed_array_and_rab_gsab_typed_array_elements_kind_sizes()));
  TNode<Uint8T> size = TNode<Uint8T>::UncheckedCast(
      Load(MachineType::Uint8(), size_table, index));
  return size;
#if 0
  DCHECK(!candidates.empty());
  if (candidates.size() <= 2) {
    return SelectByteSizeForElementsKindImpl(elements_kind,
                                             std::move(candidates));
  }

  // Count which size occurs most often.
  int most_common_shift_size = 0;
  int most_common_shift_size_count = 0;
  for (int i = 0; i < 4; i++) {
    int c = static_cast<int>(base::count_if(
        candidates, [i](auto e) { return ElementsKindToShiftSize(e) == i; }));
    if (c > most_common_shift_size_count) {
      most_common_shift_size_count = c;
      most_common_shift_size = i;
    }
  }

  // Put the most common sizes to the front so that they will end up in a shared
  // "else" case.
  std::partition(candidates.begin(), candidates.end(), [&](auto e) {
    return ElementsKindToShiftSize(e) == most_common_shift_size;
  });

  return SelectByteSizeForElementsKindImpl(elements_kind,
                                           std::move(candidates));
}

TNode<Uint32T> JSGraphAssembler::SelectByteSizeForElementsKindImpl(
    TNode<Uint32T> elements_kind, std::vector<ElementsKind> candidates) {
  DCHECK(!candidates.empty());

  std::vector<uint32_t> sizes(candidates.size());
  std::transform(
      candidates.begin(), candidates.end(), sizes.begin(),
      [](auto e) { return static_cast<uint32_t>(ElementsKindToByteSize(e)); });

  if (base::all_equal(sizes)) {
    return Uint32Constant(sizes[0]);
  }

  if (candidates.size() == 2) {
    return MachineSelectIf<Uint32T>(
               Word32Equal(TNode<Word32T>::UncheckedCast(elements_kind),
                           Uint32Constant(candidates[0])))
        .Then([&]() { return Uint32Constant(sizes[0]); })
        .Else([&]() { return Uint32Constant(sizes[1]); })
        .Value();
  }

  const uint32_t c = candidates.back();
  const uint32_t s = sizes.back();
  candidates.pop_back();

  return MachineSelectIf<Uint32T>(
             Word32Equal(TNode<Word32T>::UncheckedCast(elements_kind),
                         Uint32Constant(c)))
      .Then([&]() { return Uint32Constant(s); })
      .Else([&]() {
        return SelectByteSizeForElementsKindImpl(elements_kind,
                                                 std::move(candidates));
      })
      .Value();
#endif
}

TNode<Object> JSGraphAssembler::JSCallRuntime1(
    Runtime::FunctionId function_id, TNode<Object> arg0, TNode<Context> context,
    base::Optional<FrameState> frame_state, Operator::Properties properties) {
  return MayThrow([&]() {
    if (frame_state.has_value()) {
      return AddNode<Object>(graph()->NewNode(
          javascript()->CallRuntime(function_id, 1, properties), arg0, context,
          static_cast<Node*>(*frame_state), effect(), control()));
    } else {
      return AddNode<Object>(graph()->NewNode(
          javascript()->CallRuntime(function_id, 1, properties), arg0, context,
          effect(), control()));
    }
  });
}

TNode<Object> JSGraphAssembler::JSCallRuntime2(Runtime::FunctionId function_id,
                                               TNode<Object> arg0,
                                               TNode<Object> arg1,
                                               TNode<Context> context,
                                               FrameState frame_state) {
  return MayThrow([&]() {
    return AddNode<Object>(
        graph()->NewNode(javascript()->CallRuntime(function_id, 2), arg0, arg1,
                         context, frame_state, effect(), control()));
  });
}

Node* GraphAssembler::TypeGuard(Type type, Node* value) {
  return AddNode(
      graph()->NewNode(common()->TypeGuard(type), value, effect(), control()));
}

Node* GraphAssembler::Checkpoint(FrameState frame_state) {
  return AddNode(graph()->NewNode(common()->Checkpoint(), frame_state, effect(),
                                  control()));
}

Node* GraphAssembler::DebugBreak() {
  return AddNode(
      graph()->NewNode(machine()->DebugBreak(), effect(), control()));
}

Node* GraphAssembler::Unreachable(
    GraphAssemblerLabel<0u>* block_updater_successor) {
  Node* result = UnreachableWithoutConnectToEnd();
  ConnectUnreachableToEnd();
  InitializeEffectControl(nullptr, nullptr);
  return result;
}

Node* GraphAssembler::UnreachableWithoutConnectToEnd() {
  return AddNode(
      graph()->NewNode(common()->Unreachable(), effect(), control()));
}

TNode<RawPtrT> GraphAssembler::StackSlot(int size, int alignment) {
  return AddNode<RawPtrT>(
      graph()->NewNode(machine()->StackSlot(size, alignment)));
}

Node* GraphAssembler::Store(StoreRepresentation rep, Node* object, Node* offset,
                            Node* value) {
  return AddNode(graph()->NewNode(machine()->Store(rep), object, offset, value,
                                  effect(), control()));
}

Node* GraphAssembler::Store(StoreRepresentation rep, Node* object, int offset,
                            Node* value) {
  return Store(rep, object, Int32Constant(offset), value);
}

Node* GraphAssembler::Load(MachineType type, Node* object, Node* offset) {
  return AddNode(graph()->NewNode(machine()->Load(type), object, offset,
                                  effect(), control()));
}

Node* GraphAssembler::Load(MachineType type, Node* object, int offset) {
  return Load(type, object, Int32Constant(offset));
}

Node* GraphAssembler::StoreUnaligned(MachineRepresentation rep, Node* object,
                                     Node* offset, Node* value) {
  Operator const* const op =
      (rep == MachineRepresentation::kWord8 ||
       machine()->UnalignedStoreSupported(rep))
          ? machine()->Store(StoreRepresentation(rep, kNoWriteBarrier))
          : machine()->UnalignedStore(rep);
  return AddNode(
      graph()->NewNode(op, object, offset, value, effect(), control()));
}

Node* GraphAssembler::LoadUnaligned(MachineType type, Node* object,
                                    Node* offset) {
  Operator const* const op =
      (type.representation() == MachineRepresentation::kWord8 ||
       machine()->UnalignedLoadSupported(type.representation()))
          ? machine()->Load(type)
          : machine()->UnalignedLoad(type);
  return AddNode(graph()->NewNode(op, object, offset, effect(), control()));
}

Node* GraphAssembler::ProtectedStore(MachineRepresentation rep, Node* object,
                                     Node* offset, Node* value) {
  return AddNode(graph()->NewNode(machine()->ProtectedStore(rep), object,
                                  offset, value, effect(), control()));
}

Node* GraphAssembler::ProtectedLoad(MachineType type, Node* object,
                                    Node* offset) {
  return AddNode(graph()->NewNode(machine()->ProtectedLoad(type), object,
                                  offset, effect(), control()));
}

Node* GraphAssembler::Retain(Node* buffer) {
  return AddNode(graph()->NewNode(common()->Retain(), buffer, effect()));
}

Node* GraphAssembler::IntPtrAdd(Node* a, Node* b) {
  return AddNode(graph()->NewNode(
      machine()->Is64() ? machine()->Int64Add() : machine()->Int32Add(), a, b));
}

TNode<Number> JSGraphAssembler::PlainPrimitiveToNumber(TNode<Object> value) {
  return AddNode<Number>(graph()->NewNode(
      PlainPrimitiveToNumberOperator(), PlainPrimitiveToNumberBuiltinConstant(),
      value, effect()));
}

Node* GraphAssembler::BitcastWordToTaggedSigned(Node* value) {
  return AddNode(
      graph()->NewNode(machine()->BitcastWordToTaggedSigned(), value));
}

Node* GraphAssembler::BitcastWordToTagged(Node* value) {
  return AddNode(graph()->NewNode(machine()->BitcastWordToTagged(), value,
                                  effect(), control()));
}

Node* GraphAssembler::BitcastTaggedToWord(Node* value) {
  return AddNode(graph()->NewNode(machine()->BitcastTaggedToWord(), value,
                                  effect(), control()));
}

Node* GraphAssembler::BitcastTaggedToWordForTagAndSmiBits(Node* value) {
  return AddNode(graph()->NewNode(
      machine()->BitcastTaggedToWordForTagAndSmiBits(), value));
}

Node* GraphAssembler::BitcastMaybeObjectToWord(Node* value) {
  return AddNode(graph()->NewNode(machine()->BitcastMaybeObjectToWord(), value,
                                  effect(), control()));
}

Node* GraphAssembler::DeoptimizeIf(DeoptimizeReason reason,
                                   FeedbackSource const& feedback,
                                   Node* condition, Node* frame_state) {
  return AddNode(graph()->NewNode(common()->DeoptimizeIf(reason, feedback),
                                  condition, frame_state, effect(), control()));
}

Node* GraphAssembler::DeoptimizeIfNot(DeoptimizeReason reason,
                                      FeedbackSource const& feedback,
                                      Node* condition, Node* frame_state) {
  return AddNode(graph()->NewNode(common()->DeoptimizeUnless(reason, feedback),
                                  condition, frame_state, effect(), control()));
}

TNode<Object> GraphAssembler::Call(const CallDescriptor* call_descriptor,
                                   int inputs_size, Node** inputs) {
  return Call(common()->Call(call_descriptor), inputs_size, inputs);
}

TNode<Object> GraphAssembler::Call(const Operator* op, int inputs_size,
                                   Node** inputs) {
  DCHECK_EQ(IrOpcode::kCall, op->opcode());
  return AddNode<Object>(graph()->NewNode(op, inputs_size, inputs));
}

void GraphAssembler::TailCall(const CallDescriptor* call_descriptor,
                              int inputs_size, Node** inputs) {
#ifdef DEBUG
  static constexpr int kTargetEffectControl = 3;
  DCHECK_EQ(inputs_size,
            call_descriptor->ParameterCount() + kTargetEffectControl);
#endif  // DEBUG

  Node* node = AddNode(graph()->NewNode(common()->TailCall(call_descriptor),
                                        inputs_size, inputs));

  // Unlike ConnectUnreachableToEnd, the TailCall node terminates a block; to
  // keep it live, it *must* be connected to End (also in Turboprop schedules).
  NodeProperties::MergeControlToEnd(graph(), common(), node);

  // Setting effect, control to nullptr effectively terminates the current block
  // by disallowing the addition of new nodes until a new label has been bound.
  InitializeEffectControl(nullptr, nullptr);
}

void GraphAssembler::BranchWithCriticalSafetyCheck(
    Node* condition, GraphAssemblerLabel<0u>* if_true,
    GraphAssemblerLabel<0u>* if_false) {
  BranchHint hint = BranchHint::kNone;
  if (if_true->IsDeferred() != if_false->IsDeferred()) {
    hint = if_false->IsDeferred() ? BranchHint::kTrue : BranchHint::kFalse;
  }

  BranchImpl(default_branch_semantics_, condition, if_true, if_false, hint);
}

void GraphAssembler::ConnectUnreachableToEnd() {
  DCHECK_EQ(effect()->opcode(), IrOpcode::kUnreachable);
  Node* throw_node = graph()->NewNode(common()->Throw(), effect(), control());
  NodeProperties::MergeControlToEnd(graph(), common(), throw_node);
  if (node_changed_callback_.has_value()) {
    (*node_changed_callback_)(graph()->end());
  }
  effect_ = control_ = mcgraph()->Dead();
}

Node* GraphAssembler::AddClonedNode(Node* node) {
  DCHECK(node->op()->HasProperty(Operator::kPure));
  UpdateEffectControlWith(node);
  return node;
}

Node* GraphAssembler::AddNode(Node* node) {
  if (!inline_reducers_.empty() && !inline_reductions_blocked_) {
    // Reducers may add new nodes to the graph using this graph assembler,
    // however they should never introduce nodes that need further reduction,
    // so block reduction
    BlockInlineReduction scope(this);
    Reduction reduction;
    for (auto reducer : inline_reducers_) {
      reduction = reducer->Reduce(node, nullptr);
      if (reduction.Changed()) break;
    }
    if (reduction.Changed()) {
      Node* replacement = reduction.replacement();
      if (replacement != node) {
        // Replace all uses of node and kill the node to make sure we don't
        // leave dangling dead uses.
        NodeProperties::ReplaceUses(node, replacement, effect(), control());
        node->Kill();
        return replacement;
      }
    }
  }

  if (node->opcode() == IrOpcode::kTerminate) {
    return node;
  }

  UpdateEffectControlWith(node);
  return node;
}

void GraphAssembler::Reset() {
  effect_ = nullptr;
  control_ = nullptr;
}

void GraphAssembler::InitializeEffectControl(Node* effect, Node* control) {
  effect_ = effect;
  control_ = control;
}

Operator const* JSGraphAssembler::PlainPrimitiveToNumberOperator() {
  if (!to_number_operator_.is_set()) {
    Callable callable =
        Builtins::CallableFor(isolate(), Builtin::kPlainPrimitiveToNumber);
    CallDescriptor::Flags flags = CallDescriptor::kNoFlags;
    auto call_descriptor = Linkage::GetStubCallDescriptor(
        graph()->zone(), callable.descriptor(),
        callable.descriptor().GetStackParameterCount(), flags,
        Operator::kEliminatable);
    to_number_operator_.set(common()->Call(call_descriptor));
  }
  return to_number_operator_.get();
}

}  // namespace compiler
}  // namespace internal
}  // namespace v8
