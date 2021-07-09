// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-temporal-duration.h"

#include <iomanip>
#include <sstream>

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/numbers/conversions-inl.h"
#include "src/objects/js-temporal-duration-inl.h"
#include "src/objects/js-temporal.h"
#include "src/objects/objects-inl.h"
#include "unicode/unistr.h"

namespace v8 {
namespace internal {

namespace {

// Abstract Operation

// #sec-temporal-durationsign
int32_t DurationSign(int32_t years, int32_t months, int32_t weeks, int32_t days,
                     int32_t hours, int32_t minutes, int32_t seconds,
                     int32_t milliseconds, int32_t microseconds,
                     int32_t nanoseconds) {
  // 1. For each value v of « years, months, weeks, days, hours, minutes,
  // seconds, milliseconds, microseconds, nanoseconds », do a. If v < 0, return
  // −1. b. If v > 0, return 1.
  // 2. Return 0.
  if (years < 0) return -1;
  if (years > 0) return 1;
  if (months < 0) return -1;
  if (months > 0) return 1;
  if (weeks < 0) return -1;
  if (weeks > 0) return 1;
  if (days < 0) return -1;
  if (days > 0) return 1;
  if (hours < 0) return -1;
  if (hours > 0) return 1;
  if (minutes < 0) return -1;
  if (minutes > 0) return 1;
  if (seconds < 0) return -1;
  if (seconds > 0) return 1;
  if (milliseconds < 0) return -1;
  if (milliseconds > 0) return 1;
  if (microseconds < 0) return -1;
  if (microseconds > 0) return 1;
  if (nanoseconds < 0) return -1;
  if (nanoseconds > 0) return 1;
  return 0;
}

MaybeHandle<String> TemporalDurationToString(
    Isolate* isolate, int32_t years, int32_t months, int32_t weeks,
    int32_t days, int32_t hours, int32_t minutes, int32_t seconds,
    int32_t milliseconds, int32_t microseconds, int32_t nanoseconds,
    JSTemporal::Precision precision) {
  // 1. Set seconds to the mathematical value of seconds.
  // 2. Set milliseconds to the mathematical value of milliseconds.
  // 3. Set microseconds to the mathematical value of microseconds.
  // 4. Set nanoseconds to the mathematical value of nanoseconds.
  // 5. Let sign be ! DurationSign(years, months, weeks, days, hours, minutes,
  // seconds, milliseconds, microseconds, nanoseconds).
  int32_t sign = DurationSign(years, months, weeks, days, hours, minutes,
                              seconds, milliseconds, microseconds, nanoseconds);
  // 6. Set microseconds to microseconds + the integral part of nanoseconds /
  // 1000.
  microseconds += nanoseconds / 1000;
  // 7. Set nanoseconds to nanoseconds modulo 1000.
  nanoseconds %= 1000;
  // 8. Set milliseconds to milliseconds + the integral part of microseconds /
  // 1000.
  milliseconds += microseconds / 1000;
  // 9. Set microseconds to microseconds modulo 1000.
  microseconds %= 1000;
  // 10. Set seconds to seconds + the integral part of milliseconds / 1000.
  seconds += milliseconds / 1000;
  // 11. Set milliseconds to milliseconds modulo 1000.
  milliseconds %= 1000;
  // 12. If years, months, weeks, days, hours, minutes, seconds, milliseconds,
  // microseconds, and nanoseconds are all 0, then
  if ((years | months | weeks | days | hours | minutes | seconds |
       milliseconds | microseconds | nanoseconds) == 0) {
    // a. Return the string "PT0S".
    return isolate->factory()->NewStringFromStaticChars("PT0S");
  }
  // 13. Let datePart be "".
  std::ostringstream date_part;
  // 14. If years is not 0, then
  // a. Set datePart to the string concatenation of abs(years) formatted as a
  // decimal number and the code unit 0x0059 (LATIN CAPITAL LETTER Y).
  date_part << ((years == 0) ? "" : (std::to_string(std::abs(years)) + "Y"))
            // 15. If months is not 0, then
            // a. Set datePart to the string concatenation of datePart,
            // abs(months) formatted as a decimal number, and the code unit
            // 0x004D (LATIN CAPITAL LETTER M).
            << ((months == 0) ? "" : (std::to_string(std::abs(months)) + "M"))
            // 16. If weeks is not 0, then
            // a. Set datePart to the string concatenation of datePart,
            // abs(weeks) formatted as a decimal number, and the code unit
            // 0x0057 (LATIN CAPITAL LETTER W).
            << ((weeks == 0) ? "" : (std::to_string(std::abs(weeks)) + "W"))
            // 17. If days is not 0, then
            // a. Set datePart to the string concatenation of datePart,
            // abs(days) formatted as a decimal number, and the code unit 0x0044
            // (LATIN CAPITAL LETTER D).
            << ((days == 0) ? "" : (std::to_string(std::abs(days)) + "D"));
  // 18. Let timePart be "".
  std::ostringstream time_part;
  // 19. If hours is not 0, then
  // a. Set timePart to the string concatenation of abs(hours) formatted as a
  // decimal number and the code unit 0x0048 (LATIN CAPITAL LETTER H).
  time_part << ((hours == 0) ? "" : std::to_string(std::abs(hours)) + "H")
            // 20. If minutes is not 0, then
            // a. Set timePart to the string concatenation of timePart,
            // abs(minutes) formatted as a decimal number, and the code unit
            // 0x004D (LATIN CAPITAL LETTER M).
            << ((minutes == 0) ? "" : std::to_string(std::abs(minutes)) + "M");
  // 21. If any of seconds, milliseconds, microseconds, and nanoseconds are not
  // 0, then
  if ((seconds | milliseconds | microseconds | nanoseconds) != 0) {
    // a. Let fraction be abs(milliseconds) × 106 + abs(microseconds) × 103 +
    // abs(nanoseconds).
    int32_t fraction = std::abs(milliseconds) * 1000000 +
                       std::abs(microseconds) * 1000 + std::abs(nanoseconds);
    // b. Let decimalPart be fraction formatted as a nine-digit decimal number,
    // padded to the left with zeroes if necessary.
    std::ostringstream decimal_parts_oss;
    int32_t precision_len = 9;
    decimal_parts_oss << std::setfill('0') << std::setw(precision_len)
                      << std::to_string(fraction);
    std::string decimal_parts = decimal_parts_oss.str();

    // c. If precision is "auto", then
    if (precision == JSTemporal::Precision::kAuto) {
      // i. Set decimalPart to the longest possible substring of decimalPart
      // starting at position 0 and not ending with the code unit 0x0030 (DIGIT
      // ZERO).
      while (precision_len > 0 && decimal_parts[precision_len - 1] == '0') {
        precision_len--;
      }
    } else if (precision != JSTemporal::Precision::k0) {
      // d. Else if precision ≠ 0, then
      // i. Set decimalPart to the substring of decimalPart from 0 to precision.
      precision_len = static_cast<int32_t>(precision);
    }
    decimal_parts = decimal_parts.substr(0, precision_len);
    // e. Let secondsPart be abs(seconds) formatted as a decimal number.
    time_part << std::to_string(std::abs(seconds));
    // f. If decimalPart is not "", then
    if (decimal_parts.length() > 0) {
      // i. Set secondsPart to the string-concatenation of secondsPart, the code
      // unit 0x002E (FULL STOP), and decimalPart.
      time_part << "." << decimal_parts;
    }
    // g. Set timePart to the string concatenation of timePart, secondsPart, and
    // the code unit 0x0053 (LATIN CAPITAL LETTER S).
    time_part << "S";
  }
  // 22. Let signPart be the code unit 0x002D (HYPHEN-MINUS) if sign < 0, and
  // otherwise the empty String.
  // 23. Let result be the string concatenation of signPart, the code unit
  // 0x0050 (LATIN CAPITAL LETTER P) and datePart.
  std::ostringstream result;
  result << ((sign < 0) ? "-P" : "P") << date_part.str();
  // 24. If timePart is not "", then
  if (time_part.str().length() > 0) {
    // a. Set result to the string concatenation of result, the code unit 0x0054
    // (LATIN CAPITAL LETTER T), and timePart.
    result << "T" << time_part.str();
  }
  return isolate->factory()->NewStringFromAsciiChecked(result.str().c_str());
}

}  // namespace

// #sec-temporal-isvalidduration
bool JSTemporalDuration::IsValidDuration(int32_t years, int32_t months,
                                         int32_t weeks, int32_t days,
                                         int32_t hours, int32_t minutes,
                                         int32_t seconds, int32_t milliseconds,
                                         int32_t microseconds,
                                         int32_t nanoseconds) {
  // 1. Let sign be ! DurationSign(years, months, weeks, days, hours, minutes,
  // seconds, milliseconds, microseconds, nanoseconds).
  int32_t sign = DurationSign(years, months, weeks, days, hours, minutes,
                              seconds, milliseconds, microseconds, nanoseconds);
  // 2. For each value v of « years, months, weeks, days, hours, minutes,
  // seconds, milliseconds, microseconds, nanoseconds », do a. If v is not
  // finite, return false. b. If v < 0 and sign > 0, return false. c. If v > 0
  // and sign < 0, return false.
  // 3. Return true.
  return !(
      (sign > 0 && (years < 0 || months < 0 || weeks < 0 || days < 0 ||
                    hours < 0 || minutes < 0 || seconds < 0 ||
                    milliseconds < 0 || microseconds < 0 | nanoseconds < 0)) ||
      (sign < 0 && (years > 0 || months > 0 || weeks > 0 || days > 0 ||
                    hours > 0 || minutes > 0 || seconds > 0 ||
                    milliseconds > 0 || microseconds > 0 | nanoseconds > 0)));
}

// #sec-temporal.duration
MaybeHandle<JSTemporalDuration> JSTemporalDuration::Constructor(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    Handle<Object> years, Handle<Object> months, Handle<Object> weeks,
    Handle<Object> days, Handle<Object> hours, Handle<Object> minutes,
    Handle<Object> seconds, Handle<Object> milliseconds,
    Handle<Object> microseconds, Handle<Object> nanoseconds) {
  // 1. If NewTarget is undefined, then
  if (new_target->IsUndefined()) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR(isolate,
                    NewTypeError(MessageTemplate::kMethodInvokedOnWrongType,
                                 isolate->factory()->NewStringFromStaticChars(
                                     "Temporal.Duration")),
                    JSTemporalDuration);
  }
  // 2. Let y be ? ToIntegerOrInfinity(years).
  Handle<Object> number_years;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, number_years,
                             Object::ToInteger(isolate, years),
                             JSTemporalDuration);
  int32_t y = NumberToInt32(*number_years);

