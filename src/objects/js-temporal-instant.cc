// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-temporal-objects-inl.h"
#include "src/objects/js-temporal-objects.h"
#include "src/objects/js-temporal-operations.h"
#include "src/objects/objects-inl.h"
#include "src/objects/option-utils.h"

namespace v8 {
namespace internal {

// #sec-temporal.now.instant
MaybeHandle<JSTemporalInstant> JSTemporalInstant::Now(Isolate* isolate) {
  return temporal::SystemInstant(isolate);
}

// #sec-temporal.instant
MaybeHandle<JSTemporalInstant> JSTemporalInstant::Constructor(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    Handle<Object> epoch_nanoseconds_obj) {
  const char* method = "Temporal.Instant";
  // 1. If NewTarget is undefined, then
  if (new_target->IsUndefined()) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR(
        isolate,
        NewTypeError(MessageTemplate::kMethodInvokedOnWrongType,
                     isolate->factory()->NewStringFromAsciiChecked(method)),
        JSTemporalInstant);
  }
  // 2. Let epochNanoseconds be ? ToBigInt(epochNanoseconds).
  Handle<BigInt> epoch_nanoseconds;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, epoch_nanoseconds,
                             BigInt::FromObject(isolate, epoch_nanoseconds_obj),
                             JSTemporalInstant);
  // 3. If ! IsValidEpochNanoseconds(epochNanoseconds) is false, throw a
  // RangeError exception.
  if (!temporal::IsValidEpochNanoseconds(isolate, epoch_nanoseconds)) {
    THROW_NEW_ERROR(isolate, NEW_TEMPORAL_INVALD_ARG_RANGE_ERROR(),
                    JSTemporalInstant);
  }
  // 4. Return ? CreateTemporalInstant(epochNanoseconds, NewTarget).
  return temporal::CreateTemporalInstant(isolate, target, new_target,
                                         epoch_nanoseconds);
}

namespace {

MaybeHandle<JSTemporalInstant> ScaleNumberToNanosecondsVerifyAndMake(
    Isolate* isolate, Handle<BigInt> bigint, uint32_t scale) {
  // 2. Let epochNanoseconds be epochXseconds × scaleℤ.
  Handle<BigInt> epoch_nanoseconds;
  if (scale == 1) {
    epoch_nanoseconds = bigint;
  } else {
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, epoch_nanoseconds,
        BigInt::Multiply(isolate, BigInt::FromUint64(isolate, scale), bigint),
        JSTemporalInstant);
  }
  // 3. If ! IsValidEpochNanoseconds(epochNanoseconds) is false, throw a
  // RangeError exception.
  if (!temporal::IsValidEpochNanoseconds(isolate, epoch_nanoseconds)) {
    THROW_NEW_ERROR(isolate, NEW_TEMPORAL_INVALD_ARG_RANGE_ERROR(),
                    JSTemporalInstant);
  }
  return temporal::CreateTemporalInstant(isolate, epoch_nanoseconds);
}

// The logic in Temporal.Instant.fromEpochSeconds and fromEpochMilliseconds,
// the same except a
// scaling factor, code all of them into the follow function.
MaybeHandle<JSTemporalInstant> ScaleNumberToNanosecondsVerifyAndMake(
    Isolate* isolate, Handle<Object> epoch_Xseconds_obj, uint32_t scale) {
  // 1. Set epochXseconds to ? ToNumber(epochXseconds).
  ASSIGN_RETURN_ON_EXCEPTION(isolate, epoch_Xseconds_obj,
                             Object::ToNumber(isolate, epoch_Xseconds_obj),
                             JSTemporalInstant);
  // 2. Set epochMilliseconds to ? NumberToBigInt(epochMilliseconds).
  Handle<BigInt> epoch_Xseconds;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, epoch_Xseconds,
                             BigInt::FromNumber(isolate, epoch_Xseconds_obj),
                             JSTemporalInstant);
  return ScaleNumberToNanosecondsVerifyAndMake(isolate, epoch_Xseconds, scale);
}

