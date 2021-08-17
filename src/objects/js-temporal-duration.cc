// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-temporal-duration.h"

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/numbers/conversions-inl.h"
#include "src/objects/js-objects-inl.h"
#include "src/objects/js-temporal-create-object.h"
#include "src/objects/js-temporal-duration-inl.h"
#include "src/objects/js-temporal-fields.h"
#include "src/objects/js-temporal-math-inl.h"
#include "src/objects/js-temporal-math.h"
#include "src/objects/js-temporal-options.h"
#include "src/objects/js-temporal-to-object.h"
#include "src/objects/js-temporal-to-string.h"
#include "src/objects/js-temporal.h"
#include "src/objects/objects-inl.h"
#include "unicode/unistr.h"

namespace v8 {
namespace internal {

using temporal::DurationRecord;
using temporal::converter::ToRelativeTemporalObject;
using temporal::converter::ToTemporalDuration;
using temporal::creator::CreateTemporalDuration;
using temporal::fields::ToLimitedTemporalDuration;
using temporal::math::AddDuration;
using temporal::math::CalculateOffsetShift;
using temporal::math::DurationSign;
using temporal::math::IsValidDuration;
using temporal::math::RoundDuration;
using temporal::math::TotalDurationNanoseconds;
using temporal::math::UnbalanceDurationRelative;
using temporal::options::GetOptionsObject;
using temporal::options::Increment;
using temporal::options::Precision;
using temporal::options::RoundingMode;
using temporal::options::Unit;
using temporal::writer::TemporalDurationToString;

// Abstract Operation

// #sec-temporal.duration
MaybeHandle<JSTemporalDuration> JSTemporalDuration::Constructor(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    Handle<Object> years, Handle<Object> months, Handle<Object> weeks,
    Handle<Object> days, Handle<Object> hours, Handle<Object> minutes,
    Handle<Object> seconds, Handle<Object> milliseconds,
    Handle<Object> microseconds, Handle<Object> nanoseconds) {
  // 1. If NewTarget is undefined, then
  if (new_target->IsUndefined()) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR(isolate,
                    NewTypeError(MessageTemplate::kMethodInvokedOnWrongType,
                                 isolate->factory()->NewStringFromStaticChars(
                                     "Temporal.Duration")),
                    JSTemporalDuration);
  }
  // 2. Let y be ? ToIntegerOrInfinity(years).
  Handle<Object> number_years;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, number_years,
                             Object::ToInteger(isolate, years),
                             JSTemporalDuration);
  int32_t y = NumberToInt32(*number_years);

  // 3. Let mo be ? ToIntegerOrInfinity(months).
  Handle<Object> number_months;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, number_months,
                             Object::ToInteger(isolate, months),
                             JSTemporalDuration);
  int32_t mo = NumberToInt32(*number_months);

  // 4. Let w be ? ToIntegerOrInfinity(weeks).
  Handle<Object> number_weeks;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, number_weeks,
                             Object::ToInteger(isolate, weeks),
                             JSTemporalDuration);
  int32_t w = NumberToInt32(*number_weeks);

  // 5. Let d be ? ToIntegerOrInfinity(days).
  Handle<Object> number_days;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, number_days,
                             Object::ToInteger(isolate, days),
                             JSTemporalDuration);
  int32_t d = NumberToInt32(*number_days);

  // 6. Let h be ? ToIntegerOrInfinity(hours).
  Handle<Object> number_hours;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, number_hours,
                             Object::ToInteger(isolate, hours),
                             JSTemporalDuration);
  int32_t h = NumberToInt32(*number_hours);

  // 7. Let m be ? ToIntegerOrInfinity(minutes).
  Handle<Object> number_minutes;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, number_minutes,
                             Object::ToInteger(isolate, minutes),
                             JSTemporalDuration);
  int32_t m = NumberToInt32(*number_minutes);

  // 8. Let s be ? ToIntegerOrInfinity(seconds).
  Handle<Object> number_seconds;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, number_seconds,
                             Object::ToInteger(isolate, seconds),
                             JSTemporalDuration);
  int32_t s = NumberToInt32(*number_seconds);

  // 9. Let ms be ? ToIntegerOrInfinity(milliseconds).
  Handle<Object> number_milliseconds;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, number_milliseconds,
                             Object::ToInteger(isolate, milliseconds),
                             JSTemporalDuration);
  int32_t ms = NumberToInt32(*number_milliseconds);

  // 10. Let mis be ? ToIntegerOrInfinity(microseconds).
  Handle<Object> number_microseconds;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, number_microseconds,
                             Object::ToInteger(isolate, microseconds),
                             JSTemporalDuration);
  int32_t mis = NumberToInt32(*number_microseconds);

  // 11. Let ns be ? ToIntegerOrInfinity(nanoseconds).
  Handle<Object> number_nanoseconds;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, number_nanoseconds,
                             Object::ToInteger(isolate, nanoseconds),
                             JSTemporalDuration);
  int32_t ns = NumberToInt32(*number_nanoseconds);

  if (!(std::isfinite(number_years->Number()) &&
        std::isfinite(number_months->Number()) &&
        std::isfinite(number_weeks->Number()) &&
        std::isfinite(number_days->Number()) &&
        std::isfinite(number_hours->Number()) &&
        std::isfinite(number_minutes->Number()) &&
        std::isfinite(number_seconds->Number()) &&
        std::isfinite(number_milliseconds->Number()) &&
        std::isfinite(number_microseconds->Number()) &&
        std::isfinite(number_nanoseconds->Number()))) {
    THROW_NEW_ERROR(isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
                    JSTemporalDuration);
  }
  // 12. Return ? CreateTemporalDuration(y, mo, w, d, h, m, s, ms, mis, ns,
  // NewTarget).
  return CreateTemporalDuration(isolate, target, new_target, y, mo, w, d, h, m,
                                s, ms, mis, ns);
}