  // 3. Let mo be ? ToIntegerOrInfinity(months).
  Handle<Object> number_months;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, number_months,
                             Object::ToInteger(isolate, months),
                             JSTemporalDuration);
  int32_t mo = NumberToInt32(*number_months);

  // 4. Let w be ? ToIntegerOrInfinity(weeks).
  Handle<Object> number_weeks;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, number_weeks,
                             Object::ToInteger(isolate, weeks),
                             JSTemporalDuration);
  int32_t w = NumberToInt32(*number_weeks);

  // 5. Let d be ? ToIntegerOrInfinity(days).
  Handle<Object> number_days;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, number_days,
                             Object::ToInteger(isolate, days),
                             JSTemporalDuration);
  int32_t d = NumberToInt32(*number_days);

  // 6. Let h be ? ToIntegerOrInfinity(hours).
  Handle<Object> number_hours;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, number_hours,
                             Object::ToInteger(isolate, hours),
                             JSTemporalDuration);
  int32_t h = NumberToInt32(*number_hours);

  // 7. Let m be ? ToIntegerOrInfinity(minutes).
  Handle<Object> number_minutes;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, number_minutes,
                             Object::ToInteger(isolate, minutes),
                             JSTemporalDuration);
  int32_t m = NumberToInt32(*number_minutes);

  // 8. Let s be ? ToIntegerOrInfinity(seconds).
  Handle<Object> number_seconds;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, number_seconds,
                             Object::ToInteger(isolate, seconds),
                             JSTemporalDuration);
  int32_t s = NumberToInt32(*number_seconds);

  // 9. Let ms be ? ToIntegerOrInfinity(milliseconds).
  Handle<Object> number_milliseconds;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, number_milliseconds,
                             Object::ToInteger(isolate, milliseconds),
                             JSTemporalDuration);
  int32_t ms = NumberToInt32(*number_milliseconds);

  // 10. Let mis be ? ToIntegerOrInfinity(microseconds).
  Handle<Object> number_microseconds;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, number_microseconds,
                             Object::ToInteger(isolate, microseconds),
                             JSTemporalDuration);
  int32_t mis = NumberToInt32(*number_microseconds);

  // 11. Let ns be ? ToIntegerOrInfinity(nanoseconds).
  Handle<Object> number_nanoseconds;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, number_nanoseconds,
                             Object::ToInteger(isolate, nanoseconds),
                             JSTemporalDuration);
  int32_t ns = NumberToInt32(*number_nanoseconds);

  if (!(std::isfinite(number_years->Number()) &&
        std::isfinite(number_months->Number()) &&
        std::isfinite(number_weeks->Number()) &&
        std::isfinite(number_days->Number()) &&
        std::isfinite(number_hours->Number()) &&
        std::isfinite(number_minutes->Number()) &&
        std::isfinite(number_seconds->Number()) &&
        std::isfinite(number_milliseconds->Number()) &&
        std::isfinite(number_microseconds->Number()) &&
        std::isfinite(number_nanoseconds->Number()))) {
    THROW_NEW_ERROR(isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
                    JSTemporalDuration);
  }
  // 12. Return ? CreateTemporalDuration(y, mo, w, d, h, m, s, ms, mis, ns,
  // NewTarget).
  return JSTemporal::CreateTemporalDuration(isolate, target, new_target, y, mo,
                                            w, d, h, m, s, ms, mis, ns);
}

