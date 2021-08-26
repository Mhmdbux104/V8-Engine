// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-temporal-plain-date-time.h"

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-temporal-calendar-inl.h"
#include "src/objects/js-temporal-calendar-op.h"
#include "src/objects/js-temporal-calendar.h"
#include "src/objects/js-temporal-create-object.h"
#include "src/objects/js-temporal-duration-inl.h"
#include "src/objects/js-temporal-fields.h"
#include "src/objects/js-temporal-instant-inl.h"
#include "src/objects/js-temporal-math-inl.h"
#include "src/objects/js-temporal-math.h"
#include "src/objects/js-temporal-options.h"
#include "src/objects/js-temporal-plain-date-inl.h"
#include "src/objects/js-temporal-plain-date-time-inl.h"
#include "src/objects/js-temporal-plain-time-inl.h"
#include "src/objects/js-temporal-time-zone-inl.h"
#include "src/objects/js-temporal-to-object.h"
#include "src/objects/js-temporal-to-string.h"
#include "src/objects/js-temporal.h"
#include "src/objects/objects-inl.h"

namespace v8 {
namespace internal {

using temporal::DateTimeRecord;
using temporal::DateTimeRecordCommon;
using temporal::DurationRecord;
using temporal::RejectTemporalCalendarType;
using temporal::calendar_op::CalendarEquals;
using temporal::calendar_op::CalendarFields;
using temporal::calendar_op::CalendarMergeFields;
using temporal::calendar_op::ConsolidateCalendars;
using temporal::calendar_op::DateFromFields;
using temporal::calendar_op::MonthDayFromFields;
using temporal::calendar_op::YearMonthFromFields;
using temporal::converter::SystemDateTime;
using temporal::converter::ToTemporalCalendar;
using temporal::converter::ToTemporalCalendarWithISODefault;
using temporal::converter::ToTemporalDate;
using temporal::converter::ToTemporalDateTime;
using temporal::converter::ToTemporalTime;
using temporal::converter::ToTemporalTimeZone;
using temporal::creator::BuiltinTimeZoneGetInstantFor;
using temporal::creator::CreateTemporalDate;
using temporal::creator::CreateTemporalDateTime;
using temporal::creator::CreateTemporalDuration;
using temporal::creator::CreateTemporalTime;
using temporal::creator::CreateTemporalZonedDateTime;
using temporal::fields::InterpretTemporalDateTimeFields;
using temporal::fields::PreparePartialTemporalFields;
using temporal::fields::PrepareTemporalFields;
using temporal::fields::ToLimitedTemporalDuration;
using temporal::math::AddDateTime;
using temporal::math::BalanceDuration;
using temporal::math::CompareISODateTime;
using temporal::math::DifferenceISODateTime;
using temporal::math::IsValidISODate;
using temporal::math::IsValidTime;
using temporal::math::RoundDuration;
using temporal::math::RoundISODateTime;
using temporal::options::Disambiguation;
using temporal::options::GetOptionsObject;
using temporal::options::Precision;
using temporal::options::RoundingMode;
using temporal::options::ShowCalendar;
using temporal::options::ShowOverflow;
using temporal::options::ToShowCalendarOption;
using temporal::options::ToTemporalDisambiguation;
using temporal::options::ToTemporalOverflow;
using temporal::options::ToTemporalRoundingIncrement;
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
  const char* method = "Temporal.PlainDateTime";
  // 1. If NewTarget is undefined, throw a TypeError exception.
  if (new_target->IsUndefined()) {
    THROW_NEW_ERROR(
        isolate,
        NewTypeError(MessageTemplate::kMethodInvokedOnWrongType,
                     isolate->factory()->NewStringFromAsciiChecked(method)),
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
      ToTemporalCalendarWithISODefault(isolate, calendar_like, method),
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
    Handle<Object> temporal_time_zone_like) {
  const char* method = "Temporal.Now.plainDateTime";
  // 1. Return ? SystemDateTime(temporalTimeZoneLike, calendar).
  return SystemDateTime(isolate, temporal_time_zone_like, calendar, method);
}

// #sec-temporal.now.plaindatetimeiso
MaybeHandle<JSTemporalPlainDateTime> JSTemporalPlainDateTime::NowISO(
    Isolate* isolate, Handle<Object> temporal_time_zone_like) {
  const char* method = "Temporal.Now.plainDateTimeISO";
  // 1. Let calendar be ! GetISO8601Calendar().
  Handle<JSReceiver> calendar;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, calendar,
                             JSTemporalCalendar::GetISO8601Calendar(isolate),
                             JSTemporalPlainDateTime);
  // 2. Return ? SystemDateTime(temporalTimeZoneLike, calendar).
  return SystemDateTime(isolate, temporal_time_zone_like, calendar, method);
}

// #sec-temporal.plaindatetime.from
MaybeHandle<JSTemporalPlainDateTime> JSTemporalPlainDateTime::From(
    Isolate* isolate, Handle<Object> item, Handle<Object> options_obj) {
  const char* method = "Temporal.PlainDateTime.from";
  // 1. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, options_obj, method),
                             JSTemporalPlainDateTime);
  // 2. If Type(item) is Object and item has an [[InitializedTemporalDateTime]]
  // internal slot, then
  if (item->IsJSTemporalPlainDateTime()) {
    // a. Perform ? ToTemporalOverflow(options).
    Maybe<ShowOverflow> maybe_overflow =
        ToTemporalOverflow(isolate, options, method);
    MAYBE_RETURN(maybe_overflow, Handle<JSTemporalPlainDateTime>());
    // b. Return ? CreateTemporalDateTime(item.[[ISYear]], item.[[ISOMonth]],
    // item.[[ISODay]], item.[[ISOHour]], item.[[ISOMinute]],
    // item.[[ISOSecond]], item.[[ISOMillisecond]], item.[[ISOMicrosecond]],
    // item.[[ISONanosecond]], item.[[Calendar]]).
    Handle<JSTemporalPlainDateTime> date_time =
        Handle<JSTemporalPlainDateTime>::cast(item);
    return CreateTemporalDateTime(
        isolate, date_time->iso_year(), date_time->iso_month(),
        date_time->iso_day(), date_time->iso_hour(), date_time->iso_minute(),
        date_time->iso_second(), date_time->iso_millisecond(),
        date_time->iso_microsecond(), date_time->iso_nanosecond(),
        Handle<JSReceiver>(date_time->calendar(), isolate));
  }
  // 3. Return ? ToTemporalDateTime(item, options).
  return ToTemporalDateTime(isolate, item, options, method);
}

// #sec-temporal.plaindatetime.compare
MaybeHandle<Smi> JSTemporalPlainDateTime::Compare(Isolate* isolate,
                                                  Handle<Object> one_obj,
                                                  Handle<Object> two_obj) {
  const char* method = "Temporal.PlainDateTime.compare";
  // 1. Set one to ? ToTemporalDateTime(one).
  Handle<JSTemporalPlainDateTime> one;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, one,
                             ToTemporalDateTime(isolate, one_obj, method), Smi);
  // 2. Set two to ? ToTemporalDateTime(two).
  Handle<JSTemporalPlainDateTime> two;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, two,
                             ToTemporalDateTime(isolate, two_obj, method), Smi);
  // 3. Return 𝔽(! CompareISODateTime(one.[[ISOYear]], one.[[ISOMonth]],
  // one.[[ISODay]], one.[[ISOHour]], one.[[ISOMinute]], one.[[ISOSecond]],
  // one.[[ISOMillisecond]], one.[[ISOMicrosecond]], one.[[ISONanosecond]],
  // two.[[ISOYear]], two.[[ISOMonth]], two.[[ISODay]], two.[[ISOHour]],
  // two.[[ISOMinute]], two.[[ISOSecond]], two.[[ISOMillisecond]],
  // two.[[ISOMicrosecond]], two.[[ISONanosecond]])).
  return Handle<Smi>(
      Smi::FromInt(CompareISODateTime(
          isolate, one->iso_year(), one->iso_month(), one->iso_day(),
          one->iso_hour(), one->iso_minute(), one->iso_second(),
          one->iso_millisecond(), one->iso_microsecond(), one->iso_nanosecond(),
          two->iso_year(), two->iso_month(), two->iso_day(), two->iso_hour(),
          two->iso_minute(), two->iso_second(), two->iso_millisecond(),
          two->iso_microsecond(), two->iso_nanosecond())),
      isolate);
}

