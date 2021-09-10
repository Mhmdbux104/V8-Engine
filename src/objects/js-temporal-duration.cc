// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/numbers/conversions-inl.h"
#include "src/objects/js-objects-inl.h"
#include "src/objects/js-temporal-objects-inl.h"
#include "src/objects/js-temporal-objects.h"
#include "src/objects/js-temporal-operations.h"
#include "src/objects/objects-inl.h"
#include "src/objects/option-utils.h"
#include "unicode/unistr.h"

namespace v8 {
namespace internal {

// #sec-temporal.duration
MaybeHandle<JSTemporalDuration> JSTemporalDuration::Constructor(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    Handle<Object> years, Handle<Object> months, Handle<Object> weeks,
    Handle<Object> days, Handle<Object> hours, Handle<Object> minutes,
    Handle<Object> seconds, Handle<Object> milliseconds,
    Handle<Object> microseconds, Handle<Object> nanoseconds) {
  const char* method = "Temporal.Duration";
  // 1. If NewTarget is undefined, then
  if (new_target->IsUndefined()) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR(
        isolate,
        NewTypeError(MessageTemplate::kMethodInvokedOnWrongType,
                     isolate->factory()->NewStringFromAsciiChecked(method)),
        JSTemporalDuration);
  }
  // 2. Let y be ? ToIntegerOrInfinity(years).
  Handle<Object> number_years;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, number_years,
                             temporal::ToIntegerThrowOnInfinity(isolate, years),
                             JSTemporalDuration);
  int32_t y = NumberToInt32(*number_years);

  // 3. Let mo be ? ToIntegerOrInfinity(months).
  Handle<Object> number_months;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, number_months,
      temporal::ToIntegerThrowOnInfinity(isolate, months), JSTemporalDuration);
  int32_t mo = NumberToInt32(*number_months);

  // 4. Let w be ? ToIntegerOrInfinity(weeks).
  Handle<Object> number_weeks;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, number_weeks,
                             temporal::ToIntegerThrowOnInfinity(isolate, weeks),
                             JSTemporalDuration);
  int32_t w = NumberToInt32(*number_weeks);

  // 5. Let d be ? ToIntegerOrInfinity(days).
  Handle<Object> number_days;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, number_days,
                             temporal::ToIntegerThrowOnInfinity(isolate, days),
                             JSTemporalDuration);
  int32_t d = NumberToInt32(*number_days);

  // 6. Let h be ? ToIntegerOrInfinity(hours).
  Handle<Object> number_hours;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, number_hours,
                             temporal::ToIntegerThrowOnInfinity(isolate, hours),
                             JSTemporalDuration);
  int32_t h = NumberToInt32(*number_hours);

  // 7. Let m be ? ToIntegerOrInfinity(minutes).
  Handle<Object> number_minutes;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, number_minutes,
      temporal::ToIntegerThrowOnInfinity(isolate, minutes), JSTemporalDuration);
  int32_t m = NumberToInt32(*number_minutes);

  // 8. Let s be ? ToIntegerOrInfinity(seconds).
  Handle<Object> number_seconds;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, number_seconds,
      temporal::ToIntegerThrowOnInfinity(isolate, seconds), JSTemporalDuration);
  int32_t s = NumberToInt32(*number_seconds);

  // 9. Let ms be ? ToIntegerOrInfinity(milliseconds).
  Handle<Object> number_milliseconds;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, number_milliseconds,
      temporal::ToIntegerThrowOnInfinity(isolate, milliseconds),
      JSTemporalDuration);
  int32_t ms = NumberToInt32(*number_milliseconds);

  // 10. Let mis be ? ToIntegerOrInfinity(microseconds).
  Handle<Object> number_microseconds;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, number_microseconds,
      temporal::ToIntegerThrowOnInfinity(isolate, microseconds),
      JSTemporalDuration);
  int32_t mis = NumberToInt32(*number_microseconds);

  // 11. Let ns be ? ToIntegerOrInfinity(nanoseconds).
  Handle<Object> number_nanoseconds;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, number_nanoseconds,
      temporal::ToIntegerThrowOnInfinity(isolate, nanoseconds),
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
  return temporal::CreateTemporalDuration(isolate, target, new_target, y, mo, w,
                                          d, h, m, s, ms, mis, ns);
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
    Handle<JSTemporalDuration> duration =
        Handle<JSTemporalDuration>::cast(item);
    return temporal::CreateTemporalDuration(
        isolate, duration->years().Number(), duration->months().Number(),
        duration->weeks().Number(), duration->days().Number(),
        duration->hours().Number(), duration->minutes().Number(),
        duration->seconds().Number(), duration->milliseconds().Number(),
        duration->microseconds().Number(), duration->nanoseconds().Number());
  }
  // 2. Return ? ToTemporalDuration(item).
  return temporal::ToTemporalDuration(isolate, item, method);
}

