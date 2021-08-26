// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_JS_TEMPORAL_TO_STRING_H_
#define V8_OBJECTS_JS_TEMPORAL_TO_STRING_H_

#include "src/date/date.h"
#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-objects.h"
#include "src/objects/js-temporal-options.h"
#include "src/objects/js-temporal.h"
#include "src/objects/objects.h"

namespace v8 {
namespace internal {

namespace temporal {
namespace writer {

V8_WARN_UNUSED_RESULT MaybeHandle<String> TemporalDurationToString(
    Isolate* isolate, const DurationRecord& dur, options::Precision precision);

V8_WARN_UNUSED_RESULT MaybeHandle<String> TemporalDateToString(
    Isolate* isolate, int32_t iso_year, int32_t iso_month, int32_t iso_day,
    Handle<JSReceiver> calendar, options::ShowCalendar show_calendar);

V8_WARN_UNUSED_RESULT MaybeHandle<String> TemporalTimeToString(
    Isolate* isolate, int32_t hour, int32_t minute, int32_t second,
    int32_t millisecond, int32_t microsecond, int32_t nanosecond,
    options::Precision precision);

V8_WARN_UNUSED_RESULT MaybeHandle<String> TemporalDateTimeToString(
    Isolate* isolate, int32_t iso_year, int32_t iso_month, int32_t iso_day,
    int32_t hour, int32_t minute, int32_t second, int32_t millisecond,
    int32_t microsecond, int32_t nanosecond, Handle<JSReceiver> calendar,
    options::Precision precision, options::ShowCalendar show_calendar);

V8_WARN_UNUSED_RESULT Maybe<std::string> TemporalDateTimeToStdString(
    Isolate* isolate, int32_t iso_year, int32_t iso_month, int32_t iso_day,
    int32_t hour, int32_t minute, int32_t second, int32_t millisecond,
    int32_t microsecond, int32_t nanosecond, Handle<JSReceiver> calendar,
    options::Precision precision, options::ShowCalendar show_calendar);

V8_WARN_UNUSED_RESULT MaybeHandle<String> TemporalYearMonthToString(
    Isolate* isolate, int32_t iso_year, int32_t iso_month, int32_t iso_day,
    Handle<JSReceiver> calendar, options::ShowCalendar show_calendar);

V8_WARN_UNUSED_RESULT MaybeHandle<String> TemporalMonthDayToString(
    Isolate* isolate, int32_t iso_year, int32_t iso_month, int32_t iso_day,
    Handle<JSReceiver> calendar, options::ShowCalendar show_calendar);

// #sec-temporal-temporalzoneddatetimetostring
Maybe<std::string> TemporalZonedDateTimeToStdString(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time,
    options::Precision precision, options::ShowCalendar show_calendar,
    options::ShowTimeZone show_time_zone, options::ShowOffset show_offset,
    double increment, options::Unit unit, options::RoundingMode rounding_mode);

// #sec-temporal-temporalzoneddatetimetostring
V8_WARN_UNUSED_RESULT MaybeHandle<String> TemporalZonedDateTimeToString(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time,
    options::Precision precision, options::ShowCalendar show_calendar,
    options::ShowTimeZone show_time_zone, options::ShowOffset show_offset,
    double increment, options::Unit unit, options::RoundingMode rounding_mode);

// #sec-temporal-temporalzoneddatetimetostring
V8_WARN_UNUSED_RESULT MaybeHandle<String> TemporalZonedDateTimeToString(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time,
    options::Precision precision, options::ShowCalendar show_calendar,
    options::ShowTimeZone show_time_zone, options::ShowOffset show_offset);

V8_WARN_UNUSED_RESULT MaybeHandle<String> TemporalInstantToString(
    Isolate* isolate, Handle<JSTemporalInstant> handle,
    Handle<Object> time_zone, options::Precision precision);

std::string FormatTimeZoneOffsetString(int64_t offset_nanoseconds);

// #sec-temporal-builtintimezonegetoffsetstringfor
V8_WARN_UNUSED_RESULT MaybeHandle<String> BuiltinTimeZoneGetOffsetStringFor(
    Isolate* isolate, Handle<JSReceiver> time_zone,
    Handle<JSTemporalInstant> instant);

Maybe<std::string> BuiltinTimeZoneGetOffsetStdStringFor(
    Isolate* isolate, Handle<JSReceiver> time_zone,
    Handle<JSTemporalInstant> instant);

}  // namespace writer
}  // namespace temporal
}  // namespace internal
}  // namespace v8
#endif  // V8_OBJECTS_JS_TEMPORAL_TO_STRING_H_
