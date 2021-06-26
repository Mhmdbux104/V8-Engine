// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-temporal-plain-year-month.h"

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-temporal-plain-year-month-inl.h"
#include "src/objects/objects-inl.h"

namespace v8 {
namespace internal {

// #sec-temporal-createtemporalyearmonth
MaybeHandle<JSTemporalPlainYearMonth>
JSTemporalPlainYearMonth::CreateTemporalYearMonth(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    int32_t iso_year, int32_t iso_month, Handle<JSTemporalCalendar> calendar,
    int32_t reference_iso_day) {
  printf(
      "CreateTemporalYearMonth TBW isoYear=%d isoMonth=%d referenceIsoDay=%d "
      "calendar=???\n",
      iso_year, iso_month, reference_iso_day);

  Handle<JSReceiver> new_target_receiver = Handle<JSReceiver>::cast(new_target);
  Handle<Map> map;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, map,
      JSFunction::GetDerivedMap(isolate, target, new_target_receiver),
      JSTemporalPlainYearMonth);

  Handle<JSTemporalPlainYearMonth> plain_year_month =
      Handle<JSTemporalPlainYearMonth>::cast(
          isolate->factory()->NewFastOrSlowJSObjectFromMap(map));
  DisallowGarbageCollection no_gc;
  // ...
  return plain_year_month;
}

MaybeHandle<JSTemporalPlainYearMonth> JSTemporalPlainYearMonth::Constructor(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    Handle<Object> iso_year, Handle<Object> iso_month,
    Handle<Object> calendar_like, Handle<Object> reference_iso_day){
    TEMPORAL_UNIMPLEMENTED(JSTemporalPlainYearMonth)}

// #sec-temporal.plainyearmonth.from
MaybeHandle<JSTemporalPlainYearMonth> JSTemporalPlainYearMonth::From(
    Isolate* isolate, Handle<Object> item,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalPlainYearMonth)}

// #sec-temporal.plainyearmonth.compare
MaybeHandle<Smi> JSTemporalPlainYearMonth::Compare(Isolate* isolate,
                                                   Handle<Object> one,
                                                   Handle<Object> two){
    TEMPORAL_UNIMPLEMENTED(Smi)}

// #sec-temporal.plainyearmonth.prototype.with
MaybeHandle<JSTemporalPlainYearMonth> JSTemporalPlainYearMonth::With(
    Isolate* isolate, Handle<JSTemporalPlainYearMonth> handle,
    Handle<Object> temporal_year_month_like,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalPlainYearMonth)}

// #sec-temporal.plainyearmonth.prototype.add
MaybeHandle<JSTemporalPlainYearMonth> JSTemporalPlainYearMonth::Add(
    Isolate* isolate, Handle<JSTemporalPlainYearMonth> handle,
    Handle<Object> temporal_duration_like,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalPlainYearMonth)}

// #sec-temporal.plainyearmonth.prototype.subtract
MaybeHandle<JSTemporalPlainYearMonth> JSTemporalPlainYearMonth::Subtract(
    Isolate* isolate, Handle<JSTemporalPlainYearMonth> handle,
    Handle<Object> temporal_duration_like,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalPlainYearMonth)}

// #sec-temporal.plainyearmonth.prototype.until
MaybeHandle<JSTemporalDuration> JSTemporalPlainYearMonth::Until(
    Isolate* isolate, Handle<JSTemporalPlainYearMonth> handle,
    Handle<Object> other,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalDuration)}

// #sec-temporal.plainyearmonth.prototype.since
MaybeHandle<JSTemporalDuration> JSTemporalPlainYearMonth::Since(
    Isolate* isolate, Handle<JSTemporalPlainYearMonth> handle,
    Handle<Object> other,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalDuration)}

// #sec-temporal.plainyearmonth.prototype.equals
MaybeHandle<Smi> JSTemporalPlainYearMonth::Equals(
    Isolate* isolate, Handle<JSTemporalPlainYearMonth> handle,
    Handle<Object> other){TEMPORAL_UNIMPLEMENTED(Smi)}

// #sec-temporal.plainyearmonth.prototype.tostring
MaybeHandle<String> JSTemporalPlainYearMonth::ToString(
    Isolate* isolate, Handle<JSTemporalPlainYearMonth> handle,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(String)}

// #sec-temporal.plainyearmonth.prototype.tolocalestring
MaybeHandle<String> JSTemporalPlainYearMonth::ToLocaleString(
    Isolate* isolate, Handle<JSTemporalPlainYearMonth> handle,
    Handle<Object> locales,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(String)}

// #sec-temporal.plainyearmonth.prototype.tojson
MaybeHandle<String> JSTemporalPlainYearMonth::ToJSON(
    Isolate* isolate, Handle<JSTemporalPlainYearMonth> handle) {
  TEMPORAL_UNIMPLEMENTED(String)
}

}  // namespace internal
}  // namespace v8
