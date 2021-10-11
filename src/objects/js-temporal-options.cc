// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <set>

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-objects-inl.h"
#include "src/objects/js-temporal-objects.h"
#include "src/objects/js-temporal-operations.h"
#include "src/objects/option-utils.h"

namespace v8 {
namespace internal {
namespace temporal {

// #sec-temporal-toshowcalendaroption
Maybe<ShowCalendar> ToShowCalendarOption(Isolate* isolate,
                                         Handle<JSReceiver> options,
                                         const char* method) {
  // 1. Return ? GetOption(normalizedOptions, "calendarName", « String », «
  // "auto", "always", "never" », "auto").
  return GetStringOption<ShowCalendar>(
      isolate, options, "calendarName", method, {"auto", "always", "never"},
      {ShowCalendar::kAuto, ShowCalendar::kAlways, ShowCalendar::kNever},
      ShowCalendar::kAuto);
}

// #sec-temporal-toshowtimezonenameoption
Maybe<ShowTimeZone> ToShowTimeZoneNameOption(Isolate* isolate,
                                             Handle<JSReceiver> options,
                                             const char* method) {
  return GetStringOption<ShowTimeZone>(
      isolate, options, "timeZoneName", method, {"auto", "never"},
      {ShowTimeZone::kAuto, ShowTimeZone::kNever}, ShowTimeZone::kAuto);
}

// #sec-temporal-totemporaloverflow
Maybe<ShowOverflow> ToTemporalOverflow(Isolate* isolate,
                                       Handle<JSReceiver> options,
                                       const char* method) {
  return GetStringOption<ShowOverflow>(
      isolate, options, "overflow", method, {"constrain", "reject"},
      {ShowOverflow::kConstrain, ShowOverflow::kReject},
      ShowOverflow::kConstrain);
}

// #sec-temporal-totemporaldisambiguation
Maybe<Disambiguation> ToTemporalDisambiguation(Isolate* isolate,
                                               Handle<JSReceiver> options,
                                               const char* method) {
  return GetStringOption<Disambiguation>(
      isolate, options, "disambiguation", method,
      {"compatible", "earlier", "later", "reject"},
      {Disambiguation::kCompatible, Disambiguation::kEarlier,
       Disambiguation::kLater, Disambiguation::kReject},
      Disambiguation::kCompatible);
}

// sec-temporal-totemporalroundingmode
Maybe<RoundingMode> ToTemporalRoundingMode(Isolate* isolate,
                                           Handle<JSReceiver> options,
                                           RoundingMode fallback,
                                           const char* method) {
  return GetStringOption<RoundingMode>(
      isolate, options, "roundingMode", method,
      {"ceil", "floor", "trunc", "halfExpand"},
      {RoundingMode::kCeil, RoundingMode::kFloor, RoundingMode::kTrunc,
       RoundingMode::kHalfExpand},
      fallback);
}

// #sec-temporal-toshowoffsetoption
Maybe<ShowOffset> ToShowOffsetOption(Isolate* isolate,
                                     Handle<JSReceiver> options,
                                     const char* method) {
  return GetStringOption<ShowOffset>(
      isolate, options, "offset", method, {"auto", "never"},
      {ShowOffset::kAuto, ShowOffset::kNever}, ShowOffset::kAuto);
}

// #sec-temporal-totemporaloffset
Maybe<Offset> ToTemporalOffset(Isolate* isolate, Handle<JSReceiver> options,
                               Offset fallback, const char* method) {
  return GetStringOption<Offset>(
      isolate, options, "offset", method, {"prefer", "use", "ignore", "reject"},
      {Offset::kPrefer, Offset::kUse, Offset::kIgnore, Offset::kReject},
      fallback);
}

#define UNIT_STRINGS                                                          \
  "year", "years", "month", "months", "week", "weeks", "day", "days", "hour", \
      "hours", "minute", "minutes", "second", "seconds", "millisecond",       \
      "milliseconds", "microsecond", "microseconds", "nanosecond",            \
      "nanoseconds"

#define UNIT_ENUM                                                    \
  Unit::kYear, Unit::kYear, Unit::kMonth, Unit::kMonth, Unit::kWeek, \
      Unit::kWeek, Unit::kDay, Unit::kDay, Unit::kHour, Unit::kHour, \
      Unit::kMinute, Unit::kMinute, Unit::kSecond, Unit::kSecond,    \
      Unit::kMillisecond, Unit::kMillisecond, Unit::kMicrosecond,    \
      Unit::kMicrosecond, Unit::kNanosecond, Unit::kNanosecond

#define UNIT_STRINGS_AND_ENUM \
  {UNIT_STRINGS}, { UNIT_ENUM }
#define UNIT_STRINGS_AND_ENUM_WITH_AUTO \
  {"auto", UNIT_STRINGS}, { Unit::kAuto, UNIT_ENUM }

// #sec-temporal-tolargesttemporalunit
Maybe<Unit> ToLargestTemporalUnit(Isolate* isolate,
                                  Handle<JSReceiver> normalized_options,
                                  std::set<Unit> disallowed_units,
                                  Unit fallback, Unit auto_value,
                                  const char* method) {
  // 1. Assert: disallowedUnits does not contain fallback or "auto".
  CHECK_EQ(disallowed_units.find(fallback), disallowed_units.end());
  CHECK_EQ(disallowed_units.find(Unit::kAuto), disallowed_units.end());
  // 2. Assert: If autoValue is present, fallback is "auto", and disallowedUnits
  // does not contain autoValue.
  CHECK(auto_value == Unit::kNotPresent || fallback == Unit::kAuto);
  CHECK(auto_value == Unit::kNotPresent ||
        disallowed_units.find(auto_value) == disallowed_units.end());
  // 3. Let largestUnit be ? GetOption(normalizedOptions, "largestUnit", «
  // String », « "auto", "year", "years", "month", "months", "week", "weeks",
  // "day", "days", "hour", "hours", "minute", "minutes", "second", "seconds",
  // "millisecond", "milliseconds", "microsecond", "microseconds", "nanosecond",
  // "nanoseconds" », fallback).
  Maybe<Unit> maybe_largest_unit =
      GetStringOption<Unit>(isolate, normalized_options, "largestUnit", method,
                            UNIT_STRINGS_AND_ENUM_WITH_AUTO, fallback);
  MAYBE_RETURN(maybe_largest_unit, Nothing<Unit>());
  // 4. If largestUnit is "auto" and autoValue is present, then
  if (maybe_largest_unit.FromJust() == Unit::kAuto &&
      auto_value != Unit::kNotPresent) {
    // a. Return autoValue.
    return Just(auto_value);
  }
  // 5. If largestUnit is in the Plural column of Table 12, then
  // a. Set largestUnit to the corresponding Singular value of the same row.
  // 6. If disallowedUnits contains largestUnit, then
  if (disallowed_units.find(maybe_largest_unit.FromJust()) !=
      disallowed_units.end()) {
    // a. Throw a RangeError exception.
    THROW_NEW_ERROR_RETURN_VALUE(
        isolate,
        NewRangeError(MessageTemplate::kInvalidUnit,
                      isolate->factory()->NewStringFromAsciiChecked(method),
                      isolate->factory()->largestUnit_string()),
        Nothing<Unit>());
  }
  // 7. Return largestUnit.
  return maybe_largest_unit;
}

// #sec-temporal-tolargesttemporalunit
Maybe<Unit> ToSmallestTemporalUnit(Isolate* isolate,
                                   Handle<JSReceiver> normalized_options,
                                   std::set<Unit> disallowed_units,
                                   Unit fallback, const char* method) {
  // 1. Assert: disallowedUnits does not contain fallback.
  CHECK_EQ(disallowed_units.find(fallback), disallowed_units.end());
  // 2. Let smallestUnit be ? GetOption(normalizedOptions, "smallestUnit", «
  // String », « "year", "years", "month", "months", "week", "weeks", "day",
  // "days", "hour", "hours", "minute", "minutes", "second", "seconds",
  // "millisecond", "milliseconds", "microsecond", "microseconds", "nanosecond",
  // "nanoseconds" », fallback).
  Maybe<Unit> maybe_smallest_unit =
      GetStringOption<Unit>(isolate, normalized_options, "smallestUnit", method,
                            UNIT_STRINGS_AND_ENUM, fallback);
  MAYBE_RETURN(maybe_smallest_unit, Nothing<Unit>());
  // 3. If smallestUnit is in the Plural column of Table 12, then
  // a. Set smallestUnit to the corresponding Singular value of the same row.
  // 4. If disallowedUnits contains smallestUnit, then
  if (disallowed_units.find(maybe_smallest_unit.FromJust()) !=
      disallowed_units.end()) {
    // a. Throw a RangeError exception.
    THROW_NEW_ERROR_RETURN_VALUE(
        isolate,
        NewRangeError(MessageTemplate::kInvalidUnit,
                      isolate->factory()->NewStringFromAsciiChecked(method),
                      isolate->factory()->smallestUnit_string()),
        Nothing<Unit>());
  }
  // 5. Return smallestUnit.
  return maybe_smallest_unit;
}

Unit LargerOfTwoTemporalUnits(Isolate* isolate, Unit u1, Unit u2) {
  // 1. If either u1 or u2 is "year", return "year".
  if (u1 == Unit::kYear || u2 == Unit::kYear) return Unit::kYear;
  // 2. If either u1 or u2 is "month", return "month".
  if (u1 == Unit::kMonth || u2 == Unit::kMonth) return Unit::kMonth;
  // 3. If either u1 or u2 is "week", return "week".
  if (u1 == Unit::kWeek || u2 == Unit::kWeek) return Unit::kWeek;
  // 4. If either u1 or u2 is "day", return "day".
  if (u1 == Unit::kDay || u2 == Unit::kDay) return Unit::kDay;
  // 5. If either u1 or u2 is "hour", return "hour".
  if (u1 == Unit::kHour || u2 == Unit::kHour) return Unit::kHour;
  // 6. If either u1 or u2 is "minute", return "minute".
  if (u1 == Unit::kMinute || u2 == Unit::kMinute) return Unit::kMinute;
  // 7. If either u1 or u2 is "second", return "second".
  if (u1 == Unit::kSecond || u2 == Unit::kSecond) return Unit::kSecond;
  // 8. If either u1 or u2 is "millisecond", return "millisecond".
  if (u1 == Unit::kMillisecond || u2 == Unit::kMillisecond)
    return Unit::kMillisecond;
  // 9. If either u1 or u2 is "microsecond", return "microsecond".
  if (u1 == Unit::kMicrosecond || u2 == Unit::kMicrosecond)
    return Unit::kMicrosecond;
  // 10. Return "nanosecond".
  return Unit::kNanosecond;
}

Unit DefaultTemporalLargestUnit(Isolate* isolate, const DurationRecord& dur) {
  // 1. If years is not zero, return "year".
  if (dur.years != 0) return Unit::kYear;
  // 2. If months is not zero, return "month".
  if (dur.months != 0) return Unit::kMonth;
  // 3. If weeks is not zero, return "week".
  if (dur.weeks != 0) return Unit::kWeek;
  // 4. If days is not zero, return "day".
  if (dur.days != 0) return Unit::kDay;
  // 5dur.. If hours is not zero, return "hour".
  if (dur.hours != 0) return Unit::kHour;
  // 6. If minutes is not zero, return "minute".
  if (dur.minutes != 0) return Unit::kMinute;
  // 7. If seconds is not zero, return "second".
  if (dur.seconds != 0) return Unit::kSecond;
  // 8. If milliseconds is not zero, return "millisecond".
  if (dur.milliseconds != 0) return Unit::kMillisecond;
  // 9. If microseconds is not zero, return "microsecond".
  if (dur.microseconds != 0) return Unit::kMicrosecond;
  // 10. Return "nanosecond".
  return Unit::kNanosecond;
}

// #sec-temporal-tolargesttemporalunit
Maybe<Unit> ToTemporalDurationTotalUnit(Isolate* isolate,
                                        Handle<JSReceiver> normalized_options,
                                        const char* method) {
  // 1. Let unit be ? GetOption(normalizedOptions, "unit", « String », « "year",
  // "years", "month", "months", "week", "weeks", "day", "days", "hour",
  // "hours", "minute", "minutes", "second", "seconds", "millisecond",
  // "milliseconds", "microsecond", "microseconds", "nanosecond", "nanoseconds"
  // », undefined).
  Maybe<Unit> maybe_unit =
      GetStringOption<Unit>(isolate, normalized_options, "unit", method,
                            UNIT_STRINGS_AND_ENUM, Unit::kNotPresent);
  MAYBE_RETURN(maybe_unit, Nothing<Unit>());
  // 2. If unit is undefined, then
  if (maybe_unit.FromJust() == Unit::kNotPresent) {
    // a. Throw a RangeError exception.
    THROW_NEW_ERROR_RETURN_VALUE(
        isolate,
        NewRangeError(MessageTemplate::kInvalidUnit,
                      isolate->factory()->NewStringFromAsciiChecked(method),
                      isolate->factory()->unit_string()),
        Nothing<Unit>());
  }
  // 3. If unit is in the Plural column of Table 12, then
  // a. Set unit to the corresponding Singular value of the same row.
  // 4. Return unit.
  return maybe_unit;
}

// #sec-temporal-validatetemporalunitrange
Maybe<bool> ValidateTemporalUnitRange(Isolate* isolate, Unit largest_unit,
                                      Unit smallest_unit, const char* method) {
#define THROW()                                                            \
  THROW_NEW_ERROR_RETURN_VALUE(                                            \
      isolate,                                                             \
      NewRangeError(MessageTemplate::kInvalidUnit,                         \
                    isolate->factory()->NewStringFromAsciiChecked(method), \
                    isolate->factory()->largestUnit_string()),             \
      Nothing<bool>());

  switch (smallest_unit) {
    // 1. If smallestUnit is "year" and largestUnit is not "year", then
    case Unit::kYear:
      if (largest_unit != Unit::kYear) {
        // a. Throw a RangeError exception.
        THROW();
      }
      return Just(true);
    // 2. If smallestUnit is "month" and largestUnit is not "year" or "month",
    // then
    case Unit::kMonth:
      if (!(largest_unit == Unit::kYear || largest_unit == Unit::kMonth)) {
        // a. Throw a RangeError exception.
        THROW();
      }
      return Just(true);
    // 3. If smallestUnit is "week" and largestUnit is not one of "year",
    // "month", or "week", then
    case Unit::kWeek:
      if (!(largest_unit == Unit::kYear || largest_unit == Unit::kMonth ||
            largest_unit == Unit::kWeek)) {
        // a. Throw a RangeError exception.
        THROW();
      }
      return Just(true);
    // 4. If smallestUnit is "day" and largestUnit is not one of "year",
    // "month", "week", or "day", then
    case Unit::kDay:
      if (!(largest_unit == Unit::kYear || largest_unit == Unit::kMonth ||
            largest_unit == Unit::kWeek || largest_unit == Unit::kDay)) {
        // a. Throw a RangeError exception.
        THROW();
      }
      return Just(true);
    // 5. If smallestUnit is "hour" and largestUnit is not one of "year",
    // "month", "week", "day", or "hour", then
    case Unit::kHour:
      if (!(largest_unit == Unit::kYear || largest_unit == Unit::kMonth ||
            largest_unit == Unit::kWeek || largest_unit == Unit::kDay ||
            largest_unit == Unit::kHour)) {
        // a. Throw a RangeError exception.
        THROW();
      }
      return Just(true);
    // 6. If smallestUnit is "minute" and largestUnit is "second",
    // "millisecond", "microsecond", or "nanosecond", then
    case Unit::kMinute:
      if (largest_unit == Unit::kSecond || largest_unit == Unit::kMillisecond ||
          largest_unit == Unit::kMicrosecond ||
          largest_unit == Unit::kNanosecond) {
        // a. Throw a RangeError exception.
        THROW();
      }
      return Just(true);
    // 7. If smallestUnit is "second" and largestUnit is "millisecond",
    // "microsecond", or "nanosecond", then
    case Unit::kSecond:
      if (largest_unit == Unit::kMillisecond ||
          largest_unit == Unit::kMicrosecond ||
          largest_unit == Unit::kNanosecond) {
        // a. Throw a RangeError exception.
        THROW();
      }
      return Just(true);
    // 8. If smallestUnit is "millisecond" and largestUnit is "microsecond" or
    // "nanosecond", then
    case Unit::kMillisecond:
      if (largest_unit == Unit::kMicrosecond ||
          largest_unit == Unit::kNanosecond) {
        // a. Throw a RangeError exception.
        THROW();
      }
      return Just(true);
    // 9. If smallestUnit is "microsecond" and largestUnit is "nanosecond", then
    case Unit::kMicrosecond:
      if (largest_unit == Unit::kNanosecond) {
        // a. Throw a RangeError exception.
        THROW();
      }
#undef THROW
      return Just(true);
    default:
      return Just(true);
  }
}

Handle<String> ShowOverflowToString(Isolate* isolate, ShowOverflow overflow) {
  switch (overflow) {
    case ShowOverflow::kConstrain:
      return ReadOnlyRoots(isolate).constrain_string_handle();
    case ShowOverflow::kReject:
      return ReadOnlyRoots(isolate).reject_string_handle();
    default:
      UNREACHABLE();
  }
}

Handle<String> UnitToString(Isolate* isolate, Unit unit) {
  switch (unit) {
    case Unit::kYear:
      return ReadOnlyRoots(isolate).year_string_handle();
    case Unit::kMonth:
      return ReadOnlyRoots(isolate).month_string_handle();
    case Unit::kWeek:
      return ReadOnlyRoots(isolate).week_string_handle();
    case Unit::kDay:
      return ReadOnlyRoots(isolate).day_string_handle();
    case Unit::kHour:
      return ReadOnlyRoots(isolate).hour_string_handle();
    case Unit::kMinute:
      return ReadOnlyRoots(isolate).minute_string_handle();
    case Unit::kSecond:
      return ReadOnlyRoots(isolate).second_string_handle();
    case Unit::kMillisecond:
      return ReadOnlyRoots(isolate).millisecond_string_handle();
    case Unit::kMicrosecond:
      return ReadOnlyRoots(isolate).microsecond_string_handle();
    case Unit::kNanosecond:
      return ReadOnlyRoots(isolate).nanosecond_string_handle();
    default:
      UNREACHABLE();
  }
}

// GetOption wihle the types is << Number, String >> and values is empty.
MaybeHandle<Object> GetOption_NumberOrString(Isolate* isolate,
                                             Handle<JSReceiver> options,
                                             Handle<String> property,
                                             Handle<Object> fallback,
                                             const char* method) {
  // 1. Assert: Type(options) is Object.
  // 2. Let value be ? GetOption(options, property, « Number, String », empty,
  // fallback).
  Handle<Object> value;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, value, Object::GetPropertyOrElement(isolate, options, property),
      Object);
  // 4. If value is undefined, return fallback.
  if (value->IsUndefined()) {
    return fallback;
  }
  // 5. If types contains Type(value), then
  // a. Let type be Type(value).
  // 6. Else,
  // a. Let type be the last element of types.
  // 7. If type is Boolean, then
  // a. Set value to ! ToBoolean(value).
  // 8. Else if type is Number, then
  if (value->IsNumber()) {
    // a. Set value to ? ToNumber(value).
    ASSIGN_RETURN_ON_EXCEPTION(isolate, value, Object::ToNumber(isolate, value),
                               Object);
    // b. If value is NaN, throw a RangeError exception.
    if (value->IsNaN()) {
      THROW_NEW_ERROR(
          isolate,
          NewRangeError(MessageTemplate::kPropertyValueOutOfRange, property),
          Object);
    }
    return value;
    // 9. Else,
  } else {
    // a. Set value to ? ToString(value).
    ASSIGN_RETURN_ON_EXCEPTION(isolate, value, Object::ToString(isolate, value),
                               Object);
    return value;
  }
}

// In #sec-temporal-tosecondsstringprecision
// 13.16 ToSecondsStringPrecision ( normalizedOptions )
// 8. Let digits be ? GetStringOrNumberOption(normalizedOptions,
// "fractionalSecondDigits", « "auto" », 0, 9, "auto").
Maybe<Precision> GetFractionalSecondDigits(Isolate* isolate,
                                           Handle<JSReceiver> options,
                                           const char* method) {
  // 2. Let value be ? GetOption(options, property, « Number, String », empty,
  // fallback).
  Handle<Object> value;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, value,
      GetOption_NumberOrString(
          isolate, options, isolate->factory()->fractionalSecondDigits_string(),
          isolate->factory()->auto_string(), method),
      Nothing<Precision>());

