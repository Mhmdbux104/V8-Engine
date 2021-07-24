// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-temporal-plain-date-time.h"

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-temporal-calendar-inl.h"
#include "src/objects/js-temporal-plain-date-time-inl.h"
#include "src/objects/js-temporal.h"
#include "src/objects/objects-inl.h"

namespace v8 {
namespace internal {

using temporal::AddDateTime;
using temporal::CompareISODateTime;
using temporal::DurationRecord;
using temporal::IsValidISODate;
using temporal::IsValidTime;
using temporal::converter::ToTemporalCalendarWithISODefault;
using temporal::converter::ToTemporalDateTime;
using temporal::creator::CreateTemporalDateTime;
using temporal::fields::ToLimitedTemporalDuration;
using temporal::options::GetOptionsObject;
using temporal::options::Precision;
using temporal::options::ShowCalendar;
using temporal::options::Unit;
using temporal::writer::TemporalDateTimeToString;

// #sec-temporal-createtemporaldatetime
MaybeHandle<JSTemporalPlainDateTime> JSTemporalPlainDateTime::Constructor(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    Handle<Object> iso_year_obj, Handle<Object> iso_month_obj,
    Handle<Object> iso_day_obj, Handle<Object> hour_obj,
    Handle<Object> minute_obj, Handle<Object> second_obj,
    Handle<Object> millisecond_obj, Handle<Object> microsecond_obj,
    Handle<Object> nanosecond_obj, Handle<Object> calendar_like) {
  // 1. If NewTarget is undefined, throw a TypeError exception.
  if (new_target->IsUndefined()) {
    THROW_NEW_ERROR(isolate,
                    NewTypeError(MessageTemplate::kMethodInvokedOnWrongType,
                                 isolate->factory()->NewStringFromStaticChars(
                                     "Temporal.PlainDateTime")),
                    JSTemporalPlainDateTime);
  }
#define CHECK_FIELD(name)                                              \
  Handle<Object> number_##name;                                        \
  /* x. Let hour be ? ToIntegerOrInfinity(hour). */                    \
  ASSIGN_RETURN_ON_EXCEPTION(isolate, number_##name,                   \
                             Object::ToInteger(isolate, name##_obj),   \
                             JSTemporalPlainDateTime);                 \
  int32_t name = NumberToInt32(*number_##name);                        \
  /* x+1. If hour is +∞ or -∞, throw a RangeError exception. */    \
  if (!std::isfinite(number_##name->Number())) {                       \
    THROW_NEW_ERROR(isolate,                                           \
                    NewRangeError(MessageTemplate::kInvalidTimeValue), \
                    JSTemporalPlainDateTime);                          \
  }

  CHECK_FIELD(iso_year);
  CHECK_FIELD(iso_month);
  CHECK_FIELD(iso_day);
  CHECK_FIELD(hour);
  CHECK_FIELD(minute);
  CHECK_FIELD(second);
  CHECK_FIELD(millisecond);
  CHECK_FIELD(microsecond);
  CHECK_FIELD(nanosecond);
#undef CHECK_FIELD

  // 20. Let calendar be ? ToTemporalCalendarWithISODefault(calendarLike).
  Handle<JSReceiver> calendar;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, calendar,
      ToTemporalCalendarWithISODefault(isolate, calendar_like),
      JSTemporalPlainDateTime);

  // 21. Return ? CreateTemporalDateTime(isoYear, isoMonth, isoDay, hour,
  // minute, second, millisecond, microsecond, nanosecond, calendar, NewTarget).
  return CreateTemporalDateTime(isolate, target, new_target, iso_year,
                                iso_month, iso_day, hour, minute, second,
                                millisecond, microsecond, nanosecond, calendar);
}

// #sec-temporal.now.plaindatetime
MaybeHandle<JSTemporalPlainDateTime> JSTemporalPlainDateTime::Now(
    Isolate* isolate, Handle<Object> calendar,
    Handle<Object> temporal_time_zone_like){
    TEMPORAL_UNIMPLEMENTED(JSTemporalPlainDateTime)}

// #sec-temporal.now.plaindatetimeiso
MaybeHandle<JSTemporalPlainDateTime> JSTemporalPlainDateTime::NowISO(
    Isolate* isolate, Handle<Object> temporal_time_zone_like){
    TEMPORAL_UNIMPLEMENTED(JSTemporalPlainDateTime)}

// #sec-temporal.plaindatetime.from
MaybeHandle<JSTemporalPlainDateTime> JSTemporalPlainDateTime::From(
    Isolate* isolate, Handle<Object> item,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalPlainDateTime)}

// #sec-temporal.plaindatetime.compare
MaybeHandle<Smi> JSTemporalPlainDateTime::Compare(Isolate* isolate,
                                                  Handle<Object> one_obj,
                                                  Handle<Object> two_obj) {
  // 1. Set one to ? ToTemporalDateTime(one).
  Handle<JSTemporalPlainDateTime> one;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, one, ToTemporalDateTime(isolate, one_obj),
                             Smi);
  // 2. Set two to ? ToTemporalDateTime(two).
  Handle<JSTemporalPlainDateTime> two;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, two, ToTemporalDateTime(isolate, two_obj),
                             Smi);
  // 3. Return 𝔽(! CompareISODateTime(one.[[ISOYear]], one.[[ISOMonth]],
  // one.[[ISODay]], one.[[ISOHour]], one.[[ISOMinute]], one.[[ISOSecond]],
  // one.[[ISOMillisecond]], one.[[ISOMicrosecond]], one.[[ISONanosecond]],
  // two.[[ISOYear]], two.[[ISOMonth]], two.[[ISODay]], two.[[ISOHour]],
  // two.[[ISOMinute]], two.[[ISOSecond]], two.[[ISOMillisecond]],
  // two.[[ISOMicrosecond]], two.[[ISONanosecond]])).
  return Handle<Smi>(
      Smi::FromInt(CompareISODateTime(
          one->iso_year(), one->iso_month(), one->iso_day(), one->iso_hour(),
          one->iso_minute(), one->iso_second(), one->iso_millisecond(),
          one->iso_microsecond(), one->iso_nanosecond(), two->iso_year(),
          two->iso_month(), two->iso_day(), two->iso_hour(), two->iso_minute(),
          two->iso_second(), two->iso_millisecond(), two->iso_microsecond(),
          two->iso_nanosecond())),
      isolate);
}

// #sec-temporal.plaindatetime.prototype.tostring
MaybeHandle<String> JSTemporalPlainDateTime::ToString(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> handle,
    Handle<Object> options) {
  // TODO(ftang) - add the right code here . For now do the same as toJSON
  return TemporalDateTimeToString(
      isolate, handle->iso_year(), handle->iso_month(), handle->iso_day(),
      handle->iso_hour(), handle->iso_minute(), handle->iso_second(),
      handle->iso_millisecond(), handle->iso_microsecond(),
      handle->iso_nanosecond(), Handle<JSReceiver>(handle->calendar(), isolate),
      Precision::kAuto, ShowCalendar::kAuto);
}

// #sec-temporal.plaindatetime.prototype.tolocalestring
MaybeHandle<String> JSTemporalPlainDateTime::ToLocaleString(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> handle,
    Handle<Object> locales, Handle<Object> options) {
  return TemporalDateTimeToString(
      isolate, handle->iso_year(), handle->iso_month(), handle->iso_day(),
      handle->iso_hour(), handle->iso_minute(), handle->iso_second(),
      handle->iso_millisecond(), handle->iso_microsecond(),
      handle->iso_nanosecond(), Handle<JSReceiver>(handle->calendar(), isolate),
      Precision::kAuto, ShowCalendar::kAuto);
}

// #sec-temporal.plaindatetime.prototype.tojson
MaybeHandle<String> JSTemporalPlainDateTime::ToJSON(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> handle) {
  return TemporalDateTimeToString(
      isolate, handle->iso_year(), handle->iso_month(), handle->iso_day(),
      handle->iso_hour(), handle->iso_minute(), handle->iso_second(),
      handle->iso_millisecond(), handle->iso_microsecond(),
      handle->iso_nanosecond(), Handle<JSReceiver>(handle->calendar(), isolate),
      Precision::kAuto, ShowCalendar::kAuto);
}

// #sec-temporal.plaindatetime.prototype.with
MaybeHandle<JSTemporalPlainDateTime> JSTemporalPlainDateTime::With(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> handle,
    Handle<Object> temporal_date_time_like,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalPlainDateTime)}