// The logic in fromEpochMicroseconds and fromEpochNanoseconds are the same
// except a scaling factor, code all of them into the follow function.
MaybeHandle<JSTemporalInstant> ScaleToNanosecondsVerifyAndMake(
    Isolate* isolate, Handle<Object> epoch_Xseconds_obj, uint32_t scale) {
  // 1. Set epochMicroseconds to ? ToBigInt(epochMicroseconds).
  Handle<BigInt> epoch_Xseconds;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, epoch_Xseconds,
                             BigInt::FromObject(isolate, epoch_Xseconds_obj),
                             JSTemporalInstant);
  return ScaleNumberToNanosecondsVerifyAndMake(isolate, epoch_Xseconds, scale);
}
}  // namespace

// #sec-temporal.instant.from
MaybeHandle<JSTemporalInstant> JSTemporalInstant::From(Isolate* isolate,
                                                       Handle<Object> item) {
  const char* method = "Temporal.Instant.from";
  //  1. If Type(item) is Object and item has an [[InitializedTemporalInstant]]
  //  internal slot, then
  if (item->IsJSTemporalInstant()) {
    // a. Return ? CreateTemporalInstant(item.[[Nanoseconds]]).
    Handle<BigInt> nanoseconds =
        Handle<BigInt>(JSTemporalInstant::cast(*item).nanoseconds(), isolate);
    return temporal::CreateTemporalInstant(isolate, nanoseconds);
  }
  // 2. Return ? ToTemporalInstant(item).
  return temporal::ToTemporalInstant(isolate, item, method);
}

// #sec-temporal.instant.fromepochseconds
MaybeHandle<JSTemporalInstant> JSTemporalInstant::FromEpochSeconds(
    Isolate* isolate, Handle<Object> epoch_seconds) {
  return ScaleNumberToNanosecondsVerifyAndMake(isolate, epoch_seconds,
                                               1000000000);
}
// #sec-temporal.instant.fromepochmilliseconds
MaybeHandle<JSTemporalInstant> JSTemporalInstant::FromEpochMilliseconds(
    Isolate* isolate, Handle<Object> epoch_milliseconds) {
  return ScaleNumberToNanosecondsVerifyAndMake(isolate, epoch_milliseconds,
                                               1000000);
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
  const char* method = "Temporal.Instant.compare";
  // 1. Set one to ? ToTemporalInstant(one).
  Handle<JSTemporalInstant> one;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, one, temporal::ToTemporalInstant(isolate, one_obj, method), Smi);
  // 2. Set two to ? ToTemporalInstant(two).
  Handle<JSTemporalInstant> two;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, two, temporal::ToTemporalInstant(isolate, two_obj, method), Smi);
  // 3. Return 𝔽(! CompareEpochNanoseconds(one.[[Nanoseconds]],
  // two.[[Nanoseconds]])).
  return temporal::CompareEpochNanoseconds(
      isolate, Handle<BigInt>(one->nanoseconds(), isolate),
      Handle<BigInt>(two->nanoseconds(), isolate));
}

namespace {
// #sec-temporal.instant.prototype.add
// #sec-temporal.instant.prototype.subtract
MaybeHandle<JSTemporalInstant> AddOrSubtract(
    Isolate* isolate, Handle<JSTemporalInstant> handle,
    Handle<Object> temporal_duration_like, int factor, const char* method) {
  // 1. Let instant be the this value.
  // 2. Perform ? RequireInternalSlot(instant, [[InitializedTemporalInstant]]).
  // 3. Let duration be ? ToLimitedTemporalDuration(temporalDurationLike, «
  // "years", "months", "weeks", "days" »).
  Maybe<temporal::DurationRecord> maybe_duration = ToLimitedTemporalDuration(
      isolate, temporal_duration_like,
      std::set<temporal::Unit>({temporal::Unit::kYear, temporal::Unit::kMonth,
                                temporal::Unit::kWeek, temporal::Unit::kDay}),
      method);
  MAYBE_RETURN(maybe_duration, Handle<JSTemporalInstant>());
  temporal::DurationRecord duration = maybe_duration.FromJust();
  // 4. Let ns be ? AddInstant(instant.[[EpochNanoseconds]], duration.[[Hours]],
  // duration.[[Minutes]], duration.[[Seconds]], duration.[[Milliseconds]],
  // duration.[[Microseconds]], duration.[[Nanoseconds]]).
  Handle<BigInt> ns;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, ns,
      temporal::AddInstant(
          isolate, Handle<BigInt>(handle->nanoseconds(), isolate),
          factor * duration.hours, factor * duration.minutes,
          factor * duration.seconds, factor * duration.milliseconds,
          factor * duration.microseconds, factor * duration.nanoseconds),
      JSTemporalInstant);
  // 5. Return ! CreateTemporalInstant(ns).
  return temporal::CreateTemporalInstant(isolate, ns);
}
}  // namespace

