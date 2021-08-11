// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_JS_TEMPORAL_TO_OBJECT_H_
#define V8_OBJECTS_JS_TEMPORAL_TO_OBJECT_H_

#include "src/date/date.h"
#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-objects.h"
#include "src/objects/js-temporal-options.h"
#include "src/objects/objects.h"

namespace v8 {
namespace internal {
namespace temporal {
namespace converter {
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainDate> ToTemporalDate(
    Isolate* isolate, Handle<Object> item, Handle<JSReceiver> options);
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainDate> ToTemporalDate(
    Isolate* isolate, Handle<Object> item);
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainDateTime> ToTemporalDateTime(
    Isolate* isolate, Handle<Object> item, Handle<JSReceiver> options);
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainDateTime> ToTemporalDateTime(
    Isolate* isolate, Handle<Object> item);
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainTime> ToTemporalTime(
    Isolate* isolate, Handle<Object> item, options::ShowOverflow overflow);
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainMonthDay> ToTemporalMonthDay(
    Isolate* isolate, Handle<Object> item, Handle<JSReceiver> options);
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainMonthDay> ToTemporalMonthDay(
    Isolate* isolate, Handle<Object> item);
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainYearMonth> ToTemporalYearMonth(
    Isolate* isolate, Handle<Object> item, Handle<JSReceiver> options);
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainYearMonth> ToTemporalYearMonth(
    Isolate* isolate, Handle<Object> item);
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalZonedDateTime>
ToTemporalZonedDateTime(Isolate* isolate, Handle<Object> item,
                        Handle<JSReceiver> options);
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalZonedDateTime>
ToTemporalZonedDateTime(Isolate* isolate, Handle<Object> item);

V8_WARN_UNUSED_RESULT MaybeHandle<JSReceiver> ToTemporalCalendar(
    Isolate* isolate, Handle<Object> item);
V8_WARN_UNUSED_RESULT MaybeHandle<JSReceiver> ToTemporalCalendarWithISODefault(
    Isolate* isolate, Handle<Object> item);
V8_WARN_UNUSED_RESULT MaybeHandle<JSReceiver> ToTemporalCalendarWithISODefault(
    Isolate* isolate, const std::string& id);
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalInstant> ToTemporalInstant(
    Isolate* isolate, Handle<Object> item);
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalDuration> ToTemporalDuration(
    Isolate* isolate, Handle<Object> item);
V8_WARN_UNUSED_RESULT MaybeHandle<JSReceiver> ToTemporalTimeZone(
    Isolate* isolate, Handle<Object> item);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainDateTime> SystemDateTime(
    Isolate* isolate, Handle<Object> temporal_time_zone_like,
    Handle<Object> calendar_like);
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalZonedDateTime> SystemZonedDateTime(
    Isolate* isolate, Handle<Object> temporal_time_zone_like,
    Handle<Object> calendar_like);

// #sec-temporal-compareepochnanoseconds
V8_WARN_UNUSED_RESULT MaybeHandle<Smi> CompareEpochNanoseconds(
    Isolate* isolate, Handle<BigInt> one, Handle<BigInt> two);

}  // namespace converter
}  // namespace temporal
}  // namespace internal
}  // namespace v8
#endif  // V8_OBJECTS_JS_TEMPORAL_TO_OBJECT_H_