// #sec-temporal.duration.compare
MaybeHandle<Smi> JSTemporalDuration::Compare(Isolate* isolate,
                                             Handle<Object> one_obj,
                                             Handle<Object> two_obj,
                                             Handle<Object> options_obj) {
  const char* method = "Temporal.Duration.compare";
  // 1. Set one to ? ToTemporalDuration(one).
  Handle<JSTemporalDuration> one;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, one, temporal::ToTemporalDuration(isolate, one_obj, method),
      Smi);
  // 2. Set two to ? ToTemporalDuration(two).
  Handle<JSTemporalDuration> two;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, two, temporal::ToTemporalDuration(isolate, two_obj, method),
      Smi);
  // 3. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, options, GetOptionsObject(isolate, options_obj, method), Smi);
  // 4. Let relativeTo be ? ToRelativeTemporalObject(options).
  Handle<Object> relative_to;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, relative_to,
      temporal::ToRelativeTemporalObject(isolate, options, method), Smi);
  // 5. Let shift1 be ! CalculateOffsetShift(relativeTo, one.[[Years]],
  // one.[[Months]], one.[[Weeks]], one.[[Days]], one.[[Hours]],
  // one.[[Minutes]], one.[[Seconds]], one.[[Milliseconds]],
  // one.[[Microseconds]], one.[[Nanoseconds]]).
  Maybe<int64_t> maybe_shift1 = temporal::CalculateOffsetShift(
      isolate, relative_to,
      {one->years().Number(), one->months().Number(), one->weeks().Number(),
       one->days().Number(), one->hours().Number(), one->minutes().Number(),
       one->seconds().Number(), one->milliseconds().Number(),
       one->microseconds().Number(), one->nanoseconds().Number()});
  MAYBE_RETURN(maybe_shift1, Handle<Smi>());
  int64_t shift1 = maybe_shift1.FromJust();
  // 6. Let shift2 be ! CalculateOffsetShift(relativeTo, two.[[Years]],
  // two.[[Months]], two.[[Weeks]], two.[[Days]], two.[[Hours]],
  // two.[[Minutes]], two.[[Seconds]], two.[[Milliseconds]],
  // two.[[Microseconds]], two.[[Nanoseconds]]).
  Maybe<int64_t> maybe_shift2 = temporal::CalculateOffsetShift(
      isolate, relative_to,
      {two->years().Number(), two->months().Number(), two->weeks().Number(),
       two->days().Number(), two->hours().Number(), two->minutes().Number(),
       two->seconds().Number(), two->milliseconds().Number(),
       two->microseconds().Number(), two->nanoseconds().Number()});
  MAYBE_RETURN(maybe_shift2, Handle<Smi>());
  int64_t shift2 = maybe_shift2.FromJust();
  double days1;
  double days2;
  // 7. If any of one.[[Years]], two.[[Years]], one.[[Months]], two.[[Months]],
  // one.[[Weeks]], or two.[[Weeks]] are not 0, then
  if (!(one->years().IsZero() && two->years().IsZero() &&
        one->months().IsZero() && two->months().IsZero() &&
        one->weeks().IsZero() && two->weeks().IsZero())) {
    // a. Let unbalanceResult1 be ? UnbalanceDurationRelative(one.[[Years]],
    // one.[[Months]], one.[[Weeks]], one.[[Days]], "day", relativeTo).
    double years = one->years().Number();
    double months = one->months().Number();
    double weeks = one->weeks().Number();
    days1 = one->days().Number();
    Maybe<bool> maybe_unbalance_result1 = temporal::UnbalanceDurationRelative(
        isolate, &years, &months, &weeks, &days1, temporal::Unit::kDay,
        relative_to, method);
    MAYBE_RETURN(maybe_unbalance_result1, Handle<Smi>());
    CHECK(maybe_unbalance_result1.FromJust());
    // b. Let unbalanceResult2 be ? UnbalanceDurationRelative(two.[[Years]],
    // two.[[Months]], two.[[Weeks]], two.[[Days]], "day", relativeTo).
    years = two->years().Number();
    months = two->months().Number();
    weeks = two->weeks().Number();
    days2 = two->days().Number();
    Maybe<bool> maybe_unbalance_result2 = temporal::UnbalanceDurationRelative(
        isolate, &years, &months, &weeks, &days2, temporal::Unit::kDay,
        relative_to, method);
    MAYBE_RETURN(maybe_unbalance_result2, Handle<Smi>());
    CHECK(maybe_unbalance_result2.FromJust());
    // c. Let days1 be unbalanceResult1.[[Days]].
    // d. Let days2 be unbalanceResult2.[[Days]].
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
  double ns1 = temporal::TotalDurationNanoseconds(
      isolate, days1, one->hours().Number(), one->minutes().Number(),
      one->seconds().Number(), one->milliseconds().Number(),
      one->microseconds().Number(), one->nanoseconds().Number(), shift1);
  // 10. Let ns2 be ! TotalDurationNanoseconds(days2, two.[[Hours]],
  // two.[[Minutes]], two.[[Seconds]], two.[[Milliseconds]],
  // two.[[Microseconds]], two.[[Nanoseconds]], shift2).
  double ns2 = temporal::TotalDurationNanoseconds(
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
                                          Handle<JSTemporalDuration> duration) {
  // 1. Let duration be the this value.
  // 2. Perform ? RequireInternalSlot(duration,
  // [[InitializedTemporalDuration]]).
  // 3. Return ! DurationSign(duration.[[Years]], duration.[[Months]],
  // duration.[[Weeks]], duration.[[Days]], duration.[[Hours]],
  // duration.[[Minutes]], duration.[[Seconds]], duration.[[Milliseconds]],
  // duration.[[Microseconds]], duration.[[Nanoseconds]]).
  return Handle<Smi>(
      Smi::FromInt(temporal::DurationSign(
          isolate,
          {duration->years().Number(), duration->months().Number(),
           duration->weeks().Number(), duration->days().Number(),
           duration->hours().Number(), duration->minutes().Number(),
           duration->seconds().Number(), duration->milliseconds().Number(),
           duration->microseconds().Number(),
           duration->nanoseconds().Number()})),
      isolate);
}

// #sec-get-temporal.duration.prototype.blank
MaybeHandle<Oddball> JSTemporalDuration::Blank(
    Isolate* isolate, Handle<JSTemporalDuration> duration) {
  // 1. Let duration be the this value.
  // 2. Perform ? RequireInternalSlot(duration,
  // [[InitializedTemporalDuration]]).
  // 3. Let sign be ! DurationSign(duration.[[Years]], duration.[[Months]],
  // duration.[[Weeks]], duration.[[Days]], duration.[[Hours]],
  // duration.[[Minutes]], duration.[[Seconds]], duration.[[Milliseconds]],
  // duration.[[Microseconds]], duration.[[Nanoseconds]]).
  // 4. If sign = 0, return true.
  // 5. Return false.
  int32_t sign = temporal::DurationSign(
      isolate,
      {duration->years().Number(), duration->months().Number(),
       duration->weeks().Number(), duration->days().Number(),
       duration->hours().Number(), duration->minutes().Number(),
       duration->seconds().Number(), duration->milliseconds().Number(),
       duration->microseconds().Number(), duration->nanoseconds().Number()});
  return sign == 0 ? isolate->factory()->true_value()
                   : isolate->factory()->false_value();
}

// #sec-temporal.duration.prototype.with
MaybeHandle<JSTemporalDuration> JSTemporalDuration::With(
    Isolate* isolate, Handle<JSTemporalDuration> duration,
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
  // ii. Set value to ? ToNumber(value).
  // iii. If !IsIntegerNumber(value) is false, then
  // 1. Throw a RangeError exception
  // iv. Set result's internal slot whose name is the Internal Slot value of
  // the current row to value.
  // 4. If temporalDurationLike.[[Years]] is not undefined, then
  // a . Let years be temporalDurationLike.[[Years]].
  // 5. Else,
  // a. Let years be duration.[[Years]].
#define GET_PROP(name)                                                        \
  double name = duration->name().Number();                                    \
  {                                                                           \
    Handle<Object> value;                                                     \
    ASSIGN_RETURN_ON_EXCEPTION(                                               \
        isolate, value,                                                       \
        JSReceiver::GetProperty(isolate, receiver, factory->name##_string()), \
        JSTemporalDuration);                                                  \
    if (!value->IsUndefined()) {                                              \
      Handle<Object> number;                                                  \
      ASSIGN_RETURN_ON_EXCEPTION(isolate, number,                             \
                                 Object::ToNumber(isolate, value),            \
                                 JSTemporalDuration);                         \
      name = number->Number();                                                \
      if (name - std::floor(name) != 0) {                                     \
        THROW_NEW_ERROR(isolate,                                              \
                        NewTypeError(MessageTemplate::kInvalidArgument),      \
                        JSTemporalDuration);                                  \
      }                                                                       \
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
  return temporal::CreateTemporalDuration(isolate, years, months, weeks, days,
                                          hours, minutes, seconds, milliseconds,
                                          microseconds, nanoseconds);
}

// #sec-temporal.duration.prototype.negated
MaybeHandle<JSTemporalDuration> JSTemporalDuration::Negated(
    Isolate* isolate, Handle<JSTemporalDuration> duration) {
  // Let duration be the this value.
  // 2. Perform ? RequireInternalSlot(duration,
  // [[InitializedTemporalDuration]]).
  // 3. Return ? CreateTemporalDuration(−duration.[[Years]],
  // −duration.[[Months]], −duration.[[Weeks]], −duration.[[Days]],
  // −duration.[[Hours]], −duration.[[Minutes]], −duration.[[Seconds]],
  // −duration.[[Milliseconds]], −duration.[[Microseconds]],
  // −duration.[[Nanoseconds]]).

  return temporal::CreateTemporalDuration(
      isolate, -duration->years().Number(), -duration->months().Number(),
      -duration->weeks().Number(), -duration->days().Number(),
      -duration->hours().Number(), -duration->minutes().Number(),
      -duration->seconds().Number(), -duration->milliseconds().Number(),
      -duration->microseconds().Number(), -duration->nanoseconds().Number());
}

// #sec-temporal.duration.prototype.abs
MaybeHandle<JSTemporalDuration> JSTemporalDuration::Abs(
    Isolate* isolate, Handle<JSTemporalDuration> duration) {
  // 1. Let duration be the this value.
  // 2. Perform ? RequireInternalSlot(duration,
  // [[InitializedTemporalDuration]]).
  // 3. Return ? CreateTemporalDuration(abs(duration.[[Years]]),
  // abs(duration.[[Months]]), abs(duration.[[Weeks]]), abs(duration.[[Days]]),
  // abs(duration.[[Hours]]), abs(duration.[[Minutes]]),
  // abs(duration.[[Seconds]]), abs(duration.[[Milliseconds]]),
  // abs(duration.[[Microseconds]]), abs(duration.[[Nanoseconds]])).
  return temporal::CreateTemporalDuration(
      isolate, std::abs(duration->years().Number()),
      std::abs(duration->months().Number()),
      std::abs(duration->weeks().Number()), std::abs(duration->days().Number()),
      std::abs(duration->hours().Number()),
      std::abs(duration->minutes().Number()),
      std::abs(duration->seconds().Number()),
      std::abs(duration->milliseconds().Number()),
      std::abs(duration->microseconds().Number()),
      std::abs(duration->nanoseconds().Number()));
}

namespace {
MaybeHandle<Object> MoveRelativeZonedDateTime(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time,
    double years, double months, double weeks, double days) {
  // 1. Let intermediateNs be ? AddZonedDateTime(zonedDateTime.[[Nanoseconds]],
  // zonedDateTime.[[TimeZone]], zonedDateTime.[[Calendar]], years, months,
  // weeks, days, 0, 0, 0, 0, 0, 0).
  Handle<JSReceiver> time_zone =
      Handle<JSReceiver>(zoned_date_time->time_zone(), isolate);
  Handle<JSReceiver> calendar =
      Handle<JSReceiver>(zoned_date_time->calendar(), isolate);
  Handle<BigInt> intermediate_ns;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, intermediate_ns,
      temporal::AddZonedDateTime(
          isolate, Handle<BigInt>(zoned_date_time->nanoseconds(), isolate),
          time_zone, calendar, {years, months, weeks, days, 0, 0, 0, 0, 0, 0}),
      Object);

  // 2. Return ? CreateTemporalZonedDateTime(intermediateNs,
  // zonedDateTime.[[TimeZone]], zonedDateTime.[[Calendar]]).
  return temporal::CreateTemporalZonedDateTime(isolate, intermediate_ns,
                                               time_zone, calendar);
}

MaybeHandle<JSTemporalDuration> AddOrSubtract(
    Isolate* isolate, Handle<JSTemporalDuration> duration,
    Handle<Object> other_obj, Handle<Object> options_obj, int factor,
    const char* method) {
  // 1. Let duration be the this value.
  // 2. Perform ? RequireInternalSlot(duration,
  // [[InitializedTemporalDuration]]).
  // 3. Set other to ? ToLimitedTemporalDuration(other, « »).
  Maybe<temporal::DurationRecord> maybe_other =
      temporal::ToLimitedTemporalDuration(isolate, other_obj,
                                          std::set<temporal::Unit>({}), method);
  MAYBE_RETURN(maybe_other, Handle<JSTemporalDuration>());
  temporal::DurationRecord other = maybe_other.FromJust();
  // 4. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, options_obj, method),
                             JSTemporalDuration);

  // 5. Let relativeTo be ? ToRelativeTemporalObject(options).
  Handle<Object> relative_to;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, relative_to,
      temporal::ToRelativeTemporalObject(isolate, options, method),
      JSTemporalDuration);
  // 6. Let result be ? AddDuration(duration.[[Years]], duration.[[Months]],
  // duration.[[Weeks]], duration.[[Days]], duration.[[Hours]],
  // duration.[[Minutes]], duration.[[Seconds]], duration.[[Milliseconds]],
  // duration.[[Microseconds]], duration.[[Nanoseconds]], −other.[[Years]],
  // −other.[[Months]], −other.[[Weeks]], −other.[[Days]], −other.[[Hours]],
  // −other.[[Minutes]], −other.[[Seconds]], −other.[[Milliseconds]],
  // −other.[[Microseconds]], −other.[[Nanoseconds]], relativeTo).
  Maybe<temporal::DurationRecord> maybe_result = temporal::AddDuration(
      isolate,
      {duration->years().Number(), duration->months().Number(),
       duration->weeks().Number(), duration->days().Number(),
       duration->hours().Number(), duration->minutes().Number(),
       duration->seconds().Number(), duration->milliseconds().Number(),
       duration->microseconds().Number(), duration->nanoseconds().Number()},
      {factor * other.years, factor * other.months, factor * other.weeks,
       factor * other.days, factor * other.hours, factor * other.minutes,
       factor * other.seconds, factor * other.milliseconds,
       factor * other.microseconds, factor * other.nanoseconds},
      relative_to);
  MAYBE_RETURN(maybe_result, Handle<JSTemporalDuration>());
  temporal::DurationRecord result = maybe_result.FromJust();

  // 7. Return ? CreateTemporalDuration(result.[[Years]], result.[[Months]],
  // result.[[Weeks]], result.[[Days]], result.[[Hours]], result.[[Minutes]],
  // result.[[Seconds]], result.[[Milliseconds]], result.[[Microseconds]],
  // result.[[Nanoseconds]]).
  return temporal::CreateTemporalDuration(
      isolate, result.years, result.months, result.weeks, result.days,
      result.hours, result.minutes, result.seconds, result.milliseconds,
      result.microseconds, result.nanoseconds);
}
}  // namespace

// #sec-temporal.duration.prototype.add
MaybeHandle<JSTemporalDuration> JSTemporalDuration::Add(
    Isolate* isolate, Handle<JSTemporalDuration> duration, Handle<Object> other,
    Handle<Object> options) {
  return AddOrSubtract(isolate, duration, other, options, 1,
                       "Temporal.Duration.prototype.add");
}

// #sec-temporal.duration.prototype.subtract
MaybeHandle<JSTemporalDuration> JSTemporalDuration::Subtract(
    Isolate* isolate, Handle<JSTemporalDuration> duration, Handle<Object> other,
    Handle<Object> options) {
  return AddOrSubtract(isolate, duration, other, options, -1,
                       "Temporal.Duration.prototype.subtract");
}

// #sec-temporal.duration.prototype.round
MaybeHandle<JSTemporalDuration> JSTemporalDuration::Round(
    Isolate* isolate, Handle<JSTemporalDuration> duration,
    Handle<Object> options_obj) {
  const char* method = "Temporal.Duration.prototype.round";
  // 1. Let duration be the this value.
  // 2. Perform ? RequireInternalSlot(duration,
  // [[InitializedTemporalDuration]]).
  // 3. If options is undefined, then
  if (options_obj->IsUndefined()) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR(isolate, NewTypeError(MessageTemplate::kInvalidArgument),
                    JSTemporalDuration);
  }
  // 4. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, options_obj, method),
                             JSTemporalDuration);
  // 5. Let smallestUnitPresent be true.
  bool smallest_unit_present = true;
  // 6. Let largestUnitPresent be true.
  bool largest_unit_present = true;
  // 7. Let smallestUnit be ? ToSmallestTemporalUnit(options, « », undefined).
  Maybe<temporal::Unit> maybe_smallest_unit =
      ToSmallestTemporalUnit(isolate, options, std::set<temporal::Unit>({}),
                             temporal::Unit::kNotPresent, method);
  MAYBE_RETURN(maybe_smallest_unit, Handle<JSTemporalDuration>());
  temporal::Unit smallest_unit = maybe_smallest_unit.FromJust();
  // 8. If smallestUnit is undefined, then
  if (smallest_unit == temporal::Unit::kNotPresent) {
    // a. Set smallestUnitPresent to false.
    smallest_unit_present = false;
    // b. Set smallestUnit to "nanosecond".
    smallest_unit = temporal::Unit::kNanosecond;
  }
  // 9. Let defaultLargestUnit be !
  // DefaultTemporalLargestUnit(duration.[[Years]], duration.[[Months]],
  // duration.[[Weeks]], duration.[[Days]], duration.[[Hours]],
  // duration.[[Minutes]], duration.[[Seconds]], duration.[[Milliseconds]],
  // duration.[[Microseconds]]).
  temporal::Unit default_largest_unit = temporal::DefaultTemporalLargestUnit(
      isolate,
      {duration->years().Number(), duration->months().Number(),
       duration->weeks().Number(), duration->days().Number(),
       duration->hours().Number(), duration->minutes().Number(),
       duration->seconds().Number(), duration->milliseconds().Number(),
       duration->microseconds().Number(), duration->nanoseconds().Number()});

  // 10. Set defaultLargestUnit to !
  // LargerOfTwoTemporalUnits(defaultLargestUnit, smallestUnit).
  default_largest_unit = temporal::LargerOfTwoTemporalUnits(
      isolate, default_largest_unit, smallest_unit);

  // 11. Let largestUnit be ? ToLargestTemporalUnit(options, « », undefined).
  Maybe<temporal::Unit> maybe_largest_unit = temporal::ToLargestTemporalUnit(
      isolate, options, std::set<temporal::Unit>({}),
      temporal::Unit::kNotPresent, temporal::Unit::kNotPresent, method);
  MAYBE_RETURN(maybe_largest_unit, Handle<JSTemporalDuration>());
  temporal::Unit largest_unit = maybe_largest_unit.FromJust();

  // 12. If largestUnit is undefined, then
  if (largest_unit == temporal::Unit::kNotPresent) {
    // a. Set largestUnitPresent to false.
    largest_unit_present = false;
    // b. Set largestUnit to defaultLargestUnit.
    largest_unit = default_largest_unit;
    // 13. Else if largestUnit is "auto", then
  } else if (largest_unit == temporal::Unit::kAuto) {
    // a. Set largestUnit to defaultLargestUnit.
    largest_unit = default_largest_unit;
  }
  // 14. If smallestUnitPresent is false and largestUnitPresent is false, then
  if (smallest_unit_present == false && largest_unit_present == false) {
    // a. Throw a RangeError exception.
    THROW_NEW_ERROR(isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
                    JSTemporalDuration);
  }
  // 15. Perform ? ValidateTemporalUnitRange(largestUnit, smallestUnit).
  Maybe<bool> maybe_valid = temporal::ValidateTemporalUnitRange(
      isolate, largest_unit, smallest_unit, method);
  MAYBE_RETURN(maybe_valid, Handle<JSTemporalDuration>());
  CHECK(maybe_valid.FromJust());
  // 16. Let roundingMode be ? ToTemporalRoundingMode(options, "halfExpand").
  Maybe<temporal::RoundingMode> maybe_rounding_mode =
      temporal::ToTemporalRoundingMode(
          isolate, options, temporal::RoundingMode::kHalfExpand, method);
  MAYBE_RETURN(maybe_rounding_mode, Handle<JSTemporalDuration>());
  temporal::RoundingMode rounding_mode = maybe_rounding_mode.FromJust();
  // 17. Let maximum be !
  // MaximumTemporalDurationRoundingIncrement(smallestUnit).
  double maximum;
  Maybe<bool> maybe_maximum = MaximumTemporalDurationRoundingIncrement(
      isolate, smallest_unit, &maximum);
  MAYBE_RETURN(maybe_maximum, Handle<JSTemporalDuration>());
  bool maximum_is_defined = maybe_maximum.FromJust();
  // 18. Let roundingIncrement be ? ToTemporalRoundingIncrement(options,
  // maximum, false).
  Maybe<int> maybe_rounding_increment = temporal::ToTemporalRoundingIncrement(
      isolate, options, maximum, maximum_is_defined, false, method);
  MAYBE_RETURN(maybe_rounding_increment, Handle<JSTemporalDuration>());
  int rounding_increment = maybe_rounding_increment.FromJust();

  // 19. Let relativeTo be ? ToRelativeTemporalObject(options).
  Handle<Object> relative_to_obj;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, relative_to_obj,
      temporal::ToRelativeTemporalObject(isolate, options, method),
      JSTemporalDuration);
  // 20. Let unbalanceResult be ? UnbalanceDurationRelative(duration.[[Years]],
  // duration.[[Months]], duration.[[Weeks]], duration.[[Days]], largestUnit,
  // relativeTo).
  double years = duration->years().Number();
  double months = duration->months().Number();
  double weeks = duration->weeks().Number();
  double days = duration->days().Number();
  Maybe<bool> maybe_unbalance_result = temporal::UnbalanceDurationRelative(
      isolate, &years, &months, &weeks, &days, largest_unit, relative_to_obj,
      method);
  MAYBE_RETURN(maybe_unbalance_result, Handle<JSTemporalDuration>());
  CHECK(maybe_unbalance_result.FromJust());
  // 21. Let roundResult be ? RoundDuration(unbalanceResult.[[Years]],
  // unbalanceResult.[[Months]], unbalanceResult.[[Weeks]],
  // unbalanceResult.[[Days]], duration.[[Hours]], duration.[[Minutes]],
  // duration[[Seconds]], duration[[Milliseconds]], duration.[[Microseconds]],
  // duration.[[Nanoseconds]], roundingIncrement, smallestUnit, roundingMode,
  // relativeTo).
  int64_t remainder;
  Maybe<temporal::DurationRecord> maybe_round_result = RoundDuration(
      isolate,
      {years, months, weeks, days, duration->hours().Number(),
       duration->minutes().Number(), duration->seconds().Number(),
       duration->milliseconds().Number(), duration->microseconds().Number(),
       duration->nanoseconds().Number()},
      rounding_increment, smallest_unit, rounding_mode, &remainder, method);
  MAYBE_RETURN(maybe_round_result, Handle<JSTemporalDuration>());
  temporal::DurationRecord round_result = maybe_round_result.FromJust();

  // 22. Let adjustResult be ? AdjustRoundedDurationDays(roundResult.[[Years]],
  // roundResult.[[Months]], roundResult.[[Weeks]], roundResult.[[Days]],
  // roundResult.[[Hours]], roundResult.[[Minutes]], roundResult.[[Seconds]],
  // roundResult.[[Milliseconds]], roundResult.[[Microseconds]],
  // roundResult.[[Nanoseconds]], roundingIncrement, smallestUnit, roundingMode,
  // relativeTo).
  Maybe<temporal::DurationRecord> maybe_adjust_result =
      temporal::AdjustRoundedDurationDays(isolate, round_result,
                                          rounding_increment, smallest_unit,
                                          rounding_mode, relative_to_obj);
  MAYBE_RETURN(maybe_adjust_result, Handle<JSTemporalDuration>());
  temporal::DurationRecord adjust_result = maybe_adjust_result.FromJust();
  // 23. Let balanceResult be ? BalanceDurationRelative(adjustResult.[[Years]],
  // adjustResult.[[Months]], adjustResult.[[Weeks]], adjustResult.[[Days]],
  // largestUnit, relativeTo).
  Maybe<bool> maybe_balance_result = BalanceDurationRelative(
      isolate, &adjust_result.years, &adjust_result.months,
      &adjust_result.weeks, &adjust_result.days, largest_unit, relative_to_obj,
      method);
  MAYBE_RETURN(maybe_balance_result, Handle<JSTemporalDuration>());
  CHECK(maybe_balance_result.FromJust());

  // 24. If relativeTo has an [[InitializedTemporalZonedDateTime]] internal
  // slot, then
  if (relative_to_obj->IsJSTemporalZonedDateTime()) {
    // a. Set relativeTo to ? MoveRelativeZonedDateTime(relativeTo,
    // balanceResult.[[Years]], balanceResult.[[Months]],
    // balanceResult.[[Weeks]], 0).

    Handle<JSTemporalZonedDateTime> relative_to =
        Handle<JSTemporalZonedDateTime>::cast(relative_to_obj);
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, relative_to_obj,
        MoveRelativeZonedDateTime(isolate, relative_to, adjust_result.years,
                                  adjust_result.months, adjust_result.weeks, 0),
        JSTemporalDuration);
  }
  // 25. Let result be ? BalanceDuration(balanceResult.[[Days]],
  // adjustResult.[[Hours]], adjustResult.[[Minutes]], adjustResult.[[Seconds]],
  // adjustResult.[[Milliseconds]], adjustResult.[[Microseconds]],
  // adjustResult.[[Nanoseconds]], largestUnit, relativeTo).
  Maybe<bool> maybe_result = BalanceDuration(
      isolate, &adjust_result.days, &adjust_result.hours,
      &adjust_result.minutes, &adjust_result.seconds,
      &adjust_result.milliseconds, &adjust_result.microseconds,
      &adjust_result.nanoseconds, largest_unit, relative_to_obj);
  MAYBE_RETURN(maybe_result, Handle<JSTemporalDuration>());
  CHECK(maybe_result.FromJust());

  // 26. Return ? CreateTemporalDuration(balanceResult.[[Years]],
  // balanceResult.[[Months]], balanceResult.[[Weeks]], result.[[Days]],
  // result.[[Hours]], result.[[Minutes]], result.[[Seconds]],
  // result.[[Milliseconds]], result.[[Microseconds]], result.[[Nanoseconds]]).
  return temporal::CreateTemporalDuration(
      isolate, adjust_result.years, adjust_result.months, adjust_result.weeks,
      adjust_result.days, adjust_result.hours, adjust_result.minutes,
      adjust_result.seconds, adjust_result.milliseconds,
      adjust_result.microseconds, adjust_result.nanoseconds);
}