// #sec-temporal.plaindatetime.prototype.withplaintime
MaybeHandle<JSTemporalPlainDateTime> JSTemporalPlainDateTime::WithPlainTime(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> handle,
    Handle<Object> temporal_time_like){
    TEMPORAL_UNIMPLEMENTED(JSTemporalPlainDateTime)}

// #sec-temporal.plaindatetime.prototype.withplaindate
MaybeHandle<JSTemporalPlainDateTime> JSTemporalPlainDateTime::WithPlainDate(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> handle,
    Handle<Object> temporal_date_date_like){
    TEMPORAL_UNIMPLEMENTED(JSTemporalPlainDateTime)}

// #sec-temporal.plaindatetime.prototype.withcalendar
MaybeHandle<JSTemporalPlainDateTime> JSTemporalPlainDateTime::WithCalendar(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> handle,
    Handle<Object> calendar) {
  TEMPORAL_UNIMPLEMENTED(JSTemporalPlainDateTime)
}

namespace {
// #sec-temporal.plaindatetime.prototype.add
// #sec-temporal.plaindatetime.prototype.subtract
MaybeHandle<JSTemporalPlainDateTime> AddOrSubtract(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> handle,
    Handle<Object> temporal_duration_like, Handle<Object> options_obj,
    int factor, const char* method) {
  // 1. Let dateTime be the this value.
  // 2. Perform ? RequireInternalSlot(dateTime,
  // [[InitializedTemporalDateTime]]).
  // 3. Let duration be ? ToLimitedTemporalDuration(temporalDurationLike, « »).
  Maybe<DurationRecord> maybe_duration = ToLimitedTemporalDuration(
      isolate, temporal_duration_like, std::set<Unit>({}));
  MAYBE_RETURN(maybe_duration, Handle<JSTemporalPlainDateTime>());
  DurationRecord duration = maybe_duration.FromJust();
  // 4. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, options_obj, method),
                             JSTemporalPlainDateTime);
  // 5. Let result be ? AddDateTime(dateTime.[[ISOYear]], dateTime.[[ISOMonth]],
  // dateTime.[[ISODay]], dateTime.[[ISOHour]], dateTime.[[ISOMinute]],
  // dateTime.[[ISOSecond]], dateTime.[[ISOMillisecond]],
  // dateTime.[[ISOMicrosecond]], dateTime.[[ISONanosecond]],
  // dateTime.[[Calendar]], duration.[[Years]], duration.[[Months]],
  // duration.[[Weeks]], duration.[[Days]], duration.[[Hours]],
  // duration.[[Minutes]], duration.[[Seconds]], duration.[[Milliseconds]],
  // duration.[[Microseconds]], duration.[[Nanoseconds]], options).
  Maybe<DurationRecord> maybe_result = AddDateTime(
      isolate, handle->iso_year(), handle->iso_month(), handle->iso_day(),
      handle->iso_hour(), handle->iso_minute(), handle->iso_second(),
      handle->iso_millisecond(), handle->iso_microsecond(),
      handle->iso_nanosecond(), Handle<JSReceiver>(handle->calendar(), isolate),
      factor * duration.years, factor * duration.months,
      factor * duration.weeks, factor * duration.days, factor * duration.hours,
      factor * duration.minutes, factor * duration.seconds,
      factor * duration.milliseconds, factor * duration.microseconds,
      factor * duration.nanoseconds, options);
  MAYBE_RETURN(maybe_result, Handle<JSTemporalPlainDateTime>());
  DurationRecord result = maybe_result.FromJust();
  // 6. Assert: ! IsValidISODate(result.[[Year]], result.[[Month]],
  // result.[[Day]]) is true.
  CHECK(IsValidISODate(isolate, result.years, result.months, result.days));
  // 7. Assert: ! IsValidTime(result.[[Hour]], result.[[Minute]],
  // result.[[Second]], result.[[Millisecond]], result.[[Microsecond]],
  // result.[[Nanosecond]]) is true.
  CHECK(IsValidTime(isolate, result.hours, result.minutes, result.seconds,
                    result.milliseconds, result.microseconds,
                    result.nanoseconds));
  // 8. Return ? CreateTemporalDateTime(result.[[Year]], result.[[Month]],
  // result.[[Day]], result.[[Hour]], result.[[Minute]], result.[[Second]],
  // result.[[Millisecond]], result.[[Microsecond]], result.[[Nanosecond]],
  // dateTime.[[Calendar]]).
  return CreateTemporalDateTime(
      isolate, result.years, result.months, result.days, result.hours,
      result.minutes, result.seconds, result.milliseconds, result.microseconds,
      result.nanoseconds, Handle<JSReceiver>(handle->calendar(), isolate));
}

}  // namespace
// #sec-temporal.plaindatetime.prototype.subtract
MaybeHandle<JSTemporalPlainDateTime> JSTemporalPlainDateTime::Add(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> handle,
    Handle<Object> temporal_duration_like, Handle<Object> options) {
  return AddOrSubtract(isolate, handle, temporal_duration_like, options, 1,
                       "Temporal.PlainDateTime.prototype.add");
}

