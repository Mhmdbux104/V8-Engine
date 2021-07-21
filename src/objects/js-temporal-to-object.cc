// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <iomanip>
#include <sstream>

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-objects-inl.h"
#include "src/objects/js-temporal-calendar-inl.h"
#include "src/objects/js-temporal-duration-inl.h"
#include "src/objects/js-temporal-instant-inl.h"
#include "src/objects/js-temporal-plain-date-inl.h"
#include "src/objects/js-temporal-plain-date-time-inl.h"
#include "src/objects/js-temporal-plain-month-day-inl.h"
#include "src/objects/js-temporal-plain-time-inl.h"
#include "src/objects/js-temporal-plain-year-month-inl.h"
#include "src/objects/js-temporal-time-zone-inl.h"
#include "src/objects/js-temporal-zoned-date-time-inl.h"
#include "src/objects/js-temporal.h"

namespace v8 {
namespace internal {
namespace temporal {

using creator::CreateTemporalCalendar;
using creator::CreateTemporalDate;
using creator::CreateTemporalDateTime;
using creator::CreateTemporalDuration;
using creator::CreateTemporalTime;
using creator::CreateTemporalTimeZone;
using fields::ToTemporalDurationRecord;
using options::ShowOverflow;
using options::ToTemporalOverflow;
using parser::ParseTemporalDateString;
using parser::ParseTemporalDurationString;
using parser::ParseTemporalTimeZone;

namespace converter {

#define TO_TEMPORAL_WITH_UNDEFINED(T, N)                                  \
  MaybeHandle<JSTemporal##T> ToTemporal##N(Isolate* isolate,              \
                                           Handle<Object> item) {         \
    /* 1. If options is not present, set options to */                    \
    /* ! OrdinaryObjectCreate(null). */                                   \
    return ToTemporal##N(isolate, item,                                   \
                         isolate->factory()->NewJSObjectWithNullProto()); \
  }

TO_TEMPORAL_WITH_UNDEFINED(PlainDate, Date)
TO_TEMPORAL_WITH_UNDEFINED(PlainDateTime, DateTime)
TO_TEMPORAL_WITH_UNDEFINED(ZonedDateTime, ZonedDateTime)
TO_TEMPORAL_WITH_UNDEFINED(PlainYearMonth, YearMonth)
TO_TEMPORAL_WITH_UNDEFINED(PlainMonthDay, MonthDay)
#undef TO_TEMPORAL_WITH_UNDEFINED

#define IF_IS_TYPE_CAST_RETURN(T, obj)       \
  if (obj->IsJSTemporal##T()) {              \
    return Handle<JSTemporal##T>::cast(obj); \
  }

#define IF_IS_TYPE_CAST_CREATE_DATE(T, obj)                                \
  if (obj->IsJSTemporal##T()) {                                            \
    Handle<JSTemporal##T> t = Handle<JSTemporal##T>::cast(obj);            \
    return CreateTemporalDate(isolate, t->iso_year(), t->iso_month(),      \
                              t->iso_day(),                                \
                              Handle<JSReceiver>(t->calendar(), isolate)); \
  }

MaybeHandle<JSTemporalPlainDate> ToTemporalDate(Isolate* isolate,
                                                Handle<Object> item,
                                                Handle<JSReceiver> options) {
  // 2. Assert: Type(options) is Object.
  Handle<JSTemporalPlainDate> result;
  // 3. If Type(item) is Object, then
  if (item->IsJSReceiver()) {
    // a. If item has an [[InitializedTemporalDate]] internal slot, then
    // i. Return item.
    IF_IS_TYPE_CAST_RETURN(PlainDate, item);
    // b. If item has an [[InitializedTemporalZonedDateTime]] internal slot,
    // then
    if (item->IsJSTemporalZonedDateTime()) {
      TEMPORAL_UNIMPLEMENTED(JSTemporalPlainDate)
    }

    // c. If item has an [[InitializedTemporalDateTime]] internal slot, then
    // i. Return ! CreateTemporalDate(item.[[ISOYear]], item.[[ISOMonth]],
    // item.[[ISODay]], item.[[Calendar]]).
    IF_IS_TYPE_CAST_CREATE_DATE(PlainDateTime, item);

    // d. Let calendar be ? GetTemporalCalendarWithISODefault(item).
    // e. Let fieldNames be ? CalendarFields(calendar, « "day", "month",
    // "monthCode", "year" »). f. Let fields be ? PrepareTemporalFields(item,
    // fieldNames, «»). g. Return ? DateFromFields(calendar, fields, options).
    // TODO(ftang) Handle ojbect
    TEMPORAL_UNIMPLEMENTED(JSTemporalPlainDate)
  }
  // 4. Perform ? ToTemporalOverflow(options).
  Maybe<ShowOverflow> maybe_overflow =
      ToTemporalOverflow(isolate, options, "ToTemporalDate");
  MAYBE_RETURN(maybe_overflow, Handle<JSTemporalPlainDate>());

  // 5. Let string be ? ToString(item).
  Handle<String> string;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, string, Object::ToString(isolate, item),
                             JSTemporalPlainDate);
  // 6. Let result be ? ParseTemporalDateString(string).
  Maybe<DateRecord> maybe_result = ParseTemporalDateString(isolate, string);
  MAYBE_RETURN(maybe_result, MaybeHandle<JSTemporalPlainDate>());
  DateRecord parsed = maybe_result.FromJust();

