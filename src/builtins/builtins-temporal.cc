// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-utils-inl.h"
#include "src/builtins/builtins.h"
#include "src/objects/bigint.h"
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

#define TEMPORAL_NOW0(T)                                            \
  BUILTIN(TemporalNow##T) {                                         \
    HandleScope scope(isolate);                                     \
    RETURN_RESULT_OR_FAILURE(isolate, JSTemporal##T::Now(isolate)); \
  }

#define TEMPORAL_NOW2(T)                                                     \
  BUILTIN(TemporalNow##T) {                                                  \
    HandleScope scope(isolate);                                              \
    RETURN_RESULT_OR_FAILURE(                                                \
        isolate, JSTemporal##T::Now(isolate, args.atOrUndefined(isolate, 1), \
                                    args.atOrUndefined(isolate, 2)));        \
  }

#define TEMPORAL_NOW_ISO1(T)                                             \
  BUILTIN(TemporalNow##T##ISO) {                                         \
    HandleScope scope(isolate);                                          \
    RETURN_RESULT_OR_FAILURE(                                            \
        isolate,                                                         \
        JSTemporal##T::NowISO(isolate, args.atOrUndefined(isolate, 1))); \
  }

#define TEMPORAL_CONSTRUCTOR1(T)                                              \
  BUILTIN(Temporal##T##Constructor) {                                         \
    HandleScope scope(isolate);                                               \
    RETURN_RESULT_OR_FAILURE(                                                 \
        isolate,                                                              \
        JSTemporal##T::Constructor(isolate, args.target(), args.new_target(), \
                                   args.atOrUndefined(isolate, 1)));          \
  }

