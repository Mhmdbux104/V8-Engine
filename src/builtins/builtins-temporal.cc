// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-utils-inl.h"
#include "src/builtins/builtins.h"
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

namespace v8 {
namespace internal {

#define TBW(id, name)                                                        \
  BUILTIN(id) {                                                              \
    HandleScope scope(isolate);                                              \
    const char* method = name;                                               \
    printf("To be implemented %s\n", method);                                \
    Factory* factory = isolate->factory();                                   \
    Handle<JSObject> obj = factory->NewJSObject(isolate->object_function()); \
    return *obj;                                                             \
  }

TBW(TemporalNowTimeZone, "Temporal.now.timeZone")
TBW(TemporalNowInstant, "Temporal.now.instant")
TBW(TemporalNowPlainDateTime, "Temporal.now.plainDateTime")
TBW(TemporalNowPlainDateTimeISO, "Temporal.now.plainDateTimeISO")
TBW(TemporalNowZonedDateTime, "Temporal.now.zonedDateTime")
TBW(TemporalNowZonedDateTimeISO, "Temporal.now.zonedDateTimeISO")
TBW(TemporalNowPlainDate, "Temporal.now.plainDate")
TBW(TemporalNowPlainDateISO, "Temporal.now.plainDateISO")
TBW(TemporalNowPlainTime, "Temporal.now.plainTime")
TBW(TemporalNowPlainTimeISO, "Temporal.now.plainTimeISO")
TBW(TemporalPlainDateConstructor, "Temporal.PlainDate")
TBW(TemporalPlainTimeConstructor, "Temporal.PlainTime")
TBW(TemporalPlainDateTimeConstructor, "Temporal.PlainDateTime")
TBW(TemporalZonedDateTimeConstructor, "Temporal.ZonedDateTime")
TBW(TemporalDurationConstructor, "Temporal.Duration")
TBW(TemporalInstantConstructor, "Temporal.Instant")
TBW(TemporalPlainYearMonthConstructor, "Temporal.PlainYearMonth")
TBW(TemporalPlainMonthDayConstructor, "Temporal.PlainMonthDay")
TBW(TemporalTimeZoneFrom, "Temporal.TimeZone.from")
TBW(TemporalTimeZonePrototypeGetOffsetNanosecondsFor,
    "Temporal.TimeZone.prototype.getOffsetNanosecondsFor")
TBW(TemporalTimeZonePrototypeGetOffsetStringFor,
    "Temporal.TimeZone.prototype.getOffsetStringFor")
TBW(TemporalTimeZonePrototypeGetPlainDateTimeFor,
    "Temporal.TimeZone.prototype.getPlainDateTimeFor")
TBW(TemporalTimeZonePrototypeGetInstantFor,
    "Temporal.TimeZone.prototype.getInstantFor")
TBW(TemporalTimeZonePrototypeGetPossibleInstantsFor,
    "Temporal.TimeZone.prototype.getPossibleInstantsFor")
TBW(TemporalTimeZonePrototypeGetNextTransition,
    "Temporal.TimeZone.prototype.getNextTransition")
TBW(TemporalTimeZonePrototypeGetPreviousTransition,
    "Temporal.TimeZone.prototype.getPreviousTransition")
TBW(TemporalCalendarFrom, "Temporal.Calendar.from")

TBW(TemporalCalendarPrototypeDateFromFields,
    "Temporal.Calendar.prototype.dateFromFields")
TBW(TemporalCalendarPrototypeYearMonthFromFields,
    "Temporal.Calendar.prototype.yearMonthFromFields")
TBW(TemporalCalendarPrototypeMonthDayFromFields,
    "Temporal.Calendar.prototype.monthDayFromFields")
TBW(TemporalCalendarPrototypeDateAdd, "Temporal.Calendar.prototype.dateAdd")
TBW(TemporalCalendarPrototypeDateUntil, "Temporal.Calendar.prototype.dateUntil")
TBW(TemporalCalendarPrototypeYear, "Temporal.Calendar.prototype.year")
TBW(TemporalCalendarPrototypeMonth, "Temporal.Calendar.prototype.month")
TBW(TemporalCalendarPrototypeMonthCode, "Temporal.Calendar.prototype.monthCode")
TBW(TemporalCalendarPrototypeDay, "Temporal.Calendar.prototype.day")
TBW(TemporalCalendarPrototypeDayOfWeek, "Temporal.Calendar.prototype.dayOfWeek")
TBW(TemporalCalendarPrototypeDayOfYear, "Temporal.Calendar.prototype.dayOfYear")
TBW(TemporalCalendarPrototypeWeekOfYear,
    "Temporal.Calendar.prototype.weekOfYear")
TBW(TemporalCalendarPrototypeDaysInWeek,
    "Temporal.Calendar.prototype.daysInWeek")
TBW(TemporalCalendarPrototypeDaysInMonth,
    "Temporal.Calendar.prototype.daysInMonth")
TBW(TemporalCalendarPrototypeDaysInYear,
    "Temporal.Calendar.prototype.daysInYear")
TBW(TemporalCalendarPrototypeMonthsInYear,
    "Temporal.Calendar.prototype.MonthsInYear")
TBW(TemporalCalendarPrototypeIsLeapYear,
    "Temporal.Calendar.prototype.isLeapYear")
TBW(TemporalCalendarPrototypeFields, "Temporal.Calendar.prototype.fields")
TBW(TemporalCalendarPrototypeMergeFields,
    "Temporal.Calendar.prototype.mergeFields")

BUILTIN(TemporalTimeZoneConstructor) {
  HandleScope scope(isolate);
  RETURN_RESULT_OR_FAILURE(
      isolate,
      JSTemporalTimeZone::Constructor(isolate, args.target(), args.new_target(),
                                      args.atOrUndefined(isolate, 1)));
}

BUILTIN(TemporalTimeZonePrototypeId) {
  HandleScope scope(isolate);
  const char* method = "get Temporal.TimeZone.prototype.id";
  CHECK_RECEIVER(JSTemporalTimeZone, t, method);
  return *JSTemporalTimeZone::ToString(isolate, t, method);
}

BUILTIN(TemporalTimeZonePrototypeToString) {
  HandleScope scope(isolate);
  const char* method = "Temporal.TimeZone.prototype.toString";
  CHECK_RECEIVER(JSTemporalTimeZone, t, method);
  return *JSTemporalTimeZone::ToString(isolate, t, method);
}

BUILTIN(TemporalTimeZonePrototypeToJSON) {
  HandleScope scope(isolate);
  const char* method = "Temporal.TimeZone.prototype.toJSON";
  CHECK_RECEIVER(JSTemporalTimeZone, t, method);
  return *JSTemporalTimeZone::ToString(isolate, t, method);
}

BUILTIN(TemporalCalendarConstructor) {
  HandleScope scope(isolate);
  RETURN_RESULT_OR_FAILURE(
      isolate,
      JSTemporalCalendar::Constructor(isolate, args.target(), args.new_target(),
                                      args.atOrUndefined(isolate, 1)));
}

BUILTIN(TemporalCalendarPrototypeId) {
  HandleScope scope(isolate);
  const char* method = "get Temporal.Calendar.prototype.id";
  CHECK_RECEIVER(JSTemporalCalendar, t, method);
  return *JSTemporalCalendar::ToString(isolate, t, method);
}

BUILTIN(TemporalCalendarPrototypeToString) {
  HandleScope scope(isolate);
  const char* method = "Temporal.Calendar.prototype.toString";
  CHECK_RECEIVER(JSTemporalCalendar, t, method);
  return *JSTemporalCalendar::ToString(isolate, t, method);
}

BUILTIN(TemporalCalendarPrototypeToJSON) {
  HandleScope scope(isolate);
  const char* method = "Temporal.Calendar.prototype.toJSON";
  CHECK_RECEIVER(JSTemporalCalendar, t, method);
  return *JSTemporalCalendar::ToString(isolate, t, method);
}

}  // namespace internal
}  // namespace v8