// #sec-temporal.plaindatetime.prototype.tostring
MaybeHandle<String> JSTemporalPlainDateTime::ToString(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> date_time,
    Handle<Object> options_obj) {
  const char* method = "Temporal.PlainDateTime.prototype.toString";
  // 1. Let dateTime be the this value.
  // 2. Perform ? RequireInternalSlot(dateTime,
  // [[InitializedTemporalDateTime]]).
  // 3. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, options, GetOptionsObject(isolate, options_obj, method), String);
  // 4. Let precision be ? ToSecondsStringPrecision(options).
  Precision precision;
  double increment;
  Unit unit;
  Maybe<bool> maybe_precision = ToSecondsStringPrecision(
      isolate, options, &precision, &increment, &unit, method);
  MAYBE_RETURN(maybe_precision, Handle<String>());
  CHECK(maybe_precision.FromJust());

  // 5. Let roundingMode be ? ToTemporalRoundingMode(options, "trunc").
  Maybe<RoundingMode> maybe_rounding_mode =
      ToTemporalRoundingMode(isolate, options, RoundingMode::kTrunc, method);
  MAYBE_RETURN(maybe_rounding_mode, Handle<String>());
  RoundingMode rounding_mode = maybe_rounding_mode.FromJust();

  // 6. Let showCalendar be ? ToShowCalendarOption(options).
  Maybe<ShowCalendar> maybe_show_calendar =
      ToShowCalendarOption(isolate, options, method);
  MAYBE_RETURN(maybe_show_calendar, Handle<String>());
  ShowCalendar show_calendar = maybe_show_calendar.FromJust();

  // 7. Let result be ! RoundISODateTime(dateTime.[[ISOYear]],
  // dateTime.[[ISOMonth]], dateTime.[[ISODay]], dateTime.[[ISOHour]],
  // dateTime.[[ISOMinute]], dateTime.[[ISOSecond]],
  // dateTime.[[ISOMillisecond]], dateTime.[[ISOMicrosecond]],
  // dateTime.[[ISONanosecond]], precision.[[Increment]], precision.[[Unit]],
  // roundingMode).
  DateTimeRecordCommon result = RoundISODateTime(
      isolate, date_time->iso_year(), date_time->iso_month(),
      date_time->iso_day(), date_time->iso_hour(), date_time->iso_minute(),
      date_time->iso_second(), date_time->iso_millisecond(),
      date_time->iso_microsecond(), date_time->iso_nanosecond(), increment,
      unit, rounding_mode);
  // 8. Return ? TemporalDateTimeToString(result.[[Year]], result.[[Month]],
  // result.[[Day]], result.[[Hour]], result.[[Minute]], result.[[Second]],
  // result.[[Millisecond]], result.[[Microsecond]], result.[[Nanosecond]],
  // dateTime.[[Calendar]], precision.[[Precision]], showCalendar).

  return TemporalDateTimeToString(
      isolate, result.year, result.month, result.day, result.hour,
      result.minute, result.second, result.millisecond, result.microsecond,
      result.nanosecond, Handle<JSReceiver>(date_time->calendar(), isolate),
      precision, show_calendar);
}

// #sec-temporal.plaindatetime.prototype.tolocalestring
MaybeHandle<String> JSTemporalPlainDateTime::ToLocaleString(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> date_time,
    Handle<Object> locales, Handle<Object> options) {
  return TemporalDateTimeToString(
      isolate, date_time->iso_year(), date_time->iso_month(),
      date_time->iso_day(), date_time->iso_hour(), date_time->iso_minute(),
      date_time->iso_second(), date_time->iso_millisecond(),
      date_time->iso_microsecond(), date_time->iso_nanosecond(),
      Handle<JSReceiver>(date_time->calendar(), isolate), Precision::kAuto,
      ShowCalendar::kAuto);
}

// #sec-temporal.plaindatetime.prototype.tojson
MaybeHandle<String> JSTemporalPlainDateTime::ToJSON(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> date_time) {
  return TemporalDateTimeToString(
      isolate, date_time->iso_year(), date_time->iso_month(),
      date_time->iso_day(), date_time->iso_hour(), date_time->iso_minute(),
      date_time->iso_second(), date_time->iso_millisecond(),
      date_time->iso_microsecond(), date_time->iso_nanosecond(),
      Handle<JSReceiver>(date_time->calendar(), isolate), Precision::kAuto,
      ShowCalendar::kAuto);
}

