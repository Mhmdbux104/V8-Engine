// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-temporal-plain-time.h"

#include <iomanip>
#include <sstream>

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-temporal-calendar.h"
#include "src/objects/js-temporal-plain-time-inl.h"
#include "src/objects/js-temporal.h"
#include "src/objects/objects-inl.h"

namespace v8 {
namespace internal {

// #sec-temporal.now.plaintimeiso
MaybeHandle<JSTemporalPlainTime> JSTemporalPlainTime::NowISO(
    Isolate* isolate, Handle<Object> temporal_time_zone_like){
    TEMPORAL_UNIMPLEMENTED(JSTemporalPlainTime)}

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

#define CHECK_FIELD(name)                                              \
  Handle<Object> number_##name;                                        \
  /* x. Let hour be ? ToIntegerOrInfinity(hour). */                    \
  ASSIGN_RETURN_ON_EXCEPTION(isolate, number_##name,                   \
                             Object::ToInteger(isolate, name##_obj),   \
                             JSTemporalPlainTime);                     \
  int32_t name = NumberToInt32(*number_##name);                        \
  /* x+1. If hour is +∞ or -∞, throw a RangeError exception. */    \
  if (!std::isfinite(number_##name->Number())) {                       \
    THROW_NEW_ERROR(isolate,                                           \
                    NewRangeError(MessageTemplate::kInvalidTimeValue), \
                    JSTemporalPlainTime);                              \
  }

  CHECK_FIELD(hour);
  CHECK_FIELD(minute);
  CHECK_FIELD(second);
  CHECK_FIELD(millisecond);
  CHECK_FIELD(microsecond);
  CHECK_FIELD(nanosecond);
#undef CHECK_FIELD

  // 14. Return ? CreateTemporalTime(hour, minute, second, millisecond,
  // microsecond, nanosecond, NewTarget).
  return JSTemporal::CreateTemporalTime(isolate, target, new_target, hour,
                                        minute, second, millisecond,
                                        microsecond, nanosecond);
}

// #sec-temporal.plaintime.from
MaybeHandle<JSTemporalPlainTime> JSTemporalPlainTime::From(
    Isolate* isolate, Handle<Object> item,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalPlainTime)}

// #sec-temporal.plaintime.compare
MaybeHandle<Smi> JSTemporalPlainTime::Compare(Isolate* isolate,
                                              Handle<Object> one,
                                              Handle<Object> two){
    TEMPORAL_UNIMPLEMENTED(Smi)}

// #sec-temporal.plaintime.prototype.add
MaybeHandle<JSTemporalPlainTime> JSTemporalPlainTime::Add(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle,
    Handle<Object> temporal_duration_like){
    TEMPORAL_UNIMPLEMENTED(JSTemporalPlainTime)}

// #sec-temporal.plaintime.prototype.subtract
MaybeHandle<JSTemporalPlainTime> JSTemporalPlainTime::Subtract(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle,
    Handle<Object> temporal_duration_like){
    TEMPORAL_UNIMPLEMENTED(JSTemporalPlainTime)}

// #sec-temporal.plaintime.prototype.with
MaybeHandle<JSTemporalPlainTime> JSTemporalPlainTime::With(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle,
    Handle<Object> temporal_time_like,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalPlainTime)}

// #sec-temporal.plaintime.prototype.until
MaybeHandle<JSTemporalDuration> JSTemporalPlainTime::Until(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle, Handle<Object> other,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalDuration)}

// #sec-temporal.plaintime.prototype.since
MaybeHandle<JSTemporalDuration> JSTemporalPlainTime::Since(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle, Handle<Object> other,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalDuration)}

// #sec-temporal.plaintime.prototype.round
MaybeHandle<JSTemporalPlainTime> JSTemporalPlainTime::Round(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalPlainTime)}

// #sec-temporal.plaintime.prototype.equals
MaybeHandle<Oddball> JSTemporalPlainTime::Equals(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle,
    Handle<Object> other){TEMPORAL_UNIMPLEMENTED(Oddball)}

// #sec-temporal.plaintime.prototype.toplaindatetime
MaybeHandle<JSTemporalPlainDateTime> JSTemporalPlainTime::ToPlainDateTime(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle,
    Handle<Object> temporal_date){
    TEMPORAL_UNIMPLEMENTED(JSTemporalPlainDateTime)}

// #sec-temporal.plaintime.prototype.tozoneddatetime
MaybeHandle<JSTemporalZonedDateTime> JSTemporalPlainTime::ToZonedDateTime(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle,
    Handle<Object> item){TEMPORAL_UNIMPLEMENTED(JSTemporalZonedDateTime)}

