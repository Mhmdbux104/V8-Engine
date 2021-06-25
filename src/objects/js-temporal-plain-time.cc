// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-temporal-plain-time.h"

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-temporal-plain-time-inl.h"
#include "src/objects/objects-inl.h"

namespace v8 {
namespace internal {

// #sec-temporal.now.plaintimeiso
MaybeHandle<JSTemporalPlainTime> JSTemporalPlainTime::NowISO(
    Isolate* isolate, Handle<Object> temporal_time_zone_like) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalPlainTime> res;
  return res;
}

// #sec-temporal-createtemporaltime
MaybeHandle<JSTemporalPlainTime> JSTemporalPlainTime::CreateTemporalTime(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    int32_t hour, int32_t minute, int32_t second, int32_t millisecond,
    int32_t microsecond, int32_t nanosecond) {
  printf(
      "CreateTemporalTime TBW hour=%d minute=%d second=%d\n"
      "millisecond=%d microsecond=%d nanosecond=%d\n",
      hour, minute, second, millisecond, microsecond, nanosecond);

  // 2. If ! IsValidTime(hour, minute, second, millisecond, microsecond,
  // nanosecond) is false, throw a RangeError exception.
  if (!IsValidTime(hour, minute, second, millisecond, microsecond,
                   nanosecond)) {
    THROW_NEW_ERROR(isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
                    JSTemporalPlainTime);
  }

  // 3. If newTarget is not present, set it to %Temporal.PlainTime%.
  // TODO(ftang) not sure how to do 3.

  // 4. Let object be ? OrdinaryCreateFromConstructor(newTarget,
  // "%Temporal.PlainTime.prototype%", « [[InitializedTemporalTime]],
  // [[ISOHour]], [[ISOMinute]], [[ISOSecond]], [[ISOMillisecond]],
  // [[ISOMicrosecond]], [[ISONanosecond]], [[Calendar]] »).
  Handle<JSReceiver> new_target_receiver = Handle<JSReceiver>::cast(new_target);
  Handle<Map> map;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, map,
      JSFunction::GetDerivedMap(isolate, target, new_target_receiver),
      JSTemporalPlainTime);

  Handle<JSTemporalPlainTime> object = Handle<JSTemporalPlainTime>::cast(
      isolate->factory()->NewFastOrSlowJSObjectFromMap(map));
  DisallowGarbageCollection no_gc;
  // 5. Set object.[[ISOHour]] to hour.
  object->set_iso_hour(hour);
  // 6. Set object.[[ISOMinute]] to minute.
  object->set_iso_minute(minute);
  // 7. Set object.[[ISOSecond]] to second.
  object->set_iso_second(second);
  // 8. Set object.[[ISOMillisecond]] to millisecond.
  object->set_iso_millisecond(millisecond);
  // 9. Set object.[[ISOMicrosecond]] to microsecond.
  object->set_iso_microsecond(microsecond);
  // 10. Set object.[[ISONanosecond]] to nanosecond.
  object->set_iso_nanosecond(nanosecond);
  // 11. Set object.[[Calendar]] to ? GetISO8601Calendar().

  // TODO(ftang)
  // object->set_calendar( ...);

  // 12. Return object.
  return object;
}

// #sec-temporal-plaintime-constructor
MaybeHandle<JSTemporalPlainTime> JSTemporalPlainTime::Constructor(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    Handle<Object> hour_obj, Handle<Object> minute_obj,
    Handle<Object> second_obj, Handle<Object> millisecond_obj,
    Handle<Object> microsecond_obj, Handle<Object> nanosecond_obj) {
  // 1. If NewTarget is undefined, then
  // a. Throw a TypeError exception.
  if (new_target->IsUndefined()) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR(isolate,
                    NewTypeError(MessageTemplate::kMethodInvokedOnWrongType,
                                 isolate->factory()->NewStringFromStaticChars(
                                     "Temporal.PlainTime")),
                    JSTemporalPlainTime);
  }

  // 2. Let hour be ? ToIntegerOrInfinity(hour).
  // 3. If hour is +∞ or -∞, throw a RangeError exception.
  Handle<Object> number_hour;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, number_hour,
                             Object::ToInteger(isolate, hour_obj),
                             JSTemporalPlainTime);
  int32_t hour = NumberToInt32(*number_hour);

  // 4. Let minute be ? ToIntegerOrInfinity(minute).
  // 5. If minute is +∞ or -∞, throw a RangeError exception.
  Handle<Object> number_minute;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, number_minute,
                             Object::ToInteger(isolate, minute_obj),
                             JSTemporalPlainTime);
  int32_t minute = NumberToInt32(*number_minute);

  // 6. Let second be ? ToIntegerOrInfinity(second).
  // 7. If second is +∞ or -∞, throw a RangeError exception.
  Handle<Object> number_second;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, number_second,
                             Object::ToInteger(isolate, second_obj),
                             JSTemporalPlainTime);
  int32_t second = NumberToInt32(*number_second);

  // 8. Let millisecond be ? ToIntegerOrInfinity(millisecond).
  // 9. If millisecond is +∞ or -∞, throw a RangeError exception.
  Handle<Object> number_millisecond;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, number_millisecond,
                             Object::ToInteger(isolate, millisecond_obj),
                             JSTemporalPlainTime);
  int32_t millisecond = NumberToInt32(*number_millisecond);

  // 10. Let microsecond be ? ToIntegerOrInfinity(microsecond).
  // 11. If microsecond is +∞ or -∞, throw a RangeError exception.
  Handle<Object> number_microsecond;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, number_microsecond,
                             Object::ToInteger(isolate, microsecond_obj),
                             JSTemporalPlainTime);
  int32_t microsecond = NumberToInt32(*number_microsecond);

  // 12. Let nanosecond be ? ToIntegerOrInfinity(nanosecond).
  // 13. If nanosecond is +∞ or -∞, throw a RangeError exception.
  Handle<Object> number_nanosecond;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, number_nanosecond,
                             Object::ToInteger(isolate, nanosecond_obj),
                             JSTemporalPlainTime);
  int32_t nanosecond = NumberToInt32(*number_nanosecond);

  // 14. Return ? CreateTemporalTime(hour, minute, second, millisecond,
  // microsecond, nanosecond, NewTarget).
  return CreateTemporalTime(isolate, target, new_target, hour, minute, second,
                            millisecond, microsecond, nanosecond);
}

