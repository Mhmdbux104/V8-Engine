// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-temporal-instant.h"

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-temporal-instant-inl.h"
#include "src/objects/js-temporal-time-zone-inl.h"
#include "src/objects/js-temporal-zoned-date-time-inl.h"
#include "src/objects/js-temporal.h"
#include "src/objects/objects-inl.h"

namespace v8 {
namespace internal {
using temporal::DurationRecord;
using temporal::creator::CreateTemporalInstant;
using temporal::creator::SystemInstant;
using temporal::fields::ToLimitedTemporalDuration;
using temporal::options::GetOptionsObject;
using temporal::options::Increment;
using temporal::options::Precision;
using temporal::options::RoundingMode;
using temporal::options::Unit;
using temporal::writer::TemporalInstantToString;

// #sec-temporal.now.instant
MaybeHandle<JSTemporalInstant> JSTemporalInstant::Now(Isolate* isolate) {
  return SystemInstant(isolate);
}

// #sec-temporal.instant
MaybeHandle<JSTemporalInstant> JSTemporalInstant::Constructor(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    Handle<Object> epoch_nanoseconds_obj) {
  // 1. If NewTarget is undefined, then
  if (new_target->IsUndefined()) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR(isolate,
                    NewTypeError(MessageTemplate::kMethodInvokedOnWrongType,
                                 isolate->factory()->NewStringFromStaticChars(
                                     "Temporal.Instant")),
                    JSTemporalInstant);
  }
  // 2. Let epochNanoseconds be ? ToBigInt(epochNanoseconds).
  Handle<BigInt> epoch_nanoseconds;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, epoch_nanoseconds,
                             BigInt::FromObject(isolate, epoch_nanoseconds_obj),
                             JSTemporalInstant);
  // 3. If ! IsValidEpochNanoseconds(epochNanoseconds) is false, throw a
  // RangeError exception.
  if (!IsValidEpochNanoseconds(isolate, epoch_nanoseconds)) {
    THROW_NEW_ERROR(isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
                    JSTemporalInstant);
  }
  // 4. Return ? CreateTemporalInstant(epochNanoseconds, NewTarget).
  return CreateTemporalInstant(isolate, target, new_target, epoch_nanoseconds);
}

namespace {

MaybeHandle<BigInt> ParseTemporalInstant(Isolate* isolate,
                                         Handle<String> iso_string){
    TEMPORAL_UNIMPLEMENTED(BigInt)}

// The logic in Temporal.Instant.fromEpochSeconds, fromEpochMilliseconds,
// fromEpochMicroseconds, and fromEpochNanoseconds are all the same except a
// scaling factor, code all of them into the follow function.
MaybeHandle<JSTemporalInstant> ScaleToNanosecondsVerifyAndMake(
    Isolate* isolate, Handle<Object> epoch_Xseconds_obj, uint32_t scale) {
  // 1. Set epochMicroseconds to ? ToBigInt(epochMicroseconds).
  Handle<BigInt> epoch_Xseconds;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, epoch_Xseconds,
                             BigInt::FromObject(isolate, epoch_Xseconds_obj),
                             JSTemporalInstant);
  // 2. Let epochNanoseconds be epochXseconds × scaleℤ.
  Handle<BigInt> epoch_nanoseconds;
  if (scale == 1) {
    epoch_nanoseconds = epoch_Xseconds;
  } else {
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, epoch_nanoseconds,
        BigInt::Multiply(isolate, BigInt::FromUint64(isolate, scale),
                         epoch_Xseconds),
        JSTemporalInstant);
  }
  // 3. If ! IsValidEpochNanoseconds(epochNanoseconds) is false, throw a
  // RangeError exception.
  if (!JSTemporalInstant::IsValidEpochNanoseconds(isolate, epoch_nanoseconds)) {
    THROW_NEW_ERROR(isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
                    JSTemporalInstant);
  }
  return CreateTemporalInstant(isolate, epoch_nanoseconds);
}
}  // namespace