// #sec-temporal.duration.from
MaybeHandle<JSTemporalDuration> JSTemporalDuration::From(Isolate* isolate,
                                                         Handle<Object> item) {
  const char* method = "Temporal.Duration.from";
  //  1. If Type(item) is Object and item has an [[InitializedTemporalDuration]]
  //  internal slot, then
  if (item->IsJSTemporalDuration()) {
    // a. Return ? CreateTemporalDuration(item.[[Years]], item.[[Months]],
    // item.[[Weeks]], item.[[Days]], item.[[Hours]], item.[[Minutes]],
    // item.[[Seconds]], item.[[Milliseconds]], item.[[Microseconds]],
    // item.[[Nanoseconds]]).
    Handle<JSTemporalDuration> handle = Handle<JSTemporalDuration>::cast(item);
    return CreateTemporalDuration(
        isolate, handle->years().Number(), handle->months().Number(),
        handle->weeks().Number(), handle->days().Number(),
        handle->hours().Number(), handle->minutes().Number(),
        handle->seconds().Number(), handle->milliseconds().Number(),
        handle->microseconds().Number(), handle->nanoseconds().Number());
  }
  // 2. Return ? ToTemporalDuration(item).
  return ToTemporalDuration(isolate, item, method);
}

// #sec-temporal.duration.compare
MaybeHandle<Smi> JSTemporalDuration::Compare(Isolate* isolate,
                                             Handle<Object> one_obj,
                                             Handle<Object> two_obj,
                                             Handle<Object> options_obj) {
  const char* method = "Temporal.Duration.compare";
  // 1. Set one to ? ToTemporalDuration(one).
  Handle<JSTemporalDuration> one;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, one,
                             ToTemporalDuration(isolate, one_obj, method), Smi);
  // 2. Set two to ? ToTemporalDuration(two).
  Handle<JSTemporalDuration> two;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, two,
                             ToTemporalDuration(isolate, two_obj, method), Smi);
  // 3. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, options, GetOptionsObject(isolate, options_obj, method), Smi);
  // 4. Let relativeTo be ? ToRelativeTemporalObject(options).
  Handle<Object> relative_to;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, relative_to,
                             ToRelativeTemporalObject(isolate, options, method),
                             Smi);
  // 5. Let shift1 be ! CalculateOffsetShift(relativeTo, one.[[Years]],
  // one.[[Months]], one.[[Weeks]], one.[[Days]], one.[[Hours]],
  // one.[[Minutes]], one.[[Seconds]], one.[[Milliseconds]],
  // one.[[Microseconds]], one.[[Nanoseconds]]).
  Maybe<int64_t> maybe_shift1 = CalculateOffsetShift(
      isolate, relative_to, one->years().Number(), one->months().Number(),
      one->weeks().Number(), one->days().Number(), one->hours().Number(),
      one->minutes().Number(), one->seconds().Number(),
      one->milliseconds().Number(), one->microseconds().Number(),
      one->nanoseconds().Number());
  MAYBE_RETURN(maybe_shift1, Handle<Smi>());
  int64_t shift1 = maybe_shift1.FromJust();
  // 6. Let shift2 be ! CalculateOffsetShift(relativeTo, two.[[Years]],
  // two.[[Months]], two.[[Weeks]], two.[[Days]], two.[[Hours]],
  // two.[[Minutes]], two.[[Seconds]], two.[[Milliseconds]],
  // two.[[Microseconds]], two.[[Nanoseconds]]).
  Maybe<int64_t> maybe_shift2 = CalculateOffsetShift(
      isolate, relative_to, two->years().Number(), two->months().Number(),
      two->weeks().Number(), two->days().Number(), two->hours().Number(),
      two->minutes().Number(), two->seconds().Number(),
      two->milliseconds().Number(), two->microseconds().Number(),
      two->nanoseconds().Number());
  MAYBE_RETURN(maybe_shift2, Handle<Smi>());
  int64_t shift2 = maybe_shift2.FromJust();
  double days1;
  double days2;
  // 7. If any of one.[[Years]], two.[[Years]], one.[[Months]], two.[[Months]],
  // one.[[Weeks]], or two.[[Weeks]] are not 0, then
  if (!(one->years().IsZero() && two->years().IsZero() &&
        one->months().IsZero() && two->months().IsZero() &&
        one->weeks().IsZero() && two->weeks().IsZero())) {
    // a. Let balanceResult1 be ? UnbalanceDurationRelative(one.[[Years]],
    // one.[[Months]], one.[[Weeks]], one.[[Days]], "day", relativeTo).
    double years = one->years().Number();
    double months = one->months().Number();
    double weeks = one->weeks().Number();
    days1 = one->days().Number();
    Maybe<bool> maybe_balance_result1 =
        UnbalanceDurationRelative(isolate, &years, &months, &weeks, &days1,
                                  Unit::kDay, relative_to, method);
    MAYBE_RETURN(maybe_balance_result1, Handle<Smi>());
    CHECK(maybe_balance_result1.FromJust());
    // b. Let balanceResult2 be ? UnbalanceDurationRelative(two.[[Years]],
    // two.[[Months]], two.[[Weeks]], two.[[Days]], "day", relativeTo).
    years = two->years().Number();
    months = two->months().Number();
    weeks = two->weeks().Number();
    days2 = two->days().Number();
    Maybe<bool> maybe_balance_result2 =
        UnbalanceDurationRelative(isolate, &years, &months, &weeks, &days2,
                                  Unit::kDay, relative_to, method);
    MAYBE_RETURN(maybe_balance_result2, Handle<Smi>());
    CHECK(maybe_balance_result2.FromJust());
    // c. Let days1 be balanceResult1.[[Days]].
    // d. Let days2 be balanceResult2.[[Days]].
    // 8. Else,
  } else {
    // a. Let days1 be one.[[Days]].
    days1 = one->days().Number();
    // b. Let days2 be two.[[Days]].
    days2 = two->days().Number();
  }
  // 9. Let ns1 be ! TotalDurationNanoseconds(days1, one.[[Hours]],
  // one.[[Minutes]], one.[[Seconds]], one.[[Milliseconds]],
  // one.[[Microseconds]], one.[[Nanoseconds]], shift1).
  double ns1 = TotalDurationNanoseconds(
      isolate, days1, one->hours().Number(), one->minutes().Number(),
      one->seconds().Number(), one->milliseconds().Number(),
      one->microseconds().Number(), one->nanoseconds().Number(), shift1);
  // 10. Let ns2 be ! TotalDurationNanoseconds(days2, two.[[Hours]],
  // two.[[Minutes]], two.[[Seconds]], two.[[Milliseconds]],
  // two.[[Microseconds]], two.[[Nanoseconds]], shift2).
  double ns2 = TotalDurationNanoseconds(
      isolate, days2, two->hours().Number(), two->minutes().Number(),
      two->seconds().Number(), two->milliseconds().Number(),
      two->microseconds().Number(), two->nanoseconds().Number(), shift2);
  // 10. Let ns2 be ! TotalDurationNanoseconds(days2, two.[[Hours]],
  // two.[[Minutes]], two.[[Seconds]], two.[[Milliseconds]],
  // two.[[Microseconds]], two.[[Nanoseconds]], shift2).
  // 11. If ns1 > ns2, return 1.
  if (ns1 > ns2) {
    return Handle<Smi>(Smi::FromInt(1), isolate);
  }
  // 12. If ns1 < ns2, return −1.
  if (ns1 < ns2) {
    return Handle<Smi>(Smi::FromInt(-1), isolate);
  }
  // 13. Return 0.
  return Handle<Smi>(Smi::FromInt(0), isolate);
}

