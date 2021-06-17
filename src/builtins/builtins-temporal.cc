// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-utils-inl.h"
#include "src/builtins/builtins.h"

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
TBW(TemporalNowInstance, "Temporal.now.instance")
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
TBW(TemporalInstanceConstructor, "Temporal.Instance")
TBW(TemporalPlainYearMonthConstructor, "Temporal.PlainYearMonth")
TBW(TemporalPlainMonthDayConstructor, "Temporal.PlainMonthDay")
TBW(TemporalTimeZoneConstructor, "Temporal.TimeZone")
TBW(TemporalCalendarConstructor, "Temporal.Calendar")

}  // namespace internal
}  // namespace v8