// #sec-temporal.duration.prototype.total
MaybeHandle<Object> JSTemporalDuration::Total(
    Isolate* isolate, Handle<JSTemporalDuration> duration,
    Handle<Object> options_obj) {
  const char* method = "Temporal.Duration.prototype.total";
  Factory* factory = isolate->factory();
  // 1. Let duration be the this value.
  // 2. Perform ? RequireInternalSlot(duration,
  // [[InitializedTemporalDuration]]).
  // 3. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, options, GetOptionsObject(isolate, options_obj, method), String);
  // 4. Let relativeTo be ? ToRelativeTemporalObject(options).
  Handle<Object> relative_to_obj;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, relative_to_obj,
      temporal::ToRelativeTemporalObject(isolate, options, method), Object);
  // 5. Let unit be ? ToTemporalDurationTotalUnit(options).
  Maybe<temporal::Unit> maybe_unit =
      temporal::ToTemporalDurationTotalUnit(isolate, options, method);
  MAYBE_RETURN(maybe_unit, Handle<Object>());
  temporal::Unit unit = maybe_unit.FromJust();

  // 6. Let unbalanceResult be ? UnbalanceDurationRelative(duration.[[Years]],
  // duration.[[Months]], duration.[[Weeks]], duration.[[Days]], unit,
  // relativeTo).
  temporal::DurationRecord dur;
  dur.years = duration->years().Number();
  dur.months = duration->months().Number();
  dur.weeks = duration->weeks().Number();
  dur.days = duration->days().Number();
  Maybe<bool> maybe_unbalance_result = temporal::UnbalanceDurationRelative(
      isolate, &dur.years, &dur.months, &dur.weeks, &dur.days, unit,
      relative_to_obj, method);
  MAYBE_RETURN(maybe_unbalance_result, Handle<Object>());
  CHECK(maybe_unbalance_result.FromJust());

  // 7. Let intermediate be undefined.
  Handle<Object> intermediate = factory->undefined_value();
  // 8. If relativeTo has an [[InitializedTemporalZonedDateTime]] internal slot,
  // then
  if (relative_to_obj->IsJSTemporalZonedDateTime()) {
    Handle<JSTemporalZonedDateTime> relative_to =
        Handle<JSTemporalZonedDateTime>::cast(relative_to_obj);
    // a. Set intermediate to ? MoveRelativeZonedDateTime(relativeTo,
    // unbalanceResult.[[Years]], unbalanceResult.[[Months]],
    // unbalanceResult.[[Weeks]], 0).
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, intermediate,
        MoveRelativeZonedDateTime(isolate, relative_to, dur.years, dur.months,
                                  dur.weeks, 0),
        Object);
  }
  // 9. Let balanceResult be ? BalanceDuration(unbalanceResult.[[Days]],
  // duration.[[Hours]], duration.[[Minutes]],
  // duration.[[Seconds]], duration.[[Milliseconds]],
  // duration.[[Microseconds]], duration.[[Nanoseconds]], unit,
  // intermediate).
  dur.hours = duration->hours().Number();
  dur.minutes = duration->minutes().Number();
  dur.seconds = duration->seconds().Number();
  dur.milliseconds = duration->milliseconds().Number();
  dur.microseconds = duration->microseconds().Number();
  dur.nanoseconds = duration->nanoseconds().Number();
  Maybe<bool> maybe_balance_result =
      BalanceDuration(isolate, &dur.days, &dur.hours, &dur.minutes,
                      &dur.seconds, &dur.milliseconds, &dur.microseconds,
                      &dur.nanoseconds, unit, intermediate);
  MAYBE_RETURN(maybe_balance_result, Handle<Object>());
  CHECK(maybe_balance_result.FromJust());
  // 10. Let roundResult be ? RoundDuration(unbalanceResult.[[Years]],
  // unbalanceResult.[[Months]], unbalanceResult.[[Weeks]],
  // balanceResult.[[Days]], balanceResult.[[Hours]], balanceResult.[[Minutes]],
  // balanceResult.[[Seconds]], balanceResult.[[Milliseconds]],
  // balanceResult.[[Microseconds]], balanceResult.[[Nanoseconds]], 1, unit,
  // "trunc", relativeTo).
  int64_t remainder;
  Maybe<temporal::DurationRecord> maybe_round_result = temporal::RoundDuration(
      isolate, dur, 1, unit, temporal::RoundingMode::kTrunc, relative_to_obj,
      &remainder, method);

  MAYBE_RETURN(maybe_round_result, Handle<String>());
  temporal::DurationRecord round_result = maybe_round_result.FromJust();
  double whole;
  switch (unit) {
    // 11. If unit is "year", then
    case temporal::Unit::kYear:
      // a. Let whole be roundResult.[[Years]].
      whole = round_result.years;
      break;
    // 12. If unit is "month", then
    case temporal::Unit::kMonth:
      // a. Let whole be roundResult.[[Months]].
      whole = round_result.months;
      break;
    // 13. If unit is "week", then
    case temporal::Unit::kWeek:
      // a. Let whole be roundResult.[[Weeks]].
      whole = round_result.weeks;
      break;
    // 14. If unit is "day", then
    case temporal::Unit::kDay:
      // a. Let whole be roundResult.[[Days]].
      whole = round_result.days;
      break;
    // 15. If unit is "hour", then
    case temporal::Unit::kHour:
      // a. Let whole be roundResult.[[Hours]].
      whole = round_result.hours;
      break;
    // 16. If unit is "minute", then
    case temporal::Unit::kMinute:
      // a. Let whole be roundResult.[[Minutes]].
      whole = round_result.minutes;
      break;
    // 17. If unit is "second", then
    case temporal::Unit::kSecond:
      // a. Let whole be roundResult.[[Seconds]].
      whole = round_result.seconds;
      break;
    // 18. If unit is "millisecond", then
    case temporal::Unit::kMillisecond:
      // a. Let whole be roundResult.[[Milliseconds]].
      whole = round_result.milliseconds;
      break;
    // 19. If unit is "microsecond", then
    case temporal::Unit::kMicrosecond:
      // a. Let whole be roundResult.[[Microseconds]].
      whole = round_result.microseconds;
      break;
    // 20. If unit is "naoosecond", then
    case temporal::Unit::kNanosecond:
      // a. Let whole be roundResult.[[Nanoseconds]].
      whole = round_result.nanoseconds;
      break;
    default:
      UNREACHABLE();
  }
  // 21. Return whole + roundResult.[[Remainder]].
  return factory->NewNumber(whole + remainder);
}