// #sec-temporal.plaintime.prototype.getisofields
MaybeHandle<JSObject> JSTemporalPlainTime::GetISOFields(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle) {
  Factory* factory = isolate->factory();
  // 1. Let temporalTime be the this value.
  // 2. Perform ? RequireInternalSlot(temporalTime,
  // [[InitializedTemporalTime]]).
  // 3. Let fields be ! OrdinaryObjectCreate(%Object.prototype%).
  Handle<JSObject> fields =
      isolate->factory()->NewJSObject(isolate->object_function());
  // 4. Perform ! CreateDataPropertyOrThrow(fields, "calendar",
  // temporalTime.[[Calendar]]).
  Handle<JSTemporalCalendar> iso8601_calendar;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, iso8601_calendar,
                             JSTemporalCalendar::GetISO8601Calendar(isolate),
                             JSTemporalPlainTime);
  JSObject::AddProperty(isolate, fields, factory->calendar_string(),
                        iso8601_calendar, NONE);

  // 5. Perform ! CreateDataPropertyOrThrow(fields, "isoHour",
  // 𝔽(temporalTime.[[ISOHour]])).
  JSObject::AddProperty(isolate, fields, factory->isoHour_string(),
                        Handle<Smi>(Smi::FromInt(handle->iso_hour()), isolate),
                        NONE);
  // 6. Perform ! CreateDataPropertyOrThrow(fields, "isoMicrosecond",
  // 𝔽(temporalTime.[[ISOMicrosecond]])).
  JSObject::AddProperty(
      isolate, fields, factory->isoMicrosecond_string(),
      Handle<Smi>(Smi::FromInt(handle->iso_microsecond()), isolate), NONE);
  // 7. Perform ! CreateDataPropertyOrThrow(fields, "isoMillisecond",
  // 𝔽(temporalTime.[[ISOMillisecond]])).
  JSObject::AddProperty(
      isolate, fields, factory->isoMillisecond_string(),
      Handle<Smi>(Smi::FromInt(handle->iso_millisecond()), isolate), NONE);
  // 8. Perform ! CreateDataPropertyOrThrow(fields, "isoMinute",
  // 𝔽(temporalTime.[[ISOMinute]])).
  JSObject::AddProperty(
      isolate, fields, factory->isoMinute_string(),
      Handle<Smi>(Smi::FromInt(handle->iso_minute()), isolate), NONE);
  // 9. Perform ! CreateDataPropertyOrThrow(fields, "isoNanosecond",
  // 𝔽(temporalTime.[[ISONanosecond]])).
  JSObject::AddProperty(
      isolate, fields, factory->isoNanosecond_string(),
      Handle<Smi>(Smi::FromInt(handle->iso_nanosecond()), isolate), NONE);
  // 10. Perform ! CreateDataPropertyOrThrow(fields, "isoSecond",
  // 𝔽(temporalTime.[[ISOSecond]])).
  JSObject::AddProperty(
      isolate, fields, factory->isoSecond_string(),
      Handle<Smi>(Smi::FromInt(handle->iso_second()), isolate), NONE);
  // 11. Return fields.
  return fields;
}

namespace {
MaybeHandle<String> TemporalTimeToString(Isolate* isolate, int32_t hour,
                                         int32_t minute, int32_t second,
                                         int32_t millisecond,
                                         int32_t microsecond,
                                         int32_t nanosecond,
                                         JSTemporal::Precision precision) {
  // 1. Assert: hour, minute, second, millisecond, microsecond and nanosecond
  // are integers.
  std::ostringstream result;
  // 2. Let hour be hour formatted as a two-digit decimal number, padded to the
  // left with a zero if necessary.
  // 3. Let minute be minute formatted as a two-digit decimal number, padded to
  // the left with a zero if necessary.
  // 4. Let seconds be ! FormatSecondsStringPart(second, millisecond,
  // microsecond, nanosecond, precision).
  // 5. Return the string-concatenation of hour, the code unit 0x003A (COLON),
  // minute, and seconds.
  result << std::setfill('0') << std::setw(2) << hour << ':'
         << std::setfill('0') << std::setw(2) << minute
         << JSTemporal::FormatSecondsStringPart(
                second, millisecond, microsecond, nanosecond, precision);
  return isolate->factory()->NewStringFromAsciiChecked(result.str().c_str());
}

}  // namespace

// #sec-temporal.plaintime.prototype.tostring
MaybeHandle<String> JSTemporalPlainTime::ToString(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle,
    Handle<Object> options) {
  // TODO(ftang) - add the right code here . For now do the same as toJSON
  return TemporalTimeToString(
      isolate, handle->iso_hour(), handle->iso_minute(), handle->iso_second(),
      handle->iso_millisecond(), handle->iso_microsecond(),
      handle->iso_nanosecond(), JSTemporal::Precision::kAuto);
}

// #sec-temporal.plaintime.prototype.tolocalestring
MaybeHandle<String> JSTemporalPlainTime::ToLocaleString(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle,
    Handle<Object> locales, Handle<Object> options) {
  return TemporalTimeToString(
      isolate, handle->iso_hour(), handle->iso_minute(), handle->iso_second(),
      handle->iso_millisecond(), handle->iso_microsecond(),
      handle->iso_nanosecond(), JSTemporal::Precision::kAuto);
}

// #sec-temporal.plaintime.prototype.tojson
MaybeHandle<String> JSTemporalPlainTime::ToJSON(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle) {
  return TemporalTimeToString(
      isolate, handle->iso_hour(), handle->iso_minute(), handle->iso_second(),
      handle->iso_millisecond(), handle->iso_microsecond(),
      handle->iso_nanosecond(), JSTemporal::Precision::kAuto);
}

}  // namespace internal
}  // namespace v8