  // 7. Assert: ! IsValidISODate(result.[[Year]], result.[[Month]],
  // result.[[Day]]) is true.
  // 8. Let calendar be ? ToTemporalCalendarWithISODefault(result.[[Calendar]]).
  Handle<JSReceiver> calendar;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, calendar,
      ToTemporalCalendarWithISODefault(isolate, parsed.calendar),
      JSTemporalPlainDate);
  // 9. Return ? CreateTemporalDate(result.[[Year]], result.[[Month]],
  // result.[[Day]], calendar).
  return CreateTemporalDate(isolate, parsed.year, parsed.month, parsed.day,
                            calendar);
}

// #sec-temporal-totemporaldatetime
MaybeHandle<JSTemporalPlainDateTime> ToTemporalDateTime(
    Isolate* isolate, Handle<Object> item, Handle<JSReceiver> options) {
  // 2. If Type(item) is Object, then
  if (item->IsObject()) {
    // a. If item has an [[InitializedTemporalDateTime]] internal slot, then
    // i. Return item.
    IF_IS_TYPE_CAST_RETURN(PlainDateTime, item);
    // b. If item has an [[InitializedTemporalZonedDateTime]] internal slot,
    // then
    if (item->IsJSTemporalZonedDateTime()) {
      // i. Let instant be ! CreateTemporalInstant(item.[[Nanoseconds]]).
      // ii. Return ? BuiltinTimeZoneGetPlainDateTimeFor(item.[[TimeZone]],
      // instant, item.[[Calendar]]).
      TEMPORAL_UNIMPLEMENTED(JSTemporalPlainDateTime)
    }
    // c. If item has an [[InitializedTemporalDate]] internal slot, then
    if (item->IsJSTemporalPlainDate()) {
      // i. Return ? CreateTemporalDateTime(item.[[ISOYear]], item.[[ISOMonth]],
      // item.[[ISODay]], 0, 0, 0, 0, 0, 0, item.[[Calendar]]).
      Handle<JSTemporalPlainDate> date =
          Handle<JSTemporalPlainDate>::cast(item);
      return CreateTemporalDateTime(
          isolate, date->iso_year(), date->iso_month(), date->iso_day(), 0, 0,
          0, 0, 0, 0, Handle<JSReceiver>(date->calendar(), isolate));
    }
    // d. Let calendar be ? GetTemporalCalendarWithISODefault(item).
    // e. Let fieldNames be ? CalendarFields(calendar, « "day", "hour",
    // "microsecond", "millisecond", "minute", "month", "monthCode",
    // "nanosecond", "second", "year" »). f. Let fields be ?
    // PrepareTemporalFields(item, fieldNames, «»). g. Let result be ?
    // InterpretTemporalDateTimeFields(calendar, fields, options).
  } else {
    // 3. Else,
    // a. Perform ? ToTemporalOverflow(options).
    // b. Let string be ? ToString(item).
    // c. Let result be ? ParseTemporalDateTimeString(string).
    // d. Assert: ! IsValidISODate(result.[[Year]], result.[[Month]],
    // result.[[Day]]) is true. e. Assert: ! IsValidTime(result.[[Hour]],
    // result.[[Minute]], result.[[Second]], result.[[Millisecond]],
    // result.[[Microsecond]], result.[[Nanosecond]]) is true. f. Let calendar
    // be ? ToTemporalCalendarWithISODefault(result.[[Calendar]]).
  }
  // 4. Return ? CreateTemporalDateTime(result.[[Year]], result.[[Month]],
  // result.[[Day]], result.[[Hour]], result.[[Minute]], result.[[Second]],
  // result.[[Millisecond]], result.[[Microsecond]], result.[[Nanosecond]],
  // calendar).

  TEMPORAL_UNIMPLEMENTED(JSTemporalPlainDateTime)
}