#define TEMPORAL_ID_BY_TO_STRING(T)                          \
  BUILTIN(Temporal##T##PrototypeId) {                        \
    HandleScope scope(isolate);                              \
    const char* method = "get Temporal." #T ".prototype.id"; \
    CHECK_RECEIVER(JSTemporal##T, t, method);                \
    return *JSTemporal##T::ToString(isolate, t, method);     \
  }

#define TEMPORAL_TO_JSON_BY_TO_STRING(T)                     \
  BUILTIN(Temporal##T##PrototypeToJSON) {                    \
    HandleScope scope(isolate);                              \
    const char* method = "Temporal." #T ".prototype.toJSON"; \
    CHECK_RECEIVER(JSTemporal##T, t, method);                \
    return *JSTemporal##T::ToString(isolate, t, method);     \
  }

#define TEMPORAL_TO_STRING(T)                                  \
  BUILTIN(Temporal##T##PrototypeToString) {                    \
    HandleScope scope(isolate);                                \
    const char* method = "Temporal." #T ".prototype.toString"; \
    CHECK_RECEIVER(JSTemporal##T, t, method);                  \
    return *JSTemporal##T::ToString(isolate, t, method);       \
  }

#define TEMPORAL_PROTOTYPE_METHOD0(T, METHOD)                                \
  BUILTIN(Temporal##T##Prototype##METHOD) {                                  \
    HandleScope scope(isolate);                                              \
    const char* method = "Temporal." #T ".prototype." #METHOD;               \
    CHECK_RECEIVER(JSTemporal##T, obj, method);                              \
    RETURN_RESULT_OR_FAILURE(isolate, JSTemporal##T ::METHOD(isolate, obj)); \
  }

#define TEMPORAL_PROTOTYPE_METHOD1(T, METHOD)                                  \
  BUILTIN(Temporal##T##Prototype##METHOD) {                                    \
    HandleScope scope(isolate);                                                \
    const char* method = "Temporal." #T ".prototype." #METHOD;                 \
    CHECK_RECEIVER(JSTemporal##T, obj, method);                                \
    RETURN_RESULT_OR_FAILURE(                                                  \
        isolate,                                                               \
        JSTemporal##T ::METHOD(isolate, obj, args.atOrUndefined(isolate, 1))); \
  }

#define TEMPORAL_PROTOTYPE_METHOD2(T, METHOD)                                \
  BUILTIN(Temporal##T##Prototype##METHOD) {                                  \
    HandleScope scope(isolate);                                              \
    const char* method = "Temporal." #T ".prototype." #METHOD;               \
    CHECK_RECEIVER(JSTemporal##T, obj, method);                              \
    RETURN_RESULT_OR_FAILURE(                                                \
        isolate,                                                             \
        JSTemporal##T ::METHOD(isolate, obj, args.atOrUndefined(isolate, 1), \
                               args.atOrUndefined(isolate, 2)));             \
  }

#define TEMPORAL_PROTOTYPE_METHOD3(T, METHOD)                                \
  BUILTIN(Temporal##T##Prototype##METHOD) {                                  \
    HandleScope scope(isolate);                                              \
    const char* method = "Temporal." #T ".prototype." #METHOD;               \
    CHECK_RECEIVER(JSTemporal##T, obj, method);                              \
    RETURN_RESULT_OR_FAILURE(                                                \
        isolate,                                                             \
        JSTemporal##T ::METHOD(isolate, obj, args.atOrUndefined(isolate, 1), \
                               args.atOrUndefined(isolate, 2),               \
                               args.atOrUndefined(isolate, 3)));             \
  }

#define TEMPORAL_VALUE_OF(T)                                                 \
  BUILTIN(Temporal##T##PrototypeValueOf) {                                   \
    HandleScope scope(isolate);                                              \
    THROW_NEW_ERROR_RETURN_FAILURE(                                          \
        isolate, NewTypeError(MessageTemplate::kMethodCalledOnWrongObject,   \
                              isolate->factory()->NewStringFromAsciiChecked( \
                                  "Temporal." #T)));                         \
  }

#define TEMPORAL_METHOD1(T, METHOD)                                       \
  BUILTIN(Temporal##T##METHOD) {                                          \
    HandleScope scope(isolate);                                           \
    RETURN_RESULT_OR_FAILURE(                                             \
        isolate,                                                          \
        JSTemporal##T ::METHOD(isolate, args.atOrUndefined(isolate, 1))); \
  }

#define TEMPORAL_METHOD2(T, METHOD)                                     \
  BUILTIN(Temporal##T##METHOD) {                                        \
    HandleScope scope(isolate);                                         \
    RETURN_RESULT_OR_FAILURE(                                           \
        isolate,                                                        \
        JSTemporal##T ::METHOD(isolate, args.atOrUndefined(isolate, 1), \
                               args.atOrUndefined(isolate, 2)));        \
  }

#define TEMPORAL_METHOD3(T, METHOD)                                     \
  BUILTIN(Temporal##T##METHOD) {                                        \
    HandleScope scope(isolate);                                         \
    RETURN_RESULT_OR_FAILURE(                                           \
        isolate,                                                        \
        JSTemporal##T ::METHOD(isolate, args.atOrUndefined(isolate, 1), \
                               args.atOrUndefined(isolate, 2),          \
                               args.atOrUndefined(isolate, 3)));        \
  }

#define TEMPORAL_FROM1(T) TEMPORAL_METHOD1(T, From)
#define TEMPORAL_FROM2(T) TEMPORAL_METHOD2(T, From)

#define TEMPORAL_COMPARE2(T) TEMPORAL_METHOD2(T, Compare)
#define TEMPORAL_COMPARE3(T) TEMPORAL_METHOD3(T, Compare)

#define TEMPORAL_GET_INT(T, METHOD, field)                        \
  BUILTIN(Temporal##T##Prototype##METHOD) {                       \
    HandleScope scope(isolate);                                   \
    const char* method = "get Temporal." #T ".prototype." #field; \
    CHECK_RECEIVER(JSTemporal##T, obj, method);                   \
    return Smi::FromInt(obj->field());                            \
  }

#define TEMPORAL_GET(T, METHOD, field)                            \
  BUILTIN(Temporal##T##Prototype##METHOD) {                       \
    HandleScope scope(isolate);                                   \
    const char* method = "get Temporal." #T ".prototype." #field; \
    CHECK_RECEIVER(JSTemporal##T, obj, method);                   \
    return obj->field();                                          \
  }

#define TEMPORAL_GET_BY_FORWARD_CALENDAR(T, METHOD)                           \
  BUILTIN(Temporal##T##Prototype##METHOD) {                                   \
    HandleScope scope(isolate);                                               \
    const char* method = "get Temporal." #T ".prototype." #METHOD;            \
    CHECK_RECEIVER(JSTemporal##T, temporal_date, method);                     \
    Handle<JSObject> calendar =                                               \
        Handle<JSObject>(temporal_date->calendar(), isolate);                 \
    RETURN_RESULT_OR_FAILURE(isolate, JSTemporalCalendar::Calendar##METHOD(   \
                                          isolate, calendar, temporal_date)); \
  }

#define TEMPORAL_GET_AFTER_DIVID(T, M, field, scale)                      \
  BUILTIN(Temporal##T##Prototype##M) {                                    \
    HandleScope scope(isolate);                                           \
    const char* method = "get Temporal." #T ".prototype." #M;             \
    CHECK_RECEIVER(JSTemporal##T, handle, method);                        \
    Handle<BigInt> value;                                                 \
    ASSIGN_RETURN_FAILURE_ON_EXCEPTION(                                   \
        isolate, value,                                                   \
        BigInt::Divide(isolate, Handle<BigInt>(handle->field(), isolate), \
                       BigInt::FromUint64(isolate, scale)));              \
    return *value;                                                        \
  }

// Now
TEMPORAL_NOW0(TimeZone)
TEMPORAL_NOW0(Instant)
TEMPORAL_NOW2(PlainDateTime)
TEMPORAL_NOW_ISO1(PlainDateTime)
TEMPORAL_NOW2(PlainDate)
TEMPORAL_NOW_ISO1(PlainDate)

// There are NO Temporal.now.plainTime
// See https://github.com/tc39/proposal-temporal/issues/1540
TEMPORAL_NOW_ISO1(PlainTime)
TEMPORAL_NOW2(ZonedDateTime)
TEMPORAL_NOW_ISO1(ZonedDateTime)

// PlainDate
BUILTIN(TemporalPlainDateConstructor) {
  HandleScope scope(isolate);
  RETURN_RESULT_OR_FAILURE(
      isolate, JSTemporalPlainDate::Constructor(
                   isolate, args.target(), args.new_target(),
                   args.atOrUndefined(isolate, 1),    // iso_year
                   args.atOrUndefined(isolate, 2),    // iso_month
                   args.atOrUndefined(isolate, 3),    // iso_day
                   args.atOrUndefined(isolate, 4)));  // calendar_like
}

TEMPORAL_GET(PlainDate, Calendar, calendar)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainDate, Year)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainDate, Month)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainDate, MonthCode)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainDate, Day)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainDate, DayOfWeek)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainDate, DayOfYear)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainDate, WeekOfYear)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainDate, DaysInWeek)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainDate, DaysInMonth)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainDate, DaysInYear)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainDate, MonthsInYear)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainDate, InLeapYear)
TEMPORAL_PROTOTYPE_METHOD0(PlainDate, ToPlainYearMonth)
TEMPORAL_PROTOTYPE_METHOD0(PlainDate, ToPlainMonthDay)
TEMPORAL_PROTOTYPE_METHOD0(PlainDate, GetISOFields)
TEMPORAL_PROTOTYPE_METHOD2(PlainDate, Add)
TEMPORAL_PROTOTYPE_METHOD2(PlainDate, Subtract)
TEMPORAL_PROTOTYPE_METHOD2(PlainDate, With)
TEMPORAL_PROTOTYPE_METHOD1(PlainDate, WithCalendar)
TEMPORAL_PROTOTYPE_METHOD2(PlainDate, Until)
TEMPORAL_PROTOTYPE_METHOD2(PlainDate, Since)
TEMPORAL_PROTOTYPE_METHOD1(PlainDate, Equals)
TEMPORAL_PROTOTYPE_METHOD1(PlainDate, ToPlainDateTime)
TEMPORAL_PROTOTYPE_METHOD1(PlainDate, ToZonedDateTime)