// #sec-get-temporal.duration.prototype.sign
MaybeHandle<Smi> JSTemporalDuration::Sign(Isolate* isolate,
                                          Handle<JSTemporalDuration> handle) {
  // 1. Let duration be the this value.
  // 2. Perform ? RequireInternalSlot(duration,
  // [[InitializedTemporalDuration]]).
  // 3. Return ! DurationSign(duration.[[Years]], duration.[[Months]],
  // duration.[[Weeks]], duration.[[Days]], duration.[[Hours]],
  // duration.[[Minutes]], duration.[[Seconds]], duration.[[Milliseconds]],
  // duration.[[Microseconds]], duration.[[Nanoseconds]]).
  return Handle<Smi>(
      Smi::FromInt(DurationSign(
          isolate, handle->years().Number(), handle->months().Number(),
          handle->weeks().Number(), handle->days().Number(),
          handle->hours().Number(), handle->minutes().Number(),
          handle->seconds().Number(), handle->milliseconds().Number(),
          handle->microseconds().Number(), handle->nanoseconds().Number())),
      isolate);
}

// #sec-get-temporal.duration.prototype.blank
MaybeHandle<Oddball> JSTemporalDuration::Blank(
    Isolate* isolate, Handle<JSTemporalDuration> handle) {
  // 1. Let duration be the this value.
  // 2. Perform ? RequireInternalSlot(duration,
  // [[InitializedTemporalDuration]]).
  // 3. Let sign be ! DurationSign(duration.[[Years]], duration.[[Months]],
  // duration.[[Weeks]], duration.[[Days]], duration.[[Hours]],
  // duration.[[Minutes]], duration.[[Seconds]], duration.[[Milliseconds]],
  // duration.[[Microseconds]], duration.[[Nanoseconds]]).
  // 4. If sign = 0, return true.
  // 5. Return false.
  int32_t sign = DurationSign(
      isolate, handle->years().Number(), handle->months().Number(),
      handle->weeks().Number(), handle->days().Number(),
      handle->hours().Number(), handle->minutes().Number(),
      handle->seconds().Number(), handle->milliseconds().Number(),
      handle->microseconds().Number(), handle->nanoseconds().Number());
  return sign == 0 ? isolate->factory()->true_value()
                   : isolate->factory()->false_value();
}