  // 3. If Type(value) is Number, then
  if (value->IsNumber()) {
    // a. If value < minimum or value > maximum, throw a RangeError exception.
    double value_num = value->Number();
    if (value_num < 0 || value_num > 9) {
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate,
          NewRangeError(MessageTemplate::kPropertyValueOutOfRange,
                        isolate->factory()->fractionalSecondDigits_string()),
          Nothing<Precision>());
    }
    // b. Return floor(ℝ(value)).
    int32_t v = std::floor(value_num);
    return Just(static_cast<Precision>(v));
  } else {
    // 4. Assert: Type(value) is String.
    CHECK(value->IsString());
    // 5. If stringValues does not contain value, throw a RangeError exception.
    Handle<String> string_value;
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(isolate, string_value,
                                     Object::ToString(isolate, value),
                                     Nothing<Precision>());
    if (std::strcmp(string_value->ToCString().get(), "auto") != 0) {
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate,
          NewRangeError(MessageTemplate::kPropertyValueOutOfRange,
                        isolate->factory()->fractionalSecondDigits_string()),
          Nothing<Precision>());
    }
    // 6. Return value.
    return Just(Precision::kAuto);
  }
}

// #sec-temporal-tosecondsstringprecision
Maybe<bool> ToSecondsStringPrecision(Isolate* isolate,
                                     Handle<JSReceiver> normalized_options,
                                     Precision* precision, double* increment,
                                     Unit* unit, const char* method) {
  // 1. Let smallestUnit be ? ToSmallestTemporalUnit(normalizedOptions, «
  // "year", "month", "week", "day", "hour" », undefined).
  Maybe<Unit> maybe_smallest_unit = ToSmallestTemporalUnit(
      isolate, normalized_options,
      std::set<Unit>(
          {Unit::kYear, Unit::kMonth, Unit::kWeek, Unit::kDay, Unit::kHour}),
      Unit::kNotPresent, method);
  MAYBE_RETURN(maybe_smallest_unit, Nothing<bool>());
  Unit smallest_unit = maybe_smallest_unit.FromJust();

  switch (smallest_unit) {
    // 2. If smallestUnit is "minute", then
    case Unit::kMinute:
      // a. Return the new Record { [[Precision]]: "minute", [[Unit]]: "minute",
      // [[Increment]]: 1 }.
      *precision = Precision::kMinute;
      *unit = Unit::kMinute;
      *increment = 1;
      return Just(true);
    // 3. If smallestUnit is "second", then
    case Unit::kSecond:
      // a. Return the new Record { [[Precision]]: 0, [[Unit]]: "second",
      // [[Increment]]: 1 }.
      *precision = Precision::k0;
      *unit = Unit::kSecond;
      *increment = 1;
      return Just(true);
    // 4. If smallestUnit is "millisecond", then
    case Unit::kMillisecond:
      // a. Return the new Record { [[Precision]]: 3, [[Unit]]: "millisecond",
      // [[Increment]]: 1 }.
      *precision = Precision::k3;
      *unit = Unit::kMillisecond;
      *increment = 1;
      return Just(true);
    // 5. If smallestUnit is "microsecond", then
    case Unit::kMicrosecond:
      // a. Return the new Record { [[Precision]]: 6, [[Unit]]: "microsecond",
      // [[Increment]]: 1 }.
      *precision = Precision::k6;
      *unit = Unit::kMicrosecond;
      *increment = 1;
      return Just(true);
    // 6. If smallestUnit is "nanosecond", then
    case Unit::kNanosecond:
      // a. Return the new Record { [[Precision]]: 9, [[Unit]]: "nanosecond",
      // [[Increment]]: 1 }.
      *precision = Precision::k9;
      *unit = Unit::kNanosecond;
      *increment = 1;
      return Just(true);
    default:
      break;
  }
  // 7. Assert: smallestUnit is undefined.
  CHECK(smallest_unit == Unit::kNotPresent);
  // 8. Let digits be ? GetStringOrNumberOption(normalizedOptions,
  // "fractionalSecondDigits", « "auto" », 0, 9, "auto").
  Maybe<Precision> maybe_digits =
      GetFractionalSecondDigits(isolate, normalized_options, method);
  MAYBE_RETURN(maybe_digits, Nothing<bool>());
  *precision = maybe_digits.FromJust();

  switch (*precision) {
    // 9. If digits is "auto", then
    case Precision::kAuto:
      // a. Return the new Record { [[Precision]]: "auto", [[Unit]]:
      // "nanosecond", [[Increment]]: 1 }.
      *unit = Unit::kNanosecond;
      *increment = 1;
      return Just(true);
      // 10. If digits is 0, then
    case Precision::k0:
      // a. Return the new Record { [[Precision]]: 0, [[Unit]]: "second",
      // [[Increment]]: 1 }.
      *unit = Unit::kSecond;
      *increment = 1;
      return Just(true);
    // 11. If digits is 1, 2, or 3, then
    // a. Return the new Record { [[Precision]]: digits, [[Unit]]:
    // "millisecond", [[Increment]]: 103 − digits }.
    case Precision::k1:
      *unit = Unit::kMillisecond;
      *increment = 100;
      return Just(true);
    case Precision::k2:
      *unit = Unit::kMillisecond;
      *increment = 10;
      return Just(true);
    case Precision::k3:
      *unit = Unit::kMillisecond;
      *increment = 1;
      return Just(true);
      // 12. If digits is 4, 5, or 6, then
      // a. Return the new Record { [[Precision]]: digits, [[Unit]]:
      // "microsecond", [[Increment]]: 106 − digits }.
    case Precision::k4:
      *unit = Unit::kMicrosecond;
      *increment = 100;
      return Just(true);
    case Precision::k5:
      *unit = Unit::kMicrosecond;
      *increment = 10;
      return Just(true);
    case Precision::k6:
      *unit = Unit::kMicrosecond;
      *increment = 1;
      return Just(true);
      // 13. Assert: digits is 7, 8, or 9.
      // 14. Return the new Record { [[Precision]]: digits, [[Unit]]:
      // "nanosecond", [[Increment]]: 109 − digits }.
    case Precision::k7:
      *unit = Unit::kNanosecond;
      *increment = 100;
      return Just(true);
    case Precision::k8:
      *unit = Unit::kNanosecond;
      *increment = 10;
      return Just(true);
    case Precision::k9:
      *unit = Unit::kNanosecond;
      *increment = 1;
      return Just(true);
    default:
      UNREACHABLE();
  }
}