// PlainTime
BUILTIN(TemporalPlainTimeConstructor) {
  HandleScope scope(isolate);
  RETURN_RESULT_OR_FAILURE(isolate,
                           JSTemporalPlainTime::Constructor(
                               isolate, args.target(), args.new_target(),
                               args.atOrUndefined(isolate, 1),    // hour
                               args.atOrUndefined(isolate, 2),    // minute
                               args.atOrUndefined(isolate, 3),    // second
                               args.atOrUndefined(isolate, 4),    // millisecond
                               args.atOrUndefined(isolate, 5),    // microsecond
                               args.atOrUndefined(isolate, 6)));  // nanosecond
}

TEMPORAL_GET(PlainTime, Calendar, calendar)
TEMPORAL_GET_INT(PlainTime, Hour, iso_hour)
TEMPORAL_GET_INT(PlainTime, Minute, iso_minute)
TEMPORAL_GET_INT(PlainTime, Second, iso_second)
TEMPORAL_GET_INT(PlainTime, Millisecond, iso_millisecond)
TEMPORAL_GET_INT(PlainTime, Microsecond, iso_microsecond)
TEMPORAL_GET_INT(PlainTime, Nanosecond, iso_nanosecond)
TEMPORAL_PROTOTYPE_METHOD1(PlainTime, Add)
TEMPORAL_PROTOTYPE_METHOD1(PlainTime, Subtract)
TEMPORAL_PROTOTYPE_METHOD2(PlainTime, With)
TEMPORAL_PROTOTYPE_METHOD2(PlainTime, Until)
TEMPORAL_PROTOTYPE_METHOD2(PlainTime, Since)
TEMPORAL_PROTOTYPE_METHOD1(PlainTime, Round)
TEMPORAL_PROTOTYPE_METHOD1(PlainTime, Equals)
TEMPORAL_PROTOTYPE_METHOD1(PlainTime, ToPlainDateTime)
TEMPORAL_PROTOTYPE_METHOD1(PlainTime, ToZonedDateTime)
TEMPORAL_PROTOTYPE_METHOD0(PlainTime, GetISOFields)

// PlainDateTime
BUILTIN(TemporalPlainDateTimeConstructor) {
  HandleScope scope(isolate);
  RETURN_RESULT_OR_FAILURE(
      isolate, JSTemporalPlainDateTime::Constructor(
                   isolate, args.target(), args.new_target(),
                   args.atOrUndefined(isolate, 1),     // iso_year
                   args.atOrUndefined(isolate, 2),     // iso_month
                   args.atOrUndefined(isolate, 3),     // iso_day
                   args.atOrUndefined(isolate, 4),     // hour
                   args.atOrUndefined(isolate, 5),     // minute
                   args.atOrUndefined(isolate, 6),     // second
                   args.atOrUndefined(isolate, 7),     // millisecond
                   args.atOrUndefined(isolate, 8),     // microsecond
                   args.atOrUndefined(isolate, 9),     // nanosecond
                   args.atOrUndefined(isolate, 10)));  // calendar_like
}

