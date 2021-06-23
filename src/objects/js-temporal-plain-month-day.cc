// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-temporal-plain-month-day.h"

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-temporal-plain-month-day-inl.h"
#include "src/objects/objects-inl.h"

namespace v8 {
namespace internal {

MaybeHandle<JSTemporalPlainMonthDay>
JSTemporalPlainMonthDay::CreateTemporalMonthDay(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    int32_t iso_month, int32_t iso_day, Handle<JSTemporalCalendar> calendar,
    int32_t reference_iso_year) {
  printf(
      "CreateTemporalMonthDay TBW reference_isoYear=%d isoMonth=%d isoDay=%d "
      "calendar=???\n",
      reference_iso_year, iso_month, iso_day);

  Handle<JSReceiver> new_target_receiver = Handle<JSReceiver>::cast(new_target);
  Handle<Map> map;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, map,
      JSFunction::GetDerivedMap(isolate, target, new_target_receiver),
      JSTemporalPlainMonthDay);

  Handle<JSTemporalPlainMonthDay> plain_month_day =
      Handle<JSTemporalPlainMonthDay>::cast(
          isolate->factory()->NewFastOrSlowJSObjectFromMap(map));
  DisallowGarbageCollection no_gc;
  // ...
  return plain_month_day;
}

}  // namespace internal
}  // namespace v8