// #sec-temporal.instant.prototype.add
MaybeHandle<JSTemporalInstant> JSTemporalInstant::Add(
    Isolate* isolate, Handle<JSTemporalInstant> handle,
    Handle<Object> temporal_duration_like) {
  return AddOrSubtract(isolate, handle, temporal_duration_like, 1,
                       "Temporal.Instant.prototype.add");
}

// #sec-temporal.instant.prototype.subtract
MaybeHandle<JSTemporalInstant> JSTemporalInstant::Subtract(
    Isolate* isolate, Handle<JSTemporalInstant> handle,
    Handle<Object> temporal_duration_like) {
  return AddOrSubtract(isolate, handle, temporal_duration_like, -1,
                       "Temporal.Instant.prototype.subtract");
}

namespace {
// The common routine for until and since. The only difference is the order of
// instant.[[Nanoseconds]] and other.[[Nanoseconds]] passing in to
// DifferenceInstant
MaybeHandle<JSTemporalDuration> UntilOrSince(Isolate* isolate,
                                             Handle<JSTemporalInstant> handle,
                                             Handle<Object> other_obj,
                                             Handle<Object> options_obj,
                                             bool until, const char* method) {
  // 1. Let instant be the this value.
  // 2. Perform ? RequireInternalSlot(instant, [[InitializedTemporalInstant]]).
  // 3. Set other to ? ToTemporalInstant(other).
  Handle<JSTemporalInstant> other;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, other, temporal::ToTemporalInstant(isolate, other_obj, method),
      JSTemporalDuration);
  // 4. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, options_obj, method),
                             JSTemporalDuration);
  // 5. Let smallestUnit be ? ToSmallestTemporalUnit(options, « "year", "month",
  // "week", "day" », "nanosecond").
  Maybe<temporal::Unit> maybe_smallest_unit = ToSmallestTemporalUnit(
      isolate, options,
      std::set<temporal::Unit>({temporal::Unit::kYear, temporal::Unit::kMonth,
                                temporal::Unit::kWeek, temporal::Unit::kDay}),
      temporal::Unit::kNanosecond, method);
  MAYBE_RETURN(maybe_smallest_unit, Handle<JSTemporalDuration>());
  temporal::Unit smallest_unit = maybe_smallest_unit.FromJust();
  // 6. Let defaultLargestUnit be ! LargerOfTwoTemporalUnits("second",
  // smallestUnit).
  temporal::Unit default_largest_unit =
      LargerOfTwoTemporalUnits(isolate, temporal::Unit::kSecond, smallest_unit);
  // 7. Let largestUnit be ? ToLargestTemporalUnit(options, « "year", "month",
  // "week", "day" », "auto", defaultLargestUnit).
  Maybe<temporal::Unit> maybe_largest_unit = ToLargestTemporalUnit(
      isolate, options,
      std::set<temporal::Unit>({temporal::Unit::kYear, temporal::Unit::kMonth,
                                temporal::Unit::kWeek, temporal::Unit::kDay}),
      temporal::Unit::kAuto, default_largest_unit, method);
  MAYBE_RETURN(maybe_largest_unit, Handle<JSTemporalDuration>());
  temporal::Unit largest_unit = maybe_largest_unit.FromJust();
  // 8. Perform ? ValidateTemporalUnitRange(largestUnit, smallestUnit).
  Maybe<bool> maybe_valid =
      ValidateTemporalUnitRange(isolate, largest_unit, smallest_unit, method);
  MAYBE_RETURN(maybe_valid, Handle<JSTemporalDuration>());
  CHECK(maybe_valid.FromJust());
  // 9. Let roundingMode be ? ToTemporalRoundingMode(options, "trunc").
  Maybe<temporal::RoundingMode> maybe_rounding_mode =
      temporal::ToTemporalRoundingMode(isolate, options,
                                       temporal::RoundingMode::kTrunc, method);
  MAYBE_RETURN(maybe_rounding_mode, Handle<JSTemporalDuration>());
  temporal::RoundingMode rounding_mode = maybe_rounding_mode.FromJust();

  // 10. Let maximum be !
  // MaximumTemporalDurationRoundingIncrement(smallestUnit).
  double maximum;
  Maybe<bool> maybe_maximum = MaximumTemporalDurationRoundingIncrement(
      isolate, smallest_unit, &maximum);
  MAYBE_RETURN(maybe_maximum, Handle<JSTemporalDuration>());
  bool maximum_is_defined = maybe_maximum.FromJust();
  // 11. Let roundingIncrement be ? ToTemporalRoundingIncrement(options,
  // maximum, false).
  Maybe<int> maybe_rounding_increment = temporal::ToTemporalRoundingIncrement(
      isolate, options, maximum, maximum_is_defined, false, method);
  MAYBE_RETURN(maybe_rounding_increment, Handle<JSTemporalDuration>());
  int rounding_increment = maybe_rounding_increment.FromJust();
  // 12. Let roundedNs be ! DifferenceInstant(instant.[[Nanoseconds]],
  // other.[[Nanoseconds]], roundingIncrement, smallestUnit, roundingMode).
  Handle<BigInt> first = Handle<BigInt>(
      until ? handle->nanoseconds() : other->nanoseconds(), isolate);
  Handle<BigInt> second = Handle<BigInt>(
      until ? other->nanoseconds() : handle->nanoseconds(), isolate);
  Handle<BigInt> rounded_ns;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, rounded_ns,
      DifferenceInstant(isolate, first, second, rounding_increment,
                        smallest_unit, rounding_mode),
      JSTemporalDuration);
  // 13. Let result be ! BalanceDuration(0, 0, 0, 0, 0, 0, roundedNs,
  // largestUnit).
  double result_days = 0;
  double result_hours = 0;
  double result_minutes = 0;
  double result_seconds = 0;
  double result_milliseconds = 0;
  double result_microseconds = 0;
  double result_nanoseconds = rounded_ns->AsInt64();
  Maybe<bool> maybe_result =
      BalanceDuration(isolate, &result_days, &result_hours, &result_minutes,
                      &result_seconds, &result_milliseconds,
                      &result_microseconds, &result_nanoseconds, largest_unit);
  MAYBE_RETURN(maybe_result, Handle<JSTemporalDuration>());
  // 14. Return ? CreateTemporalDuration(0, 0, 0, 0, result.[[Hours]],
  // result.[[Minutes]], result.[[Seconds]], result.[[Milliseconds]],
  // result.[[Microseconds]], result.[[Nanoseconds]]).
  return temporal::CreateTemporalDuration(
      isolate, 0, 0, 0, 0, result_hours, result_minutes, result_seconds,
      result_milliseconds, result_microseconds, result_nanoseconds);
}

}  // namespace