// #sec-temporal.duration.from
MaybeHandle<JSTemporalDuration> JSTemporalDuration::From(Isolate* isolate,
                                                         Handle<Object> item) {
  //  1. If Type(item) is Object and item has an [[InitializedTemporalDuration]]
  //  internal slot, then
  if (item->IsJSTemporalDuration()) {
    // a. Return ? CreateTemporalDuration(item.[[Years]], item.[[Months]],
    // item.[[Weeks]], item.[[Days]], item.[[Hours]], item.[[Minutes]],
    // item.[[Seconds]], item.[[Milliseconds]], item.[[Microseconds]],
    // item.[[Nanoseconds]]).
    Handle<JSTemporalDuration> handle = Handle<JSTemporalDuration>::cast(item);
    return JSTemporal::CreateTemporalDuration(
        isolate, handle->years(), handle->months(), handle->weeks(),
        handle->days(), handle->hours(), handle->minutes(), handle->seconds(),
        handle->milliseconds(), handle->microseconds(), handle->nanoseconds());
  }
  // 2. Return ? ToTemporalDuration(item).
  return ToTemporalDuration(isolate, item);
}

// #sec-temporal.duration.compare
MaybeHandle<Smi> JSTemporalDuration::Compare(
    Isolate* isolate, Handle<Object> one, Handle<Object> two,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(Smi)}