// #sec-temporal.plaindatetime.prototype.subtract
MaybeHandle<JSTemporalPlainDateTime> JSTemporalPlainDateTime::Subtract(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> handle,
    Handle<Object> temporal_duration_like, Handle<Object> options) {
  return AddOrSubtract(isolate, handle, temporal_duration_like, options, -1,
                       "Temporal.PlainDateTime.prototype.subtract");
}

// #sec-temporal.plaindatetime.prototype.until
MaybeHandle<JSTemporalDuration> JSTemporalPlainDateTime::Until(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> handle,
    Handle<Object> other,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalDuration)}

// #sec-temporal.plaindatetime.prototype.since
MaybeHandle<JSTemporalDuration> JSTemporalPlainDateTime::Since(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> handle,
    Handle<Object> other,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalDuration)}

// #sec-temporal.plaindatetime.prototype.round
MaybeHandle<JSTemporalPlainDateTime> JSTemporalPlainDateTime::Round(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> handle,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalPlainDateTime)}

// #sec-temporal.plaindatetime.prototype.equals
MaybeHandle<Oddball> JSTemporalPlainDateTime::Equals(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> handle,
    Handle<Object> other){TEMPORAL_UNIMPLEMENTED(Oddball)}

// #sec-temporal.plaindatetime.prototype.tozoneddatetime
MaybeHandle<JSTemporalZonedDateTime> JSTemporalPlainDateTime::ToZonedDateTime(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> handle,
    Handle<Object> temporal_time_zone_like,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalZonedDateTime)}
