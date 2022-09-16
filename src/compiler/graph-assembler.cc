// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/graph-assembler.h"

#include "src/base/container-utils.h"
#include "src/codegen/callable.h"
#include "src/compiler/access-builder.h"
#include "src/compiler/common-operator.h"
#include "src/compiler/graph-reducer.h"
#include "src/compiler/linkage.h"
#include "src/compiler/type-cache.h"
// For TNode types.
#include "src/objects/elements-kind.h"
#include "src/objects/heap-number.h"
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

Node* GraphAssembler::UintPtrConstant(uintptr_t value) {
  return AddClonedNode(mcgraph()->UintPtrConstant(value));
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
PURE_ASSEMBLER_MACH_BINOP_LIST(PURE_BINOP_DEF)
#undef PURE_BINOP_DEF

TNode<Word32T> GraphAssembler::Word32And(TNode<Word32T> left,
                                         TNode<Word32T> right) {
  return AddNode<Word32T>(
      graph()->NewNode(machine()->Word32And(), left, right));
}
TNode<Word32T> GraphAssembler::Word32Shr(TNode<Word32T> left,
                                         TNode<Word32T> right) {
  return AddNode<Word32T>(
      graph()->NewNode(machine()->Word32Shr(), left, right));
}
TNode<BoolT> GraphAssembler::Word32Equal(TNode<Word32T> left,
                                         TNode<Word32T> right) {
  return AddNode<BoolT>(
      graph()->NewNode(machine()->Word32Equal(), left, right));
}
TNode<BoolT> GraphAssembler::Uint32LessThanOrEqual(TNode<Uint32T> left,
                                                   TNode<Uint32T> right) {
  return AddNode<BoolT>(
      graph()->NewNode(machine()->Uint32LessThanOrEqual(), left, right));
}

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
  enum AccessFlag {
    kByteLength = 0x01,
    kLength = 0x02,  // TypedArrays only
  };

  explicit ArrayBufferViewAccessBuilder(JSGraphAssembler* assembler,
                                        uint32_t flags,
                                        InstanceType instance_type,
                                        std::vector<ElementsKind> candidates)
      : assembler_(assembler),
        flags_(flags),
        instance_type_(instance_type),
        candidates_(std::move(candidates)) {
    DCHECK_NOT_NULL(assembler_);
    DCHECK_NE(flags_, 0);
    DCHECK_EQ(instance_type_ == JS_DATA_VIEW_TYPE, candidates_.empty());
    DCHECK_IMPLIES(flags_ & AccessFlag::kLength, !candidates_.empty());

    // TODO(nicohartmann@): Remove.
    USE(flags_);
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

  Tristate is_length_tracking() const {
    if (instance_type_ == JS_DATA_VIEW_TYPE) return Maybe;
    for (auto c : candidates_) {
      if (IsRabGsabTypedArrayElementsKind(c)) return Maybe;
    }
    return No;
  }
  Tristate is_backed_by_rab() const {
    if (instance_type_ == JS_DATA_VIEW_TYPE) return Maybe;
    for (auto c : candidates_) {
      if (IsRabGsabTypedArrayElementsKind(c)) return Maybe;
    }
    return No;
  }

  void BuildAll(TNode<JSArrayBufferView> array_buffer_view,
                TNode<Context> context, const FrameState& frame_state) {}

  void Build(TNode<JSArrayBufferView> typed_array, TNode<Context> context) {
    auto& a = *assembler_;

    DCHECK_EQ(is_length_tracking(), Maybe);
    DCHECK_EQ(is_backed_by_rab(), Maybe);

    TNode<Word32T> bitfield = a.EnterMachineGraph<Word32T>(
        a.LoadField<Word32T>(AccessBuilder::ForJSArrayBufferViewBitField(),
                             typed_array),
        UseInfo::TruncatingWord32());
    TNode<Word32T> length_tracking_bit = a.Word32And(
        bitfield,
        a.MachineUint32Constant(JSArrayBufferView::kIsLengthTracking));

    // Load the underlying buffer.
    TNode<HeapObject> array_buffer = a.LoadField<HeapObject>(
        AccessBuilder::ForJSArrayBufferViewBuffer(), typed_array);
    DCHECK_EQ(is_backed_by_rab(), Maybe);
    TNode<Word32T> backed_by_rab_bit = a.Word32And(
        bitfield, a.MachineUint32Constant(JSArrayBufferView::kIsBackedByRab));

    TNode<Number> byte_length =
        a.MachineSelectIf<Number>(
             TNode<BoolT>::UncheckedCast(length_tracking_bit))
            .Then([&]() {
              return a
                  .MachineSelectIf<Number>(
                      TNode<BoolT>::UncheckedCast(backed_by_rab_bit))
                  .Then([&]() {
                    // 3) Length-tracking backed by RAB (JSArrayBuffer
                    // stores the length)
                    return a.LoadField<Number>(
                        AccessBuilder::ForJSArrayBufferByteLength(),
                        array_buffer);
                  })
                  .Else([&]() {
                    // 4) Length-tracking backed by GSAB (BackingStore
                    // stores the length)
                    //                    a.DebugBreak();
                    //                    return a.NumberConstant(3);
                    return TNode<Number>::UncheckedCast(a.TypeGuard(
                        TypeCache::Get()->kJSArrayBufferViewByteLengthType,
                        a.JSCallRuntime1(
                            Runtime::kGrowableSharedArrayBufferByteLength,
                            array_buffer, context, base::nullopt,
                            Operator::kNoWrite)));
                  })
                  .Value();
            })
            .Else([&]() {
              TNode<Number> unchecked_byte_length = a.LoadField<Number>(
                  AccessBuilder::ForJSArrayBufferViewByteLength(), typed_array);
              return a
                  .MachineSelectIf<Number>(
                      TNode<BoolT>::UncheckedCast(backed_by_rab_bit))
                  .Then([&]() {
                    // 2) Non-length tracking backed by RAB (can go oob once
                    // constructed)
                    TNode<Number> underlying_byte_length = a.LoadField<Number>(
                        AccessBuilder::ForJSArrayBufferByteLength(),
                        array_buffer);
                    return a
                        .SelectIf<Number>(a.NumberLessThanOrEqual(
                            unchecked_byte_length, underlying_byte_length))
                        .Then([&]() { return unchecked_byte_length; })
                        .Else([&]() { return a.NumberConstant(0); })
                        .Value();
                  })
                  .Else([&]() {
                    // 1) Normal (backed by AB/SAB) or non-length tracking
                    // backed by GSAB (can't go oob once constructed)
                    return unchecked_byte_length;
                  })
                  .Value();
            })
            .Value();

#if 0
    TNode<Number> byte_length;
    bool needs_oob_check = false;
    if (is_length_tracking() == No) {
      // 1) Normal (backed by AB / SAB) or non-length tracking backed by GSAB
      // (can't go oob once constructed)
      byte_length = a.LoadField<Number>(
          AccessBuilder::ForJSArrayBufferViewByteLength(), typed_array);
      if (is_backed_by_rab() != No) {
        // 2) Non-length tracking backed by RAB (can go oob once constructed)
        needs_oob_check = true;
      }
    } else {
      DCHECK_EQ(is_length_tracking(), Maybe);

      TNode<Word32T> bitfield = a.EnterMachineGraph<Word32T>(
          a.LoadField<Word32T>(AccessBuilder::ForJSArrayBufferViewBitField(),
                               typed_array),
          UseInfo::TruncatingWord32());
      TNode<Word32T> length_tracking_bit = a.Word32And(
          bitfield, a.Uint32Constant(JSArrayBufferView::kIsLengthTracking));

        needs_oob_check = true;
        // Load the underlying buffer.
        TNode<HeapObject> array_buffer = a.LoadField<HeapObject>(
            AccessBuilder::ForJSArrayBufferViewBuffer(), typed_array);
      byte_length =
          a.MachineSelectIf<Number>(
               TNode<BoolT>::UncheckedCast(length_tracking_bit))
              .Then([&]() {
               if (is_backed_by_rab() == Yes) {
                  // 3) Length-tracking backed by RAB (JSArrayBuffer stores the
                  // length)
                  return a.LoadField<Number>(
                      AccessBuilder::ForJSArrayBufferByteLength(),
                      array_buffer);
                } else if (is_backed_by_rab() == No) {
                  // 4) Length-tracking backed by GSAB (BackingStore stores the
                  // length)
                  return TNode<Number>::UncheckedCast(a.TypeGuard(
                        TypeCache::Get()->kJSArrayBufferViewByteLengthType,
                      a.JSCallRuntime1(
                          Runtime::kGrowableSharedArrayBufferByteLength,
                          array_buffer, context, frame_state)));
                } else {
                  DCHECK_EQ(is_backed_by_rab(), Maybe);
                  TNode<Word32T> backed_by_rab_bit = a.Word32And(
                      bitfield,
                      a.Uint32Constant(JSArrayBufferView::kIsBackedByRab));
                  return a
                      .MachineSelectIf<Number>(
                          TNode<BoolT>::UncheckedCast(backed_by_rab_bit))
                      .Then([&]() {
                        // 3) Length-tracking backed by RAB (JSArrayBuffer
                        // stores the length)
                        return a.LoadField<Number>(
                            AccessBuilder::ForJSArrayBufferByteLength(),
                            array_buffer);
                      })
                      .Else([&]() {
                        // 4) Length-tracking backed by GSAB (BackingStore
                        // stores the length)
                        return TNode<Number>::UncheckedCast(a.TypeGuard(
                          TypeCache::Get()->kJSArrayBufferViewByteLengthType,
                            a.JSCallRuntime1(
                                Runtime::kGrowableSharedArrayBufferByteLength,
                                array_buffer, context, frame_state)));
                      })
                      .Value();
                }
              })
              .Else([&]() {
                // 1, 2
                TNode<Number> unchecked_byte_length = a.LoadField<Number>(
                    AccessBuilder::ForJSArrayBufferViewByteLength(),
                    typed_array);

                // If we statically know that we are not rab backed, we don't
                // need the bounds check.
                if (is_backed_by_rab() == No) return unchecked_byte_length;
                return unchecked_byte_length;
              })
              .Value();
    }

    if (needs_oob_check) {
      // We have loaded a {byte_length} from the respective place, but we need
      // to check if we got out of bounds due to the buffer being shrunk.
    }
#endif
    byte_length_ = byte_length;

#if 0
    if (is_resizeable() == No) {
    } else if (is_resizeable() == Yes) {
    } else {
      // Load the underlying buffer.
      TNode<HeapObject> array_buffer = a.LoadField<HeapObject>(
          AccessBuilder::ForJSArrayBufferViewBuffer(), typed_array);

      // Load the array buffer bitfield and check the shared bit.
      TNode<Word32T> bitfield = a.EnterMachineGraph<Word32T>(
          a.LoadField<Word32T>(AccessBuilder::ForJSArrayBufferBitField(),
                               array_buffer),
          UseInfo::TruncatingWord32());
      TNode<Word32T> shared_bit =
          a.Word32And(bitfield, a.Uint32Constant(JSArrayBuffer::kIsShared));
      TNode<BoolT> is_not_gsab = a.Word32Equal(shared_bit, a.Uint32Constant(0));
    }

    TNode<Uint32T> elements_kind;

    // If we have to distinguish elements kinds, we have to load them.
    if (!all_of_same_size || contains_non_rab_gsab_elements_kinds) {
      TNode<Map> typed_array_map = a.LoadField<Map>(
          AccessBuilder::ForMap(WriteBarrierKind::kNoWriteBarrier),
          typed_array);
      TNode<Uint8T> bit_field2 = a.EnterMachineGraph<Uint8T>(
          a.LoadField<Uint8T>(AccessBuilder::ForMapBitField2(),
                              typed_array_map),
          UseInfo::TruncatingWord32());
      elements_kind = TNode<Uint32T>::UncheckedCast(
          a.Word32Shr(TNode<Word32T>::UncheckedCast(bit_field2),
                      a.Uint32Constant(Map::Bits2::ElementsKindBits::kShift)));
    }

    TNode<Number> byte_length;

    TNode<Number> byte_length =
        a.MachineSelectIf<Number>(is_not_gsab)
            .Then([&]() {  // Case: RAB
              // Load the byte length from the array buffer.
              return a.LoadField<Number>(
                  AccessBuilder::ForJSArrayBufferByteLength(), array_buffer);
            })
            .Else([&]() {  // Case: Length-tracking GSAB
              // Note that we don't get here for fixed-length GSABs because they
              // do have the normal ElementsKinds.
              return TNode<Number>::UncheckedCast(
                  a.TypeGuard(Type::Number(),
                              a.JSCallRuntime1(
                                  Runtime::kGrowableSharedArrayBufferByteLength,
                                  array_buffer, context, frame_state)));
            })
            .Value();

    // Load buffer and offset from the typed array.
    TNode<Number> byte_offset = a.LoadField<Number>(
        AccessBuilder::ForJSArrayBufferViewByteOffset(), typed_array);

    TNode<Number> element_size;

    // If all elements kinds have the same byte size anyway, we just use it.
    if (all_of_same_size) {
      element_size =
          a.NumberConstant(ElementsKindToByteSize(elements_kinds[0]));
    } else {
      // Otherwise we generate runtime code to compute it.
      DCHECK_NE(static_cast<Node*>(elements_kind), nullptr);
      element_size = a.ExitMachineGraph<Number>(
          a.SelectByteSizeForElementsKind(elements_kind, elements_kinds),
          MachineRepresentation::kWord32, Type::Unsigned32());
    }

    auto RabGsabLengthAccessBuilder =
        a.MachineSelectIf<Number>(is_not_gsab)
            .Then([&]() {  // Case: RAB
#if 0
              // Load the byte length from the array buffer.
              TNode<Number> byte_length = a.LoadField<Number>(
                  AccessBuilder::ForJSArrayBufferByteLength(), array_buffer);
#endif
              // Load the typed array bitfield and check the length tracking
              // bit.
              TNode<Word32T> bitfield = a.EnterMachineGraph<Word32T>(
                  a.LoadField<Word32T>(
                      AccessBuilder::ForJSArrayBufferViewBitField(),
                      typed_array),
                  UseInfo::TruncatingWord32());
              TNode<Word32T> length_tracking_bit = a.Word32And(
                  bitfield,
                  a.Uint32Constant(JSArrayBufferView::kIsLengthTracking));
              TNode<BoolT> is_fixed_length =
                  a.Word32Equal(length_tracking_bit, a.Uint32Constant(0));

              return a.MachineSelectIf<Number>(is_fixed_length)
                  .Then([&]() {  // Case: Fixed-length RAB
                    TNode<Number> view_byte_length = a.LoadField<Number>(
                        AccessBuilder::ForJSArrayBufferViewByteLength(),
                        typed_array);
                    // If byte_length < (byte_offset + view_byte_length), the
                    // OOB.
                    return a
                        .SelectIf<Number>(a.NumberLessThan(
                            byte_length,
                            a.NumberAdd(byte_offset, view_byte_length)))
                        .Then([&]() { return a.NumberConstant(0); })
                        .Else([&]() {
                          // Load the length (byte_length * element_size).
                          return a.LoadField<Number>(
                              AccessBuilder::ForJSTypedArrayLength(),
                              typed_array);
                        })
                        .Value();
                  })
                  .Else([&]() {  // Case: Length-tracking RAB
                    // Check that {offset} <= {byte_length}, otherwise return 0.
                    return a
                        .SelectIf<Number>(
                            a.NumberLessThanOrEqual(byte_offset, byte_length))
                        .Then([&]() {
                          // length = floor((byte_length - byte_offset) /
                          // element_size).
                          return a.NumberFloor(a.NumberDivide(
                              a.NumberSubtract(byte_length, byte_offset),
                              element_size));
                        })
                        .Else([&]() { return a.NumberConstant(0); })
                        .ExpectTrue()
                        .Value();
                  })
                  .Value();
            })
            .Else([&]() {  // Case: Length-tracking GSAB
#if 0
              // Note that we don't get here for fixed-length GSABs because they
              // do have the normal ElementsKinds.
              TNode<Number> byte_length = TNode<Number>::UncheckedCast(
                  a.TypeGuard(Type::Number(),
                            a.JSCallRuntime1(
                                Runtime::kGrowableSharedArrayBufferByteLength,
                                array_buffer, context, frame_state)));
#endif
              // We don't need to check for {offset} <= {byte_length} here,
              // because TA constructor would throw if this happend and
              // {byte_length} can never shrink for GSABs.
              return a.NumberFloor(a.NumberDivide(
                  a.NumberSubtract(byte_length, byte_offset), element_size));
            });

    if (contains_non_rab_gsab_elements_kinds) {
      DCHECK_NE(static_cast<Node*>(elements_kind), nullptr);

      TNode<BoolT> is_not_resizeable = TNode<BoolT>::UncheckedCast(a.Word32Or(
          a.Uint32LessThan(
              elements_kind,
              a.Uint32Constant(FIRST_RAB_GSAB_FIXED_TYPED_ARRAY_ELEMENTS_KIND)),
          a.Uint32LessThan(
              a.Uint32Constant(LAST_RAB_GSAB_FIXED_TYPED_ARRAY_ELEMENTS_KIND),
              elements_kind)));

      length_ = a.MachineSelectIf<Number>(is_not_resizeable)
                    .Then([&]() {  // Case: normal AB
                      // Load the length from the TA directly.
                      return a.LoadField<Number>(
                          AccessBuilder::ForJSTypedArrayLength(), typed_array);
                    })
                    .Else([&]() { return RabGsabLengthAccessBuilder.Value(); })
                    .Value();
    } else {
      length_ = RabGsabLengthAccessBuilder.Value();
    }
#endif
  }

  TNode<Number> GetByteLength() const {
    DCHECK_NE(flags_ & AccessFlag::kByteLength, 0);
    DCHECK(byte_length_);
    return byte_length_;
  }

  TNode<Number> GetLength() const {
    DCHECK_NE(flags_ & AccessFlag::kLength, 0);
    DCHECK(length_);
    return length_;
  }

 private:
  JSGraphAssembler* assembler_;
  uint32_t flags_;
  InstanceType instance_type_;
  std::vector<ElementsKind> candidates_;
  TNode<Number> byte_length_;
  TNode<Number> length_;
};

TNode<Number> JSGraphAssembler::ArrayBufferViewByteLength(
    TNode<JSArrayBufferView> array_buffer_view, InstanceType instance_type,
    std::vector<ElementsKind> elements_kinds, TNode<Context> context) {
  ArrayBufferViewAccessBuilder builder(
      this, ArrayBufferViewAccessBuilder::kByteLength, instance_type,
      std::move(elements_kinds));

  builder.Build(array_buffer_view, context);
  return builder.GetByteLength();
}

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
      Word32And(bitfield, MachineUint32Constant(JSArrayBuffer::kIsShared));
  TNode<BoolT> is_not_gsab = Word32Equal(shared_bit, MachineUint32Constant(0));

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
                  MachineUint32Constant(Map::Bits2::ElementsKindBits::kShift)));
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
                MachineUint32Constant(JSArrayBufferView::kIsLengthTracking));
            TNode<BoolT> is_fixed_length =
                Word32Equal(length_tracking_bit, MachineUint32Constant(0));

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
                       MachineUint32Constant(
                           FIRST_RAB_GSAB_FIXED_TYPED_ARRAY_ELEMENTS_KIND)),
        Uint32LessThan(MachineUint32Constant(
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

TNode<Uint32T> JSGraphAssembler::MachineUint32Constant(uint32_t value) {
  auto it = machine_uint32constant_cache_.find(value);
  if (it != machine_uint32constant_cache_.end()) {
    return TNode<Uint32T>::UncheckedCast(it->second);
  }
  return Uint32Constant(value);
  //  TNode<Uint32T> constant = EnterMachineGraph<Uint32T>(
  //    Uint32Constant(value), UseInfo::TruncatingWord32());
  //  machine_uint32constant_cache_[value] = constant;
  //  return constant;
}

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
    return MachineUint32Constant(first_size);
  }

  TNode<Uint32T> index = TNode<Uint32T>::UncheckedCast(
      Int32Sub(elements_kind,
               MachineUint32Constant(FIRST_FIXED_TYPED_ARRAY_ELEMENTS_KIND)));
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