// #sec-get-temporal.duration.prototype.sign
MaybeHandle<Smi> JSTemporalDuration::Sign(Isolate* isolate,
                                          Handle<JSTemporalDuration> handle) {
  // 1. Let duration be the this value.
  // 2. Perform ? RequireInternalSlot(duration,
  // [[InitializedTemporalDuration]]).
  // 3. Return ! DurationSign(duration.[[Years]], duration.[[Months]],
  // duration.[[Weeks]], duration.[[Days]], duration.[[Hours]],
  // duration.[[Minutes]], duration.[[Seconds]], duration.[[Milliseconds]],
  // duration.[[Microseconds]], duration.[[Nanoseconds]]).
  return Handle<Smi>(Smi::FromInt(DurationSign(
                         handle->years(), handle->months(), handle->weeks(),
                         handle->days(), handle->hours(), handle->minutes(),
                         handle->seconds(), handle->milliseconds(),
                         handle->microseconds(), handle->nanoseconds())),
                     isolate);
}

// #sec-get-temporal.duration.prototype.blank
MaybeHandle<Oddball> JSTemporalDuration::Blank(
    Isolate* isolate, Handle<JSTemporalDuration> handle) {
  // 1. Let duration be the this value.
  // 2. Perform ? RequireInternalSlot(duration,
  // [[InitializedTemporalDuration]]).
  // 3. Let sign be ! DurationSign(duration.[[Years]], duration.[[Months]],
  // duration.[[Weeks]], duration.[[Days]], duration.[[Hours]],
  // duration.[[Minutes]], duration.[[Seconds]], duration.[[Milliseconds]],
  // duration.[[Microseconds]], duration.[[Nanoseconds]]).
  // 4. If sign = 0, return true.
  // 5. Return false.
  int32_t sign = DurationSign(
      handle->years(), handle->months(), handle->weeks(), handle->days(),
      handle->hours(), handle->minutes(), handle->seconds(),
      handle->milliseconds(), handle->microseconds(), handle->nanoseconds());
  return sign == 0 ? isolate->factory()->true_value()
                   : isolate->factory()->false_value();
}

