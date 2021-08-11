// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_JS_TEMPORAL_MATH_H_
#define V8_OBJECTS_JS_TEMPORAL_MATH_H_

#include "src/date/date.h"
#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-temporal-options.h"
#include "src/objects/js-temporal.h"

namespace v8 {
namespace internal {
namespace temporal {
namespace math {

Maybe<bool> DifferenceISODate(Isolate* isolate, int32_t y1, int32_t m1,
                              int32_t d1, int32_t y2, int32_t m2, int32_t d2,
                              options::Unit largest_unit, int32_t* out_years,
                              int32_t* out_months, int32_t* out_weeks,
                              int32_t* out_days, const char* service);

// #sec-temporal-regulateisodate
Maybe<bool> RegulateISODate(Isolate* isolate, int32_t* year, int32_t* month,
                            int32_t* day, options::ShowOverflow overflow);
Maybe<bool> RegulateTime(Isolate* isolate, int32_t* hour, int32_t* minute,
                         int32_t* second, int32_t* millisecond,
                         int32_t* microsecond, int32_t* nanosecond,
                         options::ShowOverflow overflow);

// #sec-temporal-addisodate
Maybe<bool> AddISODate(Isolate* isolate, int32_t year, int32_t month,
                       int32_t day, int32_t years, int32_t months,
                       int32_t weeks, int32_t days,
                       options::ShowOverflow overflow, int32_t* out_year,
                       int32_t* out_month, int32_t* out_day);

void BalanceISODate(Isolate* isolate, int32_t* year, int32_t* month,
                    int32_t* day);

// #sec-temporal-adddatetime
Maybe<DurationRecord> AddDateTime(
    Isolate* isolate, int32_t year, int32_t month, int32_t day, int32_t hour,
    int32_t minute, int32_t second, int32_t millisecond, int32_t microsecond,
    int32_t nanosecond, Handle<JSReceiver> calendar, int32_t years,
    int32_t months, int32_t weeks, int32_t days, int32_t hours, int32_t minutes,
    int32_t seconds, int32_t milliseconds, int32_t microseconds,
    int32_t nanoseconds, Handle<JSReceiver> options);

}  // namespace math
}  // namespace temporal
}  // namespace internal
}  // namespace v8
#endif  // V8_OBJECTS_JS_TEMPORAL_MATH_H_