// #sec-temporal.instant.from
MaybeHandle<JSTemporalInstant> JSTemporalInstant::From(Isolate* isolate,
                                                       Handle<Object> item) {
  //  1. If Type(item) is Object and item has an [[InitializedTemporalInstant]]
  //  internal slot, then
  if (item->IsJSTemporalInstant()) {
    // a. Return ? CreateTemporalInstant(item.[[Nanoseconds]]).
    Handle<BigInt> nanoseconds =
        Handle<BigInt>(JSTemporalInstant::cast(*item).nanoseconds(), isolate);
    return CreateTemporalInstant(isolate, nanoseconds);
  }
  // 2. Return ? ToTemporalInstant(item).
  return ToTemporalInstant(isolate, item);
}

// #sec-temporal.instant.fromepochseconds
MaybeHandle<JSTemporalInstant> JSTemporalInstant::FromEpochSeconds(
    Isolate* isolate, Handle<Object> epoch_seconds) {
  return ScaleToNanosecondsVerifyAndMake(isolate, epoch_seconds, 1000000000);
}
// #sec-temporal.instant.fromepochmilliseconds
MaybeHandle<JSTemporalInstant> JSTemporalInstant::FromEpochMilliseconds(
    Isolate* isolate, Handle<Object> epoch_milliseconds) {
  return ScaleToNanosecondsVerifyAndMake(isolate, epoch_milliseconds, 1000000);
}

// #sec-temporal.instant.fromepochmicroseconds
MaybeHandle<JSTemporalInstant> JSTemporalInstant::FromEpochMicroseconds(
    Isolate* isolate, Handle<Object> epoch_microseconds) {
  return ScaleToNanosecondsVerifyAndMake(isolate, epoch_microseconds, 1000);
}
// #sec-temporal.instant.fromepochnanoeconds
MaybeHandle<JSTemporalInstant> JSTemporalInstant::FromEpochNanoseconds(
    Isolate* isolate, Handle<Object> epoch_nanoseconds) {
  return ScaleToNanosecondsVerifyAndMake(isolate, epoch_nanoseconds, 1);
}

// #sec-temporal.instant.compare
MaybeHandle<Smi> JSTemporalInstant::Compare(Isolate* isolate,
                                            Handle<Object> one_obj,
                                            Handle<Object> two_obj) {
  // 1. Set one to ? ToTemporalInstant(one).
  Handle<JSTemporalInstant> one;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, one, ToTemporalInstant(isolate, one_obj),
                             Smi);
  // 2. Set two to ? ToTemporalInstant(two).
  Handle<JSTemporalInstant> two;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, two, ToTemporalInstant(isolate, two_obj),
                             Smi);
  // 3. Return 𝔽(! CompareEpochNanoseconds(one.[[Nanoseconds]],
  // two.[[Nanoseconds]])).
  return CompareEpochNanoseconds(isolate,
                                 Handle<BigInt>(one->nanoseconds(), isolate),
                                 Handle<BigInt>(two->nanoseconds(), isolate));
}

// #sec-temporal.instant.prototype.add
MaybeHandle<JSTemporalInstant> JSTemporalInstant::Add(
    Isolate* isolate, Handle<JSTemporalInstant> handle,
    Handle<Object> temporal_duration_like) {
  // 1. Let instant be the this value.
  // 2. Perform ? RequireInternalSlot(instant, [[InitializedTemporalInstant]]).
  // 3. Let duration be ? ToLimitedTemporalDuration(temporalDurationLike, «
  // "years", "months", "weeks", "days" »).
  Maybe<DurationRecord> maybe_duration = ToLimitedTemporalDuration(
      isolate, temporal_duration_like,
      std::set<Unit>({Unit::kYear, Unit::kMonth, Unit::kWeek, Unit::kDay}));
  MAYBE_RETURN(maybe_duration, Handle<JSTemporalInstant>());
  DurationRecord duration = maybe_duration.FromJust();
  // 4. Let ns be ? AddInstant(instant.[[EpochNanoseconds]], duration.[[Hours]],
  // duration.[[Minutes]], duration.[[Seconds]], duration.[[Milliseconds]],
  // duration.[[Microseconds]], duration.[[Nanoseconds]]).
  Handle<BigInt> ns;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, ns,
      JSTemporalInstant::AddInstant(
          isolate, Handle<BigInt>(handle->nanoseconds(), isolate),
          duration.hours, duration.minutes, duration.seconds,
          duration.milliseconds, duration.microseconds, duration.nanoseconds),
      JSTemporalInstant);
  // 5. Return ! CreateTemporalInstant(ns).
  return CreateTemporalInstant(isolate, ns);
}