// #sec-temporal.instant.prototype.until
MaybeHandle<JSTemporalDuration> JSTemporalInstant::Until(
    Isolate* isolate, Handle<JSTemporalInstant> handle, Handle<Object> other,
    Handle<Object> options) {
  return UntilOrSince(isolate, handle, other, options, true,
                      "Temporal.Instant.prototype.until");
}

// #sec-temporal.instant.prototype.since
MaybeHandle<JSTemporalDuration> JSTemporalInstant::Since(
    Isolate* isolate, Handle<JSTemporalInstant> handle, Handle<Object> other,
    Handle<Object> options) {
  return UntilOrSince(isolate, handle, other, options, false,
                      "Temporal.Instant.prototype.since");
}

// #sec-temporal.instant.prototype.round
MaybeHandle<JSTemporalInstant> JSTemporalInstant::Round(
    Isolate* isolate, Handle<JSTemporalInstant> handle,
    Handle<Object> options_obj) {
  const char* method = "Temporal.Instant.prototype.round";
  // 1. Let instant be the this value.
  // 2. Perform ? RequireInternalSlot(instant, [[InitializedTemporalInstant]]).
  // 3. If options is undefined, then
  if (options_obj->IsUndefined()) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR(isolate, NEW_TEMPORAL_INVALD_ARG_TYPE_ERROR(),
                    JSTemporalInstant);
  }
  // 4. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, options_obj, method),
                             JSTemporalInstant);
  // 5. Let smallestUnit be ? ToSmallestTemporalUnit(options, « "year", "month",
  // "week", "day" », undefined).
  Maybe<temporal::Unit> maybe_smallest_unit = ToSmallestTemporalUnit(
      isolate, options,
      std::set<temporal::Unit>({temporal::Unit::kYear, temporal::Unit::kMonth,
                                temporal::Unit::kWeek, temporal::Unit::kDay}),
      temporal::Unit::kNotPresent, method);
  MAYBE_RETURN(maybe_smallest_unit, Handle<JSTemporalInstant>());
  temporal::Unit smallest_unit = maybe_smallest_unit.FromJust();
  // 6. If smallestUnit is undefined, throw a RangeError exception.
  if (smallest_unit == temporal::Unit::kNotPresent) {
    THROW_NEW_ERROR(isolate, NEW_TEMPORAL_INVALD_ARG_RANGE_ERROR(),
                    JSTemporalInstant);
  }
  // 7. Let roundingMode be ? ToTemporalRoundingMode(options, "halfExpand").
  Maybe<temporal::RoundingMode> maybe_rounding_mode =
      temporal::ToTemporalRoundingMode(
          isolate, options, temporal::RoundingMode::kHalfExpand, method);
  MAYBE_RETURN(maybe_rounding_mode, Handle<JSTemporalInstant>());
  temporal::RoundingMode rounding_mode = maybe_rounding_mode.FromJust();
  double maximum;
  switch (smallest_unit) {
    // 8. If smallestUnit is "hour", then
    case temporal::Unit::kHour:
      // a. Let maximum be 24.
      maximum = 24;
      break;
    // 9. Else if smallestUnit is "minute", then
    case temporal::Unit::kMinute:
      // a. Let maximum be 1440.
      maximum = 1440;
      break;
    // 10. Else if smallestUnit is "second", then
    case temporal::Unit::kSecond:
      // a. Let maximum be 86400.
      maximum = 86400;
      break;
    // 11. Else if smallestUnit is "millisecond", then
    case temporal::Unit::kMillisecond:
      // a. Let maximum be 8.64 × 107.
      maximum = 86400000;
      break;
    // 12. Else if smallestUnit is "microsecond", then
    case temporal::Unit::kMicrosecond:
      // a. Let maximum be 8.64 × 1010.
      maximum = 86400000000;
      break;
    // 13. Else,
    default:
      // a. Assert: smallestUnit is "nanosecond".
      CHECK_EQ(smallest_unit, temporal::Unit::kNanosecond);
      // b. Let maximum be 8.64 × 1013.
      maximum = 86400000000000;
      break;
  }
  // 14. Let roundingIncrement be ? ToTemporalRoundingIncrement(options,
  // maximum, true).
  Maybe<int> maybe_rounding_increment = temporal::ToTemporalRoundingIncrement(
      isolate, options, maximum, true, true, method);
  MAYBE_RETURN(maybe_rounding_increment, Handle<JSTemporalInstant>());
  int rounding_increment = maybe_rounding_increment.FromJust();
  // 15. Let roundedNs be ? RoundTemporalInstant(instant.[[Nanoseconds]],
  // roundingIncrement, smallestUnit, roundingMode).
  Handle<BigInt> rounded_ns;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, rounded_ns,
      RoundTemporalInstant(isolate,
                           Handle<BigInt>(handle->nanoseconds(), isolate),
                           rounding_increment, smallest_unit, rounding_mode),
      JSTemporalInstant);
  // 16. Return ! CreateTemporalInstant(roundedNs).
  return temporal::CreateTemporalInstant(isolate, rounded_ns);
}