// #sec-temporal.plaindatetime.prototype.toplaindatetime
MaybeHandle<JSTemporalPlainDateTime> JSTemporalPlainDateTime::ToPlainDateTime(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> handle){
    TEMPORAL_UNIMPLEMENTED(JSTemporalPlainDateTime)}
// #sec-temporal.plaindatetime.prototype.toplaindate
MaybeHandle<JSTemporalPlainDate> JSTemporalPlainDateTime::ToPlainDate(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> handle){
    TEMPORAL_UNIMPLEMENTED(JSTemporalPlainDate)}
// #sec-temporal.plaindatetime.prototype.toplainyearmonth
MaybeHandle<JSTemporalPlainYearMonth> JSTemporalPlainDateTime::ToPlainYearMonth(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> handle){
    TEMPORAL_UNIMPLEMENTED(JSTemporalPlainYearMonth)}
// #sec-temporal.plaindatetime.prototype.toplainmonthday
MaybeHandle<JSTemporalPlainMonthDay> JSTemporalPlainDateTime::ToPlainMonthDay(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> handle){
    TEMPORAL_UNIMPLEMENTED(JSTemporalPlainMonthDay)}
// #sec-temporal.plaindatetime.prototype.toplaintime
MaybeHandle<JSTemporalPlainTime> JSTemporalPlainDateTime::ToPlainTime(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> handle) {
  TEMPORAL_UNIMPLEMENTED(JSTemporalPlainTime)
}