// #sec-temporal.plaindatetime.prototype.with
MaybeHandle<JSTemporalPlainDateTime> JSTemporalPlainDateTime::With(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> date_time,
    Handle<Object> temporal_date_time_like_obj, Handle<Object> options_obj) {
  const char* method = "Temporal.PlainDateTime.prototype.with";
  Factory* factory = isolate->factory();
  // 1. Let dateTime be the this value.
  // 2. Perform ? RequireInternalSlot(dateTime,
  // [[InitializedTemporalDateTime]]).
  // 3. If Type(temporalDateTimeLike) is not Object, then
  if (!temporal_date_time_like_obj->IsJSReceiver()) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR(isolate, NewTypeError(MessageTemplate::kInvalidArgument),
                    JSTemporalPlainDateTime);
  }
  Handle<JSReceiver> temporal_date_time_like =
      Handle<JSReceiver>::cast(temporal_date_time_like_obj);
  // 4. Perform ? RejectTemporalCalendarType(temporalDateTimeLike).
  Maybe<bool> maybe_reject_temporal_calendar_type =
      RejectTemporalCalendarType(isolate, temporal_date_time_like);
  MAYBE_RETURN(maybe_reject_temporal_calendar_type,
               Handle<JSTemporalPlainDateTime>());
  // 5. Let calendarProperty be ? Get(temporalDateTimeLike, "calendar").
  Handle<Object> calendar_property;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, calendar_property,
      Object::GetPropertyOrElement(isolate, temporal_date_time_like,
                                   factory->calendar_string()),
      JSTemporalPlainDateTime);

  // 6. If calendarProperty is not undefined, then
  if (!calendar_property->IsUndefined()) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR(isolate, NewTypeError(MessageTemplate::kInvalidArgument),
                    JSTemporalPlainDateTime);
  }
  // 7. Let timeZoneProperty be ? Get(temporalDateTimeLike, "timeZone").
  Handle<Object> time_zone_property;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, time_zone_property,
      Object::GetPropertyOrElement(isolate, temporal_date_time_like,
                                   factory->timeZone_string()),
      JSTemporalPlainDateTime);
  // 8. If timeZoneProperty is not undefined, then
  if (!time_zone_property->IsUndefined()) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR(isolate, NewTypeError(MessageTemplate::kInvalidArgument),
                    JSTemporalPlainDateTime);
  }
  // 9. Let calendar be dateTime.[[Calendar]].
  Handle<JSReceiver> calendar =
      Handle<JSReceiver>(date_time->calendar(), isolate);
  // 10. Let fieldNames be ? CalendarFields(calendar, « "day", "hour",
  // "microsecond", "millisecond", "minute", "month", "monthCode",
  // "nanosecond", "second", "year" »).
  Handle<FixedArray> field_names = factory->NewFixedArray(10);
  int i = 0;
  field_names->set(i++, *(factory->day_string()));
  field_names->set(i++, *(factory->hour_string()));
  field_names->set(i++, *(factory->microsecond_string()));
  field_names->set(i++, *(factory->millisecond_string()));
  field_names->set(i++, *(factory->minute_string()));
  field_names->set(i++, *(factory->month_string()));
  field_names->set(i++, *(factory->monthCode_string()));
  field_names->set(i++, *(factory->nanosecond_string()));
  field_names->set(i++, *(factory->second_string()));
  field_names->set(i++, *(factory->year_string()));
  CHECK_EQ(i, 10);
  ASSIGN_RETURN_ON_EXCEPTION(isolate, field_names,
                             CalendarFields(isolate, calendar, field_names),
                             JSTemporalPlainDateTime);

  // 11. Let partialDateTime be ?
  // PreparePartialTemporalFields(temporalDateTimeLike, fieldNames).
  Handle<JSReceiver> partial_date_time;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, partial_date_time,
                             PreparePartialTemporalFields(
                                 isolate, temporal_date_time_like, field_names),
                             JSTemporalPlainDateTime);

  // 12. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, options_obj, method),
                             JSTemporalPlainDateTime);
  // 13. Let fields be ? PrepareTemporalFields(dateTime, fieldNames, «»).
  Handle<JSReceiver> fields;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, fields,
      PrepareTemporalFields(isolate, date_time, field_names, false, false),
      JSTemporalPlainDateTime);

  // 14. Set fields to ? CalendarMergeFields(calendar, fields, partialDateTime).
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, fields,
      CalendarMergeFields(isolate, calendar, fields, partial_date_time),
      JSTemporalPlainDateTime);
  // 15. Set fields to ? PrepareTemporalFields(fields, fieldNames, «»).
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, fields,
      PrepareTemporalFields(isolate, fields, field_names, false, false),
      JSTemporalPlainDateTime);
  // 16. Let result be ? InterpretTemporalDateTimeFields(calendar, fields,
  // options).
  Maybe<DateTimeRecord> maybe_result = InterpretTemporalDateTimeFields(
      isolate, calendar, fields, options, method);
  MAYBE_RETURN(maybe_result, Handle<JSTemporalPlainDateTime>());
  DateTimeRecord result = maybe_result.FromJust();
  // 17. Assert: ! IsValidISODate(result.[[Year]], result.[[Month]],
  // result.[[Day]]) is true.
  CHECK(IsValidISODate(isolate, result.year, result.month, result.day));
  // 18. Assert: ! IsValidTime(result.[[Hour]], result.[[Minute]],
  // result.[[Second]], result.[[Millisecond]], result.[[Microsecond]],
  // result.[[Nanosecond]]) is true.
  CHECK(IsValidTime(isolate, result.hour, result.minute, result.second,
                    result.millisecond, result.microsecond, result.nanosecond));
  // 19. Return ? CreateTemporalDateTime(result.[[Year]], result.[[Month]],
  // result.[[Day]], result.[[Hour]], result.[[Minute]], result.[[Second]],
  // result.[[Millisecond]], result.[[Microsecond]], result.[[Nanosecond]],
  // calendar).
  return CreateTemporalDateTime(isolate, result.year, result.month, result.day,
                                result.hour, result.minute, result.second,
                                result.millisecond, result.microsecond,
                                result.nanosecond, calendar);
}