// #sec-temporal.instant.prototype.equals
MaybeHandle<Oddball> JSTemporalInstant::Equals(Isolate* isolate,
                                               Handle<JSTemporalInstant> handle,
                                               Handle<Object> other_obj) {
  const char* method = "Temporal.Instant.prototype.equals";
  // 1. Let instant be the this value.
  // 2. Perform ? RequireInternalSlot(instant, [[InitializedTemporalInstant]]).
  // 3. Set other to ? ToTemporalInstant(other).
  Handle<JSTemporalInstant> other;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, other, temporal::ToTemporalInstant(isolate, other_obj, method),
      Oddball);
  // 4. If instant.[[Nanoseconds]] ≠ other.[[Nanoseconds]], return false.
  // 5. Return true.
  return BigInt::CompareToBigInt(
             Handle<BigInt>(handle->nanoseconds(), isolate),
             Handle<BigInt>(other->nanoseconds(), isolate)) ==
                 ComparisonResult::kEqual
             ? isolate->factory()->true_value()
             : isolate->factory()->false_value();
}

MaybeHandle<String> JSTemporalInstant::ToString(
    Isolate* isolate, Handle<JSTemporalInstant> instant,
    Handle<Object> options_obj) {
  // 1. Let instant be the this value.
  // 2. Perform ? RequireInternalSlot(instant, [[InitializedTemporalInstant]]).
  Handle<JSReceiver> options;
  const char* method = "Temporal.Instant.prototype.toString";
  // 3. Set options to ? GetOptionsObject(options).
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, options, GetOptionsObject(isolate, options_obj, method), String);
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
        temporal::ToTemporalTimeZone(isolate, time_zone, method), String);
  }

  // 6. Let precision be ? ToSecondsStringPrecision(options).
  temporal::Precision precision;
  double increment;
  temporal::Unit unit;
  Maybe<bool> maybe_precision = ToSecondsStringPrecision(
      isolate, options, &precision, &increment, &unit, method);
  MAYBE_RETURN(maybe_precision, Handle<String>());

  // 7. Let roundingMode be ? ToTemporalRoundingMode(options, "trunc").
  Maybe<temporal::RoundingMode> maybe_rounding_mode =
      temporal::ToTemporalRoundingMode(isolate, options,
                                       temporal::RoundingMode::kTrunc, method);
  MAYBE_RETURN(maybe_rounding_mode, Handle<String>());
  temporal::RoundingMode rounding_mode = maybe_rounding_mode.FromJust();

  // 8. Let ns be ℝ(instant.[[Nanoseconds]]).
  Handle<BigInt> ns = Handle<BigInt>(instant->nanoseconds(), isolate);

  // 9. Let roundedNs be ? RoundTemporalInstant(ns, precision.[[Increment]],
  // precision.[[Unit]], roundingMode).
  Handle<BigInt> rounded_ns;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, rounded_ns,
                             temporal::RoundTemporalInstant(
                                 isolate, ns, increment, unit, rounding_mode),
                             String);

  // 10. Let roundedInstant be ? CreateTemporalInstant(roundedNs).
  Handle<JSTemporalInstant> rounded_instant;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, rounded_instant,
      temporal::CreateTemporalInstant(isolate, rounded_ns), String);

  // 11. Return ? TemporalInstantToString(roundedInstant, timeZone,
  // precision.[[Precision]]).
  return TemporalInstantToString(isolate, rounded_instant, time_zone,
                                 precision);
}

