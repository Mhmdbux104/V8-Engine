// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-temporal-duration.h"

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/numbers/conversions-inl.h"
#include "src/objects/js-temporal-duration-inl.h"
#include "src/objects/objects-inl.h"
#include "unicode/unistr.h"

namespace v8 {
namespace internal {

namespace {

// Abstract Operation

// #sec-temporal-durationsign
int32_t DurationSign(int32_t years, int32_t months, int32_t weeks, int32_t days,
                     int32_t hours, int32_t minutes, int32_t seconds,
                     int32_t milliseconds, int32_t microseconds,
                     int32_t nanoseconds) {
  // 1. For each value v of « years, months, weeks, days, hours, minutes,
  // seconds, milliseconds, microseconds, nanoseconds », do a. If v < 0, return
  // −1. b. If v > 0, return 1.
  // 2. Return 0.
  if (years < 0) return -1;
  if (years > 0) return 1;
  if (months < 0) return -1;
  if (months > 0) return 1;
  if (weeks < 0) return -1;
  if (weeks > 0) return 1;
  if (days < 0) return -1;
  if (days > 0) return 1;
  if (hours < 0) return -1;
  if (hours > 0) return 1;
  if (minutes < 0) return -1;
  if (minutes > 0) return 1;
  if (seconds < 0) return -1;
  if (seconds > 0) return 1;
  if (milliseconds < 0) return -1;
  if (milliseconds > 0) return 1;
  if (microseconds < 0) return -1;
  if (microseconds > 0) return 1;
  if (nanoseconds < 0) return -1;
  if (nanoseconds > 0) return 1;
  return 0;
}

// #sec-temporal-isvalidduration
bool IsValidDuration(int32_t years, int32_t months, int32_t weeks, int32_t days,
                     int32_t hours, int32_t minutes, int32_t seconds,
                     int32_t milliseconds, int32_t microseconds,
                     int32_t nanoseconds) {
  // 1. Let sign be ! DurationSign(years, months, weeks, days, hours, minutes,
  // seconds, milliseconds, microseconds, nanoseconds).
  int32_t sign = DurationSign(years, months, weeks, days, hours, minutes,
                              seconds, milliseconds, microseconds, nanoseconds);
  // 2. For each value v of « years, months, weeks, days, hours, minutes,
  // seconds, milliseconds, microseconds, nanoseconds », do a. If v is not
  // finite, return false. b. If v < 0 and sign > 0, return false. c. If v > 0
  // and sign < 0, return false.
  // 3. Return true.
  return !(
      (sign > 0 && (years < 0 || months < 0 || weeks < 0 || days < 0 ||
                    hours < 0 || minutes < 0 || seconds < 0 ||
                    milliseconds < 0 || microseconds < 0 | nanoseconds < 0)) ||
      (sign < 0 && (years > 0 || months > 0 || weeks > 0 || days > 0 ||
                    hours > 0 || minutes > 0 || seconds > 0 ||
                    milliseconds > 0 || microseconds > 0 | nanoseconds > 0)));
}

}  // namespace

// #sec-temporal-createtemporalduration
MaybeHandle<JSTemporalDuration> JSTemporalDuration::CreateTemporalDuration(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    int32_t years, int32_t months, int32_t weeks, int32_t days, int32_t hours,
    int32_t minutes, int32_t seconds, int32_t milliseconds,
    int32_t microseconds, int32_t nanoseconds) {
  // 1. If ! IsValidDuration(years, months, weeks, days, hours, minutes,
  // seconds, milliseconds, microseconds, nanoseconds) is false, throw a
  // RangeError exception.
  if (!IsValidDuration(years, months, weeks, days, hours, minutes, seconds,
                       milliseconds, microseconds, nanoseconds)) {
    THROW_NEW_ERROR(isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
                    JSTemporalDuration);
  }

  // 2. If newTarget is not present, set it to %Temporal.Duration%.

  // TODO(ftang) not sure how to do this.

  // 3. Let object be ? OrdinaryCreateFromConstructor(newTarget,
  // "%Temporal.Duration.prototype%", « [[InitializedTemporalDuration]],
  // [[Years]], [[Months]], [[Weeks]], [[Days]], [[Hours]], [[Minutes]],
  // [[Seconds]], [[Milliseconds]], [[Microseconds]], [[Nanoseconds]] »).
  Handle<JSReceiver> new_target_receiver = Handle<JSReceiver>::cast(new_target);
  Handle<Map> map;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, map,
      JSFunction::GetDerivedMap(isolate, target, new_target_receiver),
      JSTemporalDuration);