// #sec-temporal.duration.prototype.with
MaybeHandle<JSTemporalDuration> JSTemporalDuration::With(
    Isolate* isolate, Handle<JSTemporalDuration> handle,
    Handle<Object> temporal_duration_like) {
  Factory* factory = isolate->factory();
  if (!temporal_duration_like->IsJSObject()) {
    THROW_NEW_ERROR(isolate, NewTypeError(MessageTemplate::kInvalidArgument),
                    JSTemporalDuration);
  }
  Handle<JSReceiver> receiver =
      Handle<JSReceiver>::cast(temporal_duration_like);
  // 1. Let duration be the this value.
  // 2. Perform ? RequireInternalSlot(duration,
  // [[InitializedTemporalDuration]]).
  // 3. Let temporalDurationLike be ? ToPartialDuration(temporalDurationLike).
  // ToPartialDuration
  // 3. Let any be false.
  bool any = false;
  // 4. For each row of Table 7, except the header row, in table order, do
  // a. Let property be the Property value of the current row.
  // b. Let value be ? Get(temporalDurationLike, property).
  // c. If value is not undefined, then
  // i. Set any to true.
  // ii. Set value to ? ToIntegerOrInfinity(value).
  // iii. Set result's internal slot whose name is the Internal Slot value of
  // the current row to value.
  // 4. If temporalDurationLike.[[Years]] is not undefined, then
  // a . Let years be temporalDurationLike.[[Years]].
  // 5. Else,
  // a. Let years be duration.[[Years]].
#define GET_PROP(name)                                                        \
  int32_t name = handle->name();                                              \
  {                                                                           \
    Handle<Object> value;                                                     \
    ASSIGN_RETURN_ON_EXCEPTION(                                               \
        isolate, value,                                                       \
        JSReceiver::GetProperty(isolate, receiver, factory->name##_string()), \
        JSTemporalDuration);                                                  \
    if (!value->IsUndefined()) {                                              \
      Handle<Object> number;                                                  \
      ASSIGN_RETURN_ON_EXCEPTION(isolate, number,                             \
                                 Object::ToInteger(isolate, value),           \
                                 JSTemporalDuration);                         \
      name = NumberToInt32(*number);                                          \
      any = true;                                                             \
    }                                                                         \
  }

  GET_PROP(years);
  GET_PROP(months);
  GET_PROP(weeks);
  GET_PROP(days);
  GET_PROP(hours);
  GET_PROP(minutes);
  GET_PROP(seconds);
  GET_PROP(milliseconds);
  GET_PROP(microseconds);
  GET_PROP(nanoseconds);
#undef GET_PROP

  // 5. If any is false, then
  if (!any) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR(isolate, NewTypeError(MessageTemplate::kInvalidArgument),
                    JSTemporalDuration);
  }

  // 24. Return ? CreateTemporalDuration(years, months, weeks, days, hours,
  // minutes, seconds, milliseconds, microseconds, nanoseconds).
  return JSTemporal::CreateTemporalDuration(
      isolate, years, months, weeks, days, hours, minutes, seconds,
      milliseconds, microseconds, nanoseconds);
}