// #sec-temporal.duration.prototype.with
MaybeHandle<JSTemporalDuration> JSTemporalDuration::With(
    Isolate* isolate, Handle<JSTemporalDuration> handle,
    Handle<Object> temporal_duration_like) {
  Factory* factory = isolate->factory();
  if (!temporal_duration_like->IsJSReceiver()) {
    THROW_NEW_ERROR(isolate, NewTypeError(MessageTemplate::kInvalidArgument),
                    JSTemporalDuration);
  }
  Handle<JSReceiver> receiver =
      Handle<JSReceiver>::cast(temporal_duration_like);
  // 1. Let duration be the this value.
  // 2. Perform ? RequireInternalSlot(duration,
  // [[InitializedTemporalDuration]]).
  // 3. Let temporalDurationLike be ? ToPartialDuration(temporalDurationLike).
  // ToPartialDuration
  // 3. Let any be false.
  bool any = false;
  // 4. For each row of Table 7, except the header row, in table order, do
  // a. Let property be the Property value of the current row.
  // b. Let value be ? Get(temporalDurationLike, property).
  // c. If value is not undefined, then
  // i. Set any to true.
  // ii. Set value to ? ToIntegerOrInfinity(value).
  // iii. Set result's internal slot whose name is the Internal Slot value of
  // the current row to value.
  // 4. If temporalDurationLike.[[Years]] is not undefined, then
  // a . Let years be temporalDurationLike.[[Years]].
  // 5. Else,
  // a. Let years be duration.[[Years]].
#define GET_PROP(name)                                                        \
  double name = handle->name().Number();                                      \
  {                                                                           \
    Handle<Object> value;                                                     \
    ASSIGN_RETURN_ON_EXCEPTION(                                               \
        isolate, value,                                                       \
        JSReceiver::GetProperty(isolate, receiver, factory->name##_string()), \
        JSTemporalDuration);                                                  \
    if (!value->IsUndefined()) {                                              \
      Handle<Object> number;                                                  \
      ASSIGN_RETURN_ON_EXCEPTION(isolate, number,                             \
                                 Object::ToInteger(isolate, value),           \
                                 JSTemporalDuration);                         \
      name = number->Number();                                                \
      any = true;                                                             \
    }                                                                         \
  }

  GET_PROP(years);
  GET_PROP(months);
  GET_PROP(weeks);
  GET_PROP(days);
  GET_PROP(hours);
  GET_PROP(minutes);
  GET_PROP(seconds);
  GET_PROP(milliseconds);
  GET_PROP(microseconds);
  GET_PROP(nanoseconds);
#undef GET_PROP

  // 5. If any is false, then
  if (!any) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR(isolate, NewTypeError(MessageTemplate::kInvalidArgument),
                    JSTemporalDuration);
  }

  // 24. Return ? CreateTemporalDuration(years, months, weeks, days, hours,
  // minutes, seconds, milliseconds, microseconds, nanoseconds).
  return CreateTemporalDuration(isolate, years, months, weeks, days, hours,
                                minutes, seconds, milliseconds, microseconds,
                                nanoseconds);
}

