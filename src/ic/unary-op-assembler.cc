// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/ic/unary-op-assembler.h"

#include "src/common/globals.h"

namespace v8 {
namespace internal {

// Unary op helper classes.
namespace {

class UnaryNumericOpAssembler : public CodeStubAssembler {
 public:
  explicit UnaryNumericOpAssembler(compiler::CodeAssemblerState* state)
      : CodeStubAssembler(state) {}
  virtual ~UnaryNumericOpAssembler() = default;

 protected:
  // Must return a tagged value.
  virtual TNode<Number> SmiOp(TNode<Smi> smi_value,
                              TVariable<Smi>* var_feedback, Label* do_float_op,
                              TVariable<Float64T>* var_float) = 0;
  // Must return a Float64 value.
  virtual TNode<Float64T> FloatOp(TNode<Float64T> float_value) = 0;
  // Must return a tagged value.
  virtual TNode<HeapObject> BigIntOp(TNode<Context> context,
                                     TNode<HeapObject> bigint_value) = 0;

  TNode<Object> UnaryOpWithFeedback(TNode<Context> context, TNode<Object> value,
                                    TNode<UintPtrT> slot,
                                    TNode<HeapObject> maybe_feedback_vector) {
    TVARIABLE(Object, var_value, value);
    TVARIABLE(Object, var_result);
    TVARIABLE(Float64T, var_float_value);
    TVARIABLE(Smi, var_feedback, SmiConstant(BinaryOperationFeedback::kNone));
    Label start(this, {&var_value, &var_feedback}), end(this);
    Label do_float_op(this, &var_float_value);
    Goto(&start);
    // We might have to try again after ToNumeric conversion.
    BIND(&start);
    {
      Label if_smi(this), if_heapnumber(this), if_oddball(this);
      Label if_bigint(this, Label::kDeferred);
      Label if_other(this, Label::kDeferred);
      TNode<Object> value = var_value.value();
      GotoIf(TaggedIsSmi(value), &if_smi);

      TNode<HeapObject> value_heap_object = CAST(value);
      TNode<Map> map = LoadMap(value_heap_object);
      GotoIf(IsHeapNumberMap(map), &if_heapnumber);
      TNode<Uint16T> instance_type = LoadMapInstanceType(map);
      GotoIf(IsBigIntInstanceType(instance_type), &if_bigint);
      Branch(InstanceTypeEqual(instance_type, ODDBALL_TYPE), &if_oddball,
             &if_other);

      BIND(&if_smi);
      {
        var_result =
            SmiOp(CAST(value), &var_feedback, &do_float_op, &var_float_value);
        Goto(&end);
      }

      BIND(&if_heapnumber);
      {
        var_float_value = LoadHeapNumberValue(value_heap_object);
        Goto(&do_float_op);
      }

      BIND(&if_bigint);
      {
        var_result = BigIntOp(context, value_heap_object);
        CombineFeedback(&var_feedback, BinaryOperationFeedback::kBigInt);
        Goto(&end);
      }

      BIND(&if_oddball);
      {
        // We do not require an Or with earlier feedback here because once we
        // convert the value to a number, we cannot reach this path. We can
        // only reach this path on the first pass when the feedback is kNone.
        CSA_ASSERT(this, SmiEqual(var_feedback.value(),
                                  SmiConstant(BinaryOperationFeedback::kNone)));
        OverwriteFeedback(&var_feedback,
                          BinaryOperationFeedback::kNumberOrOddball);
        var_value =
            LoadObjectField(value_heap_object, Oddball::kToNumberOffset);
        Goto(&start);
      }

      BIND(&if_other);
      {
        // We do not require an Or with earlier feedback here because once we
        // convert the value to a number, we cannot reach this path. We can
        // only reach this path on the first pass when the feedback is kNone.
        CSA_ASSERT(this, SmiEqual(var_feedback.value(),
                                  SmiConstant(BinaryOperationFeedback::kNone)));
        OverwriteFeedback(&var_feedback, BinaryOperationFeedback::kAny);
        var_value = CallBuiltin(Builtins::kNonNumberToNumeric, context,
                                value_heap_object);
        Goto(&start);
      }
    }

    BIND(&do_float_op);
    {
      CombineFeedback(&var_feedback, BinaryOperationFeedback::kNumber);
      var_result =
          AllocateHeapNumberWithValue(FloatOp(var_float_value.value()));
      Goto(&end);
    }

    BIND(&end);
    UpdateFeedback(var_feedback.value(), maybe_feedback_vector, slot);
    return var_result.value();
  }
};

class NegateAssemblerImpl : public UnaryNumericOpAssembler {
 public:
  explicit NegateAssemblerImpl(compiler::CodeAssemblerState* state)
      : UnaryNumericOpAssembler(state) {}