// #sec-temporal-totemporaltime
MaybeHandle<JSTemporalPlainTime> ToTemporalTime(Isolate* isolate,
                                                Handle<Object> item,
                                                Handle<JSReceiver> options) {
  // 1. If overflow is not present, set it to "constrain".
  // 2. Assert: overflow is either "constrain" or "reject".
  // 3. If Type(item) is Object, then
  if (item->IsObject()) {
    // a. If item has an [[InitializedTemporalTime]] internal slot, then
    // i. Return item.
    IF_IS_TYPE_CAST_RETURN(PlainTime, item);
    // b. If item has an [[InitializedTemporalZonedDateTime]] internal slot,
    // then
    if (item->IsJSTemporalZonedDateTime()) {
      // i. Let instant be ! CreateTemporalInstant(item.[[Nanoseconds]]).
      // ii. Set plainDateTime to ?
      // BuiltinTimeZoneGetPlainDateTimeFor(item.[[TimeZone]], instant,
      // item.[[Calendar]]). iii. Return !
      // CreateTemporalTime(plainDateTime.[[ISOHour]],
      // plainDateTime.[[ISOMinute]], plainDateTime.[[ISOSecond]],
      // plainDateTime.[[ISOMillisecond]], plainDateTime.[[ISOMicrosecond]],
      // plainDateTime.[[ISONanosecond]]).
      TEMPORAL_UNIMPLEMENTED(JSTemporalPlainTime)
    }
    // c. If item has an [[InitializedTemporalDateTime]] internal slot, then
    if (item->IsJSTemporalPlainDateTime()) {
      // i. Return ! CreateTemporalTime(item.[[ISOHour]], item.[[ISOMinute]],
      // item.[[ISOSecond]], item.[[ISOMillisecond]], item.[[ISOMicrosecond]],
      // item.[[ISONanosecond]]).
      TEMPORAL_UNIMPLEMENTED(JSTemporalPlainTime)
    }
    // d. Let calendar be ? GetTemporalCalendarWithISODefault(item).
    // e. If ? ToString(calendar) is not "iso8601", then
    // i. Throw a RangeError exception.
    // f. Let result be ? ToTemporalTimeRecord(item).
    // g. Set result to ? RegulateTime(result.[[Hour]], result.[[Minute]],
    // result.[[Second]], result.[[Millisecond]], result.[[Microsecond]],
    // result.[[Nanosecond]], overflow).
  } else {
    // 4. Else,
    // a. Let string be ? ToString(item).
    // b. Let result be ? ParseTemporalTimeString(string).
    // c. Assert: ! IsValidTime(result.[[Hour]], result.[[Minute]],
    // result.[[Second]], result.[[Millisecond]], result.[[Microsecond]],
    // result.[[Nanosecond]]) is true. d. If result.[[Calendar]] is not one of
    // undefined or "iso8601", then i. Throw a RangeError exception.
  }
  // 5. Return ? CreateTemporalTime(result.[[Hour]], result.[[Minute]],
  // result.[[Second]], result.[[Millisecond]], result.[[Microsecond]],
  // result.[[Nanosecond]]).
  TEMPORAL_UNIMPLEMENTED(JSTemporalPlainTime)
}

// #sec-temporal-totemporalmonthday
MaybeHandle<JSTemporalPlainMonthDay> ToTemporalMonthDay(
    Isolate* isolate, Handle<Object> item,
    Handle<JSReceiver> options){TEMPORAL_UNIMPLEMENTED(JSTemporalPlainMonthDay)}

// #sec-temporal-totemporalyearmonth
MaybeHandle<JSTemporalPlainYearMonth> ToTemporalYearMonth(
    Isolate* isolate, Handle<Object> item, Handle<JSReceiver> options){
    TEMPORAL_UNIMPLEMENTED(JSTemporalPlainYearMonth)}

