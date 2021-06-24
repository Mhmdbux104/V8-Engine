// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-temporal-plain-time.h"

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-temporal-plain-time-inl.h"
#include "src/objects/objects-inl.h"

namespace v8 {
namespace internal {

// #sec-temporal.now.plaintimeiso
MaybeHandle<JSTemporalPlainTime> JSTemporalPlainTime::NowISO(
    Isolate* isolate, Handle<Object> temporal_time_zone_like) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalPlainTime> res;
  return res;
}

// #sec-temporal-plaintime-constructor
MaybeHandle<JSTemporalPlainTime> JSTemporalPlainTime::Constructor(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    Handle<Object> hour, Handle<Object> minute, Handle<Object> second,
    Handle<Object> millisecond, Handle<Object> microsecond,
    Handle<Object> nanosecond) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalPlainTime> res;
  return res;
}

// #sec-temporal.plaintime.from
MaybeHandle<JSTemporalPlainTime> JSTemporalPlainTime::From(
    Isolate* isolate, Handle<Object> item, Handle<Object> options) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalPlainTime> res;
  return res;
}

// #sec-temporal.plaintime.compare
MaybeHandle<Smi> JSTemporalPlainTime::Compare(Isolate* isolate,
                                              Handle<Object> one,
                                              Handle<Object> two) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<Smi> res;
  return res;
}

// #sec-temporal.plaintime.prototype.add
MaybeHandle<JSTemporalPlainTime> JSTemporalPlainTime::Add(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle,
    Handle<Object> temporal_duration_like) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalPlainTime> res;
  return res;
}

// #sec-temporal.plaintime.prototype.subtract
MaybeHandle<JSTemporalPlainTime> JSTemporalPlainTime::Subtract(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle,
    Handle<Object> temporal_duration_like) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalPlainTime> res;
  return res;
}

// #sec-temporal.plaintime.prototype.with
MaybeHandle<JSTemporalPlainTime> JSTemporalPlainTime::With(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle,
    Handle<Object> temporal_time_like, Handle<Object> options) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalPlainTime> res;
  return res;
}

// #sec-temporal.plaintime.prototype.until
MaybeHandle<JSTemporalDuration> JSTemporalPlainTime::Until(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle, Handle<Object> other,
    Handle<Object> options) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalDuration> res;
  return res;
}

// #sec-temporal.plaintime.prototype.since
MaybeHandle<JSTemporalDuration> JSTemporalPlainTime::Since(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle, Handle<Object> other,
    Handle<Object> options) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalDuration> res;
  return res;
}

// #sec-temporal.plaintime.prototype.round
MaybeHandle<JSTemporalPlainTime> JSTemporalPlainTime::Round(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle,
    Handle<Object> options) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalPlainTime> res;
  return res;
}

// #sec-temporal.plaintime.prototype.equals
MaybeHandle<Oddball> JSTemporalPlainTime::Equals(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle,
    Handle<Object> other) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<Oddball> res;
  return res;
}

// #sec-temporal.plaintime.prototype.toplaindatetime
MaybeHandle<JSTemporalPlainDateTime> JSTemporalPlainTime::ToPlainDateTime(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle,
    Handle<Object> temporal_date) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalPlainDateTime> res;
  return res;
}

// #sec-temporal.plaintime.prototype.tozoneddatetime
MaybeHandle<JSTemporalZonedDateTime> JSTemporalPlainTime::ToZonedDateTime(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle, Handle<Object> item) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalZonedDateTime> res;
  return res;
}

// #sec-temporal.plaintime.prototype.getisofields
MaybeHandle<JSObject> JSTemporalPlainTime::GetISOFields(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSObject> res;
  return res;
}

// #sec-temporal.plaintime.prototype.tostring
MaybeHandle<String> JSTemporalPlainTime::ToString(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle,
    Handle<Object> options) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<String> res;
  return res;
}

// #sec-temporal.plaintime.prototype.tolocalestring
MaybeHandle<String> JSTemporalPlainTime::ToLocaleString(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle,
    Handle<Object> locales, Handle<Object> options) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<String> res;
  return res;
}

// #sec-temporal.plaintime.prototype.tojson
MaybeHandle<String> JSTemporalPlainTime::ToJSON(
    Isolate* isolate, Handle<JSTemporalPlainTime> handle) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<String> res;
  return res;
}

}  // namespace internal
}  // namespace v8