TEMPORAL_GET(PlainDateTime, Calendar, calendar)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainDateTime, Year)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainDateTime, Month)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainDateTime, MonthCode)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainDateTime, Day)
TEMPORAL_GET_INT(PlainDateTime, Hour, iso_hour)
TEMPORAL_GET_INT(PlainDateTime, Minute, iso_minute)
TEMPORAL_GET_INT(PlainDateTime, Second, iso_second)
TEMPORAL_GET_INT(PlainDateTime, Millisecond, iso_millisecond)
TEMPORAL_GET_INT(PlainDateTime, Microsecond, iso_microsecond)
TEMPORAL_GET_INT(PlainDateTime, Nanosecond, iso_nanosecond)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainDateTime, DayOfWeek)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainDateTime, DayOfYear)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainDateTime, WeekOfYear)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainDateTime, DaysInWeek)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainDateTime, DaysInMonth)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainDateTime, DaysInYear)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainDateTime, MonthsInYear)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainDateTime, InLeapYear)
TEMPORAL_PROTOTYPE_METHOD2(PlainDateTime, With)
TEMPORAL_PROTOTYPE_METHOD1(PlainDateTime, WithPlainTime)
TEMPORAL_PROTOTYPE_METHOD1(PlainDateTime, WithPlainDate)
TEMPORAL_PROTOTYPE_METHOD1(PlainDateTime, WithCalendar)
TEMPORAL_PROTOTYPE_METHOD2(PlainDateTime, Add)
TEMPORAL_PROTOTYPE_METHOD2(PlainDateTime, Subtract)
TEMPORAL_PROTOTYPE_METHOD2(PlainDateTime, Until)
TEMPORAL_PROTOTYPE_METHOD2(PlainDateTime, Since)
TEMPORAL_PROTOTYPE_METHOD1(PlainDateTime, Round)
TEMPORAL_PROTOTYPE_METHOD1(PlainDateTime, Equals)
TEMPORAL_PROTOTYPE_METHOD2(PlainDateTime, ToZonedDateTime)
TEMPORAL_PROTOTYPE_METHOD0(PlainDateTime, ToPlainDate)
TEMPORAL_PROTOTYPE_METHOD0(PlainDateTime, ToPlainYearMonth)
TEMPORAL_PROTOTYPE_METHOD0(PlainDateTime, ToPlainMonthDay)
TEMPORAL_PROTOTYPE_METHOD0(PlainDateTime, ToPlainTime)
TEMPORAL_PROTOTYPE_METHOD0(PlainDateTime, GetISOFields)

// PlainYearMonth
BUILTIN(TemporalPlainYearMonthConstructor) {
  HandleScope scope(isolate);
  RETURN_RESULT_OR_FAILURE(
      isolate, JSTemporalPlainYearMonth::Constructor(
                   isolate, args.target(), args.new_target(),
                   args.atOrUndefined(isolate, 1),    // iso_year
                   args.atOrUndefined(isolate, 2),    // iso_month
                   args.atOrUndefined(isolate, 3),    // calendar_like
                   args.atOrUndefined(isolate, 4)));  // reference_iso_day
}

TEMPORAL_GET(PlainYearMonth, Calendar, calendar)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainYearMonth, Year)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainYearMonth, Month)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainYearMonth, MonthCode)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainYearMonth, DaysInYear)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainYearMonth, DaysInMonth)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainYearMonth, MonthsInYear)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainYearMonth, InLeapYear)
TEMPORAL_PROTOTYPE_METHOD2(PlainYearMonth, With)
TEMPORAL_PROTOTYPE_METHOD2(PlainYearMonth, Add)
TEMPORAL_PROTOTYPE_METHOD2(PlainYearMonth, Subtract)
TEMPORAL_PROTOTYPE_METHOD2(PlainYearMonth, Until)
TEMPORAL_PROTOTYPE_METHOD2(PlainYearMonth, Since)
TEMPORAL_PROTOTYPE_METHOD1(PlainYearMonth, Equals)
TEMPORAL_PROTOTYPE_METHOD1(PlainYearMonth, ToPlainDate)
TEMPORAL_PROTOTYPE_METHOD0(PlainYearMonth, GetISOFields)

// PlainMonthDay
BUILTIN(TemporalPlainMonthDayConstructor) {
  HandleScope scope(isolate);
  RETURN_RESULT_OR_FAILURE(
      isolate, JSTemporalPlainMonthDay::Constructor(
                   isolate, args.target(), args.new_target(),
                   args.atOrUndefined(isolate, 1),    // iso_month
                   args.atOrUndefined(isolate, 2),    // iso_day
                   args.atOrUndefined(isolate, 3),    // calendar_like
                   args.atOrUndefined(isolate, 4)));  // reference_iso_year
}

TEMPORAL_GET(PlainMonthDay, Calendar, calendar)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainMonthDay, MonthCode)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainMonthDay, Day)
TEMPORAL_PROTOTYPE_METHOD2(PlainMonthDay, With)
TEMPORAL_PROTOTYPE_METHOD1(PlainMonthDay, Equals)
TEMPORAL_PROTOTYPE_METHOD1(PlainMonthDay, ToPlainDate)
TEMPORAL_PROTOTYPE_METHOD0(PlainMonthDay, GetISOFields)