// #sec-temporal-totemporalzoneddatetime
MaybeHandle<JSTemporalZonedDateTime> ToTemporalZonedDateTime(
    Isolate* isolate, Handle<Object> item,
    Handle<JSReceiver> options){TEMPORAL_UNIMPLEMENTED(JSTemporalZonedDateTime)}

// #sec-temporal-totemporalcalendar
MaybeHandle<JSReceiver> ToTemporalCalendar(
    Isolate* isolate, Handle<Object> temporal_calendar_like) {
  // 1.If Type(temporalCalendarLike) is Object, then
  if (temporal_calendar_like->IsJSReceiver()) {
    // a. If temporalCalendarLike has an [[InitializedTemporalDate]],
    // [[InitializedTemporalDateTime]], [[InitializedTemporalMonthDay]],
    // [[InitializedTemporalTime]], [[InitializedTemporalYearMonth]], or
    // [[InitializedTemporalZonedDateTime]] internal slot, then i. Return
    // temporalCalendarLike.[[Calendar]].

#define EXTRACT_CALENDAR(T, obj)                                            \
  if (obj->IsJSTemporal##T()) {                                             \
    return Handle<JSReceiver>(Handle<JSTemporal##T>::cast(obj)->calendar(), \
                              isolate);                                     \
  }

    EXTRACT_CALENDAR(PlainDate, temporal_calendar_like)
    EXTRACT_CALENDAR(PlainDateTime, temporal_calendar_like)
    EXTRACT_CALENDAR(PlainMonthDay, temporal_calendar_like)
    EXTRACT_CALENDAR(PlainTime, temporal_calendar_like)
    EXTRACT_CALENDAR(PlainYearMonth, temporal_calendar_like)
    EXTRACT_CALENDAR(ZonedDateTime, temporal_calendar_like)

#undef EXTRACT_CALENDAR
    Handle<JSReceiver> obj = Handle<JSReceiver>::cast(temporal_calendar_like);

    // b. If ? HasProperty(temporalCalendarLike, "calendar") is false, return
    // temporalCalendarLike.
    Maybe<bool> maybe_has =
        JSReceiver::HasProperty(obj, isolate->factory()->calendar_string());

    MAYBE_RETURN(maybe_has, Handle<JSReceiver>());
    if (!maybe_has.FromJust()) {
      return obj;
    }
    // c.  Set temporalCalendarLike to ?
    // Get(temporalCalendarLike, "calendar"). d. If Type(temporalCalendarLike)
    // is Object and ? HasProperty(temporalCalendarLike, "calendar") is false,
    // return temporalCalendarLike.
    TEMPORAL_UNIMPLEMENTED(JSReceiver)
  }

  // 2. Let identifier be ? ToString(temporalCalendarLike).
  Handle<String> identifier;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, identifier,
                             Object::ToString(isolate, temporal_calendar_like),
                             JSReceiver);
  // 3. If ! IsBuiltinCalendar(identifier) is false, then
  if (!JSTemporalCalendar::IsBuiltinCalendar(isolate, identifier)) {
    // a. Let identifier be ? ParseTemporalCalendarString(identifier).
    TEMPORAL_UNIMPLEMENTED(JSReceiver)
  }
  // 4. Return ? CreateTemporalCalendar(identifier).
  return CreateTemporalCalendar(isolate, identifier);
}

// #sec-temporal-totemporalcalendarwithisodefault
MaybeHandle<JSReceiver> ToTemporalCalendarWithISODefault(
    Isolate* isolate, Handle<Object> temporal_calendar_like) {
  // 1. If temporalCalendarLike is undefined, then
  if (temporal_calendar_like->IsUndefined()) {
    // a. Return ? GetISO8601Calendar().
    return JSTemporalCalendar::GetISO8601Calendar(isolate);
  }
  // 2. Return ? ToTemporalCalendar(temporalCalendarLike).
  return ToTemporalCalendar(isolate, temporal_calendar_like);
}

// #sec-temporal-totemporalcalendarwithisodefault
MaybeHandle<JSReceiver> ToTemporalCalendarWithISODefault(
    Isolate* isolate, const std::string& calendar) {
  // TODO(ftang) create other kind of calendar based on calendar
  return JSTemporalCalendar::GetISO8601Calendar(isolate);
}