// #sec-temporal.plaindatetime.prototype.withplaintime
MaybeHandle<JSTemporalPlainDateTime> JSTemporalPlainDateTime::WithPlainTime(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> date_time,
    Handle<Object> plain_time_like) {
  const char* method = "Temporal.PlainDateTime.prototype.withPlainTime";
  // 1. Let temporalDateTime be the this value.
  // 2. Perform ? RequireInternalSlot(temporalDateTime,
  // [[InitializedTemporalDateTime]]).
  // 3. If plainTimeLike is undefined, then
  if (plain_time_like->IsUndefined()) {
    // a. Return ? CreateTemporalDateTime(temporalDateTime.[[ISOYear]],
    // temporalDateTime.[[ISOMonth]], temporalDateTime.[[ISODay]], 0, 0, 0, 0,
    // 0, 0, temporalDateTime.[[Calendar]]).
    return CreateTemporalDateTime(
        isolate, date_time->iso_year(), date_time->iso_month(),
        date_time->iso_day(), 0, 0, 0, 0, 0, 0,
        Handle<JSReceiver>(date_time->calendar(), isolate));
  }
  Handle<JSTemporalPlainTime> plain_time;
  // 4. Let plainTime be ? ToTemporalTime(plainTimeLike).
  ASSIGN_RETURN_ON_EXCEPTION(isolate, plain_time,
                             ToTemporalTime(isolate, plain_time_like,
                                            ShowOverflow::kConstrain, method),
                             JSTemporalPlainDateTime);
  // 5. Return ? CreateTemporalDateTime(temporalDateTime.[[ISOYear]],
  // temporalDateTime.[[ISOMonth]], temporalDateTime.[[ISODay]],
  // plainTime.[[ISOHour]], plainTime.[[ISOMinute]], plainTime.[[ISOSecond]],
  // plainTime.[[ISOMillisecond]], plainTime.[[ISOMicrosecond]],
  // plainTime.[[ISONanosecond]], temporalDateTime.[[Calendar]]).
  return CreateTemporalDateTime(
      isolate, date_time->iso_year(), date_time->iso_month(),
      date_time->iso_day(), plain_time->iso_hour(), plain_time->iso_minute(),
      plain_time->iso_second(), plain_time->iso_millisecond(),
      plain_time->iso_microsecond(), plain_time->iso_nanosecond(),
      Handle<JSReceiver>(date_time->calendar(), isolate));
}

// #sec-temporal.plaindatetime.prototype.withplaindate
MaybeHandle<JSTemporalPlainDateTime> JSTemporalPlainDateTime::WithPlainDate(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> date_time,
    Handle<Object> temporal_date_like) {
  const char* method = "Temporal.PlainDateTime.prototype.withPlainDate";
  // 1. Let temporalDateTime be the this value.
  // 2. Perform ? RequireInternalSlot(temporalDateTime,
  // [[InitializedTemporalDateTime]]).
  // 3. Let plainDate be ? ToTemporalDate(plainDateLike).
  Handle<JSTemporalPlainDate> plain_date;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, plain_date, ToTemporalDate(isolate, temporal_date_like, method),
      JSTemporalPlainDateTime);
  // 4. Let calendar be ? ConsolidateCalendars(temporalDateTime.[[Calendar]],
  // plainDate.[[Calendar]]).
  Handle<JSReceiver> calendar;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, calendar,
      ConsolidateCalendars(isolate,
                           Handle<JSReceiver>(date_time->calendar(), isolate),
                           Handle<JSReceiver>(plain_date->calendar(), isolate)),
      JSTemporalPlainDateTime);
  // 5. Return ? CreateTemporalDateTime(plainDate.[[ISOYear]],
  // plainDate.[[ISOMonth]], plainDate.[[ISODay]], temporalDateTime.[[ISOHour]],
  // temporalDateTime.[[ISOMinute]], temporalDateTime.[[ISOSecond]],
  // temporalDateTime.[[ISOMillisecond]], temporalDateTime.[[ISOMicrosecond]],
  // temporalDateTime.[[ISONanosecond]], calendar).
  return CreateTemporalDateTime(
      isolate, plain_date->iso_year(), plain_date->iso_month(),
      plain_date->iso_day(), date_time->iso_hour(), date_time->iso_minute(),
      date_time->iso_second(), date_time->iso_millisecond(),
      date_time->iso_microsecond(), date_time->iso_nanosecond(), calendar);
}

// #sec-temporal.plaindatetime.prototype.withcalendar
MaybeHandle<JSTemporalPlainDateTime> JSTemporalPlainDateTime::WithCalendar(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> date_time,
    Handle<Object> calendar_obj) {
  const char* method = "Temporal.PlainDateTime.prototype.withCalendar";
  // 1. Let temporalDateTime be the this value.
  // 2. Perform ? RequireInternalSlot(temporalDateTime,
  // [[InitializedTemporalDateTime]]).
  // 3. Let calendar be ? ToTemporalCalendar(calendar).
  Handle<JSReceiver> calendar;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, calendar,
                             ToTemporalCalendar(isolate, calendar_obj, method),
                             JSTemporalPlainDateTime);
  // 4. Return ? CreateTemporalDateTime(temporalDateTime.[[ISOYear]],
  // temporalDateTime.[[ISOMonth]], temporalDateTime.[[ISODay]],
  // temporalDateTime.[[ISOHour]], temporalDateTime.[[ISOMinute]],
  // temporalDateTime.[[ISOSecond]], temporalDateTime.[[ISOMillisecond]],
  // temporalDateTime.[[ISOMicrosecond]], temporalDateTime.[[ISONanosecond]],
  // calendar).
  return CreateTemporalDateTime(
      isolate, date_time->iso_year(), date_time->iso_month(),
      date_time->iso_day(), date_time->iso_hour(), date_time->iso_minute(),
      date_time->iso_second(), date_time->iso_millisecond(),
      date_time->iso_microsecond(), date_time->iso_nanosecond(), calendar);
}

