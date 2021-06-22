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

}  // namespace internal
}  // namespace v8