// #sec-temporal.duration.prototype.negated
MaybeHandle<JSTemporalDuration> JSTemporalDuration::Negated(
    Isolate* isolate, Handle<JSTemporalDuration> handle) {
  // Let duration be the this value.
  // 2. Perform ? RequireInternalSlot(duration,
  // [[InitializedTemporalDuration]]).
  // 3. Return ? CreateTemporalDuration(−duration.[[Years]],
  // −duration.[[Months]], −duration.[[Weeks]], −duration.[[Days]],
  // −duration.[[Hours]], −duration.[[Minutes]], −duration.[[Seconds]],
  // −duration.[[Milliseconds]], −duration.[[Microseconds]],
  // −duration.[[Nanoseconds]]).

  return JSTemporal::CreateTemporalDuration(
      isolate, -handle->years(), -handle->months(), -handle->weeks(),
      -handle->days(), -handle->hours(), -handle->minutes(), -handle->seconds(),
      -handle->milliseconds(), -handle->microseconds(), -handle->nanoseconds());
}

// #sec-temporal.duration.prototype.abs
MaybeHandle<JSTemporalDuration> JSTemporalDuration::Abs(
    Isolate* isolate, Handle<JSTemporalDuration> handle) {
  // 1. Let duration be the this value.
  // 2. Perform ? RequireInternalSlot(duration,
  // [[InitializedTemporalDuration]]).
  // 3. Return ? CreateTemporalDuration(abs(duration.[[Years]]),
  // abs(duration.[[Months]]), abs(duration.[[Weeks]]), abs(duration.[[Days]]),
  // abs(duration.[[Hours]]), abs(duration.[[Minutes]]),
  // abs(duration.[[Seconds]]), abs(duration.[[Milliseconds]]),
  // abs(duration.[[Microseconds]]), abs(duration.[[Nanoseconds]])).
  return JSTemporal::CreateTemporalDuration(
      isolate, std::abs(handle->years()), std::abs(handle->months()),
      std::abs(handle->weeks()), std::abs(handle->days()),
      std::abs(handle->hours()), std::abs(handle->minutes()),
      std::abs(handle->seconds()), std::abs(handle->milliseconds()),
      std::abs(handle->microseconds()), std::abs(handle->nanoseconds()));
}

