// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-utils-gen.h"
#include "src/builtins/number-builtins-reducer-inl.h"
#include "src/codegen/turboshaft-builtins-assembler-inl.h"
#include "src/common/globals.h"

namespace v8::internal {

#include "src/compiler/turboshaft/define-assembler-macros.inc"

using namespace compiler::turboshaft;  // NOLINT(build/namespaces)

class NumberBuiltinsAssemblerTS
    : public TurboshaftBuiltinsAssembler<NumberBuiltinsReducer,
                                         FeedbackCollectorReducer> {
 public:
  using Base = TurboshaftBuiltinsAssembler<NumberBuiltinsReducer,
                                           FeedbackCollectorReducer>;

  using Base::Asm;
  using Base::Base;

  V<Float64> SmiToFloat64(V<Smi> smi) {
    return ChangeInt32ToFloat64(UntagSmi(smi));
  }

  V<Word32> IsAdditiveSafeIntegerFeedbackEnabled() {
    if (Is64()) {
      // FIXME:
      return __ Word32Constant(1);
      // return
      // LoadRuntimeFlag(ExternalReference::additive_safe_int_feedback_flag());
    } else {
      return __ Word32Constant(0);
    }
  }

  V<Float64> LoadHeapNumberValue(V<HeapNumber> heap_number) {
    return __ LoadField(heap_number,
                        AccessBuilderTS::ForHeapNumberOrOddballOrHoleValue());
  }

  V<Smi> TrySmiAdd(V<Smi> lhs, V<Smi> rhs, Label<>& if_overflow,
                   bool overflow_unlikely = false) {
    // FIXME:
    return lhs;
  }

  V<Word32> IsAdditiveSafeIntegerFeedback(V<Object> value) {
    // FIXME:
    return __ Word32Constant(1);
  }

  V<Object> AddWithFeedback(V<Context> context, V<Object> lhs, V<Object> rhs,
                            UpdateFeedbackMode update_feedback_mode,
                            bool rhs_known_smi) {
    Label<Object> done(this);
    Label<Float64, Float64> do_fadd(this);
    Label<> check_rhsisoddball(this);  // TODO

    IF (ObjectIsSmi(lhs)) {
      Comment("lhs is Smi");
      V<Smi> lhs_smi = V<Smi>::Cast(lhs);

      if (!rhs_known_smi) {
        IF_NOT (ObjectIsSmi(rhs)) {
          // Check if the {rhs} is a HeapNumber.
          V<HeapObject> rhs_heap_object = V<HeapObject>::Cast(rhs);
          GOTO_IF_NOT(HeapObjectIsNumber(rhs_heap_object), check_rhsisoddball);

          IF (IsAdditiveSafeIntegerFeedback(V<HeapNumber>::Cast(rhs))) {
            CombineFeedback(BinaryOperationFeedback::kAdditiveSafeInteger);
          } ELSE {
            CombineFeedback(BinaryOperationFeedback::kNumber);
          }

          GOTO(do_fadd, SmiToFloat64(lhs_smi),
               LoadHeapNumberValue(V<HeapNumber>::Cast(rhs_heap_object)));
        }
      }

      // rhs is smi
      Comment("perform smi operation");
      Label<> if_overflow(this);
      // If rhs is known to be an Smi we want to fast path Smi operation. This
      // is for AddSmi operation. For the normal Add operation, we want to fast
      // path both Smi and Number operations, so this path should not be marked
      // as Deferred.
      V<Smi> rhs_smi = V<Smi>::Cast(rhs);
      V<Smi> smi_result = TrySmiAdd(lhs_smi, rhs_smi, if_overflow,
                                    /*overflow unlikely*/ rhs_known_smi);
      // Not overflowed.
      CombineFeedback(BinaryOperationFeedback::kSignedSmall);
      GOTO(done, smi_result);

      BIND(if_overflow);
      {
        IF (IsAdditiveSafeIntegerFeedbackEnabled()) {
          CombineFeedback(BinaryOperationFeedback::kAdditiveSafeInteger);
        } ELSE {
          CombineFeedback(BinaryOperationFeedback::kNumber);
        }
        GOTO(do_fadd, SmiToFloat64(lhs_smi), SmiToFloat64(rhs_smi));
      }
    } ELSE IF (HeapObjectIsNumber(V<HeapObject>::Cast(lhs))) {
      V<HeapNumber> lhs_heap_number = V<HeapNumber>::Cast(lhs);
      if (!rhs_known_smi) {
        IF_NOT (ObjectIsSmi(rhs)) {
          // Check if the {rhs} is a HeapNumber.
          V<HeapObject> rhs_heap_object = V<HeapObject>::Cast(rhs);
          GOTO_IF_NOT(HeapObjectIsNumber(rhs_heap_object), check_rhsisoddball);
          V<Float64> lhs_f64 = LoadHeapNumberValue(lhs_heap_number);
          V<Float64> rhs_f64 = LoadHeapNumberValue(V<HeapNumber>::Cast(rhs));

          CombineFeedback(BinaryOperationFeedback::kNumber);
          GOTO_IF_NOT(IsAdditiveSafeIntegerFeedback(lhs), do_fadd, lhs_f64,
                      rhs_f64);
          GOTO_IF_NOT(IsAdditiveSafeIntegerFeedback(rhs), do_fadd, lhs_f64,
                      rhs_f64);

          OverwriteFeedback(BinaryOperationFeedback::kAdditiveSafeInteger);
          GOTO(do_fadd, lhs_f64, rhs_f64);
        }
      }

      IF (IsAdditiveSafeIntegerFeedbackEnabled()) {
        CombineFeedback(BinaryOperationFeedback::kAdditiveSafeInteger);
      } ELSE {
        CombineFeedback(BinaryOperationFeedback::kNumber);
      }
      GOTO(do_fadd, LoadHeapNumberValue(lhs_heap_number),
           SmiToFloat64(V<Smi>::Cast(rhs)));
    } ELSE IF(InstanceTypeEqual(LoadInstanceType(lhs), ODDBALL_TYPE)) {
      // No checks on rhs are done yet. We just know lhs is an Oddball.
      GOTO_IF(ObjectIsNumber(rhs), call_with_oddball_feedback);
      GOTO(check_rhsisoddball);
    } ELSE {
      // Check if the {rhs} is a smi, and exit the string and bigint check early
      // if it is.
      GOTO_IF(ObjectIsSmi(rhs), call_with_any_feedback);
      V<Word32> lhs_instance_type = LoadInstanceType(lhs);

      IF(IsStringInstanceType(lhs_instance_type)) {
        V<Word32> rhs_instance_type = LoadInstanceType(rhs);

        IF(IsStringInstanceType(rhs_instance_type)) {
          // Fast path where both {lhs} and {rhs} are strings. Since {lhs} is a
          // string we no longer need an Oddball check.
          CombineFeedback(BinaryOperationFeedback::kString);
          V<Object> result = CallBuiltin(Builtin::kStringAdd_CheckNone, context(), lhs, rhs);
          GOTO(done, result);
        } ELSE IF(IsStringWrapper(rhs)) {
          // lhs is a string and rhs is a string wrapper.
          V<PropertyCell> to_primitive_protector =
            StringWrapperToPrimitiveProtectorConstant();
          GOTO_IF(TaggedEqual(LoadObjectField(to_primitive_protector, PropertyCell::kValueOffset),
            SmiConstant(Protectors::kProtectorInvalid)), call_with_any_feedback);

          CombineFeedback(BinaryOperationFeedback::kStringOrStringWrapper);
          V<String> rhs_string = LoadJSPrimitiveWrapperValue(rhs_heap_object);
          V<Object> result = CallBuiltin(Builtin::kStringAdd_CheckNone, context(), lhs, rhs_string);
          GOTO(done, result);
        } ELSE {
          GOTO(call_with_any_feedback);
        }
      } ELSE IF(IsBigIntInstanceType(lhs_instance_type)) {
        GOTO_IF_NOT(IsBigInt(rhs), call_with_any_feedback);
        if (Is64()) {
          GotoIfLargeBigInt(lhs, bigint);
          GotoIfLargeBigInt(rhs, bigint);
          GOTO(bigint64);
        } else {
          GOTO(bigint);
        }
      } ELSE {
        GOTO(call_with_any_feedback);
      }
    }

    // FIXME
    GOTO(done, __ SmiConstant(Smi::zero()));

    BIND(do_fadd, lhs_f64, rhs_f64);
    {
      V<Float64> result_f64 = Float64Add(lhs_f64, rhs_f64);
      V<Object> result = AllocateHeapNumberWithValue(result_f64, factory());

      IF(IsAdditiveSafeIntegerFeedbackEnabled()) {
        IF(FeedbackIs(BinaryOperationFeedback::kAdditiveSafeInteger)) {
          IF_NOT(IsAdditiveSafeIntegerFeedback(result)) {
            CombineFeedback(BinaryOperationFeedback::kNumber);
          }
        }
      }

      GOTO(done, result);
    }


    BIND(check_rhsisoddball);
    {
      // Check if rhs is an oddball. At this point we know lhs is either a
      // Smi or number or oddball and rhs is not a number or Smi.
      V<Word32> rhs_instance_type = LoadInstanceType(rhs);
      GOTO_IF(InstanceTypeEqual(rhs_instance_type, ODDBALL_TYPE), call_with_oddball_feedback);

      GOTO(call_with_any_feedback);
    }

    // FIXME:
    BIND(check_rhsisoddball);
    GOTO(done, __ SmiConstant(Smi::zero()));

    BIND(done, result);
    return result;

#if 0
TNode<Object> BinaryOpAssembler::Generate_AddWithFeedback(
    const LazyNode<Context>& context, TNode<Object> lhs, TNode<Object> rhs,
    TNode<UintPtrT> slot_id, const LazyNode<HeapObject>& maybe_feedback_vector,
    UpdateFeedbackMode update_feedback_mode, bool rhs_known_smi) {
  // Shared entry for floating point addition.
  Label do_fadd(this), if_lhsisnotnumber(this, Label::kDeferred),
      check_rhsisoddball(this, Label::kDeferred),
      call_with_oddball_feedback(this), call_with_any_feedback(this),
      call_add_stub(this), end(this), bigint(this, Label::kDeferred),
      bigint64(this);
  TVARIABLE(Float64T, var_fadd_lhs);
  TVARIABLE(Float64T, var_fadd_rhs);
  TVARIABLE(Smi, var_type_feedback);
  TVARIABLE(Object, var_result);

  // Check if the {lhs} is a Smi or a HeapObject.
  Label if_lhsissmi(this);
  // If rhs is known to be an Smi we want to fast path Smi operation. This is
  // for AddSmi operation. For the normal Add operation, we want to fast path
  // both Smi and Number operations, so this path should not be marked as
  // Deferred.
  Label if_lhsisnotsmi(this,
                       rhs_known_smi ? Label::kDeferred : Label::kNonDeferred);
  // Branch(TaggedIsNotSmi(lhs), &if_lhsisnotsmi, &if_lhsissmi);

  auto IsAdditiveSafeIntegerFeedback = [&](TNode<Float64T> value) {
    return Select<BoolT>(
        IsAdditiveSafeIntegerFeedbackEnabled(),
        [&] { return IsAdditiveSafeInteger(value); },
        [&] { return BoolConstant(false); });
  };

//  BIND(&if_lhsissmi);
//  {
//    Comment("lhs is Smi");
//    TNode<Smi> lhs_smi = CAST(lhs);
//    if (!rhs_known_smi) {
//      // Check if the {rhs} is also a Smi.
//      Label if_rhsissmi(this), if_rhsisnotsmi(this);
//      Branch(TaggedIsSmi(rhs), &if_rhsissmi, &if_rhsisnotsmi);
//
//      BIND(&if_rhsisnotsmi);
//      {
//        // Check if the {rhs} is a HeapNumber.
//        TNode<HeapObject> rhs_heap_object = CAST(rhs);
//        GotoIfNot(IsHeapNumber(rhs_heap_object), &check_rhsisoddball);
//
//        var_fadd_lhs = SmiToFloat64(lhs_smi);
//        var_fadd_rhs = LoadHeapNumberValue(rhs_heap_object);
//        var_type_feedback = SelectSmiConstant(
//            IsAdditiveSafeIntegerFeedback(var_fadd_rhs.value()),
//            BinaryOperationFeedback::kAdditiveSafeInteger,
//            BinaryOperationFeedback::kNumber);
//        Goto(&do_fadd);
//      }
//
//      BIND(&if_rhsissmi);
//    }
//
//    {
//      Comment("perform smi operation");
//      // If rhs is known to be an Smi we want to fast path Smi operation. This
//      // is for AddSmi operation. For the normal Add operation, we want to fast
//      // path both Smi and Number operations, so this path should not be marked
//      // as Deferred.
//      TNode<Smi> rhs_smi = CAST(rhs);
//      Label if_overflow(this,
//                        rhs_known_smi ? Label::kDeferred : Label::kNonDeferred);
//      TNode<Smi> smi_result = TrySmiAdd(lhs_smi, rhs_smi, &if_overflow);
//      // Not overflowed.
//      {
//        var_type_feedback = SmiConstant(BinaryOperationFeedback::kSignedSmall);
//        UpdateFeedback(var_type_feedback.value(), maybe_feedback_vector(),
//                       slot_id, update_feedback_mode);
//        var_result = smi_result;
//        Goto(&end);
//      }
//
//      BIND(&if_overflow);
//      {
//        var_fadd_lhs = SmiToFloat64(lhs_smi);
//        var_fadd_rhs = SmiToFloat64(rhs_smi);
//        var_type_feedback =
//            SelectSmiConstant(IsAdditiveSafeIntegerFeedbackEnabled(),
//                              BinaryOperationFeedback::kAdditiveSafeInteger,
//                              BinaryOperationFeedback::kNumber);
//        Goto(&do_fadd);
//      }
//    }
//  }

//   BIND(&if_lhsisnotsmi);
//   {
//     // Check if {lhs} is a HeapNumber.
//     TNode<HeapObject> lhs_heap_object = CAST(lhs);
//     GotoIfNot(IsHeapNumber(lhs_heap_object), &if_lhsisnotnumber);
// 
//     if (!rhs_known_smi) {
//       // Check if the {rhs} is Smi.
//       Label if_rhsissmi(this), if_rhsisnotsmi(this);
//       Branch(TaggedIsSmi(rhs), &if_rhsissmi, &if_rhsisnotsmi);
// 
//       BIND(&if_rhsisnotsmi);
//       {
//         // Check if the {rhs} is a HeapNumber.
//         TNode<HeapObject> rhs_heap_object = CAST(rhs);
//         GotoIfNot(IsHeapNumber(rhs_heap_object), &check_rhsisoddball);
// 
//         var_fadd_lhs = LoadHeapNumberValue(lhs_heap_object);
//         var_fadd_rhs = LoadHeapNumberValue(rhs_heap_object);
//         var_type_feedback = SmiConstant(BinaryOperationFeedback::kNumber);
//         GotoIfNot(IsAdditiveSafeIntegerFeedback(var_fadd_lhs.value()),
//                   &do_fadd);
//         GotoIfNot(IsAdditiveSafeIntegerFeedback(var_fadd_rhs.value()),
//                   &do_fadd);
//         var_type_feedback =
//             SmiConstant(BinaryOperationFeedback::kAdditiveSafeInteger);
//         Goto(&do_fadd);
//       }
// 
//       BIND(&if_rhsissmi);
//     }
//     {
//       var_fadd_lhs = LoadHeapNumberValue(lhs_heap_object);
//       var_fadd_rhs = SmiToFloat64(CAST(rhs));
//       var_type_feedback =
//           SelectSmiConstant(IsAdditiveSafeIntegerFeedback(var_fadd_lhs.value()),
//                             BinaryOperationFeedback::kAdditiveSafeInteger,
//                             BinaryOperationFeedback::kNumber);
//       Goto(&do_fadd);
//     }
//   }

//   BIND(&do_fadd);
//   {
//     TNode<Float64T> value =
//         Float64Add(var_fadd_lhs.value(), var_fadd_rhs.value());
//     TNode<HeapNumber> result = AllocateHeapNumberWithValue(value);
//     var_result = result;
// 
//     Label AdditiveSafeInteger_overflow_check_done(this);
//     GotoIfNot(IsAdditiveSafeIntegerFeedbackEnabled(),
//               &AdditiveSafeInteger_overflow_check_done);
//     {
//       GotoIfNot(
//           SmiEqual(var_type_feedback.value(),
//                    SmiConstant(BinaryOperationFeedback::kAdditiveSafeInteger)),
//           &AdditiveSafeInteger_overflow_check_done);
//       GotoIf(IsAdditiveSafeIntegerFeedback(value),
//              &AdditiveSafeInteger_overflow_check_done);
//       var_type_feedback = SmiConstant(BinaryOperationFeedback::kNumber);
//       Goto(&AdditiveSafeInteger_overflow_check_done);
//     }
//     BIND(&AdditiveSafeInteger_overflow_check_done);
// 
//     UpdateFeedback(var_type_feedback.value(), maybe_feedback_vector(), slot_id,
//                    update_feedback_mode);
//     Goto(&end);
//   }

//  BIND(&if_lhsisnotnumber);
//  {
//    // No checks on rhs are done yet. We just know lhs is not a number or Smi.
//    Label if_lhsisoddball(this), if_lhsisnotoddball(this);
//    TNode<Uint16T> lhs_instance_type = LoadInstanceType(CAST(lhs));
//    TNode<BoolT> lhs_is_oddball =
//        InstanceTypeEqual(lhs_instance_type, ODDBALL_TYPE);
//    Branch(lhs_is_oddball, &if_lhsisoddball, &if_lhsisnotoddball);
//
//    BIND(&if_lhsisoddball);
//    {
//      GotoIf(TaggedIsSmi(rhs), &call_with_oddball_feedback);
//
//      // Check if {rhs} is a HeapNumber.
//      Branch(IsHeapNumber(CAST(rhs)), &call_with_oddball_feedback,
//             &check_rhsisoddball);
//    }
//
//    BIND(&if_lhsisnotoddball);
//    {
//      // Check if the {rhs} is a smi, and exit the string and bigint check early
//      // if it is.
//      GotoIf(TaggedIsSmi(rhs), &call_with_any_feedback);
//      TNode<HeapObject> rhs_heap_object = CAST(rhs);
//
//      Label lhs_is_string(this), lhs_is_bigint(this);
//      GotoIf(IsStringInstanceType(lhs_instance_type), &lhs_is_string);
//      GotoIf(IsBigIntInstanceType(lhs_instance_type), &lhs_is_bigint);
//      Goto(&call_with_any_feedback);
//
//      BIND(&lhs_is_bigint);
//      {
//        GotoIfNot(IsBigInt(rhs_heap_object), &call_with_any_feedback);
//        if (Is64()) {
//          GotoIfLargeBigInt(CAST(lhs), &bigint);
//          GotoIfLargeBigInt(CAST(rhs), &bigint);
//          Goto(&bigint64);
//        } else {
//          Goto(&bigint);
//        }
//      }
//
//      BIND(&lhs_is_string);
//      {
//        Label lhs_is_string_rhs_is_not_string(this);
//
//        TNode<Uint16T> rhs_instance_type = LoadInstanceType(rhs_heap_object);
//
//        // Fast path where both {lhs} and {rhs} are strings. Since {lhs} is a
//        // string we no longer need an Oddball check.
//        GotoIfNot(IsStringInstanceType(rhs_instance_type),
//                  &lhs_is_string_rhs_is_not_string);
//
//        var_type_feedback = SmiConstant(BinaryOperationFeedback::kString);
//        UpdateFeedback(var_type_feedback.value(), maybe_feedback_vector(),
//                       slot_id, update_feedback_mode);
//        var_result =
//            CallBuiltin(Builtin::kStringAdd_CheckNone, context(), lhs, rhs);
//
//        Goto(&end);
//
//        BIND(&lhs_is_string_rhs_is_not_string);
//
//        GotoIfNot(IsStringWrapper(rhs_heap_object), &call_with_any_feedback);
//
//        // lhs is a string and rhs is a string wrapper.
//
//        TNode<PropertyCell> to_primitive_protector =
//            StringWrapperToPrimitiveProtectorConstant();
//        GotoIf(TaggedEqual(LoadObjectField(to_primitive_protector,
//                                           PropertyCell::kValueOffset),
//                           SmiConstant(Protectors::kProtectorInvalid)),
//               &call_with_any_feedback);
//
//        var_type_feedback =
//            SmiConstant(BinaryOperationFeedback::kStringOrStringWrapper);
//        UpdateFeedback(var_type_feedback.value(), maybe_feedback_vector(),
//                       slot_id, update_feedback_mode);
//        TNode<String> rhs_string =
//            CAST(LoadJSPrimitiveWrapperValue(CAST(rhs_heap_object)));
//        var_result = CallBuiltin(Builtin::kStringAdd_CheckNone, context(), lhs,
//                                 rhs_string);
//        Goto(&end);
//      }
//    }
//  }
  // TODO(v8:12199): Support "string wrapper + string" concatenation too.

//  BIND(&check_rhsisoddball);
//  {
//    // Check if rhs is an oddball. At this point we know lhs is either a
//    // Smi or number or oddball and rhs is not a number or Smi.
//    TNode<Uint16T> rhs_instance_type = LoadInstanceType(CAST(rhs));
//    TNode<BoolT> rhs_is_oddball =
//        InstanceTypeEqual(rhs_instance_type, ODDBALL_TYPE);
//    GotoIf(rhs_is_oddball, &call_with_oddball_feedback);
//    Goto(&call_with_any_feedback);
//  }

  if (Is64()) {
    BIND(&bigint64);
    {
      // Both {lhs} and {rhs} are of BigInt type and can fit in 64-bit
      // registers.
      Label if_overflow(this);
      TVARIABLE(UintPtrT, lhs_raw);
      TVARIABLE(UintPtrT, rhs_raw);
      BigIntToRawBytes(CAST(lhs), &lhs_raw, &lhs_raw);
      BigIntToRawBytes(CAST(rhs), &rhs_raw, &rhs_raw);
      var_result = BigIntFromInt64(
          TryIntPtrAdd(UncheckedCast<IntPtrT>(lhs_raw.value()),
                       UncheckedCast<IntPtrT>(rhs_raw.value()), &if_overflow));

      var_type_feedback = SmiConstant(BinaryOperationFeedback::kBigInt64);
      UpdateFeedback(var_type_feedback.value(), maybe_feedback_vector(),
                     slot_id, update_feedback_mode);
      Goto(&end);

      BIND(&if_overflow);
      Goto(&bigint);
    }
  }

  BIND(&bigint);
  {
    // Both {lhs} and {rhs} are of BigInt type.
    Label bigint_too_big(this);
    var_result = CallBuiltin(Builtin::kBigIntAddNoThrow, context(), lhs, rhs);
    // Check for sentinel that signals BigIntTooBig exception.
    GotoIf(TaggedIsSmi(var_result.value()), &bigint_too_big);

    var_type_feedback = SmiConstant(BinaryOperationFeedback::kBigInt);
    UpdateFeedback(var_type_feedback.value(), maybe_feedback_vector(), slot_id,
                   update_feedback_mode);
    Goto(&end);

    BIND(&bigint_too_big);
    {
      // Update feedback to prevent deopt loop.
      UpdateFeedback(SmiConstant(BinaryOperationFeedback::kAny),
                     maybe_feedback_vector(), slot_id, update_feedback_mode);
      ThrowRangeError(context(), MessageTemplate::kBigIntTooBig);
    }
  }

  BIND(&call_with_oddball_feedback);
  {
    var_type_feedback = SmiConstant(BinaryOperationFeedback::kNumberOrOddball);
    Goto(&call_add_stub);
  }

  BIND(&call_with_any_feedback);
  {
    var_type_feedback = SmiConstant(BinaryOperationFeedback::kAny);
    Goto(&call_add_stub);
  }

  BIND(&call_add_stub);
  {
    UpdateFeedback(var_type_feedback.value(), maybe_feedback_vector(), slot_id,
                   update_feedback_mode);
    var_result = CallBuiltin(Builtin::kAdd, context(), lhs, rhs);
    Goto(&end);
  }

//  BIND(&end);
//  return var_result.value();
}
#endif
  }
};

// #ifdef V8_ENABLE_EXPERIMENTAL_TSA_BUILTINS

TS_BUILTIN(Add_WithFeedback, NumberBuiltinsAssemblerTS) {
  // TODO(nicohartmann): It would be great to deduce the parameter type from the
  // Descriptor directly.
  V<Object> lhs = Parameter<Object>(Descriptor::kLeft);
  V<Object> rhs = Parameter<Object>(Descriptor::kRight);
  V<Context> context = Parameter<Context>(Descriptor::kContext);
  V<FeedbackVector> feedback_vector =
      Parameter<FeedbackVector>(Descriptor::kFeedbackVector);
  V<WordPtr> slot = Parameter<WordPtr>(Descriptor::kSlot);

  SetFeedbackSlot(slot);
  SetFeedbackVector(feedback_vector);

  V<Object> result = AddWithFeedback(
      context, lhs, rhs, UpdateFeedbackMode::kGuaranteedFeedback, false);
  Return(result);
}

TS_BUILTIN(BitwiseNot_WithFeedback, NumberBuiltinsAssemblerTS) {
  // TODO(nicohartmann): It would be great to deduce the parameter type from the
  // Descriptor directly.
  V<Object> value = Parameter<Object>(Descriptor::kValue);
  V<Context> context = Parameter<Context>(Descriptor::kContext);
  V<FeedbackVector> feedback_vector =
      Parameter<FeedbackVector>(Descriptor::kFeedbackVector);
  V<WordPtr> slot = Parameter<WordPtr>(Descriptor::kSlot);

  SetFeedbackSlot(slot);
  SetFeedbackVector(feedback_vector);

  V<Object> result = BitwiseNot(context, value);
  Return(result);
}

// #endif  // V8_ENABLE_EXPERIMENTAL_TSA_BUILTINS

#include "src/compiler/turboshaft/undef-assembler-macros.inc"

}  // namespace v8::internal