namespace {
// #sec-temporal.plaindatetime.prototype.add
// #sec-temporal.plaindatetime.prototype.subtract
MaybeHandle<JSTemporalPlainDateTime> AddOrSubtract(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> date_time,
    Handle<Object> temporal_duration_like, Handle<Object> options_obj,
    int factor, const char* method) {
  // 1. Let dateTime be the this value.
  // 2. Perform ? RequireInternalSlot(dateTime,
  // [[InitializedTemporalDateTime]]).
  // 3. Let duration be ? ToLimitedTemporalDuration(temporalDurationLike, « »).
  Maybe<DurationRecord> maybe_duration = ToLimitedTemporalDuration(
      isolate, temporal_duration_like, std::set<Unit>({}), method);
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
  Maybe<DateTimeRecordCommon> maybe_result = AddDateTime(
      isolate, date_time->iso_year(), date_time->iso_month(),
      date_time->iso_day(), date_time->iso_hour(), date_time->iso_minute(),
      date_time->iso_second(), date_time->iso_millisecond(),
      date_time->iso_microsecond(), date_time->iso_nanosecond(),
      Handle<JSReceiver>(date_time->calendar(), isolate),
      {factor * duration.years, factor * duration.months,
       factor * duration.weeks, factor * duration.days, factor * duration.hours,
       factor * duration.minutes, factor * duration.seconds,
       factor * duration.milliseconds, factor * duration.microseconds,
       factor * duration.nanoseconds},
      options);
  MAYBE_RETURN(maybe_result, Handle<JSTemporalPlainDateTime>());
  DateTimeRecordCommon result = maybe_result.FromJust();
  // 6. Assert: ! IsValidISODate(result.[[Year]], result.[[Month]],
  // result.[[Day]]) is true.
  CHECK(IsValidISODate(isolate, result.year, result.month, result.day));
  // 7. Assert: ! IsValidTime(result.[[Hour]], result.[[Minute]],
  // result.[[Second]], result.[[Millisecond]], result.[[Microsecond]],
  // result.[[Nanosecond]]) is true.
  CHECK(IsValidTime(isolate, result.hour, result.minute, result.second,
                    result.millisecond, result.microsecond, result.nanosecond));
  // 8. Return ? CreateTemporalDateTime(result.[[Year]], result.[[Month]],
  // result.[[Day]], result.[[Hour]], result.[[Minute]], result.[[Second]],
  // result.[[Millisecond]], result.[[Microsecond]], result.[[Nanosecond]],
  // dateTime.[[Calendar]]).
  return CreateTemporalDateTime(
      isolate, result.year, result.month, result.day, result.hour,
      result.minute, result.second, result.millisecond, result.microsecond,
      result.nanosecond, Handle<JSReceiver>(date_time->calendar(), isolate));
}

}  // namespace
// #sec-temporal.plaindatetime.prototype.subtract
MaybeHandle<JSTemporalPlainDateTime> JSTemporalPlainDateTime::Add(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> date_time,
    Handle<Object> temporal_duration_like, Handle<Object> options) {
  return AddOrSubtract(isolate, date_time, temporal_duration_like, options, 1,
                       "Temporal.PlainDateTime.prototype.add");
}

// #sec-temporal.plaindatetime.prototype.subtract
MaybeHandle<JSTemporalPlainDateTime> JSTemporalPlainDateTime::Subtract(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> date_time,
    Handle<Object> temporal_duration_like, Handle<Object> options) {
  return AddOrSubtract(isolate, date_time, temporal_duration_like, options, -1,
                       "Temporal.PlainDateTime.prototype.subtract");
}

namespace {

// #sec-temporal.plaindatetime.prototype.until
// #sec-temporal.plaindatetime.prototype.since
MaybeHandle<JSTemporalDuration> UntilOrSince(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> date_time,
    Handle<Object> other_obj, Handle<Object> options_obj, int32_t sign,
    const char* method) {
  // 1. Let dateTime be the this value.
  // 2. Perform ? RequireInternalSlot(dateTime,
  // [[InitializedTemporalDateTime]]).
  // 3. Set other to ? ToTemporalDateTime(other).
  Handle<JSTemporalPlainDateTime> other;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, other,
                             ToTemporalDateTime(isolate, other_obj, method),
                             JSTemporalDuration);