  Handle<JSTemporalDuration> object = Handle<JSTemporalDuration>::cast(
      isolate->factory()->NewFastOrSlowJSObjectFromMap(map));
  DisallowGarbageCollection no_gc;
  // 4. Set object.[[Years]] to years.
  object->set_years(years);
  // 5. Set object.[[Months]] to months.
  object->set_months(months);
  // 6. Set object.[[Weeks]] to weeks.
  object->set_weeks(weeks);
  // 7. Set object.[[Days]] to days.
  object->set_days(days);
  // 8. Set object.[[Hours]] to hours.
  object->set_hours(hours);
  // 9. Set object.[[Minutes]] to minutes.
  object->set_minutes(minutes);
  // 10. Set object.[[Seconds]] to seconds.
  object->set_seconds(seconds);
  // 11. Set object.[[Milliseconds]] to milliseconds.
  object->set_milliseconds(milliseconds);
  // 12. Set object.[[Microseconds]] to microseconds.
  object->set_microseconds(microseconds);
  // 13. Set object.[[Nanoseconds]] to nanoseconds.
  object->set_nanoseconds(nanoseconds);
  // 14. Return object.
  return object;
}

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

  // 12. Return ? CreateTemporalDuration(y, mo, w, d, h, m, s, ms, mis, ns,
  // NewTarget).
  return CreateTemporalDuration(isolate, target, new_target, y, mo, w, d, h, m,
                                s, ms, mis, ns);
}

// #sec-temporal.duration.from
MaybeHandle<JSTemporalDuration> JSTemporalDuration::From(Isolate* isolate,
                                                         Handle<Object> item) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalDuration> res;
  return res;
}

// #sec-temporal.duration.compare
MaybeHandle<Smi> JSTemporalDuration::Compare(Isolate* isolate,
                                             Handle<Object> one,
                                             Handle<Object> two,
                                             Handle<Object> options) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  return Handle<Smi>(Smi::FromInt(1), isolate);
}

// #sec-get-temporal.duration.prototype.sign
MaybeHandle<Smi> JSTemporalDuration::Sign(Isolate* isolate,
                                          Handle<JSTemporalDuration> handle) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  return Handle<Smi>(Smi::FromInt(1), isolate);
}

// #sec-get-temporal.duration.prototype.blank
MaybeHandle<Oddball> JSTemporalDuration::Blank(
    Isolate* isolate, Handle<JSTemporalDuration> handle) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  return isolate->factory()->false_value();
}

// #sec-temporal.duration.prototype.with
MaybeHandle<JSTemporalDuration> JSTemporalDuration::With(
    Isolate* isolate, Handle<JSTemporalDuration> handle,
    Handle<Object> temporal_duration_like) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalDuration> res;
  return res;
}

// #sec-temporal.duration.prototype.negated
MaybeHandle<JSTemporalDuration> JSTemporalDuration::Negated(
    Isolate* isolate, Handle<JSTemporalDuration> handle) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalDuration> res;
  return res;
}

// #sec-temporal.duration.prototype.abs
MaybeHandle<JSTemporalDuration> JSTemporalDuration::Abs(
    Isolate* isolate, Handle<JSTemporalDuration> handle) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalDuration> res;
  return res;
}

// #sec-temporal.duration.prototype.add
MaybeHandle<JSTemporalDuration> JSTemporalDuration::Add(
    Isolate* isolate, Handle<JSTemporalDuration> handle, Handle<Object> other,
    Handle<Object> options) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalDuration> res;
  return res;
}

// #sec-temporal.duration.prototype.subtract
MaybeHandle<JSTemporalDuration> JSTemporalDuration::Subtract(
    Isolate* isolate, Handle<JSTemporalDuration> handle, Handle<Object> other,
    Handle<Object> options) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalDuration> res;
  return res;
}

// #sec-temporal.duration.prototype.round
MaybeHandle<JSTemporalDuration> JSTemporalDuration::Round(
    Isolate* isolate, Handle<JSTemporalDuration> handle,
    Handle<Object> options) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalDuration> res;
  return res;
}

// #sec-temporal.duration.prototype.total
MaybeHandle<Smi> JSTemporalDuration::Total(Isolate* isolate,
                                           Handle<JSTemporalDuration> handle,
                                           Handle<Object> options) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  return Handle<Smi>(Smi::FromInt(1), isolate);
}

// #sec-temporal.duration.prototype.tostring
MaybeHandle<String> JSTemporalDuration::ToString(
    Isolate* isolate, Handle<JSTemporalDuration> handle,
    Handle<Object> options) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<String> res;
  return res;
}

// #sec-temporal.duration.prototype.tolocalestring
MaybeHandle<String> JSTemporalDuration::ToLocaleString(
    Isolate* isolate, Handle<JSTemporalDuration> handle, Handle<Object> locales,
    Handle<Object> options) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<String> res;
  return res;
}

// #sec-temporal.duration.prototype.tojson
MaybeHandle<String> JSTemporalDuration::ToJSON(
    Isolate* isolate, Handle<JSTemporalDuration> handle) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<String> res;
  return res;
}

}  // namespace internal
}  // namespace v8