  TNode<Object> Negate(TNode<Context> context, TNode<Object> value,
                       TNode<UintPtrT> slot,
                       TNode<HeapObject> maybe_feedback_vector) {
    return UnaryOpWithFeedback(context, value, slot, maybe_feedback_vector);
  }

 private:
  TNode<Number> SmiOp(TNode<Smi> smi_value, TVariable<Smi>* var_feedback,
                      Label* do_float_op,
                      TVariable<Float64T>* var_float) override {
    TVARIABLE(Number, var_result);
    Label if_zero(this), if_min_smi(this), end(this);
    // Return -0 if operand is 0.
    GotoIf(SmiEqual(smi_value, SmiConstant(0)), &if_zero);

    // Special-case the minimum Smi to avoid overflow.
    GotoIf(SmiEqual(smi_value, SmiConstant(Smi::kMinValue)), &if_min_smi);

    // Else simply subtract operand from 0.
    CombineFeedback(var_feedback, BinaryOperationFeedback::kSignedSmall);
    var_result = SmiSub(SmiConstant(0), smi_value);
    Goto(&end);

    BIND(&if_zero);
    CombineFeedback(var_feedback, BinaryOperationFeedback::kNumber);
    var_result = MinusZeroConstant();
    Goto(&end);

    BIND(&if_min_smi);
    *var_float = SmiToFloat64(smi_value);
    Goto(do_float_op);

    BIND(&end);
    return var_result.value();
  }

  TNode<Float64T> FloatOp(TNode<Float64T> float_value) override {
    return Float64Neg(float_value);
  }

  TNode<HeapObject> BigIntOp(TNode<Context> context,
                             TNode<HeapObject> bigint_value) override {
    return CAST(CallRuntime(Runtime::kBigIntUnaryOp, context, bigint_value,
                            SmiConstant(Operation::kNegate)));
  }
};

class IncDecAssembler : public UnaryNumericOpAssembler {
 public:
  explicit IncDecAssembler(compiler::CodeAssemblerState* state)
      : UnaryNumericOpAssembler(state) {}

  TNode<Object> Decrement(TNode<Context> context, TNode<Object> value,
                          TNode<UintPtrT> slot,
                          TNode<HeapObject> maybe_feedback_vector) {
    op_ = Operation::kDecrement;
    return UnaryOpWithFeedback(context, value, slot, maybe_feedback_vector);
  }

  TNode<Object> Increment(TNode<Context> context, TNode<Object> value,
                          TNode<UintPtrT> slot,
                          TNode<HeapObject> maybe_feedback_vector) {
    op_ = Operation::kIncrement;
    return UnaryOpWithFeedback(context, value, slot, maybe_feedback_vector);
  }

 private:
  Operation op() {
    DCHECK(op_ == Operation::kIncrement || op_ == Operation::kDecrement);
    return op_;
  }