  // 4. If ? CalendarEquals(dateTime.[[Calendar]], other.[[Calendar]]) is false,
  // throw a RangeError exception.
  Handle<Oddball> eq;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, eq,
      CalendarEquals(isolate,
                     Handle<JSReceiver>(date_time->calendar(), isolate),
                     Handle<JSReceiver>(other->calendar(), isolate)),
      JSTemporalDuration);
  if (eq->IsFalse()) {
    THROW_NEW_ERROR(isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
                    JSTemporalDuration);
  }

  // 5. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, options_obj, method),
                             JSTemporalDuration);

  // 6. Let smallestUnit be ? ToSmallestTemporalUnit(options, « »,
  // "nanosecond").
  Maybe<Unit> maybe_smallest_unit = ToSmallestTemporalUnit(
      isolate, options, std::set<Unit>({}), Unit::kNanosecond, method);
  MAYBE_RETURN(maybe_smallest_unit, Handle<JSTemporalDuration>());
  Unit smallest_unit = maybe_smallest_unit.FromJust();

  // 7. Let defaultLargestUnit be ! LargerOfTwoTemporalUnits("day",
  // smallestUnit).
  Unit default_largest_unit =
      LargerOfTwoTemporalUnits(isolate, Unit::kDay, smallest_unit);

  // 8. Let largestUnit be ? ToLargestTemporalUnit(options, « », "auto",
  // defaultLargestUnit).
  Maybe<Unit> maybe_largest_unit =
      ToLargestTemporalUnit(isolate, options, std::set<Unit>({}), Unit::kAuto,
                            default_largest_unit, method);
  MAYBE_RETURN(maybe_largest_unit, Handle<JSTemporalDuration>());
  Unit largest_unit = maybe_largest_unit.FromJust();

  // 9. Perform ? ValidateTemporalUnitRange(largestUnit, smallestUnit).
  Maybe<bool> maybe_valid =
      ValidateTemporalUnitRange(isolate, largest_unit, smallest_unit, method);
  MAYBE_RETURN(maybe_valid, Handle<JSTemporalDuration>());
  CHECK(maybe_valid.FromJust());

  // 10. Let roundingMode be ? ToTemporalRoundingMode(options, "trunc").
  Maybe<RoundingMode> maybe_rounding_mode =
      ToTemporalRoundingMode(isolate, options, RoundingMode::kTrunc, method);
  MAYBE_RETURN(maybe_rounding_mode, Handle<JSTemporalDuration>());
  RoundingMode rounding_mode = maybe_rounding_mode.FromJust();

  // 11. Set roundingMode to ! NegateTemporalRoundingMode(roundingMode).
  if (sign == -1) {
    rounding_mode = NegateTemporalRoundingMode(isolate, rounding_mode);
  }

  // 12. Let maximum be !
  // MaximumTemporalDurationRoundingIncrement(smallestUnit).
  double maximum;
  Maybe<bool> maybe_maximum = MaximumTemporalDurationRoundingIncrement(
      isolate, smallest_unit, &maximum);
  MAYBE_RETURN(maybe_maximum, Handle<JSTemporalDuration>());
  bool maximum_is_defined = maybe_maximum.FromJust();

  // 13. Let roundingIncrement be ? ToTemporalRoundingIncrement(options,
  // maximum, false).
  Maybe<double> maybe_rounding_increment = ToTemporalRoundingIncrement(
      isolate, options, maximum, maximum_is_defined, false, method);
  MAYBE_RETURN(maybe_rounding_increment, Handle<JSTemporalDuration>());
  double rounding_increment = maybe_rounding_increment.FromJust();

  Handle<JSTemporalPlainDateTime> first = (sign == -1) ? other : date_time;
  Handle<JSTemporalPlainDateTime> second = (sign == -1) ? date_time : other;
  // Temporal.PlainDateTime.prototype.since

  // 14. Let diff be ? DifferenceISODateTime(other.[[ISOYear]],
  // other.[[ISOMonth]], other.[[ISODay]], other.[[ISOHour]],
  // other.[[ISOMinute]], other.[[ISOSecond]], other.[[ISOMillisecond]],
  // other.[[ISOMicrosecond]], other.[[ISONanosecond]], dateTime.[[ISOYear]],
  // dateTime.[[ISOMonth]], dateTime.[[ISODay]], dateTime.[[ISOHour]],
  // dateTime.[[ISOMinute]], dateTime.[[ISOSecond]],
  // dateTime.[[ISOMillisecond]], dateTime.[[ISOMicrosecond]],
  // dateTime.[[ISONanosecond]], dateTime.[[Calendar]], largestUnit, options).

  // Temporal.PlainDateTime.prototype.until

  // 13. Let diff be ? DifferenceISODateTime(dateTime.[[ISOYear]],
  // dateTime.[[ISOMonth]], dateTime.[[ISODay]], dateTime.[[ISOHour]],
  // dateTime.[[ISOMinute]], dateTime.[[ISOSecond]],
  // dateTime.[[ISOMillisecond]], dateTime.[[ISOMicrosecond]],
  // dateTime.[[ISONanosecond]], other.[[ISOYear]], other.[[ISOMonth]],
  // other.[[ISODay]], other.[[ISOHour]], other.[[ISOMinute]],
  // other.[[ISOSecond]], other.[[ISOMillisecond]], other.[[ISOMicrosecond]],
  // other.[[ISONanosecond]], dateTime.[[Calendar]], largestUnit, options).
  Handle<JSReceiver> calendar =
      Handle<JSReceiver>(date_time->calendar(), isolate);
  Maybe<DurationRecord> maybe_diff = DifferenceISODateTime(
      isolate, first->iso_year(), first->iso_month(), first->iso_day(),
      first->iso_hour(), first->iso_minute(), first->iso_second(),
      first->iso_millisecond(), first->iso_microsecond(),
      first->iso_nanosecond(), second->iso_year(), second->iso_month(),
      second->iso_day(), second->iso_hour(), second->iso_minute(),
      second->iso_second(), second->iso_millisecond(),
      second->iso_microsecond(), second->iso_nanosecond(), calendar,
      largest_unit, options_obj);

  MAYBE_RETURN(maybe_diff, Handle<JSTemporalDuration>());
  DurationRecord diff = maybe_diff.FromJust();

  // Temporal.PlainDateTime.prototype.since

  // 15. Let roundResult be ? RoundDuration(−diff.[[Years]], −diff.[[Months]],
  // −diff.[[Weeks]], −diff.[[Days]], −diff.[[Hours]], −diff.[[Minutes]],
  // −diff.[[Seconds]], −diff.[[Milliseconds]], −diff.[[Microseconds]],
  // −diff.[[Nanoseconds]], roundingIncrement, smallestUnit, roundingMode,
  // dateTime).
  diff.years *= sign;
  diff.months *= sign;
  diff.weeks *= sign;
  diff.days *= sign;
  diff.hours *= sign;
  diff.minutes *= sign;
  diff.seconds *= sign;
  diff.milliseconds *= sign;
  diff.microseconds *= sign;
  diff.nanoseconds *= sign;

  // Temporal.PlainDateTime.prototype.until

  // 14. Let roundResult be ? RoundDuration(diff.[[Years]], diff.[[Months]],
  // diff.[[Weeks]], diff.[[Days]], diff.[[Hours]], diff.[[Minutes]],
  // diff.[[Seconds]], diff.[[Milliseconds]], diff.[[Microseconds]],
  // diff.[[Nanoseconds]], roundingIncrement, smallestUnit, roundingMode,
  // dateTime).
  int64_t remainder;
  Maybe<DurationRecord> maybe_round_result =
      RoundDuration(isolate, diff, rounding_increment, smallest_unit,
                    rounding_mode, date_time, &remainder, method);
  MAYBE_RETURN(maybe_round_result, Handle<JSTemporalDuration>());
  DurationRecord round_result = maybe_round_result.FromJust();

  // 16. Let result be ! BalanceDuration(−roundResult.[[Days]],
  // −roundResult.[[Hours]], −roundResult.[[Minutes]], −roundResult.[[Seconds]],
  // −roundResult.[[Milliseconds]], −roundResult.[[Microseconds]],
  // −roundResult.[[Nanoseconds]], largestUnit).
  round_result.days *= sign;
  round_result.hours *= sign;
  round_result.minutes *= sign;
  round_result.seconds *= sign;
  round_result.milliseconds *= sign;
  round_result.microseconds *= sign;
  round_result.nanoseconds *= sign;
  Maybe<bool> maybe_result = BalanceDuration(
      isolate, &round_result.days, &round_result.hours, &round_result.minutes,
      &round_result.seconds, &round_result.milliseconds,
      &round_result.microseconds, &round_result.nanoseconds, largest_unit);
  MAYBE_RETURN(maybe_result, Handle<JSTemporalDuration>());
  CHECK(maybe_result.FromJust());

  // 17. Return ? CreateTemporalDuration(−roundResult.[[Years]],
  // −roundResult.[[Months]], −roundResult.[[Weeks]], result.[[Days]],
  // result.[[Hours]], result.[[Minutes]], result.[[Seconds]],
  // result.[[Milliseconds]], result.[[Microseconds]], result.[[Nanoseconds]]).

  return CreateTemporalDuration(
      isolate, sign * round_result.years, sign * round_result.months,
      sign * round_result.weeks, round_result.days, round_result.hours,
      round_result.minutes, round_result.seconds, round_result.milliseconds,
      round_result.microseconds, round_result.nanoseconds);
}

}  // namespace

// #sec-temporal.plaindatetime.prototype.until
MaybeHandle<JSTemporalDuration> JSTemporalPlainDateTime::Until(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> date_time,
    Handle<Object> other_obj, Handle<Object> options_obj) {
  return UntilOrSince(isolate, date_time, other_obj, options_obj, 1,
                      "Temporal.PlainDateTime.prototype.until");
}

// #sec-temporal.plaindatetime.prototype.since
MaybeHandle<JSTemporalDuration> JSTemporalPlainDateTime::Since(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> date_time,
    Handle<Object> other_obj, Handle<Object> options_obj) {
  return UntilOrSince(isolate, date_time, other_obj, options_obj, -1,
                      "Temporal.PlainDateTime.prototype.since");
}

