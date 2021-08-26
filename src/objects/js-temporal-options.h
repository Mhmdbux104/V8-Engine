// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_JS_TEMPORAL_OPTIONS_H_
#define V8_OBJECTS_JS_TEMPORAL_OPTIONS_H_

#include "src/date/date.h"
#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-objects.h"
#include "src/objects/js-temporal.h"
#include "src/objects/objects.h"

namespace v8 {
namespace internal {
namespace temporal {
namespace options {
// TODO(ftang) Merged with Intl::GetOptionsObject
// #sec-getoptionsobject
V8_WARN_UNUSED_RESULT MaybeHandle<JSReceiver> GetOptionsObject(
    Isolate* isolate, Handle<Object> options, const char* service);

enum class Unit {
  kNotPresent,
  kAuto,
  kYear,
  kMonth,
  kWeek,
  kDay,
  kHour,
  kMinute,
  kSecond,
  kMillisecond,
  kMicrosecond,
  kNanosecond
};

Handle<String> UnitToString(Isolate* isolate, Unit unit);
// #sec-temporal-defaulttemporallargestunit
Unit DefaultTemporalLargestUnit(Isolate* isolate,
                                const temporal::DurationRecord& duration);

// #sec-temporal-largeroftwotemporalunits
Unit LargerOfTwoTemporalUnits(Isolate* isolate, Unit u1, Unit u2);

// #sec-temporal-tolargesttemporalunit
Maybe<Unit> ToLargestTemporalUnit(Isolate* isolate,
                                  Handle<JSReceiver> normalized_options,
                                  std::set<Unit> disallowed_units,
                                  Unit fallback, Unit auto_value,
                                  const char* method);
// #sec-temporal-tolargesttemporalunit
Maybe<Unit> ToSmallestTemporalUnit(Isolate* isolate,
                                   Handle<JSReceiver> normalized_options,
                                   std::set<Unit> disallowed_units,
                                   Unit fallback, const char* method);
// #sec-temporal-tolargesttemporalunit
Maybe<Unit> ToTemporalDurationTotalUnit(Isolate* isolate,
                                        Handle<JSReceiver> normalized_options,
                                        const char* method);
// #sec-temporal-validatetemporalunitrange
Maybe<bool> ValidateTemporalUnitRange(Isolate* isolate, Unit largest_unit,
                                      Unit smallest_unit, const char* method);

// #sec-temporal-maximumtemporaldurationroundingincrement
Maybe<bool> MaximumTemporalDurationRoundingIncrement(Isolate* isolate,
                                                     Unit unit,
                                                     double* maximum);

enum class Precision { k0, k1, k2, k3, k4, k5, k6, k7, k8, k9, kAuto, kMinute };

// #sec-temporal-toshowcalendaroption
enum class ShowCalendar { kAuto, kAlways, kNever };
Maybe<ShowCalendar> ToShowCalendarOption(Isolate* isolate,
                                         Handle<JSReceiver> options,
                                         const char* method);

// #sec-temporal-toshowtimezonenameoption
enum class ShowTimeZone { kAuto, kNever };
Maybe<ShowTimeZone> ToShowTimeZoneNameOption(Isolate* isolate,
                                             Handle<JSReceiver> options,
                                             const char* method);

// #sec-temporal-totemporaloverflow
enum class ShowOverflow { kConstrain, kReject };
Maybe<ShowOverflow> ToTemporalOverflow(Isolate* isolate,
                                       Handle<JSReceiver> options,
                                       const char* method);

Handle<String> ShowOverflowToString(Isolate* isolate, ShowOverflow overflow);

// #sec-temporal-totemporaldisambiguation
enum class Disambiguation { kCompatible, kEarlier, kLater, kReject };
Maybe<Disambiguation> ToTemporalDisambiguation(Isolate* isolate,
                                               Handle<JSReceiver> options,
                                               const char* method);

// sec-temporal-totemporalroundingmode
enum class RoundingMode { kCeil, kFloor, kTrunc, kHalfExpand };
Maybe<RoundingMode> ToTemporalRoundingMode(Isolate* isolate,
                                           Handle<JSReceiver> options,
                                           RoundingMode fallback,
                                           const char* method);

// #sec-temporal-negatetemporalroundingmode
RoundingMode NegateTemporalRoundingMode(Isolate* isolate,
                                        RoundingMode rounding_mode);

// #sec-temporal-toshowoffsetoption
enum class ShowOffset { kAuto, kNever };
Maybe<ShowOffset> ToShowOffsetOption(Isolate* isolate,
                                     Handle<JSReceiver> options,
                                     const char* method);

// #sec-temporal-totemporaloffset
enum class Offset { kPrefer, kUse, kIgnore, kReject };
Maybe<Offset> ToTemporalOffset(Isolate* isolate, Handle<JSReceiver> options,
                               Offset fallback, const char* method);

Maybe<bool> ToSecondsStringPrecision(Isolate* isolate,
                                     Handle<JSReceiver> options,
                                     Precision* precision, double* increment,
                                     Unit* unit, const char* method);

// Use negative value to denote undefined for dividen.
Maybe<double> ToTemporalRoundingIncrement(Isolate* isolate,
                                          Handle<JSReceiver> normalized_options,
                                          double dividen,
                                          bool dividen_is_defined,
                                          bool inclusive, const char* method);

Maybe<double> ToTemporalDateTimeRoundingIncrement(
    Isolate* isolate, Handle<JSReceiver> normalized_options, Unit smallest_unit,
    const char* method);

}  // namespace options
}  // namespace temporal
}  // namespace internal
}  // namespace v8
#endif  // V8_OBJECTS_JS_TEMPORAL_OPTIONS_H_