// #sec-temporal.duration.prototype.negated
MaybeHandle<JSTemporalDuration> JSTemporalDuration::Negated(
    Isolate* isolate, Handle<JSTemporalDuration> handle) {
  // Let duration be the this value.
  // 2. Perform ? RequireInternalSlot(duration,
  // [[InitializedTemporalDuration]]).
  // 3. Return ? CreateTemporalDuration(−duration.[[Years]],
  // −duration.[[Months]], −duration.[[Weeks]], −duration.[[Days]],
  // −duration.[[Hours]], −duration.[[Minutes]], −duration.[[Seconds]],
  // −duration.[[Milliseconds]], −duration.[[Microseconds]],
  // −duration.[[Nanoseconds]]).

  return CreateTemporalDuration(
      isolate, -handle->years().Number(), -handle->months().Number(),
      -handle->weeks().Number(), -handle->days().Number(),
      -handle->hours().Number(), -handle->minutes().Number(),
      -handle->seconds().Number(), -handle->milliseconds().Number(),
      -handle->microseconds().Number(), -handle->nanoseconds().Number());
}

// #sec-temporal.duration.prototype.abs
MaybeHandle<JSTemporalDuration> JSTemporalDuration::Abs(
    Isolate* isolate, Handle<JSTemporalDuration> handle) {
  // 1. Let duration be the this value.
  // 2. Perform ? RequireInternalSlot(duration,
  // [[InitializedTemporalDuration]]).
  // 3. Return ? CreateTemporalDuration(abs(duration.[[Years]]),
  // abs(duration.[[Months]]), abs(duration.[[Weeks]]), abs(duration.[[Days]]),
  // abs(duration.[[Hours]]), abs(duration.[[Minutes]]),
  // abs(duration.[[Seconds]]), abs(duration.[[Milliseconds]]),
  // abs(duration.[[Microseconds]]), abs(duration.[[Nanoseconds]])).
  return CreateTemporalDuration(
      isolate, std::abs(handle->years().Number()),
      std::abs(handle->months().Number()), std::abs(handle->weeks().Number()),
      std::abs(handle->days().Number()), std::abs(handle->hours().Number()),
      std::abs(handle->minutes().Number()),
      std::abs(handle->seconds().Number()),
      std::abs(handle->milliseconds().Number()),
      std::abs(handle->microseconds().Number()),
      std::abs(handle->nanoseconds().Number()));
}

namespace {
MaybeHandle<JSTemporalDuration> AddOrSubtract(Isolate* isolate,
                                              Handle<JSTemporalDuration> handle,
                                              Handle<Object> other_obj,
                                              Handle<Object> options_obj,
                                              int factor, const char* method) {
  // 1. Let duration be the this value.
  // 2. Perform ? RequireInternalSlot(duration,
  // [[InitializedTemporalDuration]]).
  // 3. Set other to ? ToLimitedTemporalDuration(other, « »).
  Maybe<DurationRecord> maybe_other =
      ToLimitedTemporalDuration(isolate, other_obj, std::set<Unit>({}), method);
  MAYBE_RETURN(maybe_other, Handle<JSTemporalDuration>());
  DurationRecord other = maybe_other.FromJust();
  // 4. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, options_obj, method),
                             JSTemporalDuration);