// #sec-temporal.duration.prototype.add
MaybeHandle<JSTemporalDuration> JSTemporalDuration::Add(
    Isolate* isolate, Handle<JSTemporalDuration> handle, Handle<Object> other,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalDuration)}

// #sec-temporal.duration.prototype.subtract
MaybeHandle<JSTemporalDuration> JSTemporalDuration::Subtract(
    Isolate* isolate, Handle<JSTemporalDuration> handle, Handle<Object> other,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalDuration)}

// #sec-temporal.duration.prototype.round
MaybeHandle<JSTemporalDuration> JSTemporalDuration::Round(
    Isolate* isolate, Handle<JSTemporalDuration> handle,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalDuration)}

// #sec-temporal.duration.prototype.total
MaybeHandle<Smi> JSTemporalDuration::Total(Isolate* isolate,
                                           Handle<JSTemporalDuration> handle,
                                           Handle<Object> options){
    TEMPORAL_UNIMPLEMENTED(Smi)}

// #sec-temporal.duration.prototype.tostring
MaybeHandle<String> JSTemporalDuration::ToString(
    Isolate* isolate, Handle<JSTemporalDuration> handle,
    Handle<Object> options) {
  // TODO(ftang) - add the right code here . For now do the same as toJSON
  return TemporalDurationToString(
      isolate, handle->years(), handle->months(), handle->weeks(),
      handle->days(), handle->hours(), handle->minutes(), handle->seconds(),
      handle->milliseconds(), handle->microseconds(), handle->nanoseconds(),
      JSTemporal::Precision::kAuto);
}

// #sec-temporal.duration.prototype.tolocalestring
MaybeHandle<String> JSTemporalDuration::ToLocaleString(
    Isolate* isolate, Handle<JSTemporalDuration> handle, Handle<Object> locales,
    Handle<Object> options) {
  // 1. Let duration be the this value.
  // 2. Perform ? RequireInternalSlot(duration,
  // [[InitializedTemporalDuration]]).
  // 3. Return ! TemporalDurationToString(duration.[[Years]],
  // duration.[[Months]], duration.[[Weeks]], duration.[[Days]],
  // duration.[[Hours]], duration.[[Minutes]], duration.[[Seconds]],
  // duration.[[Milliseconds]], duration.[[Microseconds]],
  // duration.[[Nanoseconds]], "auto").
  return TemporalDurationToString(
      isolate, handle->years(), handle->months(), handle->weeks(),
      handle->days(), handle->hours(), handle->minutes(), handle->seconds(),
      handle->milliseconds(), handle->microseconds(), handle->nanoseconds(),
      JSTemporal::Precision::kAuto);
}

// #sec-temporal.duration.prototype.tojson
MaybeHandle<String> JSTemporalDuration::ToJSON(
    Isolate* isolate, Handle<JSTemporalDuration> handle) {
  // 1. Let duration be the this value.
  // 2. Perform ? RequireInternalSlot(duration,
  // [[InitializedTemporalDuration]]).
  // 3. Return ! TemporalDurationToString(duration.[[Years]],
  // duration.[[Months]], duration.[[Weeks]], duration.[[Days]],
  // duration.[[Hours]], duration.[[Minutes]], duration.[[Seconds]],
  // duration.[[Milliseconds]], duration.[[Microseconds]],
  // duration.[[Nanoseconds]], "auto").

  return TemporalDurationToString(
      isolate, handle->years(), handle->months(), handle->weeks(),
      handle->days(), handle->hours(), handle->minutes(), handle->seconds(),
      handle->milliseconds(), handle->microseconds(), handle->nanoseconds(),
      JSTemporal::Precision::kAuto);
}

// #sec-temporal-totemporalduration
MaybeHandle<JSTemporalDuration> JSTemporalDuration::ToTemporalDuration(
    Isolate* isolate, Handle<Object> item) {
  TEMPORAL_UNIMPLEMENTED(JSTemporalDuration)
}

}  // namespace internal
}  // namespace v8