// #sec-temporal.plaindatetime.prototype.round
MaybeHandle<JSTemporalPlainDateTime> JSTemporalPlainDateTime::Round(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> date_time,
    Handle<Object> options_obj) {
  const char* method = "Temporal.PlainDateTime.prototype.round";
  // 1. Let dateTime be the this value.
  // 2. Perform ? RequireInternalSlot(dateTime,
  // [[InitializedTemporalDateTime]]).
  // 3. If options is undefined, then
  if (options_obj->IsUndefined()) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR(isolate, NewTypeError(MessageTemplate::kInvalidArgument),
                    JSTemporalPlainDateTime);
  }
  // 4. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, options_obj, method),
                             JSTemporalPlainDateTime);
  // 5. Let smallestUnit be ? ToSmallestTemporalUnit(options, « "year", "month",
  // "week" », undefined).
  Maybe<Unit> maybe_smallest_unit = ToSmallestTemporalUnit(
      isolate, options,
      std::set<Unit>({Unit::kYear, Unit::kMonth, Unit::kWeek}),
      Unit::kNotPresent, method);
  MAYBE_RETURN(maybe_smallest_unit, Handle<JSTemporalPlainDateTime>());
  Unit smallest_unit = maybe_smallest_unit.FromJust();
  // 6. If smallestUnit is undefined, throw a RangeError exception.
  if (smallest_unit == Unit::kNotPresent) {
    THROW_NEW_ERROR(isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
                    JSTemporalPlainDateTime);
  }
  // 7. Let roundingMode be ? ToTemporalRoundingMode(options, "halfExpand").
  Maybe<RoundingMode> maybe_rounding_mode = ToTemporalRoundingMode(
      isolate, options, RoundingMode::kHalfExpand, method);
  MAYBE_RETURN(maybe_rounding_mode, Handle<JSTemporalPlainDateTime>());
  RoundingMode rounding_mode = maybe_rounding_mode.FromJust();
  // 8. Let roundingIncrement be ? ToTemporalDateTimeRoundingIncrement(options,
  // smallestUnit).
  Maybe<double> maybe_rounding_increment = ToTemporalDateTimeRoundingIncrement(
      isolate, options, smallest_unit, method);
  MAYBE_RETURN(maybe_rounding_increment, Handle<JSTemporalPlainDateTime>());
  double rounding_increment = maybe_rounding_increment.FromJust();

  // 9. Let result be ! RoundISODateTime(dateTime.[[ISOYear]],
  // dateTime.[[ISOMonth]], dateTime.[[ISODay]], dateTime.[[ISOHour]],
  // dateTime.[[ISOMinute]], dateTime.[[ISOSecond]],
  // dateTime.[[ISOMillisecond]], dateTime.[[ISOMicrosecond]],
  // dateTime.[[ISONanosecond]], roundingIncrement, smallestUnit, roundingMode).
  DateTimeRecordCommon result = RoundISODateTime(
      isolate, date_time->iso_year(), date_time->iso_month(),
      date_time->iso_day(), date_time->iso_hour(), date_time->iso_minute(),
      date_time->iso_second(), date_time->iso_millisecond(),
      date_time->iso_microsecond(), date_time->iso_nanosecond(),
      rounding_increment, smallest_unit, rounding_mode);
  // 10. Return ? CreateTemporalDateTime(result.[[Year]], result.[[Month]],
  // result.[[Day]], result.[[Hour]], result.[[Minute]], result.[[Second]],
  // result.[[Millisecond]], result.[[Microsecond]], result.[[Nanosecond]],
  // dateTime.[[Calendar]]).
  return CreateTemporalDateTime(
      isolate, result.year, result.month, result.day, result.hour,
      result.minute, result.second, result.millisecond, result.microsecond,
      result.nanosecond, Handle<JSReceiver>(date_time->calendar(), isolate));
}

// #sec-temporal.plaindatetime.prototype.equals
MaybeHandle<Oddball> JSTemporalPlainDateTime::Equals(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> date_time,
    Handle<Object> other_obj) {
  const char* method = "Temporal.PlainDateTime.prototype.equals";
  // 1. Let dateTime be the this value.
  // 2. Perform ? RequireInternalSlot(dateTime,
  // [[InitializedTemporalDateTime]]).
  // 3. Set other to ? ToTemporalDateTime(other).
  Handle<JSTemporalPlainDateTime> other;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, other, ToTemporalDateTime(isolate, other_obj, method), Oddball);
  // 4. Let result be ! CompareISODateTime(dateTime.[[ISOYear]],
  // dateTime.[[ISOMonth]], dateTime.[[ISODay]], dateTime.[[ISOHour]],
  // dateTime.[[ISOMinute]], dateTime.[[ISOSecond]],
  // dateTime.[[ISOMillisecond]], dateTime.[[ISOMicrosecond]],
  // dateTime.[[ISONanosecond]], other.[[ISOYear]], other.[[ISOMonth]],
  // other.[[ISODay]], other.[[ISOHour]], other.[[ISOMinute]],
  // other.[[ISOSecond]], other.[[ISOMillisecond]], other.[[ISOMicrosecond]],
  // other.[[ISONanosecond]]).
  int32_t result = CompareISODateTime(
      isolate, date_time->iso_year(), date_time->iso_month(),
      date_time->iso_day(), date_time->iso_hour(), date_time->iso_minute(),
      date_time->iso_second(), date_time->iso_millisecond(),
      date_time->iso_microsecond(), date_time->iso_nanosecond(),
      other->iso_year(), other->iso_month(), other->iso_day(),
      other->iso_hour(), other->iso_minute(), other->iso_second(),
      other->iso_millisecond(), other->iso_microsecond(),
      other->iso_nanosecond());
  // 5. If result is not 0, return false.
  if (result != 0) return isolate->factory()->false_value();
  // 6. Return ? CalendarEquals(dateTime.[[Calendar]], other.[[Calendar]]).
  return CalendarEquals(isolate,
                        Handle<JSReceiver>(date_time->calendar(), isolate),
                        Handle<JSReceiver>(other->calendar(), isolate));
}

