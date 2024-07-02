// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_CODEGEN_TURBOSHAFT_BUILTINS_ASSEMBLER_INL_H_
#define V8_CODEGEN_TURBOSHAFT_BUILTINS_ASSEMBLER_INL_H_

#include <iterator>

#include "src/common/globals.h"
#include "src/compiler/turboshaft/access-builder.h"
#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/machine-lowering-reducer-inl.h"
#include "src/compiler/turboshaft/operation-matcher.h"
#include "src/objects/elements-kind.h"

namespace v8::internal {

#include "src/compiler/turboshaft/define-assembler-macros.inc"

template <template <typename> typename...>
class TurboshaftBuiltinsAssembler;

namespace detail {
namespace ts = compiler::turboshaft;

template <template <typename> typename... Reducers>
class BuiltinArguments {
 public:
  template <typename T>
  using V = ts::V<T>;
  template <typename T>
  using ConstOrV = ts::ConstOrV<T>;
  template <typename T>
  using OptionalV = ts::OptionalV<T>;
  using Word32 = ts::Word32;
  using WordPtr = ts::WordPtr;

  auto& Asm() const { return *assembler_; }

  // |argc| specifies the number of arguments passed to the builtin excluding
  // the receiver. The arguments include the receiver.
  BuiltinArguments(TurboshaftBuiltinsAssembler<Reducers...>* assembler,
                   V<WordPtr> argc, OptionalV<WordPtr> fp = {})
      : assembler_(assembler), argc_(argc) {
    if (fp.has_value()) {
      fp_ = fp.value();
    } else {
      fp_ = __ FramePointer();
    }
    const intptr_t offset =
        (StandardFrameConstants::kFixedSlotCountAboveFp + 1) *
        kSystemPointerSize;
    // base_ points to the first argument, not the receiver
    // whether present or not.
    base_ = __ WordPtrAdd(fp_, offset);
  }
  BuiltinArguments(TurboshaftBuiltinsAssembler<Reducers...>* assembler,
                   V<Word32> argc, OptionalV<WordPtr> fp = {})
      : BuiltinArguments(assembler, assembler->ChangeInt32ToInt64(argc), fp) {}

  V<WordPtr> GetLengthWithReceiver() const { return argc_; }

  V<WordPtr> GetLengthWithoutReceiver() const {
    return __ WordPtrSub(argc_, kJSArgcReceiverSlots);
  }

  V<Object> AtIndex(ConstOrV<WordPtr> index) const {
    // FIXME: CSA_DCHECK(assembler_, WordPtrLessThan(index,
    // GetLengthWithoutReceiver()));
    return V<Object>::Cast(__ LoadOffHeap(
        AtIndexPtr(index), ts::MemoryRepresentation::AnyTagged()));
  }

  void ForEach(std::function<void(V<Object>)> loop_body) {
    ForEach(0, GetLengthWithoutReceiver(), std::move(loop_body));
  }

  void ForEach(ConstOrV<WordPtr> begin_index,
               std::function<void(V<Object>)> loop_body) {
    ForEach(begin_index, GetLengthWithoutReceiver(), std::move(loop_body));
  }

  // Iterate arguments [{begins_index}, {end_index}) with {loop_body}.
  void ForEach(ConstOrV<WordPtr> begin_index, ConstOrV<WordPtr> end_index,
               std::function<void(V<Object>)> loop_body) {
    UNIMPLEMENTED();
  }

  class IteratorRange {
   public:
    using iterator_type = WordPtr;
    using value_type = Object;

    IteratorRange(const BuiltinArguments* args, ConstOrV<WordPtr> begin,
                  ConstOrV<WordPtr> end)
        : args_(args), begin_(begin), end_(end) {}

    template <typename A>
    V<iterator_type> Begin(A& assembler) const {
      return assembler.resolve(begin_);
    }

    template <typename A>
    V<Word32> IsEnd(A& assembler, V<iterator_type> current_iterator) const {
      return assembler.WordPtrEqual(current_iterator, assembler.resolve(end_));
    }

    template <typename A>
    V<iterator_type> Next(A& assembler,
                          V<iterator_type> current_iterator) const {
      return assembler.WordPtrAdd(current_iterator, 1);
    }