// ZonedDateTime

#define TEMPORAL_ZONED_DATE_TIME_GET_PREPARE(M)                               \
  HandleScope scope(isolate);                                                 \
  const char* method = "get Temporal.ZonedDateTime.prototype." #M;            \
  /* 1. Let zonedDateTime be the this value. */                               \
  /* 2. Perform ? RequireInternalSlot(zonedDateTime, */                       \
  /* [[InitializedTemporalZonedDateTime]]). */                                \
  CHECK_RECEIVER(JSTemporalZonedDateTime, zoned_date_time, method);           \
  /* 3. Let timeZone be zonedDateTime.[[TimeZone]]. */                        \
  Handle<JSObject> time_zone =                                                \
      Handle<JSObject>(zoned_date_time->time_zone(), isolate);                \
  /* 4. Let instant be ?                                   */                 \
  /* CreateTemporalInstant(zonedDateTime.[[Nanoseconds]]). */                 \
  Handle<JSTemporalInstant> instant;                                          \
  ASSIGN_RETURN_FAILURE_ON_EXCEPTION(                                         \
      isolate, instant,                                                       \
      JSTemporalInstant::CreateTemporalInstant(                               \
          isolate, Handle<BigInt>(zoned_date_time->nanoseconds(), isolate))); \
  /* 5. Let calendar be zonedDateTime.[[Calendar]]. */                        \
  Handle<JSObject> calendar =                                                 \
      Handle<JSObject>(zoned_date_time->calendar(), isolate);                 \
  /* 6. Let temporalDateTime be ?                 */                          \
  /* BuiltinTimeZoneGetPlainDateTimeFor(timeZone, */                          \
  /* instant, calendar). */                                                   \
  Handle<JSTemporalPlainDateTime> temporal_date_time;                         \
  ASSIGN_RETURN_FAILURE_ON_EXCEPTION(                                         \
      isolate, temporal_date_time,                                            \
      JSTemporalTimeZone::BuiltinTimeZoneGetPlainDateTimeFor(                 \
          isolate, time_zone, instant, calendar));

#define TEMPORAL_ZONED_DATE_TIME_GET_BY_FORWARD_TIME_ZONE_AND_CALENDAR(M) \
  BUILTIN(TemporalZonedDateTimePrototype##M) {                            \
    TEMPORAL_ZONED_DATE_TIME_GET_PREPARE(M)                               \
    /* 7. Return ? Calendar##M(calendar, temporalDateTime). */            \
    RETURN_RESULT_OR_FAILURE(                                             \
        isolate, JSTemporalCalendar::Calendar##M(isolate, calendar,       \
                                                 temporal_date_time));    \
  }

#define TEMPORAL_ZONED_DATE_TIME_GET_INT_BY_FORWARD_TIME_ZONE(M, field) \
  BUILTIN(TemporalZonedDateTimePrototype##M) {                          \
    TEMPORAL_ZONED_DATE_TIME_GET_PREPARE(M)                             \
    /* 7. Return 𝔽(temporalDateTime.[[ #field ]]). */                \
    return Smi::FromInt(temporal_date_time->field());                   \
  }

BUILTIN(TemporalZonedDateTimeConstructor) {
  HandleScope scope(isolate);
  RETURN_RESULT_OR_FAILURE(
      isolate, JSTemporalZonedDateTime::Constructor(
                   isolate, args.target(), args.new_target(),
                   args.atOrUndefined(isolate, 1),    // epoch_nanoseconds
                   args.atOrUndefined(isolate, 2),    // time_zone_like
                   args.atOrUndefined(isolate, 3)));  // calendar_like
}

TEMPORAL_GET(ZonedDateTime, Calendar, calendar)
TEMPORAL_GET(ZonedDateTime, TimeZone, time_zone)
TEMPORAL_GET(ZonedDateTime, EpochNanoseconds, nanoseconds)
TEMPORAL_ZONED_DATE_TIME_GET_BY_FORWARD_TIME_ZONE_AND_CALENDAR(Year)
TEMPORAL_ZONED_DATE_TIME_GET_BY_FORWARD_TIME_ZONE_AND_CALENDAR(Month)
TEMPORAL_ZONED_DATE_TIME_GET_BY_FORWARD_TIME_ZONE_AND_CALENDAR(MonthCode)
TEMPORAL_ZONED_DATE_TIME_GET_BY_FORWARD_TIME_ZONE_AND_CALENDAR(Day)
TEMPORAL_ZONED_DATE_TIME_GET_INT_BY_FORWARD_TIME_ZONE(Hour, iso_hour)
TEMPORAL_ZONED_DATE_TIME_GET_INT_BY_FORWARD_TIME_ZONE(Minute, iso_minute)
TEMPORAL_ZONED_DATE_TIME_GET_INT_BY_FORWARD_TIME_ZONE(Second, iso_second)
TEMPORAL_ZONED_DATE_TIME_GET_INT_BY_FORWARD_TIME_ZONE(Millisecond,
                                                      iso_millisecond)
TEMPORAL_ZONED_DATE_TIME_GET_INT_BY_FORWARD_TIME_ZONE(Microsecond,
                                                      iso_microsecond)