// #sec-temporal.plaindatetime.prototype.tozoneddatetime
MaybeHandle<JSTemporalZonedDateTime> JSTemporalPlainDateTime::ToZonedDateTime(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> date_time,
    Handle<Object> temporal_time_zone_like, Handle<Object> options_obj) {
  const char* method = "Temporal.PlainDateTime.prototype.toZonedDateTime";
  // 1. Let dateTime be the this value.
  // 2. Perform ? RequireInternalSlot(dateTime,
  // [[InitializedTemporalDateTime]]).
  // 3. Let timeZone be ? ToTemporalTimeZone(temporalTimeZoneLike).
  Handle<JSReceiver> time_zone;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, time_zone,
      ToTemporalTimeZone(isolate, temporal_time_zone_like, method),
      JSTemporalZonedDateTime);
  // 4. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, options_obj, method),
                             JSTemporalZonedDateTime);
  // 5. Let disambiguation be ? ToTemporalDisambiguation(options).
  Maybe<Disambiguation> maybe_disambiguation =
      ToTemporalDisambiguation(isolate, options, method);
  MAYBE_RETURN(maybe_disambiguation, Handle<JSTemporalZonedDateTime>());
  Disambiguation disambiguation = maybe_disambiguation.FromJust();

  // 6. Let instant be ? BuiltinTimeZoneGetInstantFor(timeZone, dateTime,
  // disambiguation).
  Handle<JSTemporalInstant> instant;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, instant,
                             BuiltinTimeZoneGetInstantFor(
                                 isolate, time_zone, date_time, disambiguation),
                             JSTemporalZonedDateTime);

  // 7. Return ? CreateTemporalZonedDateTime(instant.[[Nanoseconds]], timeZone,
  // dateTime.[[Calendar]]).
  return CreateTemporalZonedDateTime(
      isolate, Handle<BigInt>(instant->nanoseconds(), isolate), time_zone,
      Handle<JSReceiver>(date_time->calendar(), isolate));
}

// #sec-temporal.plaindatetime.prototype.toplaindate
MaybeHandle<JSTemporalPlainDate> JSTemporalPlainDateTime::ToPlainDate(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> date_time) {
  // 1. Let dateTime be the this value.
  // 2. Perform ? RequireInternalSlot(dateTime,
  // [[InitializedTemporalDateTime]]).
  // 3. Return ? CreateTemporalDate(dateTime.[[ISOYear]], dateTime.[[ISOMonth]],
  // dateTime.[[ISODay]], dateTime.[[Calendar]]).
  return CreateTemporalDate(isolate, date_time->iso_year(),
                            date_time->iso_month(), date_time->iso_day(),
                            Handle<JSReceiver>(date_time->calendar(), isolate));
}

#define IMPL_TO_PLAIN(Name, r1, r2)                                            \
  MaybeHandle<JSTemporalPlain##Name> JSTemporalPlainDateTime::ToPlain##Name(   \
      Isolate* isolate, Handle<JSTemporalPlainDateTime> date_time) {           \
    Factory* factory = isolate->factory();                                     \
    /* 1. Let dateTime be the this value.         */                           \
    /* 2. Perform ? RequireInternalSlot(dateTime, */                           \
    /* [[InitializedTemporalDateTime]]).          */                           \
    /* 3. Let calendar be dateTime.[[Calendar]].  */                           \
    Handle<JSReceiver> calendar =                                              \
        Handle<JSReceiver>(date_time->calendar(), isolate);                    \
    /* 4. Let fieldNames be ? CalendarFields(calendar, « #r1 , #r2 »). */    \
    Handle<FixedArray> field_names = factory->NewFixedArray(2);                \
    field_names->set(0, *(factory->r1##_string()));                            \
    field_names->set(1, *(factory->r2##_string()));                            \
    ASSIGN_RETURN_ON_EXCEPTION(isolate, field_names,                           \
                               CalendarFields(isolate, calendar, field_names), \
                               JSTemporalPlain##Name);                         \
    /* 5. Let fields be ? PrepareTemporalFields(dateTime, fieldNames,          \
     * «»).*/                                                                \
    Handle<JSReceiver> fields;                                                 \
    ASSIGN_RETURN_ON_EXCEPTION(                                                \
        isolate, fields,                                                       \
        PrepareTemporalFields(isolate, date_time, field_names, false, false),  \
        JSTemporalPlain##Name);                                                \
    /* 6. Return ? Name## FromFields(calendar, fields). */                     \
    return Name##FromFields(isolate, calendar, fields,                         \
                            isolate->factory()->undefined_value());            \
  }

// #sec-temporal.plaindatetime.prototype.toplainyearmonth
IMPL_TO_PLAIN(YearMonth, monthCode, year)
// #sec-temporal.plaindatetime.prototype.toplainmonthday
IMPL_TO_PLAIN(MonthDay, day, monthCode)
#undef IMPL_TO_PLAIN

// #sec-temporal.plaindatetime.prototype.toplaintime
MaybeHandle<JSTemporalPlainTime> JSTemporalPlainDateTime::ToPlainTime(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> date_time) {
  // 1. Let dateTime be the this value.
  // 2. Perform ? RequireInternalSlot(dateTime,
  // [[InitializedTemporalDateTime]]).
  // 3. Return ? CreateTemporalTime(dateTime.[[ISOHour]],
  // dateTime.[[ISOMinute]], dateTime.[[ISOSecond]],
  // dateTime.[[ISOMillisecond]], dateTime.[[ISOMicrosecond]],
  // dateTime.[[ISONanosecond]]).
  return CreateTemporalTime(
      isolate, date_time->iso_hour(), date_time->iso_minute(),
      date_time->iso_second(), date_time->iso_millisecond(),
      date_time->iso_microsecond(), date_time->iso_nanosecond());
}

#define ADD_INT_FIELD(obj, str, field)       \
  JSObject::AddProperty(                     \
      isolate, obj, factory->str##_string(), \
      Handle<Smi>(Smi::FromInt(date_time->field()), isolate), NONE);

// #sec-temporal.plaindatetime.prototype.getisofields
MaybeHandle<JSReceiver> JSTemporalPlainDateTime::GetISOFields(
    Isolate* isolate, Handle<JSTemporalPlainDateTime> date_time) {
  Factory* factory = isolate->factory();
  // 1. Let dateTime be the this value.
  // 2. Perform ? RequireInternalSlot(temporalDateTime,
  // [[InitializedTemporalDateTime]]).
  // 3. Let fields be ! OrdinaryObjectCreate(%Object.prototype%).
  Handle<JSObject> fields =
      isolate->factory()->NewJSObject(isolate->object_function());
  // 4. Perform ! CreateDataPropertyOrThrow(fields, "calendar",
  // temporalTime.[[Calendar]]).
  JSObject::AddProperty(isolate, fields, factory->calendar_string(),
                        Handle<JSReceiver>(date_time->calendar(), isolate),
                        NONE);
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