// #sec-temporal.instant.prototype.subtract
MaybeHandle<JSTemporalInstant> JSTemporalInstant::Subtract(
    Isolate* isolate, Handle<JSTemporalInstant> handle,
    Handle<Object> temporal_duration_like) {
  // 1. Let instant be the this value.
  // 2. Perform ? RequireInternalSlot(instant, [[InitializedTemporalInstant]]).
  // 3. Let duration be ? ToLimitedTemporalDuration(temporalDurationLike, «
  // "years", "months", "weeks", "days" »).
  Maybe<DurationRecord> maybe_duration = ToLimitedTemporalDuration(
      isolate, temporal_duration_like,
      std::set<Unit>({Unit::kYear, Unit::kMonth, Unit::kWeek, Unit::kDay}));
  MAYBE_RETURN(maybe_duration, Handle<JSTemporalInstant>());
  DurationRecord duration = maybe_duration.FromJust();
  // 4. Let ns be ? AddInstant(instant.[[EpochNanoseconds]],
  // −duration.[[Hours]], −duration.[[Minutes]], −duration.[[Seconds]],
  // −duration.[[Milliseconds]], −duration.[[Microseconds]],
  // −duration.[[Nanoseconds]]).
  Handle<BigInt> ns;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, ns,
      JSTemporalInstant::AddInstant(
          isolate, Handle<BigInt>(handle->nanoseconds(), isolate),
          -duration.hours, -duration.minutes, -duration.seconds,
          -duration.milliseconds, -duration.microseconds,
          -duration.nanoseconds),
      JSTemporalInstant);
  // 5. Return ! CreateTemporalInstant(ns).
  return CreateTemporalInstant(isolate, ns);
}

// #sec-temporal.instant.prototype.until
MaybeHandle<JSTemporalDuration> JSTemporalInstant::Until(
    Isolate* isolate, Handle<JSTemporalInstant> handle, Handle<Object> other,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalDuration)}

// #sec-temporal.instant.prototype.since
MaybeHandle<JSTemporalDuration> JSTemporalInstant::Since(
    Isolate* isolate, Handle<JSTemporalInstant> handle, Handle<Object> other,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalDuration)}

// #sec-temporal.instant.prototype.round
MaybeHandle<JSTemporalInstant> JSTemporalInstant::Round(
    Isolate* isolate, Handle<JSTemporalInstant> handle,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalInstant)}

// #sec-temporal.instant.prototype.equals
MaybeHandle<Oddball> JSTemporalInstant::Equals(Isolate* isolate,
                                               Handle<JSTemporalInstant> handle,
                                               Handle<Object> other_obj) {
  // 1. Let instant be the this value.
  // 2. Perform ? RequireInternalSlot(instant, [[InitializedTemporalInstant]]).
  // 3. Set other to ? ToTemporalInstant(other).
  Handle<JSTemporalInstant> other;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, other,
                             ToTemporalInstant(isolate, other_obj), Oddball);
  // 4. If instant.[[Nanoseconds]] ≠ other.[[Nanoseconds]], return false.
  // 5. Return true.
  return BigInt::CompareToBigInt(
             Handle<BigInt>(handle->nanoseconds(), isolate),
             Handle<BigInt>(other->nanoseconds(), isolate)) ==
                 ComparisonResult::kEqual
             ? isolate->factory()->true_value()
             : isolate->factory()->false_value();
}