// #sec-temporal-maximumtemporaldurationroundingincrement
Maybe<bool> MaximumTemporalDurationRoundingIncrement(Isolate* isolate,
                                                     Unit unit,
                                                     double* maximum) {
  switch (unit) {
    // 1. If unit is "year", "month", "week", or "day", then
    case Unit::kYear:
    case Unit::kMonth:
    case Unit::kWeek:
    case Unit::kDay:
      // a. Return undefined.
      return Just(false);
    // 2. If unit is "hour", then
    case Unit::kHour:
      // a. Return 24.
      *maximum = 24;
      return Just(true);
    // 3. If unit is "minute" or "second", then
    case Unit::kMinute:
    case Unit::kSecond:
      // a. Return 60.
      *maximum = 60;
      return Just(true);
    default:
      // 4. Assert: unit is one of "millisecond", "microsecond", or
      // "nanosecond".
      CHECK(unit == Unit::kMillisecond || unit == Unit::kMicrosecond ||
            unit == Unit::kNanosecond);
      // 5. Return 1000.
      *maximum = 1000;
      return Just(true);
  }
}

Maybe<int> ToTemporalRoundingIncrement(Isolate* isolate,
                                       Handle<JSReceiver> normalized_options,
                                       int dividend, bool dividend_is_defined,
                                       bool inclusive, const char* method) {
  int maximum;
  // 1. If dividend is undefined, then
  if (!dividend_is_defined) {
    // a. Let maximum be +∞.
    maximum = INT_MAX;
    // 2. Else if inclusive is true, then
  } else if (inclusive) {
    // a. Let maximum be dividend.
    maximum = dividend;
    // 3. Else if dividend is more than 1, then
  } else if (dividend > 1) {
    // a. Let maximum be dividend − 1.
    maximum = dividend - 1;
    // 4. Else,
  } else {
    // a. Let maximum be 1.
    maximum = 1;
  }
  // 5. Let increment be ? GetOption(normalizedOptions, "roundingIncrement", «
  // Number », empty, 1).
  // 6. If increment < 1 or increment > maximum, throw a RangeError exception.
  Maybe<int> maybe_increment = GetNumberOption(
      isolate, normalized_options,
      isolate->factory()->roundingIncrement_string(), 1, maximum, 1);
  MAYBE_RETURN(maybe_increment, Nothing<int>());
  // 7. Set increment to floor(ℝ(increment)).
  int increment = maybe_increment.FromJust();

  // 8. If dividend is not undefined and dividend modulo increment is not zero,
  // then
  if ((dividend_is_defined) && ((dividend % increment) != 0)) {
    // a. Throw a RangeError exception.
    THROW_NEW_ERROR_RETURN_VALUE(isolate, NEW_TEMPORAL_INVALD_ARG_RANGE_ERROR(),
                                 Nothing<int>());
  }
  // 9. Return increment.
  return Just(increment);
}