// #sec-temporal.duration.prototype.tostring
MaybeHandle<String> JSTemporalDuration::ToString(
    Isolate* isolate, Handle<JSTemporalDuration> duration,
    Handle<Object> options_obj) {
  const char* method = "Temporal.Duration.prototype.toString";
  // 3. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, options, GetOptionsObject(isolate, options_obj, method), String);
  // 4. Let precision be ? ToSecondsStringPrecision(options).
  temporal::Precision precision;
  double increment;
  temporal::Unit unit;
  Maybe<bool> maybe_precision = temporal::ToSecondsStringPrecision(
      isolate, options, &precision, &increment, &unit, method);
  MAYBE_RETURN(maybe_precision, Handle<String>());
  CHECK(maybe_precision.FromJust());

  // 5. If precision.[[Unit]] is "minute", throw a RangeError exception.
  if (unit == temporal::Unit::kMinute) {
    THROW_NEW_ERROR(isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
                    String);
  }
  // 6. Let roundingMode be ? ToTemporalRoundingMode(options, "trunc").
  Maybe<temporal::RoundingMode> maybe_rounding_mode =
      temporal::ToTemporalRoundingMode(isolate, options,
                                       temporal::RoundingMode::kTrunc, method);
  MAYBE_RETURN(maybe_rounding_mode, Handle<String>());
  temporal::RoundingMode rounding_mode = maybe_rounding_mode.FromJust();

  // 7. Let result be ? RoundDuration(duration.[[Years]], duration.[[Months]],
  // duration.[[Weeks]], duration.[[Days]], duration.[[Hours]],
  // duration.[[Minutes]], duration.[[Seconds]], duration.[[Milliseconds]],
  // duration.[[Microseconds]], duration.[[Nanoseconds]],
  // precision.[[Increment]], precision.[[Unit]], roundingMode).
  int64_t remainder;
  Maybe<temporal::DurationRecord> maybe_result = temporal::RoundDuration(
      isolate,
      {duration->years().Number(), duration->months().Number(),
       duration->weeks().Number(), duration->days().Number(),
       duration->hours().Number(), duration->minutes().Number(),
       duration->seconds().Number(), duration->milliseconds().Number(),
       duration->microseconds().Number(), duration->nanoseconds().Number()},
      increment, unit, rounding_mode, &remainder, method);
  MAYBE_RETURN(maybe_result, Handle<String>());
  temporal::DurationRecord result = maybe_result.FromJust();
  // 8. Return ! TemporalDurationToString(result.[[Years]], result.[[Months]],
  // result.[[Weeks]], result.[[Days]], result.[[Hours]], result.[[Minutes]],
  // result.[[Seconds]], result.[[Milliseconds]], result.[[Microseconds]],
  // result.[[Nanoseconds]], precision.[[Precision]]).

  return temporal::TemporalDurationToString(isolate, result, precision);
}

