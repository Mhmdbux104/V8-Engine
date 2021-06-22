// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_JS_TEMPORAL_PLAIN_YEAR_MONTH_H_
#define V8_OBJECTS_JS_TEMPORAL_PLAIN_YEAR_MONTH_H_

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/objects.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

#include "torque-generated/src/objects/js-temporal-plain-year-month-tq.inc"

class JSTemporalPlainYearMonth
    : public TorqueGeneratedJSTemporalPlainYearMonth<JSTemporalPlainYearMonth,
                                                     JSObject> {
 public:
  // Abstract Operations

  // #sec-temporal-createtemporalyearmonth
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalPlainYearMonth>
  CreateTemporalYearMonth(Isolate* isolate, Handle<JSFunction> target,
                          Handle<HeapObject> new_target, int32_t iso_year,
                          int32_t iso_month,
                          Handle<JSTemporalCalendar> calendar,
                          int32_t reference_iso_day);

  DECL_PRINTER(JSTemporalPlainYearMonth)

  TQ_OBJECT_CONSTRUCTORS(JSTemporalPlainYearMonth)
};

}  // namespace internal
}  // namespace v8
#include "src/objects/object-macros-undef.h"
#endif  // V8_OBJECTS_JS_TEMPORAL_PLAIN_YEAR_MONTH_H_