  TNode<Number> SmiOp(TNode<Smi> value, TVariable<Smi>* var_feedback,
                      Label* do_float_op,
                      TVariable<Float64T>* var_float) override {
    TNode<Smi> one = SmiConstant(1);
    Label if_overflow(this), if_notoverflow(this);
    TNode<Smi> result = op() == Operation::kIncrement
                            ? TrySmiAdd(value, one, &if_overflow)
                            : TrySmiSub(value, one, &if_overflow);
    Goto(&if_notoverflow);

    BIND(&if_overflow);
    {
      *var_float = SmiToFloat64(value);
      Goto(do_float_op);
    }

    BIND(&if_notoverflow);
    CombineFeedback(var_feedback, BinaryOperationFeedback::kSignedSmall);
    return result;
  }

  TNode<Float64T> FloatOp(TNode<Float64T> float_value) override {
    return op() == Operation::kIncrement
               ? Float64Add(float_value, Float64Constant(1.0))
               : Float64Sub(float_value, Float64Constant(1.0));
  }

  TNode<HeapObject> BigIntOp(TNode<Context> context,
                             TNode<HeapObject> bigint_value) override {
    return CAST(CallRuntime(Runtime::kBigIntUnaryOp, context, bigint_value,
                            SmiConstant(op())));
  }

 private:
  Operation op_ = Operation::kEqual;  // Dummy initialization.
};

}  // namespace

TNode<Object> UnaryOpAssembler::Generate_BitwiseNotWithFeedback(
    TNode<Context> context, TNode<Object> value, TNode<UintPtrT> slot,
    TNode<HeapObject> maybe_feedback_vector) {
  TVARIABLE(Word32T, var_word32);
  TVARIABLE(Smi, var_feedback);
  TVARIABLE(BigInt, var_bigint);
  TVARIABLE(Object, var_result);
  Label if_number(this), if_bigint(this, Label::kDeferred), out(this);
  TaggedToWord32OrBigIntWithFeedback(context, value, &if_number, &var_word32,
                                     &if_bigint, &var_bigint, &var_feedback);

  // Number case.
  BIND(&if_number);
  var_result =
      ChangeInt32ToTagged(Signed(Word32BitwiseNot(var_word32.value())));
  TNode<Smi> result_type = SelectSmiConstant(
      TaggedIsSmi(var_result.value()), BinaryOperationFeedback::kSignedSmall,
      BinaryOperationFeedback::kNumber);
  UpdateFeedback(SmiOr(result_type, var_feedback.value()),
                 maybe_feedback_vector, slot);
  Goto(&out);

  // BigInt case.
  BIND(&if_bigint);
  UpdateFeedback(SmiConstant(BinaryOperationFeedback::kBigInt),
                 maybe_feedback_vector, slot);
  var_result = CallRuntime(Runtime::kBigIntUnaryOp, context, var_bigint.value(),
                           SmiConstant(Operation::kBitwiseNot));
  Goto(&out);

  BIND(&out);
  return var_result.value();
}

TNode<Object> UnaryOpAssembler::Generate_DecrementWithFeedback(
    TNode<Context> context, TNode<Object> value, TNode<UintPtrT> slot,
    TNode<HeapObject> maybe_feedback_vector) {
  IncDecAssembler a(state());
  return a.Decrement(context, value, slot, maybe_feedback_vector);
}

TNode<Object> UnaryOpAssembler::Generate_IncrementWithFeedback(
    TNode<Context> context, TNode<Object> value, TNode<UintPtrT> slot,
    TNode<HeapObject> maybe_feedback_vector) {
  IncDecAssembler a(state());
  return a.Increment(context, value, slot, maybe_feedback_vector);
}

TNode<Object> UnaryOpAssembler::Generate_NegateWithFeedback(
    TNode<Context> context, TNode<Object> value, TNode<UintPtrT> slot,
    TNode<HeapObject> maybe_feedback_vector) {
  NegateAssemblerImpl a(state());
  return a.Negate(context, value, slot, maybe_feedback_vector);
}

}  // namespace internal
}  // namespace v8