#define ADD_INT_FIELD(obj, str, field)                                       \
  JSObject::AddProperty(isolate, obj, factory->str##_string(),               \
                        Handle<Smi>(Smi::FromInt(handle->field()), isolate), \
                        NONE);

// #sec-temporal.plaindatetime.prototype.getisofields
MaybeHandle<JSReceiver> JSTemporalPlainDateTime::GetISOFields(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> handle) {
  Factory* factory = isolate->factory();
  // 1. Let temporalTime be the this value.
  // 2. Perform ? RequireInternalSlot(temporalDateTime,
  // [[InitializedTemporalDateTime]]).
  // 3. Let fields be ! OrdinaryObjectCreate(%Object.prototype%).
  Handle<JSObject> fields =
      isolate->factory()->NewJSObject(isolate->object_function());
  // 4. Perform ! CreateDataPropertyOrThrow(fields, "calendar",
  // temporalTime.[[Calendar]]).
  JSObject::AddProperty(isolate, fields, factory->calendar_string(),
                        Handle<JSReceiver>(handle->calendar(), isolate), NONE);
  // 5. Perform ! CreateDataPropertyOrThrow(fields, "isoDay",
  // 𝔽(dateTime.[[ISODay]])).
  // 6. Perform ! CreateDataPropertyOrThrow(fields, "isoHour",
  // 𝔽(temporalTime.[[ISOHour]])).
  // 7. Perform ! CreateDataPropertyOrThrow(fields, "isoMicrosecond",
  // 𝔽(temporalTime.[[ISOMicrosecond]])).
  // 8. Perform ! CreateDataPropertyOrThrow(fields, "isoMillisecond",
  // 𝔽(temporalTime.[[ISOMillisecond]])).
  // 9. Perform ! CreateDataPropertyOrThrow(fields, "isoMinute",
  // 𝔽(temporalTime.[[ISOMinute]])).
  // 10. Perform ! CreateDataPropertyOrThrow(fields, "isoMonth",
  // 𝔽(temporalTime.[[ISOMonth]])).
  // 11. Perform ! CreateDataPropertyOrThrow(fields, "isoNanosecond",
  // 𝔽(temporalTime.[[ISONanosecond]])).
  // 12. Perform ! CreateDataPropertyOrThrow(fields, "isoSecond",
  // 𝔽(temporalTime.[[ISOSecond]])).
  // 13. Perform ! CreateDataPropertyOrThrow(fields, "isoYear",
  // 𝔽(temporalTime.[[ISOYear]])).
  ADD_INT_FIELD(fields, isoDay, iso_day)
  ADD_INT_FIELD(fields, isoHour, iso_hour)
  ADD_INT_FIELD(fields, isoMicrosecond, iso_microsecond)
  ADD_INT_FIELD(fields, isoMillisecond, iso_millisecond)
  ADD_INT_FIELD(fields, isoMinute, iso_minute)
  ADD_INT_FIELD(fields, isoMonth, iso_month)
  ADD_INT_FIELD(fields, isoNanosecond, iso_nanosecond)
  ADD_INT_FIELD(fields, isoSecond, iso_second)
  ADD_INT_FIELD(fields, isoYear, iso_year)
  // 14. Return fields.
  return fields;
}

}  // namespace internal
}  // namespace v8