TEMPORAL_ZONED_DATE_TIME_GET_INT_BY_FORWARD_TIME_ZONE(Nanosecond,
                                                      iso_nanosecond)
TEMPORAL_GET_AFTER_DIVID(ZonedDateTime, EpochSeconds, nanoseconds, 1000000000)
TEMPORAL_GET_AFTER_DIVID(ZonedDateTime, EpochMilliseconds, nanoseconds, 1000000)
TEMPORAL_GET_AFTER_DIVID(ZonedDateTime, EpochMicroseconds, nanoseconds, 1000)
TEMPORAL_ZONED_DATE_TIME_GET_BY_FORWARD_TIME_ZONE_AND_CALENDAR(DayOfWeek)
TEMPORAL_ZONED_DATE_TIME_GET_BY_FORWARD_TIME_ZONE_AND_CALENDAR(DayOfYear)
TEMPORAL_ZONED_DATE_TIME_GET_BY_FORWARD_TIME_ZONE_AND_CALENDAR(WeekOfYear)
TEMPORAL_ZONED_DATE_TIME_GET_BY_FORWARD_TIME_ZONE_AND_CALENDAR(DaysInWeek)
TEMPORAL_ZONED_DATE_TIME_GET_BY_FORWARD_TIME_ZONE_AND_CALENDAR(DaysInMonth)
TEMPORAL_ZONED_DATE_TIME_GET_BY_FORWARD_TIME_ZONE_AND_CALENDAR(DaysInYear)
TEMPORAL_ZONED_DATE_TIME_GET_BY_FORWARD_TIME_ZONE_AND_CALENDAR(MonthsInYear)
TEMPORAL_ZONED_DATE_TIME_GET_BY_FORWARD_TIME_ZONE_AND_CALENDAR(InLeapYear)
TEMPORAL_PROTOTYPE_METHOD0(ZonedDateTime, HoursInDay)
TEMPORAL_PROTOTYPE_METHOD0(ZonedDateTime, OffsetNanoseconds)
TEMPORAL_PROTOTYPE_METHOD0(ZonedDateTime, Offset)
TEMPORAL_PROTOTYPE_METHOD2(ZonedDateTime, With)
TEMPORAL_PROTOTYPE_METHOD1(ZonedDateTime, WithPlainTime)
TEMPORAL_PROTOTYPE_METHOD1(ZonedDateTime, WithPlainDate)
TEMPORAL_PROTOTYPE_METHOD1(ZonedDateTime, WithTimeZone)
TEMPORAL_PROTOTYPE_METHOD1(ZonedDateTime, WithCalendar)
TEMPORAL_PROTOTYPE_METHOD2(ZonedDateTime, Add)
TEMPORAL_PROTOTYPE_METHOD2(ZonedDateTime, Subtract)
TEMPORAL_PROTOTYPE_METHOD2(ZonedDateTime, Until)
TEMPORAL_PROTOTYPE_METHOD2(ZonedDateTime, Since)
TEMPORAL_PROTOTYPE_METHOD1(ZonedDateTime, Round)
TEMPORAL_PROTOTYPE_METHOD1(ZonedDateTime, Equals)
TEMPORAL_PROTOTYPE_METHOD0(ZonedDateTime, StartOfDay)
TEMPORAL_PROTOTYPE_METHOD0(ZonedDateTime, ToInstant)
TEMPORAL_PROTOTYPE_METHOD0(ZonedDateTime, ToPlainDate)
TEMPORAL_PROTOTYPE_METHOD0(ZonedDateTime, ToPlainTime)
TEMPORAL_PROTOTYPE_METHOD0(ZonedDateTime, ToPlainDateTime)
TEMPORAL_PROTOTYPE_METHOD0(ZonedDateTime, ToPlainYearMonth)
TEMPORAL_PROTOTYPE_METHOD0(ZonedDateTime, ToPlainMonthDay)
TEMPORAL_PROTOTYPE_METHOD0(ZonedDateTime, GetISOFields)

// Duration
BUILTIN(TemporalDurationConstructor) {
  HandleScope scope(isolate);
  RETURN_RESULT_OR_FAILURE(
      isolate, JSTemporalDuration::Constructor(
                   isolate, args.target(), args.new_target(),
                   args.atOrUndefined(isolate, 1),     // years
                   args.atOrUndefined(isolate, 2),     // months
                   args.atOrUndefined(isolate, 3),     // weeks
                   args.atOrUndefined(isolate, 4),     // days
                   args.atOrUndefined(isolate, 5),     // hours
                   args.atOrUndefined(isolate, 6),     // minutes
                   args.atOrUndefined(isolate, 7),     // seconds
                   args.atOrUndefined(isolate, 8),     // milliseconds
                   args.atOrUndefined(isolate, 9),     // microseconds
                   args.atOrUndefined(isolate, 10)));  // nanoseconds
}

