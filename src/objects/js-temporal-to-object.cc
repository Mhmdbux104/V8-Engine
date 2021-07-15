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
using creator::CreateTemporalTimeZone;
using options::ShowOverflow;
using options::ToTemporalOverflow;
using parser::ParseTemporalDateString;
using parser::ParseTemporalTimeZone;

namespace converter {

// #sec-temporal-totemporaldate
MaybeHandle<JSTemporalPlainDate> ToTemporalDate(Isolate* isolate,
                                                Handle<Object> item) {
  // 1. If options is not present, set options to ! OrdinaryObjectCreate(null).
  return ToTemporalDate(isolate, item,
                        isolate->factory()->NewJSObjectWithNullProto());
}
MaybeHandle<JSTemporalPlainDate> ToTemporalDate(Isolate* isolate,
                                                Handle<Object> item,
                                                Handle<JSReceiver> options) {
  // 2. Assert: Type(options) is Object.
  Handle<JSTemporalPlainDate> result;
  // 3. If Type(item) is Object, then
  if (item->IsJSObject()) {
    // a. If item has an [[InitializedTemporalDate]] internal slot, then
    if (item->IsJSTemporalPlainDate()) {
      // i. Return item.
      result = Handle<JSTemporalPlainDate>::cast(item);
      return result;
    }
    // b. If item has an [[InitializedTemporalZonedDateTime]] internal slot,
    // then
    if (item->IsJSTemporalZonedDateTime()) {
      TEMPORAL_UNIMPLEMENTED(JSTemporalPlainDate)
    }
    // c. If item has an [[InitializedTemporalDateTime]] internal slot, then
    if (item->IsJSTemporalPlainDateTime()) {
      // i. Return ! CreateTemporalDate(item.[[ISOYear]], item.[[ISOMonth]],
      // item.[[ISODay]], item.[[Calendar]]).
      Handle<JSTemporalPlainDateTime> date_time;
      date_time = Handle<JSTemporalPlainDateTime>::cast(item);
      Handle<JSTemporalCalendar> calendar = Handle<JSTemporalCalendar>::cast(
          Handle<JSObject>(date_time->calendar(), isolate));
      return CreateTemporalDate(isolate, date_time->iso_year(),
                                date_time->iso_month(), date_time->iso_day(),
                                calendar);
    }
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
  Handle<JSTemporalCalendar> calendar;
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
    Isolate* isolate, Handle<Object> item,
    Handle<JSReceiver> options){TEMPORAL_UNIMPLEMENTED(JSTemporalPlainDateTime)}

// #sec-temporal-totemporaltime
MaybeHandle<JSTemporalPlainTime> ToTemporalTime(Isolate* isolate,
                                                Handle<Object> item,
                                                Handle<JSReceiver> options){
    TEMPORAL_UNIMPLEMENTED(JSTemporalPlainTime)}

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
MaybeHandle<JSTemporalCalendar> ToTemporalCalendar(
    Isolate* isolate, Handle<Object> temporal_calendar_like) {
  // 1.If Type(temporalCalendarLike) is Object, then
  if (temporal_calendar_like->IsJSObject()) {
    // a. If temporalCalendarLike has an [[InitializedTemporalDate]],
    // [[InitializedTemporalDateTime]], [[InitializedTemporalMonthDay]],
    // [[InitializedTemporalTime]], [[InitializedTemporalYearMonth]], or
    // [[InitializedTemporalZonedDateTime]] internal slot, then i. Return
    // temporalCalendarLike.[[Calendar]].

#define EXTRACT_CALENDAR(T)                                             \
  if (temporal_calendar_like->IsJSTemporal##T()) {                      \
    Handle<JSTemporal##T> t =                                           \
        Handle<JSTemporal##T>::cast(temporal_calendar_like);            \
    Handle<JSObject> o = Handle<JSObject>(t->calendar(), isolate);      \
    CHECK(o->IsJSTemporalCalendar());                                   \
    Handle<JSTemporalCalendar> r = Handle<JSTemporalCalendar>::cast(o); \
    return r;                                                           \
  }

    EXTRACT_CALENDAR(PlainDate)
    EXTRACT_CALENDAR(PlainDateTime)
    EXTRACT_CALENDAR(PlainMonthDay)
    EXTRACT_CALENDAR(PlainTime)
    EXTRACT_CALENDAR(PlainYearMonth)
    EXTRACT_CALENDAR(ZonedDateTime)

#undef EXTRACT_CALENDAR

    // b. If ? HasProperty(temporalCalendarLike, "calendar") is false, return
    // temporalCalendarLike. c. Set temporalCalendarLike to ?
    // Get(temporalCalendarLike, "calendar"). d. If Type(temporalCalendarLike)
    // is Object and ? HasProperty(temporalCalendarLike, "calendar") is false,
    // return temporalCalendarLike.
    TEMPORAL_UNIMPLEMENTED(JSTemporalCalendar)
  }

  // 2. Let identifier be ? ToString(temporalCalendarLike).
  Handle<String> identifier;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, identifier,
                             Object::ToString(isolate, temporal_calendar_like),
                             JSTemporalCalendar);
  // 3. If ! IsBuiltinCalendar(identifier) is false, then
  if (!JSTemporalCalendar::IsBuiltinCalendar(isolate, identifier)) {
    // a. Let identifier be ? ParseTemporalCalendarString(identifier).
    TEMPORAL_UNIMPLEMENTED(JSTemporalCalendar)
  }
  // 4. Return ? CreateTemporalCalendar(identifier).
  return CreateTemporalCalendar(isolate, identifier);
}

// #sec-temporal-totemporalcalendarwithisodefault
MaybeHandle<JSTemporalCalendar> ToTemporalCalendarWithISODefault(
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
MaybeHandle<JSTemporalCalendar> ToTemporalCalendarWithISODefault(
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
                                                   Handle<Object> item){
    TEMPORAL_UNIMPLEMENTED(JSTemporalDuration)}

// #sec-temporal-totemporaltimezone
MaybeHandle<JSTemporalTimeZone> ToTemporalTimeZone(
    Isolate* isolate, Handle<Object> temporal_time_zone_like) {
  // 1. If Type(temporalTimeZoneLike) is Object, then
  if (temporal_time_zone_like->IsJSObject()) {
    // a. If temporalTimeZoneLike has an [[InitializedTemporalZonedDateTime]]
    // internal slot, then
    if (temporal_time_zone_like->IsJSTemporalZonedDateTime()) {
      // i. Return temporalTimeZoneLike.[[TimeZone]].
      Handle<JSTemporalZonedDateTime> zoned_date_time =
          Handle<JSTemporalZonedDateTime>::cast(temporal_time_zone_like);
      Handle<JSObject> time_zone_obj =
          Handle<JSObject>(zoned_date_time->time_zone(), isolate);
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