  // 5. Let relativeTo be ? ToRelativeTemporalObject(options).
  Handle<Object> relative_to;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, relative_to,
                             ToRelativeTemporalObject(isolate, options, method),
                             JSTemporalDuration);
  // 6. Let result be ? AddDuration(duration.[[Years]], duration.[[Months]],
  // duration.[[Weeks]], duration.[[Days]], duration.[[Hours]],
  // duration.[[Minutes]], duration.[[Seconds]], duration.[[Milliseconds]],
  // duration.[[Microseconds]], duration.[[Nanoseconds]], −other.[[Years]],
  // −other.[[Months]], −other.[[Weeks]], −other.[[Days]], −other.[[Hours]],
  // −other.[[Minutes]], −other.[[Seconds]], −other.[[Milliseconds]],
  // −other.[[Microseconds]], −other.[[Nanoseconds]], relativeTo).
  Maybe<DurationRecord> maybe_result = AddDuration(
      isolate, handle->years().Number(), handle->months().Number(),
      handle->weeks().Number(), handle->days().Number(),
      handle->hours().Number(), handle->minutes().Number(),
      handle->seconds().Number(), handle->milliseconds().Number(),
      handle->microseconds().Number(), handle->nanoseconds().Number(),
      factor * other.years, factor * other.months, factor * other.weeks,
      factor * other.days, factor * other.hours, factor * other.minutes,
      factor * other.seconds, factor * other.milliseconds,
      factor * other.microseconds, factor * other.nanoseconds, relative_to);
  MAYBE_RETURN(maybe_result, Handle<JSTemporalDuration>());
  DurationRecord result = maybe_result.FromJust();

  // 7. Return ? CreateTemporalDuration(result.[[Years]], result.[[Months]],
  // result.[[Weeks]], result.[[Days]], result.[[Hours]], result.[[Minutes]],
  // result.[[Seconds]], result.[[Milliseconds]], result.[[Microseconds]],
  // result.[[Nanoseconds]]).
  return CreateTemporalDuration(
      isolate, result.years, result.months, result.weeks, result.days,
      result.hours, result.minutes, result.seconds, result.milliseconds,
      result.microseconds, result.nanoseconds);
}
}  // namespace

// #sec-temporal.duration.prototype.add
MaybeHandle<JSTemporalDuration> JSTemporalDuration::Add(
    Isolate* isolate, Handle<JSTemporalDuration> handle, Handle<Object> other,
    Handle<Object> options) {
  return AddOrSubtract(isolate, handle, other, options, 1,
                       "Temporal.Duration.prototype.add");
}

// #sec-temporal.duration.prototype.subtract
MaybeHandle<JSTemporalDuration> JSTemporalDuration::Subtract(
    Isolate* isolate, Handle<JSTemporalDuration> handle, Handle<Object> other,
    Handle<Object> options) {
  return AddOrSubtract(isolate, handle, other, options, -1,
                       "Temporal.Duration.prototype.subtract");
}

// #sec-temporal.duration.prototype.round
MaybeHandle<JSTemporalDuration> JSTemporalDuration::Round(
    Isolate* isolate, Handle<JSTemporalDuration> handle,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalDuration)}

// #sec-temporal.duration.prototype.total
MaybeHandle<Smi> JSTemporalDuration::Total(Isolate* isolate,
                                           Handle<JSTemporalDuration> handle,
                                           Handle<Object> options){
    TEMPORAL_UNIMPLEMENTED(Smi)}

