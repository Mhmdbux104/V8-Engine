// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-temporal-duration.h"

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-temporal-duration-inl.h"
#include "src/objects/objects-inl.h"
#include "unicode/unistr.h"

namespace v8 {
namespace internal {

// #sec-temporal-createtemporalduration
MaybeHandle<JSTemporalDuration> JSTemporalDuration::CreateTemporalDuration(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    int32_t years, int32_t months, int32_t weeks, int32_t days, int32_t hours,
    int32_t minutes, int32_t seconds, int32_t milliseconds,
    int32_t microseconds, int32_t nanoseconds) {
  printf(
      "CreateTemporalDuration TBW years=%d months=%d weeks=%d days=%d\n"
      "hours=%d minutes=%d seconds=%d\n"
      "milliseconds=%d microseconds=%d nanoseconds=%d\n",
      years, months, weeks, days, hours, minutes, seconds, milliseconds,
      microseconds, nanoseconds);

  Handle<JSReceiver> new_target_receiver = Handle<JSReceiver>::cast(new_target);
  Handle<Map> map;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, map,
      JSFunction::GetDerivedMap(isolate, target, new_target_receiver),
      JSTemporalDuration);

  Handle<JSTemporalDuration> duration = Handle<JSTemporalDuration>::cast(
      isolate->factory()->NewFastOrSlowJSObjectFromMap(map));
  DisallowGarbageCollection no_gc;
  // ...
  return duration;
}

}  // namespace internal
}  // namespace v8