// #sec-temporal.duration.prototype.tolocalestring
MaybeHandle<String> JSTemporalDuration::ToLocaleString(
    Isolate* isolate, Handle<JSTemporalDuration> duration,
    Handle<Object> locales, Handle<Object> options) {
  // 1. Let duration be the this value.
  // 2. Perform ? RequireInternalSlot(duration,
  // [[InitializedTemporalDuration]]).
  // 3. Return ! TemporalDurationToString(duration.[[Years]],
  // duration.[[Months]], duration.[[Weeks]], duration.[[Days]],
  // duration.[[Hours]], duration.[[Minutes]], duration.[[Seconds]],
  // duration.[[Milliseconds]], duration.[[Microseconds]],
  // duration.[[Nanoseconds]], "auto").
  return temporal::TemporalDurationToString(
      isolate,
      {duration->years().Number(), duration->months().Number(),
       duration->weeks().Number(), duration->days().Number(),
       duration->hours().Number(), duration->minutes().Number(),
       duration->seconds().Number(), duration->milliseconds().Number(),
       duration->microseconds().Number(), duration->nanoseconds().Number()},
      temporal::Precision::kAuto);
}

// #sec-temporal.duration.prototype.tojson
MaybeHandle<String> JSTemporalDuration::ToJSON(
    Isolate* isolate, Handle<JSTemporalDuration> duration) {
  // 1. Let duration be the this value.
  // 2. Perform ? RequireInternalSlot(duration,
  // [[InitializedTemporalDuration]]).
  // 3. Return ! TemporalDurationToString(duration.[[Years]],
  // duration.[[Months]], duration.[[Weeks]], duration.[[Days]],
  // duration.[[Hours]], duration.[[Minutes]], duration.[[Seconds]],
  // duration.[[Milliseconds]], duration.[[Microseconds]],
  // duration.[[Nanoseconds]], "auto").

  return temporal::TemporalDurationToString(
      isolate,
      {duration->years().Number(), duration->months().Number(),
       duration->weeks().Number(), duration->days().Number(),
       duration->hours().Number(), duration->minutes().Number(),
       duration->seconds().Number(), duration->milliseconds().Number(),
       duration->microseconds().Number(), duration->nanoseconds().Number()},
      temporal::Precision::kAuto);
}

}  // namespace internal
}  // namespace v8