// #sec-temporal.duration.prototype.tostring
MaybeHandle<String> JSTemporalDuration::ToString(
    Isolate* isolate, Handle<JSTemporalDuration> handle,
    Handle<Object> options_obj) {
  const char* method = "Temporal.Duration.prototype.toString";
  // 3. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, options, GetOptionsObject(isolate, options_obj, method), String);
  // 4. Let precision be ? ToSecondsStringPrecision(options).
  Precision precision;
  Increment increment;
  Unit unit;
  Maybe<bool> maybe_precision = ToSecondsStringPrecision(
      isolate, options, &precision, &increment, &unit, method);
  MAYBE_RETURN(maybe_precision, Handle<String>());
  CHECK(maybe_precision.FromJust());

  // 5. If precision.[[Unit]] is "minute", throw a RangeError exception.
  if (unit == Unit::kMinute) {
    THROW_NEW_ERROR(isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
                    String);
  }
  // 6. Let roundingMode be ? ToTemporalRoundingMode(options, "trunc").
  Maybe<RoundingMode> maybe_rounding_mode =
      ToTemporalRoundingMode(isolate, options, RoundingMode::kTrunc, method);
  MAYBE_RETURN(maybe_rounding_mode, Handle<String>());
  RoundingMode rounding_mode = maybe_rounding_mode.FromJust();

  // 7. Let result be ? RoundDuration(duration.[[Years]], duration.[[Months]],
  // duration.[[Weeks]], duration.[[Days]], duration.[[Hours]],
  // duration.[[Minutes]], duration.[[Seconds]], duration.[[Milliseconds]],
  // duration.[[Microseconds]], duration.[[Nanoseconds]],
  // precision.[[Increment]], precision.[[Unit]], roundingMode).
  int64_t remainder;
  Maybe<DurationRecord> maybe_result = RoundDuration(
      isolate, handle->years().Number(), handle->months().Number(),
      handle->weeks().Number(), handle->days().Number(),
      handle->hours().Number(), handle->minutes().Number(),
      handle->seconds().Number(), handle->milliseconds().Number(),
      handle->microseconds().Number(), handle->nanoseconds().Number(),
      increment, unit, rounding_mode, &remainder, method);
  MAYBE_RETURN(maybe_result, Handle<String>());
  DurationRecord result = maybe_result.FromJust();
  // 8. Return ! TemporalDurationToString(result.[[Years]], result.[[Months]],
  // result.[[Weeks]], result.[[Days]], result.[[Hours]], result.[[Minutes]],
  // result.[[Seconds]], result.[[Milliseconds]], result.[[Microseconds]],
  // result.[[Nanoseconds]], precision.[[Precision]]).

  return TemporalDurationToString(
      isolate, result.years, result.months, result.weeks, result.days,
      result.hours, result.minutes, result.seconds, result.milliseconds,
      result.microseconds, result.nanoseconds, precision);
}

// #sec-temporal.duration.prototype.tolocalestring
MaybeHandle<String> JSTemporalDuration::ToLocaleString(
    Isolate* isolate, Handle<JSTemporalDuration> handle, Handle<Object> locales,
    Handle<Object> options) {
  // 1. Let duration be the this value.
  // 2. Perform ? RequireInternalSlot(duration,
  // [[InitializedTemporalDuration]]).
  // 3. Return ! TemporalDurationToString(duration.[[Years]],
  // duration.[[Months]], duration.[[Weeks]], duration.[[Days]],
  // duration.[[Hours]], duration.[[Minutes]], duration.[[Seconds]],
  // duration.[[Milliseconds]], duration.[[Microseconds]],
  // duration.[[Nanoseconds]], "auto").
  return TemporalDurationToString(
      isolate, handle->years().Number(), handle->months().Number(),
      handle->weeks().Number(), handle->days().Number(),
      handle->hours().Number(), handle->minutes().Number(),
      handle->seconds().Number(), handle->milliseconds().Number(),
      handle->microseconds().Number(), handle->nanoseconds().Number(),
      Precision::kAuto);
}

// #sec-temporal.duration.prototype.tojson
MaybeHandle<String> JSTemporalDuration::ToJSON(
    Isolate* isolate, Handle<JSTemporalDuration> handle) {
  // 1. Let duration be the this value.
  // 2. Perform ? RequireInternalSlot(duration,
  // [[InitializedTemporalDuration]]).
  // 3. Return ! TemporalDurationToString(duration.[[Years]],
  // duration.[[Months]], duration.[[Weeks]], duration.[[Days]],
  // duration.[[Hours]], duration.[[Minutes]], duration.[[Seconds]],
  // duration.[[Milliseconds]], duration.[[Microseconds]],
  // duration.[[Nanoseconds]], "auto").

  return TemporalDurationToString(
      isolate, handle->years().Number(), handle->months().Number(),
      handle->weeks().Number(), handle->days().Number(),
      handle->hours().Number(), handle->minutes().Number(),
      handle->seconds().Number(), handle->milliseconds().Number(),
      handle->microseconds().Number(), handle->nanoseconds().Number(),
      Precision::kAuto);
}

}  // namespace internal
}  // namespace v8
