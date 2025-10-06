// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
#include "src/builtins/builtins-math-gen.h"

#include "src/builtins/builtins-iterator-gen.h"
#include "src/builtins/builtins-utils-gen.h"
#include "src/codegen/code-stub-assembler.h"
#include "src/objects/js-objects.h"
#include "torque-generated/csa-types.h"

namespace v8 {
namespace internal {

#include "src/codegen/define-code-stub-assembler-macros.inc"

TNode<Number> MathBuiltinsAssembler::MathSumPreciseHelper(
    TNode<Context> context, TNode<JSAny> items) {
  // 1. Perform ? RequireObjectCoercible(items).
  TNode<JSReceiver> receiver = ToObject_Inline(context, items);

  // 2. Let iteratorRecord be ? GetIterator(items, sync).
  IteratorBuiltinsAssembler iterator_assembler(state());
  TorqueStructIteratorRecord iterator =
      iterator_assembler.GetIterator(context, receiver);

  TNode<Map> fast_iterator_result_map = CAST(
      LoadContextElementNoCell(context, Context::ITERATOR_RESULT_MAP_INDEX));

  // 3. Let state be minus-zero.
  const int kStateMinusZero = 0;
  const int kStateFinite = 1;
  const int kStatePlusInfinity = 2;
  const int kStateMinusInfinity = 3;
  const int kStateNaN = 4;

  TVariable<IntPtrT> var_state(this);
  var_state = IntPtrConstant(kStateMinusZero);

  // 4. Let sum be 0.
  const int kXSumSmallAccumulatorSize = 1080;
  TNode<ByteArray> accumulator =
      AllocateByteArray(UintPtrConstant(kXSumSmallAccumulatorSize));
  CallBuiltin(Builtin::kXsumSmallInit, context, accumulator);

  // 5. Let count be 0.
  TVariable<Smi> var_count(this);
  var_count = SmiConstant(0);

  // 6. Let next be not-started.
  // 7. Repeat, while next is not done,
  VariableList vars({&var_state, &var_count}, zone());
  Label loop(this, vars), done(this);
  Goto(&loop);
  BIND(&loop);
  {
    // a. Set next to ? IteratorStepValue(iteratorRecord).
    TNode<JSReceiver> next = iterator_assembler.IteratorStep(
        context, iterator, &done, fast_iterator_result_map);
    TNode<Object> next_value = iterator_assembler.IteratorValue(
        context, next, fast_iterator_result_map);

    // b. If next is not done, then
    // i. Set count to count + 1.
    var_count = SmiAdd(var_count.value(), SmiConstant(1));

    // ii. If count >= 2**53, then throw a RangeError.
    CSA_DCHECK(this,
               SmiLessThan(var_count.value(), SmiConstant(kMaxSafeInteger)));

    // iv. If next is not a Number, then throw a TypeError.
    TNode<Number> num = ToNumber_Inline(context, next_value);

    auto NumberIsNaN = [&](TNode<Number> number) {
      TVARIABLE(BoolT, result);
      Label is_smi(this), is_heap_number(this), end(this);
      Branch(TaggedIsSmi(number), &is_smi, &is_heap_number);
      BIND(&is_smi);
      result = BoolConstant(false);
      Goto(&end);
      BIND(&is_heap_number);
      TNode<Float64T> value = LoadHeapNumberValue(CAST(number));
      result = Float64NotEqual(value, value);
      Goto(&end);
      BIND(&end);
      return result.value();
    };
    // vi. If state is not not-a-number, then
    Label if_not_nan(this);
    GotoIf(WordNotEqual(var_state.value(), IntPtrConstant(kStateNaN)),
           &if_not_nan);
    Goto(&loop);

    BIND(&if_not_nan);
    {
      Label if_is_nan(this), if_is_pos_inf(this), if_is_neg_inf(this),
          if_is_finite(this), end(this);
      GotoIf(NumberIsNaN(num), &if_is_nan);
      GotoIf(TaggedEqual(num, InfinityStringConstant()), &if_is_pos_inf);
      GotoIf(TaggedEqual(num, MinusInfinityStringConstant()), &if_is_neg_inf);
      Goto(&if_is_finite);

      BIND(&if_is_nan);
      {
        var_state = IntPtrConstant(kStateNaN);
        Goto(&end);
      }

      BIND(&if_is_pos_inf);
      {
        Label if_state_is_neg_inf(this), if_state_is_not_neg_inf(this);
        Branch(
            WordEqual(var_state.value(), IntPtrConstant(kStateMinusInfinity)),
            &if_state_is_neg_inf, &if_state_is_not_neg_inf);
        BIND(&if_state_is_neg_inf);
        {
          var_state = IntPtrConstant(kStateNaN);
          Goto(&if_state_is_not_neg_inf);
        }
        BIND(&if_state_is_not_neg_inf);
        {
          var_state = IntPtrConstant(kStatePlusInfinity);
          Goto(&end);
        }
      }

      BIND(&if_is_neg_inf);
      {
        Label if_state_is_pos_inf(this), if_state_is_not_pos_inf(this);
        Branch(WordEqual(var_state.value(), IntPtrConstant(kStatePlusInfinity)),
               &if_state_is_pos_inf, &if_state_is_not_pos_inf);
        BIND(&if_state_is_pos_inf);
        {
          var_state = IntPtrConstant(kStateNaN);
          Goto(&if_state_is_not_pos_inf);
        }
        BIND(&if_state_is_not_pos_inf);
        {
          var_state = IntPtrConstant(kStateMinusInfinity);
          Goto(&end);
        }
      }

      BIND(&if_is_finite);
      {
        Label if_not_minus_zero(this);
        GotoIf(TaggedNotEqual(num, SmiConstant(0)), &if_not_minus_zero);
        GotoIf(Float64NotEqual(ChangeNumberToFloat64(num), Float64Constant(0)),
               &if_not_minus_zero);
        Goto(&end);

        BIND(&if_not_minus_zero);
        {
          Label if_state_is_finite(this);
          GotoIf(WordEqual(var_state.value(), IntPtrConstant(kStateMinusZero)),
                 &if_state_is_finite);
          GotoIf(WordEqual(var_state.value(), IntPtrConstant(kStateFinite)),
                 &if_state_is_finite);
          Goto(&end);

          BIND(&if_state_is_finite);
          {
            var_state = IntPtrConstant(kStateFinite);
            CallBuiltin(Builtin::kXsumSmallAdd1, context, accumulator, num);
            Goto(&end);
          }
        }
      }
      BIND(&end);
    }
    Goto(&loop);
  }

  BIND(&done);
  BIND(&done);
  Label return_nan(this), return_pos_inf(this), return_neg_inf(this),
      return_minus_zero(this), return_finite(this);
  GotoIf(WordEqual(var_state.value(), IntPtrConstant(kStateNaN)), &return_nan);
  GotoIf(WordEqual(var_state.value(), IntPtrConstant(kStatePlusInfinity)),
         &return_pos_inf);
  GotoIf(WordEqual(var_state.value(), IntPtrConstant(kStateMinusInfinity)),
         &return_neg_inf);
  GotoIf(WordEqual(var_state.value(), IntPtrConstant(kStateMinusZero)),
         &return_minus_zero);
  Goto(&return_finite);

  BIND(&return_nan);
  return NanConstant();

  BIND(&return_pos_inf);
  return AllocateHeapNumberWithValue(Float64Constant(V8_INFINITY));

  BIND(&return_neg_inf);
  return AllocateHeapNumberWithValue(Float64Constant(-V8_INFINITY));

  BIND(&return_minus_zero);
  return MinusZeroConstant();

  BIND(&return_finite);
  return CAST(CallBuiltin(Builtin::kXsumSmallRound, context, accumulator));
}

}  // namespace internal
}  // namespace v8