// #sec-temporal.instant.prototype.tolocalestring
MaybeHandle<String> JSTemporalInstant::ToLocaleString(
    Isolate* isolate, Handle<JSTemporalInstant> handle, Handle<Object> locales,
    Handle<Object> options) {
  // 1. Let instant be the this value.
  // 2. Perform ? RequireInternalSlot(instant, [[InitializedTemporalInstant]]).
  // 3. Return ? TemporalInstantToString(instant, undefined, "auto").
  return TemporalInstantToString(isolate, handle,
                                 isolate->factory()->undefined_value(),
                                 temporal::Precision::kAuto);
}

// #sec-temporal.instant.prototype.tojson
MaybeHandle<String> JSTemporalInstant::ToJSON(
    Isolate* isolate, Handle<JSTemporalInstant> handle) {
  // 1. Let instant be the this value.
  // 2. Perform ? RequireInternalSlot(instant, [[InitializedTemporalInstant]]).
  // 3. Return ? TemporalInstantToString(instant, undefined, "auto").
  return TemporalInstantToString(isolate, handle,
                                 isolate->factory()->undefined_value(),
                                 temporal::Precision::kAuto);
}

// #sec-temporal.instant.prototype.tozoneddatetime
MaybeHandle<JSTemporalZonedDateTime> JSTemporalInstant::ToZonedDateTime(
    Isolate* isolate, Handle<JSTemporalInstant> handle,
    Handle<Object> item_obj) {
  const char* method = "Temporal.Instant.prototype.toZonedDateTime";
  Factory* factory = isolate->factory();
  // 1. Let instant be the this value.
  // 2. Perform ? RequireInternalSlot(instant, [[InitializedTemporalInstant]]).
  // 3. If Type(item) is not Object, then
  if (!item_obj->IsJSReceiver()) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR(isolate, NEW_TEMPORAL_INVALD_ARG_TYPE_ERROR(),
                    JSTemporalZonedDateTime);
  }
  Handle<JSReceiver> item = Handle<JSReceiver>::cast(item_obj);
  // 4. Let calendarLike be ? Get(item, "calendar").
  Handle<Object> calendar_like;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, calendar_like,
      Object::GetPropertyOrElement(isolate, item, factory->calendar_string()),
      JSTemporalZonedDateTime);
  // 5. If calendarLike is undefined, then
  if (calendar_like->IsUndefined()) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR(isolate, NEW_TEMPORAL_INVALD_ARG_TYPE_ERROR(),
                    JSTemporalZonedDateTime);
  }
  // 6. Let calendar be ? ToTemporalCalendar(calendarLike).
  Handle<JSReceiver> calendar;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, calendar,
      temporal::ToTemporalCalendar(isolate, calendar_like, method),
      JSTemporalZonedDateTime);

  // 7. Let temporalTimeZoneLike be ? Get(item, "timeZone").
  Handle<Object> temporal_time_zone_like;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, temporal_time_zone_like,
      Object::GetPropertyOrElement(isolate, item, factory->timeZone_string()),
      JSTemporalZonedDateTime);
  // 8. If temporalTimeZoneLike is undefined, then
  if (calendar_like->IsUndefined()) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR(isolate, NEW_TEMPORAL_INVALD_ARG_TYPE_ERROR(),
                    JSTemporalZonedDateTime);
  }
  // 9. Let timeZone be ? ToTemporalTimeZone(temporalTimeZoneLike).
  Handle<JSReceiver> time_zone;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, time_zone,
      temporal::ToTemporalTimeZone(isolate, temporal_time_zone_like, method),
      JSTemporalZonedDateTime);
  // 10. Return ? CreateTemporalZonedDateTime(instant.[[Nanoseconds]], timeZone,
  // calendar).
  return temporal::CreateTemporalZonedDateTime(
      isolate, Handle<BigInt>(handle->nanoseconds(), isolate), time_zone,
      calendar);
}