TEMPORAL_GET_INT(Duration, Years, years)
TEMPORAL_GET_INT(Duration, Months, months)
TEMPORAL_GET_INT(Duration, Weeks, weeks)
TEMPORAL_GET_INT(Duration, Days, days)
TEMPORAL_GET_INT(Duration, Hours, hours)
TEMPORAL_GET_INT(Duration, Minutes, minutes)
TEMPORAL_GET_INT(Duration, Seconds, seconds)
TEMPORAL_GET_INT(Duration, Milliseconds, milliseconds)
TEMPORAL_GET_INT(Duration, Microseconds, microseconds)
TEMPORAL_GET_INT(Duration, Nanoseconds, nanoseconds)
TEMPORAL_PROTOTYPE_METHOD0(Duration, Sign)
TEMPORAL_PROTOTYPE_METHOD0(Duration, Blank)
TEMPORAL_PROTOTYPE_METHOD1(Duration, With)
TEMPORAL_PROTOTYPE_METHOD0(Duration, Negated)
TEMPORAL_PROTOTYPE_METHOD0(Duration, Abs)
TEMPORAL_PROTOTYPE_METHOD2(Duration, Add)
TEMPORAL_PROTOTYPE_METHOD2(Duration, Subtract)
TEMPORAL_PROTOTYPE_METHOD1(Duration, Round)
TEMPORAL_PROTOTYPE_METHOD1(Duration, Total)

// Instant
TEMPORAL_CONSTRUCTOR1(Instant)
TEMPORAL_METHOD1(Instant, FromEpochSeconds)
TEMPORAL_METHOD1(Instant, FromEpochMilliseconds)
TEMPORAL_METHOD1(Instant, FromEpochMicroseconds)
TEMPORAL_METHOD1(Instant, FromEpochNanoseconds)
TEMPORAL_GET_AFTER_DIVID(Instant, EpochSeconds, nanoseconds, 1000000000)
TEMPORAL_GET_AFTER_DIVID(Instant, EpochMilliseconds, nanoseconds, 1000000)
TEMPORAL_GET_AFTER_DIVID(Instant, EpochMicroseconds, nanoseconds, 1000)
TEMPORAL_GET(Instant, EpochNanoseconds, nanoseconds)
TEMPORAL_PROTOTYPE_METHOD1(Instant, Add)
TEMPORAL_PROTOTYPE_METHOD1(Instant, Subtract)
TEMPORAL_PROTOTYPE_METHOD2(Instant, Until)
TEMPORAL_PROTOTYPE_METHOD2(Instant, Since)
TEMPORAL_PROTOTYPE_METHOD1(Instant, Round)
TEMPORAL_PROTOTYPE_METHOD1(Instant, Equals)

TEMPORAL_FROM2(PlainDate)
TEMPORAL_FROM2(PlainTime)
TEMPORAL_FROM2(PlainDateTime)
TEMPORAL_FROM2(ZonedDateTime)
TEMPORAL_FROM1(Duration)
TEMPORAL_FROM1(Instant)
TEMPORAL_FROM2(PlainYearMonth)
TEMPORAL_FROM2(PlainMonthDay)
TEMPORAL_FROM1(TimeZone)
TEMPORAL_FROM1(Calendar)

TEMPORAL_COMPARE2(PlainDate)
TEMPORAL_COMPARE2(PlainTime)
TEMPORAL_COMPARE2(PlainDateTime)
TEMPORAL_COMPARE2(ZonedDateTime)
// Temporal.Duration.compare has 3 args
TEMPORAL_COMPARE3(Duration)
TEMPORAL_COMPARE2(Instant)
TEMPORAL_COMPARE2(PlainYearMonth)
// There are no compare for PlainMonthDay
// See https://github.com/tc39/proposal-temporal/issues/1547

// Temporal.*.prototype.toString
TEMPORAL_PROTOTYPE_METHOD1(Duration, ToString)
TEMPORAL_PROTOTYPE_METHOD1(Instant, ToString)
TEMPORAL_PROTOTYPE_METHOD1(PlainDate, ToString)
TEMPORAL_PROTOTYPE_METHOD1(PlainDateTime, ToString)
TEMPORAL_PROTOTYPE_METHOD1(PlainYearMonth, ToString)
TEMPORAL_PROTOTYPE_METHOD1(PlainMonthDay, ToString)
TEMPORAL_PROTOTYPE_METHOD1(PlainTime, ToString)
TEMPORAL_PROTOTYPE_METHOD1(ZonedDateTime, ToString)

#ifdef V8_INTL_SUPPORT
// Temporal.*.prototype.toLocaleString
TEMPORAL_PROTOTYPE_METHOD2(Duration, ToLocaleString)
TEMPORAL_PROTOTYPE_METHOD2(Instant, ToLocaleString)
TEMPORAL_PROTOTYPE_METHOD2(PlainDate, ToLocaleString)
TEMPORAL_PROTOTYPE_METHOD2(PlainDateTime, ToLocaleString)
TEMPORAL_PROTOTYPE_METHOD2(PlainYearMonth, ToLocaleString)
TEMPORAL_PROTOTYPE_METHOD2(PlainMonthDay, ToLocaleString)
TEMPORAL_PROTOTYPE_METHOD2(PlainTime, ToLocaleString)
TEMPORAL_PROTOTYPE_METHOD2(ZonedDateTime, ToLocaleString)

