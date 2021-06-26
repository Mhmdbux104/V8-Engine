// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-temporal-zoned-date-time.h"

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-temporal-zoned-date-time-inl.h"
#include "src/objects/js-temporal.h"
#include "src/objects/objects-inl.h"

namespace v8 {
namespace internal {
// #sec-temporal.now.zoneddatetime
MaybeHandle<JSTemporalZonedDateTime> JSTemporalZonedDateTime::Now(
    Isolate* isolate, Handle<Object> calendar,
    Handle<Object> temporal_time_zone_like){
    TEMPORAL_UNIMPLEMENTED(JSTemporalZonedDateTime)}

// #sec-temporal.now.zoneddatetimeiso
MaybeHandle<JSTemporalZonedDateTime> JSTemporalZonedDateTime::NowISO(
    Isolate* isolate, Handle<Object> temporal_time_zone_like){
    TEMPORAL_UNIMPLEMENTED(JSTemporalZonedDateTime)}

// #sec-temporal.zoneddatetime.from
MaybeHandle<JSTemporalZonedDateTime> JSTemporalZonedDateTime::From(
    Isolate* isolate, Handle<Object> item,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalZonedDateTime)}

// #sec-temporal.zoneddatetime.compare
MaybeHandle<Smi> JSTemporalZonedDateTime::Compare(Isolate* isolate,
                                                  Handle<Object> one,
                                                  Handle<Object> two){
    TEMPORAL_UNIMPLEMENTED(Smi)}

// #sec-temporal.zoneddatetime.prototype.tostring
MaybeHandle<String> JSTemporalZonedDateTime::ToString(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> handle,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(String)}

// #sec-temporal.zoneddatetime.prototype.tolocalestring
MaybeHandle<String> JSTemporalZonedDateTime::ToLocaleString(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> handle,
    Handle<Object> locales,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(String)}

// #sec-temporal.zoneddatetime.prototype.tojson
MaybeHandle<String> JSTemporalZonedDateTime::ToJSON(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> handle) {
  TEMPORAL_UNIMPLEMENTED(String)
}

}  // namespace internal
}  // namespace v8