// #sec-temporal.instant.prototype.tozoneddatetimeiso
MaybeHandle<JSTemporalZonedDateTime> JSTemporalInstant::ToZonedDateTimeISO(
    Isolate* isolate, Handle<JSTemporalInstant> handle,
    Handle<Object> item_obj) {
  const char* method = "Temporal.Instant.prototype.toZonedDateTimeISO";
  Factory* factory = isolate->factory();
  // 1. Let instant be the this value.
  // 2. Perform ? RequireInternalSlot(instant, [[InitializedTemporalInstant]]).
  // 3. If Type(item) is Object, then
  if (item_obj->IsJSReceiver()) {
    Handle<JSReceiver> item = Handle<JSReceiver>::cast(item_obj);
    // a. Let timeZoneProperty be ? Get(item, "timeZone").
    Handle<Object> time_zone_property;
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, time_zone_property,
        Object::GetPropertyOrElement(isolate, item, factory->timeZone_string()),
        JSTemporalZonedDateTime);
    // b. If timeZoneProperty is not undefined, then
    if (!time_zone_property->IsUndefined()) {
      // i. Set item to timeZoneProperty.
      item_obj = time_zone_property;
    }
  }
  // 4. Let timeZone be ? ToTemporalTimeZone(item).
  Handle<JSReceiver> time_zone;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, time_zone,
      temporal::ToTemporalTimeZone(isolate, item_obj, method),
      JSTemporalZonedDateTime);
  // 5. Let calendar be ! GetISO8601Calendar().
  Handle<JSTemporalCalendar> calendar;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, calendar,
                             temporal::GetISO8601Calendar(isolate),
                             JSTemporalZonedDateTime);
  // 6. Return ? CreateTemporalZonedDateTime(instant.[[Nanoseconds]], timeZone,
  // calendar).
  return temporal::CreateTemporalZonedDateTime(
      isolate, Handle<BigInt>(handle->nanoseconds(), isolate), time_zone,
      calendar);
}

}  // namespace internal
}  // namespace v8