Maybe<int> ToTemporalDateTimeRoundingIncrement(
    Isolate* isolate, Handle<JSReceiver> normalized_options, Unit smallest_unit,
    const char* method) {
  double maximum;
  switch (smallest_unit) {
    // 1. If smallestUnit is "day", then
    case Unit::kDay:
      // a. Let maximum be 1.
      maximum = 1;
      break;
    // 2. Else if smallestUnit is "hour", then
    case Unit::kHour:
      // a. Let maximum be 24.
      maximum = 24;
      break;
    // 3. Else if smallestUnit is "minute" or "second", then
    case Unit::kMinute:
    case Unit::kSecond:
      // a. Let maximum be 60.
      maximum = 60;
      break;
    // 4. Else,
    case Unit::kMillisecond:
    case Unit::kMicrosecond:
    case Unit::kNanosecond:
      // a. Assert: smallestUnit is "millisecond", "microsecond", or
      // "nanosecond". b. Let maximum be 1000.
      maximum = 1000;
      break;
    default:
      UNREACHABLE();
  }
  // 5. Return ? ToTemporalRoundingIncrement(normalizedOptions, maximum, false).
  return ToTemporalRoundingIncrement(isolate, normalized_options, maximum, true,
                                     false, method);
}

// #sec-temporal-negatetemporalroundingmode
RoundingMode NegateTemporalRoundingMode(Isolate* isolate,
                                        RoundingMode rounding_mode) {
  // 1. If roundingMode is "ceil", return "floor".
  if (rounding_mode == RoundingMode::kCeil) return RoundingMode::kFloor;
  // 2. If roundingMode is "floor", return "ceil".
  if (rounding_mode == RoundingMode::kFloor) return RoundingMode::kCeil;
  // 3. Return roundingMode.
  return rounding_mode;
}

}  // namespace temporal
}  // namespace internal
}  // namespace v8