namespace {

MaybeHandle<BigInt> RoundNumberToIncrement(Isolate* isolate, Handle<BigInt> x,
                                           Handle<BigInt> increment,
                                           RoundingMode rounding_mode) {
  Handle<BigInt> rounded;
  // TODO(ftang) change code to respect rounding_mode
  ASSIGN_RETURN_ON_EXCEPTION(isolate, rounded,
                             BigInt::Divide(isolate, x, increment), BigInt);
  return BigInt::Multiply(isolate, rounded, increment);
}

MaybeHandle<BigInt> RoundTemporalInstant(Isolate* isolate, Handle<BigInt> ns,
                                         Increment increment, Unit unit,
                                         RoundingMode rounding_mode) {
  Handle<BigInt> increment_ns;
  int64_t factor;
  switch (increment) {
    case Increment::k1:
      factor = 1;
      break;
    case Increment::k10:
      factor = 10;
      break;
    case Increment::k100:
      factor = 100;
      break;
    default:
      UNREACHABLE();
  }
  switch (unit) {
    case Unit::kHour:
      factor *= 3600000000000;
      break;
    case Unit::kMinute:
      factor *= 60000000000;
      break;
    case Unit::kSecond:
      factor *= 1000000000;
      break;
    case Unit::kMillisecond:
      factor *= 1000000;
      break;
    case Unit::kMicrosecond:
      factor *= 1000;
      break;
    case Unit::kNanosecond:
      break;
    default:
      UNREACHABLE();
  }
  return RoundNumberToIncrement(
      isolate, ns, BigInt::FromUint64(isolate, factor), rounding_mode);
}
}  // namespace

MaybeHandle<String> JSTemporalInstant::ToString(
    Isolate* isolate, Handle<JSTemporalInstant> instant,
    Handle<Object> options_obj) {
  // 1. Let instant be the this value.
  // 2. Perform ? RequireInternalSlot(instant, [[InitializedTemporalInstant]]).
  Handle<JSReceiver> options;
  const char* service = "Temporal.Instant.prototype.toString";
  // 3. Set options to ? GetOptionsObject(options).
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, options_obj, service),
                             String);
  // 4. Let timeZone be ? Get(options, "timeZone").
  Handle<Object> time_zone;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, time_zone,
      Object::GetPropertyOrElement(isolate, options,
                                   isolate->factory()->timeZone_string()),
      String);

  // 5. If timeZone is not undefined, then
  if (!time_zone->IsUndefined(isolate)) {
    // a. Set timeZone to ? ToTemporalTimeZone(timeZone).
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, time_zone,
        JSTemporalTimeZone::ToTemporalTimeZone(isolate, time_zone), String);
  }

  // 6. Let precision be ? ToSecondsStringPrecision(options).
  Precision precision = Precision::kAuto;  // TODO(ftang) change me
  Increment increment = Increment::k1;     // TODO(ftang) change me
  Unit unit = Unit::kMillisecond;          // TODO(ftang) change me

  // 7. Let roundingMode be ? ToTemporalRoundingMode(options, "trunc").
  RoundingMode rounding_mode = RoundingMode::kTrunc;  // TODO(ftang) change me

  // 8. Let ns be ℝ(instant.[[Nanoseconds]]).
  Handle<BigInt> ns = Handle<BigInt>(instant->nanoseconds(), isolate);

  // 9. Let roundedNs be ? RoundTemporalInstant(ns, precision.[[Increment]],
  // precision.[[Unit]], roundingMode).
  Handle<BigInt> rounded_ns;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, rounded_ns,
      RoundTemporalInstant(isolate, ns, increment, unit, rounding_mode),
      String);

  // 10. Let roundedInstant be ? CreateTemporalInstant(roundedNs).
  Handle<JSTemporalInstant> rounded_instant;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, rounded_instant,
                             CreateTemporalInstant(isolate, rounded_ns),
                             String);

  // 11. Return ? TemporalInstantToString(roundedInstant, timeZone,
  // precision.[[Precision]]).
  return TemporalInstantToString(isolate, rounded_instant, time_zone,
                                 precision);
}

// #sec-temporal.instant.prototype.tolocalestring
MaybeHandle<String> JSTemporalInstant::ToLocaleString(
    Isolate* isolate, Handle<JSTemporalInstant> handle, Handle<Object> locales,
    Handle<Object> options) {
  TEMPORAL_UNIMPLEMENTED(String)
  // 1. Let instant be the this value.
  // 2. Perform ? RequireInternalSlot(instant, [[InitializedTemporalInstant]]).
  // 3. Return ? TemporalInstantToString(instant, undefined, "auto").
  return TemporalInstantToString(
      isolate, handle, isolate->factory()->undefined_value(), Precision::kAuto);
}