// Temporal.Calendar.prototype.era/eraYear
TEMPORAL_PROTOTYPE_METHOD1(Calendar, Era)
TEMPORAL_PROTOTYPE_METHOD1(Calendar, EraYear)
// get Temporal.*.prototype.era/eraYear
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainDate, Era)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainDate, EraYear)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainDateTime, Era)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainDateTime, EraYear)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainYearMonth, Era)
TEMPORAL_GET_BY_FORWARD_CALENDAR(PlainYearMonth, EraYear)
TEMPORAL_ZONED_DATE_TIME_GET_BY_FORWARD_TIME_ZONE_AND_CALENDAR(Era)
TEMPORAL_ZONED_DATE_TIME_GET_BY_FORWARD_TIME_ZONE_AND_CALENDAR(EraYear)
#endif  // V8_INTL_SUPPORT

// Temporal.*.prototype.toJSON
TEMPORAL_PROTOTYPE_METHOD0(Duration, ToJSON)
TEMPORAL_PROTOTYPE_METHOD0(Instant, ToJSON)
TEMPORAL_PROTOTYPE_METHOD0(PlainDate, ToJSON)
TEMPORAL_PROTOTYPE_METHOD0(PlainDateTime, ToJSON)
TEMPORAL_PROTOTYPE_METHOD0(PlainYearMonth, ToJSON)
TEMPORAL_PROTOTYPE_METHOD0(PlainMonthDay, ToJSON)
TEMPORAL_PROTOTYPE_METHOD0(PlainTime, ToJSON)
TEMPORAL_PROTOTYPE_METHOD0(ZonedDateTime, ToJSON)

// Temporal.*.prototype.valueOf
TEMPORAL_VALUE_OF(PlainDate)
TEMPORAL_VALUE_OF(PlainTime)
TEMPORAL_VALUE_OF(PlainDateTime)
TEMPORAL_VALUE_OF(ZonedDateTime)
TEMPORAL_VALUE_OF(Duration)
TEMPORAL_VALUE_OF(Instant)
TEMPORAL_VALUE_OF(PlainYearMonth)
TEMPORAL_VALUE_OF(PlainMonthDay)

// Calendar
TEMPORAL_CONSTRUCTOR1(Calendar)

TEMPORAL_ID_BY_TO_STRING(Calendar)
TEMPORAL_TO_JSON_BY_TO_STRING(Calendar)
TEMPORAL_TO_STRING(Calendar)

TEMPORAL_PROTOTYPE_METHOD2(Calendar, DateFromFields)
TEMPORAL_PROTOTYPE_METHOD2(Calendar, YearMonthFromFields)
TEMPORAL_PROTOTYPE_METHOD2(Calendar, MonthDayFromFields)
TEMPORAL_PROTOTYPE_METHOD3(Calendar, DateAdd)
TEMPORAL_PROTOTYPE_METHOD3(Calendar, DateUntil)
TEMPORAL_PROTOTYPE_METHOD1(Calendar, Year)
TEMPORAL_PROTOTYPE_METHOD1(Calendar, Month)
TEMPORAL_PROTOTYPE_METHOD1(Calendar, MonthCode)
TEMPORAL_PROTOTYPE_METHOD1(Calendar, Day)
TEMPORAL_PROTOTYPE_METHOD1(Calendar, DayOfWeek)
TEMPORAL_PROTOTYPE_METHOD1(Calendar, DayOfYear)
TEMPORAL_PROTOTYPE_METHOD1(Calendar, WeekOfYear)
TEMPORAL_PROTOTYPE_METHOD1(Calendar, DaysInWeek)
TEMPORAL_PROTOTYPE_METHOD1(Calendar, DaysInMonth)
TEMPORAL_PROTOTYPE_METHOD1(Calendar, DaysInYear)
TEMPORAL_PROTOTYPE_METHOD1(Calendar, MonthsInYear)
TEMPORAL_PROTOTYPE_METHOD1(Calendar, InLeapYear)
TEMPORAL_PROTOTYPE_METHOD1(Calendar, Fields)
TEMPORAL_PROTOTYPE_METHOD2(Calendar, MergeFields)

// TimeZone
TEMPORAL_CONSTRUCTOR1(TimeZone)

TEMPORAL_ID_BY_TO_STRING(TimeZone)
TEMPORAL_TO_JSON_BY_TO_STRING(TimeZone)
TEMPORAL_TO_STRING(TimeZone)

TEMPORAL_PROTOTYPE_METHOD1(TimeZone, GetOffsetNanosecondsFor)
TEMPORAL_PROTOTYPE_METHOD1(TimeZone, GetOffsetStringFor)
TEMPORAL_PROTOTYPE_METHOD2(TimeZone, GetPlainDateTimeFor)
TEMPORAL_PROTOTYPE_METHOD2(TimeZone, GetInstantFor)
TEMPORAL_PROTOTYPE_METHOD1(TimeZone, GetPossibleInstantsFor)
TEMPORAL_PROTOTYPE_METHOD1(TimeZone, GetNextTransition)
TEMPORAL_PROTOTYPE_METHOD1(TimeZone, GetPreviousTransition)

}  // namespace internal
}  // namespace v8
