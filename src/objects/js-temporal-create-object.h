// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_JS_TEMPORAL_CREATE_OBJECT_H_
#define V8_OBJECTS_JS_TEMPORAL_CREATE_OBJECT_H_

#include "src/date/date.h"
#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-objects.h"
#include "src/objects/js-temporal-options.h"
#include "src/objects/objects.h"

namespace v8 {
namespace internal {
namespace temporal {
namespace creator {
// Creator
// #sec-temporal-createtemporaldate
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainDate> CreateTemporalDate(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    int32_t iso_year, int32_t iso_month, int32_t iso_day,
    Handle<JSReceiver> calendar);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainDate> CreateTemporalDate(
    Isolate* isolate, int32_t iso_year, int32_t iso_month, int32_t iso_day,
    Handle<JSReceiver> calendar);

// #sec-temporal-createtemporaldatetime
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainDateTime>
CreateTemporalDateTime(Isolate* isolate, Handle<JSFunction> target,
                       Handle<HeapObject> new_target, int32_t iso_year,
                       int32_t iso_month, int32_t iso_day, int32_t hour,
                       int32_t minute, int32_t second, int32_t millisecond,
                       int32_t microsecond, int32_t nanosecond,
                       Handle<JSReceiver> calendar);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainDateTime>
CreateTemporalDateTime(Isolate* isolate, int32_t iso_year, int32_t iso_month,
                       int32_t iso_day, int32_t hour, int32_t minute,
                       int32_t second, int32_t millisecond, int32_t microsecond,
                       int32_t nanosecond, Handle<JSReceiver> calendar);

// #sec-temporal-createtemporalmonthday
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainMonthDay>
CreateTemporalMonthDay(Isolate* isolate, Handle<JSFunction> target,
                       Handle<HeapObject> new_target, int32_t iso_month,
                       int32_t iso_day, Handle<JSReceiver> calendar,
                       int32_t reference_iso_year);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainMonthDay>
CreateTemporalMonthDay(Isolate* isolate, int32_t iso_month, int32_t iso_day,
                       Handle<JSReceiver> calendar, int32_t reference_iso_year);

// #sec-temporal-createtemporalplaintime
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainTime> CreateTemporalTime(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    int32_t hour, int32_t minute, int32_t second, int32_t millisecond,
    int32_t microsecond, int32_t nanosecond);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainTime> CreateTemporalTime(
    Isolate* isolate, int32_t hour, int32_t minute, int32_t second,
    int32_t millisecond, int32_t microsecond, int32_t nanosecond);

// #sec-temporal-createtemporalyearmonth
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainYearMonth>
CreateTemporalYearMonth(Isolate* isolate, Handle<JSFunction> target,
                        Handle<HeapObject> new_target, int32_t iso_year,
                        int32_t iso_month, Handle<JSReceiver> calendar,
                        int32_t reference_iso_day);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainYearMonth>
CreateTemporalYearMonth(Isolate* isolate, int32_t iso_year, int32_t iso_month,
                        Handle<JSReceiver> calendar, int32_t reference_iso_day);

// #sec-temporal-createtemporalzoneddatetime
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalZonedDateTime>
CreateTemporalZonedDateTime(Isolate* isolate, Handle<JSFunction> target,
                            Handle<HeapObject> new_target,
                            Handle<BigInt> epoch_nanoseconds,
                            Handle<JSReceiver> time_zone,
                            Handle<JSReceiver> calendar);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalZonedDateTime>
CreateTemporalZonedDateTime(Isolate* isolate, Handle<BigInt> epoch_nanoseconds,
                            Handle<JSReceiver> time_zone,
                            Handle<JSReceiver> calendar);

// #sec-temporal-createtemporalcalendar
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalCalendar> CreateTemporalCalendar(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    Handle<String> identifier);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalCalendar> CreateTemporalCalendar(
    Isolate* isolate, Handle<String> identifier);

// #sec-temporal-createtemporalinstant
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalInstant> CreateTemporalInstant(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    Handle<BigInt> epoch_nanoseconds);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalInstant> CreateTemporalInstant(
    Isolate* isolate, Handle<BigInt> epoch_nanoseconds);

// #sec-temporal-createtemporalduration
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalDuration> CreateTemporalDuration(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    double years, double months, double weeks, double days, double hours,
    double minutes, double seconds, double milliseconds, double microseconds,
    double nanoseconds);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalDuration> CreateTemporalDuration(
    Isolate* isolate, double years, double months, double weeks, double days,
    double hours, double minutes, double seconds, double milliseconds,
    double microseconds, double nanoseconds);

// #sec-temporal-createtemporaltimezone
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalTimeZone> CreateTemporalTimeZone(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    Handle<String> identifier);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalTimeZone> CreateTemporalTimeZone(
    Isolate* isolate, const std::string& identifier);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalTimeZone> CreateTemporalTimeZone(
    Isolate* isolate, Handle<String> identifier);

// Special case for UTC, skip string checking
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalTimeZone> CreateTemporalTimeZoneUTC(
    Isolate* isolate);

// #sec-temporal-systeminstant
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalInstant> SystemInstant(
    Isolate* isolate);

// #sec-temporal-systemtimezone
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalTimeZone> SystemTimeZone(
    Isolate* isolate);

V8_WARN_UNUSED_RESULT MaybeHandle<BigInt> SystemUTCEpochNanoseconds(
    Isolate* isolate);

// #sec-temporal-builtintimezonegetplaindatetimefor
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainDateTime>
BuiltinTimeZoneGetPlainDateTimeFor(Isolate* isolate,
                                   Handle<JSReceiver> time_zone,
                                   Handle<JSTemporalInstant> instant,
                                   Handle<JSReceiver> calendar);

// #sec-temporal-builtintimezonegetinstantfor
V8_WARN_UNUSED_RESULT
MaybeHandle<JSTemporalInstant> BuiltinTimeZoneGetInstantFor(
    Isolate* isolate, Handle<JSReceiver> time_zone,
    Handle<JSTemporalPlainDateTime> date_time,
    options::Disambiguation disambiguation);

// #sec-temporal-builtintimezonegetoffsetstringfor
V8_WARN_UNUSED_RESULT MaybeHandle<String> BuiltinTimeZoneGetOffsetStringFor(
    Isolate* isolate, Handle<JSReceiver> time_zone,
    Handle<JSTemporalInstant> instant);

}  // namespace creator
}  // namespace temporal
}  // namespace internal
}  // namespace v8
#endif  // V8_OBJECTS_JS_TEMPORAL_CREATE_OBJECT_H_