// #sec-temporal.instant.prototype.tojson
MaybeHandle<String> JSTemporalInstant::ToJSON(
    Isolate* isolate, Handle<JSTemporalInstant> handle) {
  // 1. Let instant be the this value.
  // 2. Perform ? RequireInternalSlot(instant, [[InitializedTemporalInstant]]).
  // 3. Return ? TemporalInstantToString(instant, undefined, "auto").
  return TemporalInstantToString(
      isolate, handle, isolate->factory()->undefined_value(), Precision::kAuto);
}

// #sec-temporal.instant.prototype.tozoneddatetime
MaybeHandle<JSTemporalZonedDateTime> JSTemporalInstant::ToZonedDateTime(
    Isolate* isolate, Handle<JSTemporalInstant> handle,
    Handle<Object> item){TEMPORAL_UNIMPLEMENTED(JSTemporalZonedDateTime)}

// #sec-temporal.instant.prototype.tozoneddatetimeiso
MaybeHandle<JSTemporalZonedDateTime> JSTemporalInstant::ToZonedDateTimeISO(
    Isolate* isolate, Handle<JSTemporalInstant> handle, Handle<Object> item) {
  TEMPORAL_UNIMPLEMENTED(JSTemporalZonedDateTime)
}

// Abstract Operations
// #sec-temporal-isvalidepochnanoseconds
bool JSTemporalInstant::IsValidEpochNanoseconds(
    Isolate* isolate, Handle<BigInt> epoch_nanoseconds) {
  // 1. Assert: Type(epochNanoseconds) is BigInt.
  // 2. If epochNanoseconds < −86400ℤ × 1017ℤ or epochNanoseconds > 86400ℤ ×
  // 1017ℤ, then a. Return false.
  // 3. Return true.
  Handle<BigInt> upper_bound =
      BigInt::Multiply(
          isolate, BigInt::FromUint64(isolate, 86400),
          BigInt::Exponentiate(isolate, BigInt::FromUint64(isolate, 10),
                               BigInt::FromUint64(isolate, 17))
              .ToHandleChecked())
          .ToHandleChecked();
  Handle<BigInt> lower_bound = BigInt::UnaryMinus(isolate, upper_bound);
  return !(BigInt::CompareToBigInt(epoch_nanoseconds, lower_bound) ==
               ComparisonResult::kLessThan ||
           BigInt::CompareToBigInt(epoch_nanoseconds, upper_bound) ==
               ComparisonResult::kGreaterThan);
}

// #sec-temporal-createtemporalcalendar
MaybeHandle<JSTemporalInstant> JSTemporalInstant::ToTemporalInstant(
    Isolate* isolate, Handle<Object> item) {
  // 1. If Type(item) is Object, then
  // a. If item has an [[InitializedTemporalInstant]] internal slot, then
  if (item->IsJSTemporalInstant()) {
    // i. Return item.
    return Handle<JSTemporalInstant>(JSTemporalInstant::cast(*item), isolate);
  }
  // b. If item has an [[InitializedTemporalZonedDateTime]] internal slot, then
  if (item->IsJSTemporalZonedDateTime()) {
    // i. Return ! CreateTemporalInstant(item.[[Nanoseconds]]).
    Handle<BigInt> nanoseconds = Handle<BigInt>(
        JSTemporalZonedDateTime::cast(*item).nanoseconds(), isolate);
    return CreateTemporalInstant(isolate, nanoseconds);
  }
  // 2. Let string be ? ToString(item).
  Handle<String> string;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, string, Object::ToString(isolate, item),
                             JSTemporalInstant);

  // 3. Let epochNanoseconds be ? ParseTemporalInstant(string).
  Handle<BigInt> epoch_nanoseconds;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, epoch_nanoseconds,
                             ParseTemporalInstant(isolate, string),
                             JSTemporalInstant);

  // 4. Return ? CreateTemporalInstant(ℤ(epochNanoseconds)).
  return CreateTemporalInstant(isolate, epoch_nanoseconds);
}

