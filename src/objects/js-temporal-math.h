// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_JS_TEMPORAL_MATH_H_
#define V8_OBJECTS_JS_TEMPORAL_MATH_H_

#include "src/date/date.h"
#include "src/execution/isolate.h"
#include "src/heap/factory.h"
//#include "src/objects/js-temporal-options.h"
#include "src/objects/js-temporal-options.h"
#include "src/objects/js-temporal.h"

namespace v8 {
namespace internal {
namespace temporal {
namespace math {

Maybe<bool> DifferenceISODate(Isolate* isolate, int32_t y1, int32_t m1,
                              int32_t d1, int32_t y2, int32_t m2, int32_t d2,
                              options::Unit largest_unit, double* years,
                              double* months, double* weeks, double* days,
                              const char* method);

// #sec-temporal-regulateisodate
Maybe<bool> RegulateISODate(Isolate* isolate, int32_t* year, int32_t* month,
                            int32_t* day, options::ShowOverflow overflow);
Maybe<bool> RegulateTime(Isolate* isolate, int32_t* hour, int32_t* minute,
                         int32_t* second, int32_t* millisecond,
                         int32_t* microsecond, int32_t* nanosecond,
                         options::ShowOverflow overflow);

V8_WARN_UNUSED_RESULT MaybeHandle<BigInt> AddInstant(
    Isolate* isolate, Handle<BigInt> epoch_nanoseconds, int32_t hours,
    int32_t minutes, int32_t seconds, int32_t milliseconds,
    int32_t microseconds, int32_t nanoseconds);

// #sec-temporal-addisodate
Maybe<bool> AddISODate(Isolate* isolate, int32_t year, int32_t month,
                       int32_t day, double years, double months, double weeks,
                       double days, options::ShowOverflow overflow,
                       int32_t* out_year, int32_t* out_month, int32_t* out_day);

void BalanceISODate(Isolate* isolate, int32_t* year, int32_t* month,
                    int32_t* day);

// #sec-temporal-balanceduration
Maybe<bool> BalanceDuration(Isolate* isolate, double* days, double* hours,
                            double* minutes, double* seconds,
                            double* milliseconds, double* microseconds,
                            double* nanoseconds, options::Unit largest_unit);

// #sec-temporal-balancedurationrelative
Maybe<bool> BalanceDurationRelative(Isolate* isolate, double* years,
                                    double* months, double* weeks, double* days,
                                    options::Unit largest_unit,
                                    Handle<Object> relative_to,
                                    const char* method);

// #sec-temporal-unbalancedurationrelative
Maybe<bool> UnbalanceDurationRelative(Isolate* isolate, double* years,
                                      double* months, double* weeks,
                                      double* days, options::Unit largest_unit,
                                      Handle<Object> relative_to,
                                      const char* method);

// #sec-temporal-balanceduration
Maybe<bool> BalanceDuration(Isolate* isolate, double* days, double* hours,
                            double* minutes, double* seconds,
                            double* milliseconds, double* microseconds,
                            double* nanoseconds, options::Unit largest_unit,
                            Handle<Object> relative_to);

// #sec-temporal-adjustroundeddurationdays
Maybe<DurationRecord> AdjustRoundedDurationDays(
    Isolate* isolate, const DurationRecord& duration, double increment,
    options::Unit unit, options::RoundingMode rounding_mode,
    Handle<Object> relative_to);

Maybe<DurationRecord> DifferenceISODateTime(
    Isolate* isolate, double y1, double mon1, double d1, double h1, double min1,
    double s1, double ms1, double mus1, double ns1, double y2, double mon2,
    double d2, double h2, double min2, double s2, double ms2, double mus2,
    double ns2, Handle<JSReceiver> calendar, options::Unit largest_unit,
    Handle<Object> relative_to);

// #sec-temporal-adddatetime
Maybe<DateTimeRecordCommon> AddDateTime(
    Isolate* isolate, int32_t year, int32_t month, int32_t day, int32_t hour,
    int32_t minute, int32_t second, int32_t millisecond, int32_t microsecond,
    int32_t nanosecond, Handle<JSReceiver> calendar, const DurationRecord& dur,
    Handle<JSReceiver> options);

Maybe<DurationRecord> AddDuration(Isolate* isolate, const DurationRecord& dur1,
                                  const DurationRecord& dur2,
                                  Handle<Object> relative_to);

// #sec-temporal-addzoneddatetime
V8_WARN_UNUSED_RESULT MaybeHandle<BigInt> AddZonedDateTime(
    Isolate* isolate, Handle<BigInt> eopch_nanoseconds,
    Handle<JSReceiver> time_zone, Handle<JSReceiver> calendar,
    const DurationRecord& duration);

V8_WARN_UNUSED_RESULT MaybeHandle<BigInt> AddZonedDateTime(
    Isolate* isolate, Handle<BigInt> eopch_nanoseconds,
    Handle<JSReceiver> time_zone, Handle<JSReceiver> calendar,
    const DurationRecord& duration, Handle<JSReceiver> options);

// #sec-temporal-differenceinstant
V8_WARN_UNUSED_RESULT MaybeHandle<BigInt> DifferenceInstant(
    Isolate* isolate, Handle<BigInt> ns1, Handle<BigInt> ns2, double increment,
    options::Unit unit, options::RoundingMode rounding_mode);

// #sec-temporal-differencezoneddatetime
Maybe<DurationRecord> DifferenceZonedDateTime(
    Isolate* isolate, Handle<BigInt> ns1, Handle<BigInt> ns2,
    Handle<JSReceiver> time_zone, Handle<JSReceiver> calendar,
    options::Unit largest_unit, Handle<Object> options);

// #sec-temporal-isvalidepochnanoseconds
bool IsValidEpochNanoseconds(Isolate* isolate,
                             Handle<BigInt> epoch_nanoseconds);

// #sec-temporal-nanosecondstodays
Maybe<bool> NanosecondsToDays(Isolate* isolate, Handle<BigInt> nanoseconds,
                              Handle<Object> relative_to_obj,
                              double* result_days, double* resultj_nanoseconds,
                              double* result_day_length);

// #sec-temporal-roundtemporalinstant
V8_WARN_UNUSED_RESULT MaybeHandle<BigInt> RoundTemporalInstant(
    Isolate* isolate, Handle<BigInt> ns, double increment, options::Unit unit,
    options::RoundingMode rounding_mode);

// #sec-temporal-calculateoffsetshift
Maybe<int64_t> CalculateOffsetShift(Isolate* isolate,
                                    Handle<Object> relative_to,
                                    const DurationRecord& dur);

// #sec-temporal-roundduration
Maybe<DurationRecord> RoundDuration(Isolate* isolate, const DurationRecord& dur,
                                    double increment, options::Unit unit,
                                    options::RoundingMode rounding_mode,
                                    int64_t* remainder, const char* method);

Maybe<DurationRecord> RoundDuration(Isolate* isolate, const DurationRecord& dur,
                                    double increment, options::Unit unit,
                                    options::RoundingMode rounding_mode,
                                    Handle<Object> relative_to,
                                    int64_t* remainder, const char* method);

// #sec-temporal-roundnumbertoincrement
double RoundNumberToIncrement(Isolate* isolate, double x, double increment,
                              options::RoundingMode rounding_mode);

Handle<BigInt> RoundNumberToIncrement(Isolate* isolate, Handle<BigInt> x,
                                      double increment,
                                      options::RoundingMode rounding_mode);

// #sec-temporal-roundtime
DateTimeRecordCommon RoundTime(Isolate* isolate, int32_t hour, int32_t minute,
                               int32_t second, int32_t millisecond,
                               int32_t microsecond, int32_t nanosecond,
                               double increment, options::Unit unit,
                               options::RoundingMode rounding_mode,
                               double day_length_ns);
DateTimeRecordCommon RoundTime(Isolate* isolate, int32_t hour, int32_t minute,
                               int32_t second, int32_t millisecond,
                               int32_t microsecond, int32_t nanosecond,
                               double increment, options::Unit unit,
                               options::RoundingMode rounding_mode);
// #sec-temporal-roundisodatetime
DateTimeRecordCommon RoundISODateTime(
    Isolate* isolate, int32_t year, int32_t month, int32_t day, int32_t hour,
    int32_t minute, int32_t second, int32_t millisecond, int32_t microsecond,
    int32_t nanosecond, double increment, options::Unit unit,
    options::RoundingMode rounding_mode, double day_length_ns);
DateTimeRecordCommon RoundISODateTime(Isolate* isolate, int32_t year,
                                      int32_t month, int32_t day, int32_t hour,
                                      int32_t minute, int32_t second,
                                      int32_t millisecond, int32_t microsecond,
                                      int32_t nanosecond, double increment,
                                      options::Unit unit,
                                      options::RoundingMode rounding_mode);

V8_WARN_UNUSED_RESULT
MaybeHandle<BigInt> InterpretISODateTimeOffset(
    Isolate* isolate, double year, double month, double day, double hour,
    double minute, double second, double millisecond, double microjsecond,
    double nanosecond, int64_t offset_ns, bool offset_ns_is_null,
    Handle<JSReceiver> time_zone, options::Disambiguation disambiguation,
    options::Offset offset, const char* method);

V8_WARN_UNUSED_RESULT
MaybeHandle<BigInt> GetEpochFromISOParts(Isolate* isolate, int32_t year,
                                         int32_t month, int32_t day,
                                         int32_t hour, int32_t minute,
                                         int32_t second, int32_t millisecond,
                                         int32_t microsecond,
                                         int32_t nanosecond);

}  // namespace math
}  // namespace temporal
}  // namespace internal
}  // namespace v8
#endif  // V8_OBJECTS_JS_TEMPORAL_MATH_H_