// #sec-temporal.plaintime.from
MaybeHandle<JSTemporalPlainTime> JSTemporalPlainTime::From(
    Isolate* isolate, Handle<Object> item, Handle<Object> options) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalPlainTime> res;
  return res;
}

// #sec-temporal.plaintime.compare
MaybeHandle<Smi> JSTemporalPlainTime::Compare(Isolate* isolate,
                                              Handle<Object> one,
                                              Handle<Object> two) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<Smi> res;
  return res;
}

// #sec-temporal.plaintime.prototype.add
MaybeHandle<JSTemporalPlainTime> JSTemporalPlainTime::Add(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle,
    Handle<Object> temporal_duration_like) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalPlainTime> res;
  return res;
}

// #sec-temporal.plaintime.prototype.subtract
MaybeHandle<JSTemporalPlainTime> JSTemporalPlainTime::Subtract(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle,
    Handle<Object> temporal_duration_like) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalPlainTime> res;
  return res;
}

// #sec-temporal.plaintime.prototype.with
MaybeHandle<JSTemporalPlainTime> JSTemporalPlainTime::With(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle,
    Handle<Object> temporal_time_like, Handle<Object> options) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalPlainTime> res;
  return res;
}

// #sec-temporal.plaintime.prototype.until
MaybeHandle<JSTemporalDuration> JSTemporalPlainTime::Until(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle, Handle<Object> other,
    Handle<Object> options) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalDuration> res;
  return res;
}

// #sec-temporal.plaintime.prototype.since
MaybeHandle<JSTemporalDuration> JSTemporalPlainTime::Since(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle, Handle<Object> other,
    Handle<Object> options) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalDuration> res;
  return res;
}

// #sec-temporal.plaintime.prototype.round
MaybeHandle<JSTemporalPlainTime> JSTemporalPlainTime::Round(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle,
    Handle<Object> options) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalPlainTime> res;
  return res;
}

// #sec-temporal.plaintime.prototype.equals
MaybeHandle<Oddball> JSTemporalPlainTime::Equals(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle,
    Handle<Object> other) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<Oddball> res;
  return res;
}

// #sec-temporal.plaintime.prototype.toplaindatetime
MaybeHandle<JSTemporalPlainDateTime> JSTemporalPlainTime::ToPlainDateTime(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle,
    Handle<Object> temporal_date) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalPlainDateTime> res;
  return res;
}

// #sec-temporal.plaintime.prototype.tozoneddatetime
MaybeHandle<JSTemporalZonedDateTime> JSTemporalPlainTime::ToZonedDateTime(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle, Handle<Object> item) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalZonedDateTime> res;
  return res;
}

// #sec-temporal.plaintime.prototype.getisofields
MaybeHandle<JSObject> JSTemporalPlainTime::GetISOFields(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSObject> res;
  return res;
}

// #sec-temporal.plaintime.prototype.tostring
MaybeHandle<String> JSTemporalPlainTime::ToString(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle,
    Handle<Object> options) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<String> res;
  return res;
}

// #sec-temporal.plaintime.prototype.tolocalestring
MaybeHandle<String> JSTemporalPlainTime::ToLocaleString(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle,
    Handle<Object> locales, Handle<Object> options) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<String> res;
  return res;
}

// #sec-temporal.plaintime.prototype.tojson
MaybeHandle<String> JSTemporalPlainTime::ToJSON(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<String> res;
  return res;
}

// #sec-get-temporal.plaintime.prototype.calendar
MaybeHandle<JSTemporalCalendar> JSTemporalPlainTime::Calendar(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalCalendar> res;
  return res;
}

bool JSTemporalPlainTime::IsValidTime(int32_t hour, int32_t minute,
                                      int32_t second, int32_t millisecond,
                                      int32_t microsecond, int32_t nanosecond) {
  return
      // 2. If hour < 0 or hour > 23, then
      // a. Return false.
      hour >= 0 && hour <= 23 &&
      // 3. If minute < 0 or minute > 59, then
      // a. Return false.
      minute >= 0 && minute <= 59 &&
      // 4. If second < 0 or second > 59, then
      // a. Return false.
      second >= 0 && second <= 59 &&
      // 5. If millisecond < 0 or millisecond > 999, then
      // a. Return false.
      millisecond >= 0 && millisecond <= 999 &&
      // 6. If microsecond < 0 or microsecond > 999, then
      // a. Return false.
      microsecond >= 0 && microsecond <= 999 &&
      // 7. If nanosecond < 0 or nanosecond > 999, then
      // a. Return false.
      nanosecond >= 0 && nanosecond <= 999;
  // 8. Return true.
}

}  // namespace internal
}  // namespace v8