    template <typename A>
    V<value_type> Dereference(A& assembler,
                              V<iterator_type> current_iterator) const {
      return args_->AtIndex(current_iterator);
    }

   private:
    const BuiltinArguments* args_;
    ConstOrV<WordPtr> begin_;
    ConstOrV<WordPtr> end_;
  };

  IteratorRange Range(ConstOrV<WordPtr> begin, ConstOrV<WordPtr> end) const {
    return IteratorRange(this, begin, end);
  }

  IteratorRange Range(ConstOrV<WordPtr> begin) const {
    return IteratorRange(this, begin, GetLengthWithoutReceiver());
  }

  IteratorRange Range() const {
    return IteratorRange(this, 0, GetLengthWithoutReceiver());
  }

 private:
  V<WordPtr> AtIndexPtr(ConstOrV<WordPtr> index) const {
    V<WordPtr> offset =
        assembler_->ElementOffsetFromIndex(index, SYSTEM_POINTER_ELEMENTS, 0);
    return __ WordPtrAdd(base_, offset);
  }

  TurboshaftBuiltinsAssembler<Reducers...>* assembler_;
  V<WordPtr> argc_;
  V<WordPtr> fp_;
  V<WordPtr> base_;
};

class FeedbackCollector {
 public:
};

}  // namespace detail

template <bool CollectingFeedback, typename Next>
class FeedbackCollectorReducerImpl : public Next {
 public:
};

template <typename Next>
using FeedbackCollectorReducer = FeedbackCollectorReducerImpl<true, Next>;

template <template <typename> typename... Reducers>
class TurboshaftBuiltinsAssembler
    : public compiler::turboshaft::TSAssembler<
          Reducers..., FeedbackCollectorReducer,
          compiler::turboshaft::MachineLoweringReducer,
          compiler::turboshaft::VariableReducer> {
  using Base = compiler::turboshaft::TSAssembler<
      Reducers..., FeedbackCollectorReducer,
      compiler::turboshaft::MachineLoweringReducer,
      compiler::turboshaft::VariableReducer>;

 public:
  template <typename T>
  using V = compiler::turboshaft::V<T>;
  template <typename T>
  using ConstOrV = compiler::turboshaft::ConstOrV<T>;
  using Word32 = compiler::turboshaft::Word32;
  using WordPtr = compiler::turboshaft::WordPtr;
  using Float64 = compiler::turboshaft::Float64;
  template <typename... Ts>
  using Label = compiler::turboshaft::Label<Ts...>;
  template <typename... Ts>
  using LoopLabel = compiler::turboshaft::LoopLabel<Ts...>;
  template <typename T>
  using ScopedVar =
      compiler::turboshaft::ScopedVariable<T, TurboshaftBuiltinsAssembler>;
  using OpIndex = compiler::turboshaft::OpIndex;
  using AccessBuilderTS = compiler::turboshaft::AccessBuilderTS;
  using BuiltinCallDescriptor = compiler::turboshaft::BuiltinCallDescriptor;

  using BuiltinArguments = detail::BuiltinArguments<Reducers...>;
  TurboshaftBuiltinsAssembler(compiler::turboshaft::PipelineData* data,
                              compiler::turboshaft::Graph& graph,
                              Zone* phase_zone)
      : Base(data, graph, graph, phase_zone), matcher_(graph) {}

  void PopAndReturn(BuiltinArguments& arguments,
                    compiler::turboshaft::V<Object> return_value) {
    // PopAndReturn is supposed to be using ONLY in CSA/Torque builtins for
    // dropping ALL JS arguments that are currently located on the stack.
    // The check below ensures that there are no directly accessible stack
    // parameters from current builtin, which implies that the builtin with
    // JS calling convention (TFJ) was created with kDontAdaptArgumentsSentinel.
    // This simplifies semantics of this instruction because in case of presence
    // of directly accessible stack parameters it's impossible to distinguish
    // the following cases:
    // 1) stack parameter is included in JS arguments (and therefore it will be
    //    dropped as a part of 'pop' number of arguments),
    // 2) stack parameter is NOT included in JS arguments (and therefore it
    // should
    //    be dropped in ADDITION to the 'pop' number of arguments).
    // Additionally, in order to simplify assembly code, PopAndReturn is also
    // not allowed in builtins with stub linkage and parameters on stack.
    // FIXME: CHECK_EQ(call_descriptor()->ParameterSlotCount(), 0);
    V<WordPtr> pop_count = arguments.GetLengthWithReceiver();
    // TODO: Maybe CSA_DCHECK for size here?
    std::initializer_list<const OpIndex> temp{return_value};
    __ Return(__ TruncateWordPtrToWord32(pop_count), base::VectorOf(temp));
  }

  V<Word32> TruncateTaggedToWord32(V<Context> context, V<Object> value) {
    Label<Word32> is_number(this);
    TaggedToWord32OrBigIntImpl<Object::Conversion::kToNumber>(
        context, value, IsKnownTaggedPointer::kNo, is_number);

    BIND(is_number, number);
    return number;
  }

  enum IsKnownTaggedPointer { kNo, kYes };
  class FeedbackValues {};
  using FeedbackCollector = detail::FeedbackCollector;

  V<Word32> IsBigIntInstanceType(V<Word32> instance_type) { UNIMPLEMENTED(); }
  V<Word32> IsSmallBigInt(V<BigInt> value) { UNIMPLEMENTED(); }
  V<Word32> InstanceTypeEqual(ConstOrV<Word32> instance_type,
                              ConstOrV<Word32> other_instance_type) {
    return __ Word32Equal(instance_type, other_instance_type);
  }

#if 0
  // TODO: Consider using builtin call descriptors here.
  template <typename... Args>
  compiler::turboshaft::OpIndex CallBuiltin(Builtin id, V<Context> context,
                                            Args... args) {
    Callable callable = Builtins::CallableFor(isolate(), id);
    V<Code> target = __ HeapConstantNoHole(callable.code());
    // CallStub(callable.descriptor(), target, context, args...);
    // CallStubR(StubCallMode::kCallCodeObject, descriptor, target, context, args...);
    // CallStubRImpl(call_mode, descriptor, target, context, {args...});
  }
#endif

  V<WordPtr> ElementOffsetFromIndex(ConstOrV<WordPtr> index, ElementsKind kind,
                                    intptr_t base_size) {
    const int element_size_shift = ElementsKindToShiftSize(kind);
    if (base::Optional<intptr_t> constant_index = TryToIntPtrConstant(index)) {
      return __ WordPtrConstant(base_size +
                                (1 << element_size_shift) * (*constant_index));
    }
    if (element_size_shift == 0) {
      return __ WordPtrAdd(base_size, index);
    } else if (element_size_shift > 0) {
      return __ WordPtrAdd(base_size,
                           __ WordPtrShiftLeft(index, element_size_shift));
    } else {
      return __ WordPtrAdd(base_size, __ WordPtrShiftRightArithmetic(
                                          index, -element_size_shift));
    }
  }

  base::Optional<intptr_t> TryToIntPtrConstant(ConstOrV<WordPtr> index) {
    if (index.is_constant()) return index.constant_value();
    intptr_t value;
    if (matcher_.MatchIntegralWordPtrConstant(index.value(), &value)) {
      return value;
    }
    return base::nullopt;
  }

  V<Float64> LoadHeapNumberValue(V<HeapNumber> heap_number) {
    return __ LoadField(heap_number, AccessBuilderTS::ForHeapNumberValue());
  }

  template <Object::Conversion Conversion>
  void TaggedToWord32OrBigIntImpl(V<Context> context, V<Object> value,
                                  IsKnownTaggedPointer is_known_tagged_pointer,
                                  Label<Word32>& if_number,
                                  Label<BigInt>* if_bigint = nullptr,
                                  Label<BigInt>* if_bigint64 = nullptr,
                                  FeedbackCollector* feedback = nullptr) {
    DCHECK_EQ(Conversion == Object::Conversion::kToNumeric,
              if_bigint != nullptr);

    // Label if_exception(this, Label::kDeferred);
    if (is_known_tagged_pointer == IsKnownTaggedPointer::kNo) {
      IF (__ IsSmi(value)) {
        // CombineFeedback(feedback.var_feedback,
        //                 BinaryOperationFeedback::kSignedSmall);
        GOTO(if_number, __ UntagSmi(V<Smi>::Cast(value)));
      }
    }

    ScopedVar<HeapObject> value_heap_object(this, V<HeapObject>::Cast(value));
    WHILE(1) {
      V<HeapObject> value_heap_object = V<HeapObject>::Cast(value);
      V<Map> map = __ LoadMapField(value_heap_object);

      IF (__ IsHeapNumberMap(map)) {
        // CombineFeedback(feedback.var_feedback,
        // BinaryOperationFeedback::kNumber);
        V<Float64> value_float64 =
            LoadHeapNumberValue(V<HeapNumber>::Cast(value_heap_object));
        GOTO(if_number, __ JSTruncateFloat64ToWord32(value_float64));
      }

      V<Word32> instance_type = __ LoadInstanceTypeField(map);
      if (Conversion == Object::Conversion::kToNumeric) {
        IF (IsBigIntInstanceType(instance_type)) {
          V<BigInt> value_bigint = V<BigInt>::Cast(value_heap_object);
          if (Is64() && if_bigint64) {
            // GotoIfLargeBigInt(value_heap_object, is_bigint);
            IF (IsSmallBigInt(value_bigint)) {
              // CombineFeedback(feedback.var_feedback,
              //               BinaryOperationFeedback::kBigInt64);
              GOTO(*if_bigint64, value_bigint);
            }
            // CombineFeedback(feedback.var_feedback,
            // BinaryOperationFeedback::kBigInt);
            GOTO(*if_bigint, value_bigint);
          }
        }
      }

      // Not HeapNumber (or BigInt if conversion == kToNumeric).
      // if (feedback.var_feedback != nullptr) {
      //   // We do not require an Or with earlier feedback here because once we
      //   // convert the value to a Numeric, we cannot reach this path. We can
      //   // only reach this path on the first pass when the feedback is kNone.
      //   CSA_DCHECK(this, SmiEqual(feedback.var_feedback->value(),
      //                             SmiConstant(BinaryOperationFeedback::kNone)));
      // }
      IF (InstanceTypeEqual(instance_type, ODDBALL_TYPE)) {
        // OverwriteFeedback(feedback.var_feedback,
        //                   BinaryOperationFeedback::kNumberOrOddball);
        GOTO(if_number,
             __ UntagSmi(V<Smi>::Cast(__ LoadTaggedField(
                 value_heap_object, offsetof(Oddball, to_number_)))));
      }

      // Not an oddball either -> convert.
      //      auto builtin = Conversion == Object::Conversion::kToNumeric
      //                         ? Builtin::kNonNumberToNumeric
      //                         : Builtin::kNonNumberToNumber;
      V<Object> converted_value;
      // if (feedback.var_feedback != nullptr) {
      //   ScopedExceptionHandler handler(this, &if_exception, &var_exception);
      //   converted_value = CallBuiltin(builtin, context, value);
      // } else {
      if constexpr (Conversion == Object::Conversion::kToNumeric) {
        converted_value =
            __ template CallBuiltin<BuiltinCallDescriptor::NonNumberToNumeric>(
                isolate(), context, {V<JSAnyNotNumber>::Cast(value)});
      } else {
        converted_value =
            __ template CallBuiltin<BuiltinCallDescriptor::NonNumberToNumber>(
                isolate(), context, {V<JSAnyNotNumber>::Cast(value)});
      }
      // converted_value = CallBuiltin(builtin, context, value);
      // }
      // OverwriteFeedback(feedback.var_feedback,
      // BinaryOperationFeedback::kAny);

      GOTO_IF(__ IsSmi(converted_value), if_number,
              __ UntagSmi(V<Smi>::Cast(converted_value)));
      value_heap_object = V<HeapObject>::Cast(converted_value);
    }

    __ Unreachable();
  }

  TurboshaftBuiltinsAssembler<Reducers...>& Asm() { return *this; }

 private:
  compiler::turboshaft::OperationMatcher matcher_;
  Isolate* isolate() { return __ data() -> isolate(); }
};

#include "src/compiler/turboshaft/undef-assembler-macros.inc"

}  // namespace v8::internal

#endif  // V8_CODEGEN_TURBOSHAFT_BUILTINS_ASSEMBLER_INL_H_
