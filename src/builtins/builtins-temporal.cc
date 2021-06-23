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

TBW(TemporalPlainDateConstructor, "Temporal.PlainDate")
TBW(TemporalPlainTimeConstructor, "Temporal.PlainTime")
TBW(TemporalPlainDateTimeConstructor, "Temporal.PlainDateTime")
TBW(TemporalZonedDateTimeConstructor, "Temporal.ZonedDateTime")
TBW(TemporalDurationConstructor, "Temporal.Duration")
TBW(TemporalInstantConstructor, "Temporal.Instant")
TBW(TemporalPlainYearMonthConstructor, "Temporal.PlainYearMonth")
TBW(TemporalPlainMonthDayConstructor, "Temporal.PlainMonthDay")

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

#define TEMPORAL_METHOD1(T, METHOD)                                            \
  BUILTIN(Temporal##T##Prototype##METHOD) {                                    \
    HandleScope scope(isolate);                                                \
    const char* method = "Temporal." #T ".prototype." #METHOD;                 \
    CHECK_RECEIVER(JSTemporal##T, obj, method);                                \
    RETURN_RESULT_OR_FAILURE(                                                  \
        isolate,                                                               \
        JSTemporal##T ::METHOD(isolate, obj, args.atOrUndefined(isolate, 1))); \
  }

#define TEMPORAL_METHOD2(T, METHOD)                                          \
  BUILTIN(Temporal##T##Prototype##METHOD) {                                  \
    HandleScope scope(isolate);                                              \
    const char* method = "Temporal." #T ".prototype." #METHOD;               \
    CHECK_RECEIVER(JSTemporal##T, obj, method);                              \
    RETURN_RESULT_OR_FAILURE(                                                \
        isolate,                                                             \
        JSTemporal##T ::METHOD(isolate, obj, args.atOrUndefined(isolate, 1), \
                               args.atOrUndefined(isolate, 2)));             \
  }

#define TEMPORAL_METHOD3(T, METHOD)                                          \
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

TBW(TemporalCalendarFrom, "Temporal.Calendar.from")

TEMPORAL_ID_BY_TO_STRING(Calendar)
TEMPORAL_TO_JSON_BY_TO_STRING(Calendar)
TEMPORAL_TO_STRING(Calendar)

TEMPORAL_METHOD2(Calendar, DateFromFields)
TEMPORAL_METHOD2(Calendar, YearMonthFromFields)
TEMPORAL_METHOD2(Calendar, MonthDayFromFields)
TEMPORAL_METHOD3(Calendar, DateAdd)
TEMPORAL_METHOD3(Calendar, DateUntil)
TEMPORAL_METHOD1(Calendar, Year)
TEMPORAL_METHOD1(Calendar, Month)
TEMPORAL_METHOD1(Calendar, MonthCode)
TEMPORAL_METHOD1(Calendar, Day)
TEMPORAL_METHOD1(Calendar, DayOfWeek)
TEMPORAL_METHOD1(Calendar, DayOfYear)
TEMPORAL_METHOD1(Calendar, WeekOfYear)
TEMPORAL_METHOD1(Calendar, DaysInWeek)
TEMPORAL_METHOD1(Calendar, DaysInMonth)
TEMPORAL_METHOD1(Calendar, DaysInYear)
TEMPORAL_METHOD1(Calendar, MonthsInYear)
TEMPORAL_METHOD1(Calendar, IsLeapYear)
TEMPORAL_METHOD1(Calendar, Fields)
TEMPORAL_METHOD2(Calendar, MergeFields)

// TimeZone
TEMPORAL_CONSTRUCTOR1(TimeZone)

TBW(TemporalTimeZoneFrom, "Temporal.TimeZone.from")

TEMPORAL_ID_BY_TO_STRING(TimeZone)
TEMPORAL_TO_JSON_BY_TO_STRING(TimeZone)
TEMPORAL_TO_STRING(TimeZone)

TEMPORAL_METHOD1(TimeZone, GetOffsetNanosecondsFor)
TEMPORAL_METHOD1(TimeZone, GetOffsetStringFor)
TEMPORAL_METHOD2(TimeZone, GetPlainDateTimeFor)
TEMPORAL_METHOD2(TimeZone, GetInstantFor)
TEMPORAL_METHOD1(TimeZone, GetPossibleInstantsFor)
TEMPORAL_METHOD1(TimeZone, GetNextTransition)
TEMPORAL_METHOD1(TimeZone, GetPreviousTransition)

}  // namespace internal
}  // namespace v8
