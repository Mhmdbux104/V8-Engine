// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-temporal-plain-date.h"

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-temporal-plain-date-inl.h"
#include "src/objects/objects-inl.h"

namespace v8 {
namespace internal {

// #sec-temporal-createtemporaldate
MaybeHandle<JSTemporalPlainDate> JSTemporalPlainDate::CreateTemporalDate(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    int32_t iso_year, int32_t iso_month, int32_t iso_day,
    Handle<JSTemporalCalendar> calendar) {
  printf(
      "CreateTemporalDate TBW isoYear=%d isoMonth=%d isoDay=%d calendar=???\n",
      iso_year, iso_month, iso_day);

  Handle<JSReceiver> new_target_receiver = Handle<JSReceiver>::cast(new_target);
  Handle<Map> map;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, map,
      JSFunction::GetDerivedMap(isolate, target, new_target_receiver),
      JSTemporalPlainDate);

  Handle<JSTemporalPlainDate> plain_date = Handle<JSTemporalPlainDate>::cast(
      isolate->factory()->NewFastOrSlowJSObjectFromMap(map));
  DisallowGarbageCollection no_gc;
  // ...
  return plain_date;
}

// #sec-temporal.now.plaindate
MaybeHandle<JSTemporalPlainDate> JSTemporalPlainDate::Now(
    Isolate* isolate, Handle<Object> calendar,
    Handle<Object> temporal_time_zone_like) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalPlainDate> res;
  return res;
}

// #sec-temporal.now.plaindateiso
MaybeHandle<JSTemporalPlainDate> JSTemporalPlainDate::NowISO(
    Isolate* isolate, Handle<Object> temporal_time_zone_like) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalPlainDate> res;
  return res;
}

// #sec-temporal.plaindate.from
MaybeHandle<JSTemporalPlainDate> JSTemporalPlainDate::From(
    Isolate* isolate, Handle<Object> item, Handle<Object> options) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalPlainDate> res;
  return res;
}

// #sec-temporal.plaindate.compare
MaybeHandle<Smi> JSTemporalPlainDate::Compare(Isolate* isolate,
                                              Handle<Object> one,
                                              Handle<Object> two) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<Smi> res;
  return res;
}

// #sec-temporal.plaindate.prototype.tostring
MaybeHandle<String> JSTemporalPlainDate::ToString(
    Isolate* isolate, Handle<JSTemporalPlainDate> handle,
    Handle<Object> options) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<String> res;
  return res;
}

// #sec-temporal.plaindate.prototype.tolocalestring
MaybeHandle<String> JSTemporalPlainDate::ToLocaleString(
    Isolate* isolate, Handle<JSTemporalPlainDate> handle,
    Handle<Object> locales, Handle<Object> options) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<String> res;
  return res;
}

// #sec-temporal.plaindate.prototype.tojson
MaybeHandle<String> JSTemporalPlainDate::ToJSON(
    Isolate* isolate, Handle<JSTemporalPlainDate> handle) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<String> res;
  return res;
}

}  // namespace internal
}  // namespace v8