// #sec-temporal-totemporalinstant
MaybeHandle<JSTemporalInstant> ToTemporalInstant(Isolate* isolate,
                                                 Handle<Object> item){
    TEMPORAL_UNIMPLEMENTED(JSTemporalInstant)}

// #sec-temporal-totemporalduration
MaybeHandle<JSTemporalDuration> ToTemporalDuration(Isolate* isolate,
                                                   Handle<Object> item) {
  DurationRecord result;
  // 1. If Type(item) is Object, then
  if (item->IsJSReceiver()) {
    // a. If item has an [[InitializedTemporalDuration]] internal slot, then
    IF_IS_TYPE_CAST_RETURN(Duration, item);

    // b. Let result be ? ToTemporalDurationRecord(item).
    Maybe<DurationRecord> maybe_result =
        ToTemporalDurationRecord(isolate, Handle<JSReceiver>::cast(item));
    MAYBE_RETURN(maybe_result, Handle<JSTemporalDuration>());
    result = maybe_result.FromJust();
  } else {
    // 2. Else,
    // a. Let string be ? ToString(item).
    Handle<String> string;
    ASSIGN_RETURN_ON_EXCEPTION(isolate, string, Object::ToString(isolate, item),
                               JSTemporalDuration);
    // b. Let result be ? ParseTemporalDurationString(string).
    Maybe<DurationRecord> maybe_result =
        ParseTemporalDurationString(isolate, string);
    MAYBE_RETURN(maybe_result, Handle<JSTemporalDuration>());
    result = maybe_result.FromJust();
  }
  // 3. Return ? CreateTemporalDuration(result.[[Years]], result.[[Months]],
  // result.[[Weeks]], result.[[Days]], result.[[Hours]], result.[[Minutes]],
  // result.[[Seconds]], result.[[Milliseconds]], result.[[Microseconds]],
  // result.[[Nanoseconds]]).
  return CreateTemporalDuration(
      isolate, result.years, result.months, result.weeks, result.days,
      result.hours, result.minutes, result.seconds, result.milliseconds,
      result.microseconds, result.nanoseconds);
}

// #sec-temporal-totemporaltimezone
MaybeHandle<JSTemporalTimeZone> ToTemporalTimeZone(
    Isolate* isolate, Handle<Object> temporal_time_zone_like) {
  // 1. If Type(temporalTimeZoneLike) is Object, then
  if (temporal_time_zone_like->IsJSReceiver()) {
    // a. If temporalTimeZoneLike has an [[InitializedTemporalZonedDateTime]]
    // internal slot, then
    if (temporal_time_zone_like->IsJSTemporalZonedDateTime()) {
      // i. Return temporalTimeZoneLike.[[TimeZone]].
      Handle<JSTemporalZonedDateTime> zoned_date_time =
          Handle<JSTemporalZonedDateTime>::cast(temporal_time_zone_like);
      Handle<JSReceiver> time_zone_obj =
          Handle<JSReceiver>(zoned_date_time->time_zone(), isolate);
      return Handle<JSTemporalTimeZone>::cast(time_zone_obj);
    }
    TEMPORAL_UNIMPLEMENTED(JSTemporalTimeZone)
    // b. If ? HasProperty(temporalTimeZoneLike, "timeZone") is false, return
    // temporalTimeZoneLike. c. Set temporalTimeZoneLike to ?
    // Get(temporalTimeZoneLike, "timeZone"). d. If Type(temporalTimeZoneLike)
    // is Object and ? HasProperty(temporalTimeZoneLike, "timeZone") is false,
    // return temporalTimeZoneLike.
  }
  Handle<String> identifier;
  // 2. Let identifier be ? ToString(temporalTimeZoneLike).
  ASSIGN_RETURN_ON_EXCEPTION(isolate, identifier,
                             Object::ToString(isolate, temporal_time_zone_like),
                             JSTemporalTimeZone);
  // 3. Let result be ? ParseTemporalTimeZone(identifier).
  Maybe<std::string> maybe_result = ParseTemporalTimeZone(isolate, identifier);
  MAYBE_RETURN(maybe_result, Handle<JSTemporalTimeZone>());

  // 4. Return ? CreateTemporalTimeZone(result).
  return CreateTemporalTimeZone(isolate, maybe_result.FromJust());
}

}  // namespace converter
}  // namespace temporal
}  // namespace internal
}  // namespace v8