// #sec-temporal-compareepochnanoseconds
MaybeHandle<Smi> JSTemporalInstant::CompareEpochNanoseconds(
    Isolate* isolate, Handle<BigInt> one, Handle<BigInt> two) {
  ComparisonResult result = BigInt::CompareToBigInt(one, two);
  // 1. If epochNanosecondsOne > epochNanosecondsTwo, return 1.
  return Handle<Smi>(
      result != ComparisonResult::kEqual
          ?
          // 2. If epochNanosecondsOne < epochNanosecondsTwo, return -1.
          Smi::FromInt(result == ComparisonResult::kGreaterThan ? 1 : -1)
          :
          // 3. Return 0.
          Smi::zero(),
      isolate);
}

// #sec-temporal-addinstant
MaybeHandle<BigInt> JSTemporalInstant::AddInstant(
    Isolate* isolate, Handle<BigInt> epoch_nanoseconds, int32_t hours,
    int32_t minutes, int32_t seconds, int32_t milliseconds,
    int32_t microseconds, int32_t nanoseconds) {
  // 1. Assert: hours, minutes, seconds, milliseconds, microseconds, and
  // nanoseconds are integer Number values.
  // 2. Let result be epochNanoseconds + ℤ(nanoseconds) +
  // ℤ(microseconds) × 1000ℤ + ℤ(milliseconds) × 106ℤ + ℤ(seconds) × 109ℤ +
  // ℤ(minutes) × 60ℤ × 109ℤ + ℤ(hours) × 3600ℤ × 109ℤ.
  Handle<BigInt> result;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, result,
      BigInt::Add(isolate, epoch_nanoseconds,
                  BigInt::FromInt64(isolate, nanoseconds)),
      BigInt);
  Handle<BigInt> temp;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, temp,
      BigInt::Multiply(isolate, BigInt::FromInt64(isolate, microseconds),
                       BigInt::FromInt64(isolate, 1000)),
      BigInt);
  ASSIGN_RETURN_ON_EXCEPTION(isolate, result,
                             BigInt::Add(isolate, result, temp), BigInt);

  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, temp,
      BigInt::Multiply(isolate, BigInt::FromInt64(isolate, milliseconds),
                       BigInt::FromInt64(isolate, 1000000)),
      BigInt);
  ASSIGN_RETURN_ON_EXCEPTION(isolate, result,
                             BigInt::Add(isolate, result, temp), BigInt);

  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, temp,
      BigInt::Multiply(isolate, BigInt::FromInt64(isolate, seconds),
                       BigInt::FromInt64(isolate, 1000000000)),
      BigInt);
  ASSIGN_RETURN_ON_EXCEPTION(isolate, result,
                             BigInt::Add(isolate, result, temp), BigInt);

  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, temp,
      BigInt::Multiply(isolate, BigInt::FromInt64(isolate, minutes),
                       BigInt::FromInt64(isolate, 1000000000)),
      BigInt);
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, temp,
      BigInt::Multiply(isolate, temp, BigInt::FromInt64(isolate, 60)), BigInt);
  ASSIGN_RETURN_ON_EXCEPTION(isolate, result,
                             BigInt::Add(isolate, result, temp), BigInt);

  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, temp,
      BigInt::Multiply(isolate, BigInt::FromInt64(isolate, hours),
                       BigInt::FromInt64(isolate, 1000000000)),
      BigInt);
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, temp,
      BigInt::Multiply(isolate, temp, BigInt::FromInt64(isolate, 3600)),
      BigInt);
  ASSIGN_RETURN_ON_EXCEPTION(isolate, result,
                             BigInt::Add(isolate, result, temp), BigInt);

  // 3. If ! IsValidEpochNanoseconds(result) is false, throw a RangeError
  // exception.
  if (!JSTemporalInstant::IsValidEpochNanoseconds(isolate, result)) {
    THROW_NEW_ERROR(isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
                    BigInt);
  }
  // 4. Return result.
  return result;
}

}  // namespace internal
}  // namespace v8
