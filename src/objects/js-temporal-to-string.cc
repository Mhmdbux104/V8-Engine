// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-temporal-to-string.h"

#include <iomanip>
#include <sstream>

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-objects-inl.h"
#include "src/objects/js-temporal-calendar-inl.h"
#include "src/objects/js-temporal-calendar-op.h"
#include "src/objects/js-temporal-create-object.h"
#include "src/objects/js-temporal-duration-inl.h"
#include "src/objects/js-temporal-instant-inl.h"
#include "src/objects/js-temporal-math-inl.h"
#include "src/objects/js-temporal-math.h"
#include "src/objects/js-temporal-options.h"
#include "src/objects/js-temporal-plain-date-time-inl.h"
#include "src/objects/js-temporal-time-zone-inl.h"
#include "src/objects/js-temporal-zoned-date-time-inl.h"
#include "src/objects/js-temporal.h"

namespace v8 {
namespace internal {

using temporal::calendar_op::GetOffsetNanosecondsFor;
using temporal::creator::BuiltinTimeZoneGetPlainDateTimeFor;
using temporal::creator::CreateTemporalInstant;
using temporal::creator::CreateTemporalTimeZoneUTC;
using temporal::math::DurationSign;
using temporal::math::RoundTemporalInstant;
using temporal::options::Precision;
using temporal::options::RoundingMode;
using temporal::options::ShowCalendar;
using temporal::options::ShowOffset;
using temporal::options::ShowTimeZone;
using temporal::options::Unit;

namespace {
// #sec-temporal-formatsecondsstringpart
const std::string FormatSecondsStringPart(int32_t second, int32_t millisecond,
                                          int32_t microsecond,
                                          int32_t nanosecond,
                                          Precision precision) {
  // 1. Assert: second, millisecond, microsecond and nanosecond are integers.
  // 2. If precision is "minute", return "".
  if (precision == Precision::kMinute) {
    return "";
  }
  // 3. Let secondsString be the string-concatenation of the code unit 0x003A
  // (COLON) and second formatted as a two-digit decimal number, padded to the
  // left with zeroes if necessary.
  std::ostringstream seconds_string;
  seconds_string << ':' << std::setfill('0') << std::setw(2) << second;
  // 4. Let fraction be millisecond × 106 + microsecond × 103 + nanosecond.
  int32_t fraction = millisecond * 1000000 + microsecond * 1000 + nanosecond;

  std::ostringstream fraction_oss;
  int32_t precision_len = 9;
  fraction_oss << std::setfill('0') << std::setw(precision_len)
               << std::to_string(fraction);
  std::string fraction_str = fraction_oss.str();

  // 5. If precision is "auto", then
  if (precision == Precision::kAuto) {
    // a. If fraction is 0, return secondsString.
    if (fraction == 0) return seconds_string.str();

    // b. Set fraction to fraction formatted as a nine-digit decimal number,
    // padded to the left with zeroes if necessary. c. Set fraction to the
    // longest possible substring of fraction starting at position 0 and not
    // ending with the code unit 0x0030 (DIGIT ZERO).
    while (precision_len > 0 && fraction_str[precision_len - 1] == '0') {
      precision_len--;
    }
  } else {
    // a. If precision is 0, return secondsString.
    // b. Set fraction to fraction formatted as a nine-digit decimal number,
    // padded to the left with zeroes if necessary.
    if (precision == Precision::k0) return seconds_string.str();
    // c. Set fraction to the substring of fraction from 0 to precision.
    precision_len = static_cast<int32_t>(precision);
  }
  // 7. Return the string-concatenation of secondsString, the code unit 0x002E
  // (FULL STOP), and fraction.
  seconds_string << '.' << fraction_str.substr(0, precision_len);
  return seconds_string.str();
}

const std::string FormatCalendarAnnotation(const std::string& id,
                                           ShowCalendar show_calendar) {
  // 1.Assert: showCalendar is "auto", "always", or "never".
  // 2. If showCalendar is "never", return the empty String.
  if (show_calendar == ShowCalendar::kNever) return "";
  // 3. If showCalendar is "auto" and id is "iso8601", return the empty String.
  if (show_calendar == ShowCalendar::kAuto && id == "iso8601") {
    return "";
  }
  // 4. Return the string-concatenation of "[u-ca=", id, and "]".
  std::ostringstream oss;
  oss << "[u-ca=" << id << "]";
  return oss.str();
}

const std::string PadISOYear(int32_t y) {
  // 1. Assert: y is an integer.
  // 2. If y > 999 and y ≤ 9999, then
  if (y > 999 && y <= 9999) {
    // a. Return y formatted as a four-digit decimal number.
    return std::to_string(y);
  }
  std::ostringstream oss;
  // 3. If y ≥ 0, let yearSign be "+"; otherwise, let yearSign be "-".
  oss << ((y >= 0) ? '+' : '-');
  // 4. Let year be abs(y), formatted as a six-digit decimal number, padded to
  // the left with zeroes as necessary.
  oss << std::setfill('0') << std::setw(6) << std::abs(y);
  // 5. Return the string-concatenation of yearSign and year.
  return oss.str();
}

}  // namespace

namespace temporal {
namespace writer {
MaybeHandle<String> TemporalDurationToString(Isolate* isolate,
                                             const DurationRecord& input,
                                             Precision precision) {
  DurationRecord dur = input;
  // 1. Set seconds to the mathematical value of seconds.
  // 2. Set milliseconds to the mathematical value of milliseconds.
  // 3. Set microseconds to the mathematical value of microseconds.
  // 4. Set nanoseconds to the mathematical value of nanoseconds.
  // 5. Let sign be ! DurationSign(years, months, weeks, days, hours, minutes,
  // seconds, milliseconds, microseconds, nanoseconds).
  int32_t sign = DurationSign(isolate, input);

  // 6. Set microseconds to microseconds + the integral part of nanoseconds /
  // 1000.
  dur.microseconds += static_cast<int>(dur.nanoseconds / 1000);
  // 7. Set nanoseconds to nanoseconds modulo 1000.
  dur.nanoseconds = static_cast<int>(dur.nanoseconds) % 1000;
  // 8. Set milliseconds to milliseconds + the integral part of microseconds /
  // 1000.
  dur.milliseconds += static_cast<int>(dur.microseconds / 1000);
  // 9. Set microseconds to microseconds modulo 1000.
  dur.microseconds = static_cast<int>(dur.microseconds) % 1000;
  // 10. Set seconds to seconds + the integral part of milliseconds / 1000.
  dur.seconds += static_cast<int>(dur.milliseconds / 1000);
  // 11. Set milliseconds to milliseconds modulo 1000.
  dur.milliseconds = static_cast<int>(dur.milliseconds) % 1000;
  // 12. If years, months, weeks, days, hours, minutes, seconds, milliseconds,
  // microseconds, and nanoseconds are all 0, then
  if (dur.years == 0 && dur.months == 0 && dur.weeks == 0 && dur.days == 0 &&
      dur.hours == 0 && dur.minutes == 0 && dur.seconds == 0 &&
      dur.milliseconds == 0 && dur.microseconds == 0 && dur.nanoseconds == 0) {
    // a. Return the string "PT0S".
    return isolate->factory()->NewStringFromStaticChars("PT0S");
  }
  // 13. Let datePart be "".
  std::ostringstream date_part;
  // 14. If years is not 0, then
  // a. Set datePart to the string concatenation of abs(years) formatted as a
  // decimal number and the code unit 0x0059 (LATIN CAPITAL LETTER Y).
  if (dur.years != 0) {
    date_part << std::fixed << std::setprecision(0) << std::abs(dur.years)
              << 'Y';
  }
  // 15. If months is not 0, then
  // a. Set datePart to the string concatenation of datePart,
  // abs(months) formatted as a decimal number, and the code unit
  // 0x004D (LATIN CAPITAL LETTER M).
  if (dur.months != 0) {
    date_part << std::fixed << std::setprecision(0) << std::abs(dur.months)
              << 'M';
  }
  // 16. If weeks is not 0, then
  // a. Set datePart to the string concatenation of datePart,
  // abs(weeks) formatted as a decimal number, and the code unit
  // 0x0057 (LATIN CAPITAL LETTER W).
  if (dur.weeks != 0) {
    date_part << std::fixed << std::setprecision(0) << std::abs(dur.weeks)
              << 'W';
  }
  // 17. If days is not 0, then
  // a. Set datePart to the string concatenation of datePart,
  // abs(days) formatted as a decimal number, and the code unit 0x0044
  // (LATIN CAPITAL LETTER D).
  if (dur.days != 0) {
    date_part << std::fixed << std::setprecision(0) << std::abs(dur.days)
              << 'D';
  }
  // 18. Let timePart be "".
  std::ostringstream time_part;
  // 19. If hours is not 0, then
  // a. Set timePart to the string concatenation of abs(hours) formatted as a
  // decimal number and the code unit 0x0048 (LATIN CAPITAL LETTER H).
  if (dur.hours != 0) {
    time_part << std::fixed << std::setprecision(0) << std::abs(dur.hours)
              << 'H';
  }
  // 20. If minutes is not 0, then
  // a. Set timePart to the string concatenation of timePart,
  // abs(minutes) formatted as a decimal number, and the code unit
  // 0x004D (LATIN CAPITAL LETTER M).
  if (dur.minutes != 0) {
    time_part << std::fixed << std::setprecision(0) << std::abs(dur.minutes)
              << 'M';
  }
  // 21. If any of seconds, milliseconds, microseconds, and nanoseconds are not
  // 0, then
  if (dur.seconds != 0 || dur.milliseconds != 0 || dur.microseconds != 0 ||
      dur.nanoseconds != 0) {
    // a. Let fraction be abs(milliseconds) × 106 + abs(microseconds) × 103 +
    // abs(nanoseconds).
    int32_t fraction = std::abs(dur.milliseconds) * 1000000 +
                       std::abs(dur.microseconds) * 1000 +
                       std::abs(dur.nanoseconds);
    // b. Let decimalPart be fraction formatted as a nine-digit decimal number,
    // padded to the left with zeroes if necessary.
    std::ostringstream decimal_parts_oss;
    int32_t precision_len = 9;
    decimal_parts_oss << std::setfill('0') << std::setw(precision_len)
                      << std::to_string(fraction);
    std::string decimal_parts = decimal_parts_oss.str();

    // c. If precision is "auto", then
    if (precision == Precision::kAuto) {
      // i. Set decimalPart to the longest possible substring of decimalPart
      // starting at position 0 and not ending with the code unit 0x0030 (DIGIT
      // ZERO).
      while (precision_len > 0 && decimal_parts[precision_len - 1] == '0') {
        precision_len--;
      }
    } else if (precision != Precision::k0) {
      // d. Else if precision ≠ 0, then
      // i. Set decimalPart to the substring of decimalPart from 0 to precision.
      precision_len = static_cast<int32_t>(precision);
    }
    decimal_parts = decimal_parts.substr(0, precision_len);
    // e. Let secondsPart be abs(seconds) formatted as a decimal number.
    time_part << std::fixed << std::setprecision(0) << std::abs(dur.seconds);
    // f. If decimalPart is not "", then
    if (decimal_parts.length() > 0) {
      // i. Set secondsPart to the string-concatenation of secondsPart, the code
      // unit 0x002E (FULL STOP), and decimalPart.
      time_part << '.' << decimal_parts;
    }
    // g. Set timePart to the string concatenation of timePart, secondsPart, and
    // the code unit 0x0053 (LATIN CAPITAL LETTER S).
    time_part << 'S';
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
    result << 'T' << time_part.str();
  }
  return isolate->factory()->NewStringFromAsciiChecked(result.str().c_str());
}

MaybeHandle<String> TemporalDateToString(Isolate* isolate, int32_t iso_year,
                                         int32_t iso_month, int32_t iso_day,
                                         Handle<JSReceiver> calendar,
                                         ShowCalendar show_calendar) {
  // 1. Assert: Type(temporalDate) is Object.
  // 2. Assert: temporalDate has an [[InitializedTemporalDate]] internal slot.
  // 6. Let calendarID be ? ToString(temporalDate.[[Calendar]]).
  Handle<String> calendar_id;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, calendar_id,
                             Object::ToString(isolate, calendar), String);
  std::ostringstream result;
  // 3. Let year be ! PadISOYear(temporalDate.[[ISOYear]]).
  result << PadISOYear(iso_year)
         // 4. Let month be temporalDate.[[ISOMonth]] formatted as a two-digit
         // decimal number, padded to the left with a zero if necessary.
         << "-" << std::setfill('0') << std::setw(2)
         << iso_month
         // 5. Let day be temporalDate.[[ISODay]] formatted as a two-digit
         // decimal number, padded to the left with a zero if necessary.
         << "-" << std::setfill('0') << std::setw(2)
         << iso_day
         // 7. Let calendar be ! FormatCalendarAnnotation(calendarID,
         // showCalendar).
         << FormatCalendarAnnotation(calendar_id->ToCString().get(),
                                     show_calendar);
  // 8. Return the string-concatenation of year, the code unit 0x002D
  // (HYPHEN-MINUS), month, the code unit 0x002D (HYPHEN-MINUS), day, and
  // calendar.
  return isolate->factory()->NewStringFromAsciiChecked(result.str().c_str());
}

MaybeHandle<String> TemporalTimeToString(Isolate* isolate, int32_t hour,
                                         int32_t minute, int32_t second,
                                         int32_t millisecond,
                                         int32_t microsecond,
                                         int32_t nanosecond,
                                         Precision precision) {
  // 1. Assert: hour, minute, second, millisecond, microsecond and nanosecond
  // are integers.
  std::ostringstream result;
  // 2. Let hour be hour formatted as a two-digit decimal number, padded to the
  // left with a zero if necessary.
  // 3. Let minute be minute formatted as a two-digit decimal number, padded to
  // the left with a zero if necessary.
  // 4. Let seconds be ! FormatSecondsStringPart(second, millisecond,
  // microsecond, nanosecond, precision).
  // 5. Return the string-concatenation of hour, the code unit 0x003A (COLON),
  // minute, and seconds.
  result << std::setfill('0') << std::setw(2) << hour << ':'
         << std::setfill('0') << std::setw(2) << minute
         << FormatSecondsStringPart(second, millisecond, microsecond,
                                    nanosecond, precision);
  return isolate->factory()->NewStringFromAsciiChecked(result.str().c_str());
}

Maybe<std::string> TemporalDateTimeToStdString(
    Isolate* isolate, int32_t iso_year, int32_t iso_month, int32_t iso_day,
    int32_t hour, int32_t minute, int32_t second, int32_t millisecond,
    int32_t microsecond, int32_t nanosecond, Handle<JSReceiver> calendar,
    Precision precision, ShowCalendar show_calendar) {
  // 8. Let calendarID be ? ToString(calendar).
  Handle<String> calendar_id;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(isolate, calendar_id,
                                   Object::ToString(isolate, calendar),
                                   Nothing<std::string>());
  // 1. Assert: isoYear, isoMonth, isoDay, hour, minute, second, millisecond,
  // microsecond, and nanosecond are integers.
  std::ostringstream result;
  // 2. Let year be ! PadISOYear(isoYear).
  result << PadISOYear(iso_year)
         // 3. Let month be isoMonth formatted as a two-digit decimal number,
         // padded to the left with a zero if necessary.
         << '-' << std::setfill('0') << std::setw(2)
         << iso_month
         // 4. Let day be isoDay formatted as a two-digit decimal number, padded
         // to the left with a zero if necessary.
         << '-' << std::setfill('0') << std::setw(2)
         << iso_day
         // 5. Let hour be hour formatted as a two-digit decimal number, padded
         // to the left with a zero if necessary.
         << 'T' << std::setfill('0') << std::setw(2) << hour
         << ':'
         // 6. Let minute be minute formatted as a two-digit decimal number,
         // padded to the left with a zero if necessary.
         << std::setfill('0') << std::setw(2)
         << minute
         // 7. Let seconds be ! FormatSecondsStringPart(second, millisecond,
         // microsecond, nanosecond, precision).
         << FormatSecondsStringPart(second, millisecond, microsecond,
                                    nanosecond, precision)
         // 9. Let calendarString be ! FormatCalendarAnnotation(calendarID,
         // showCalendar).
         << FormatCalendarAnnotation(calendar_id->ToCString().get(),
                                     show_calendar);
  // 10. Return the string-concatenation of year, the code unit 0x002D
  // (HYPHEN-MINUS), month, the code unit 0x002D (HYPHEN-MINUS), day, 0x0054
  // (LATIN CAPITAL LETTER T), hour, the code unit 0x003A (COLON), minute,
  return Just<std::string>(result.str());
}
MaybeHandle<String> TemporalDateTimeToString(
    Isolate* isolate, int32_t iso_year, int32_t iso_month, int32_t iso_day,
    int32_t hour, int32_t minute, int32_t second, int32_t millisecond,
    int32_t microsecond, int32_t nanosecond, Handle<JSReceiver> calendar,
    Precision precision, ShowCalendar show_calendar) {
  Maybe<std::string> maybe_result = TemporalDateTimeToStdString(
      isolate, iso_year, iso_month, iso_day, hour, minute, second, millisecond,
      microsecond, nanosecond, calendar, precision, show_calendar);
  MAYBE_RETURN(maybe_result, Handle<String>());
  return isolate->factory()->NewStringFromAsciiChecked(
      maybe_result.FromJust().c_str());
}

MaybeHandle<String> TemporalYearMonthToString(
    Isolate* isolate, int32_t iso_year, int32_t iso_month, int32_t iso_day,
    Handle<JSReceiver> calendar, ShowCalendar show_calendar) {
  Handle<String> calendar_id;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, calendar_id,
                             Object::ToString(isolate, calendar), String);
  std::string calendar_str = calendar_id->ToCString().get();
  // 1. Assert: Type(yearMonth) is Object.
  // 2. Assert: yearMonth has an [[InitializedTemporalYearMonth]] internal slot.
  std::ostringstream result;
  // 3. Let year be ! PadISOYear(yearMonth.[[ISOYear]]).
  result << PadISOYear(iso_year)
         // 4. Let month be yearMonth.[[ISOMonth]] formatted as a two-digit
         // decimal number, padded to the left with a zero if necessary.
         // 5. Let result be the string-concatenation of year, the code unit
         // 0x002D (HYPHEN-MINUS), and month.
         << '-' << std::setfill('0') << std::setw(2) << iso_month;
  // 6. Let calendarID be ? ToString(yearMonth.[[Calendar]]).
  // 7. If calendarID is not "iso8601", then
  if (calendar_str != "iso8601") {
    // a. Let day be yearMonth.[[ISODay]] formatted as a two-digit decimal
    // number, padded to the left with a zero if necessary. b. Set result to the
    // string-concatenation of result, the code unit 0x002D (HYPHEN-MINUS), and
    // day.
    result << '-' << std::setfill('0') << std::setw(2) << iso_day;
  }
  // 8. Let calendarString be ! FormatCalendarAnnotation(calendarID,
  // showCalendar).
  // 9. If calendarString is not the empty String, then
  // a. Set result to the string-concatenation of result and calendarString.
  result << FormatCalendarAnnotation(calendar_str, show_calendar);
  // 10. Return result.
  return isolate->factory()->NewStringFromAsciiChecked(result.str().c_str());
}

MaybeHandle<String> TemporalMonthDayToString(Isolate* isolate, int32_t iso_year,
                                             int32_t iso_month, int32_t iso_day,
                                             Handle<JSReceiver> calendar,
                                             ShowCalendar show_calendar) {
  Handle<String> calendar_id;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, calendar_id,
                             Object::ToString(isolate, calendar), String);
  std::string calendar_str = calendar_id->ToCString().get();
  // 1. Assert: Type(monthDay) is Object.
  // 2. Assert: monthDay has an [[InitializedTemporalMonthDay]] internal slot.
  std::ostringstream result;
  // 3. Let month be monthDay.[[ISOMonth]] formatted as a two-digit decimal
  // number, padded to the left with a zero if necessary.
  // 4. Let day be monthDay.[[ISODay]] formatted as a two-digit decimal number,
  // padded to the left with a zero if necessary.
  // 5. Let result be the string-concatenation of month, the code unit 0x002D
  // (HYPHEN-MINUS), and day.
  // 6. Let calendarID be ? ToString(monthDay.[[Calendar]]).
  // 7. If calendarID is not "iso8601", then
  if (calendar_str != "iso8601") {
    // a. Let year be ! PadISOYear(monthDay.[[ISOYear]]).
    result << PadISOYear(iso_year)
           // b. Set result to the string-concatenation of year, the code unit
           // 0x002D (HYPHEN-MINUS), and result.
           << '-';
  }
  result << std::setfill('0') << std::setw(2) << iso_month << "-"
         << std::setfill('0') << std::setw(2) << iso_day;
  // 8. Let calendarString be ! FormatCalendarAnnotation(calendarID,
  // showCalendar).
  // 9. If calendarString is not the empty String, then
  // a. Set result to the string-concatenation of result and calendarString.
  result << FormatCalendarAnnotation(calendar_str, show_calendar);
  // 10. Return result.
  return isolate->factory()->NewStringFromAsciiChecked(result.str().c_str());
}

MaybeHandle<String> TemporalInstantToString(Isolate* isolate,
                                            Handle<JSTemporalInstant> instant,
                                            Handle<Object> time_zone_obj,
                                            Precision precision) {
  // 1. Assert: Type(instant) is Object.
  // 2. Assert: instant has an [[InitializedTemporalInstant]] internal slot.
  // 3. Let outputTimeZone be timeZone.
  Handle<JSTemporalTimeZone> output_time_zone;

  // 4. If outputTimeZone is undefined, then
  if (time_zone_obj->IsUndefined()) {
    // a. Set outputTimeZone to ? CreateTemporalTimeZone("UTC").
    ASSIGN_RETURN_ON_EXCEPTION(isolate, output_time_zone,
                               CreateTemporalTimeZoneUTC(isolate), String);
  } else {
    CHECK(time_zone_obj->IsJSTemporalTimeZone());
    output_time_zone = Handle<JSTemporalTimeZone>::cast(time_zone_obj);
  }

  // 5. Let isoCalendar be ? GetISO8601Calendar().
  Handle<JSTemporalCalendar> iso_calendar;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, iso_calendar,
                             JSTemporalCalendar::GetISO8601Calendar(isolate),
                             String);
  // 6. Let dateTime be ? BuiltinTimeZoneGetPlainDateTimeFor(outputTimeZone,
  // instant, isoCalendar).
  Handle<JSTemporalPlainDateTime> date_time;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, date_time,
      BuiltinTimeZoneGetPlainDateTimeFor(isolate, output_time_zone, instant,
                                         iso_calendar),
      String);
  // 7. Let dateTimeString be ? TemporalDateTimeToString(dateTime.[[ISOYear]],
  // dateTime.[[ISOMonth]], dateTime.[[ISODay]], dateTime.[[ISOHour]],
  // dateTime.[[ISOMinute]], dateTime.[[ISOSecond]],
  // dateTime.[[ISOMillisecond]], dateTime.[[ISOMicrosecond]],
  // dateTime.[[ISONanosecond]], undefined, precision, "never").

  Maybe<std::string> maybe_date_time_string = TemporalDateTimeToStdString(
      isolate, date_time->iso_year(), date_time->iso_month(),
      date_time->iso_day(), date_time->iso_hour(), date_time->iso_minute(),
      date_time->iso_second(), date_time->iso_millisecond(),
      date_time->iso_microsecond(), date_time->iso_nanosecond(),
      iso_calendar,  // Unimportant due to ShowCalendar::kNever
      precision, ShowCalendar::kNever);
  MAYBE_RETURN(maybe_date_time_string, Handle<String>());
  std::ostringstream result;
  result << maybe_date_time_string.FromJust();
  // 8. If timeZone is undefined, then
  if (time_zone_obj->IsUndefined()) {
    // a. Let timeZoneString be "Z".
    result << 'Z';
  } else {
    // 9. Else,
    // a. Let timeZoneString be ? BuiltinTimeZoneGetOffsetStringFor(timeZone,
    // instant).
    CHECK(time_zone_obj->IsJSReceiver());
    Handle<JSReceiver> time_zone = Handle<JSReceiver>::cast(time_zone_obj);
    Maybe<std::string> maybe_time_zone_string =
        BuiltinTimeZoneGetOffsetStdStringFor(isolate, time_zone, instant);
    MAYBE_RETURN(maybe_time_zone_string, Handle<String>());
    result << maybe_time_zone_string.FromJust();
  }
  // 10. Return the string-concatenation of dateTimeString and timeZoneString.
  return isolate->factory()->NewStringFromAsciiChecked(result.str().c_str());
}

// #sec-temporal-temporalzoneddatetimetostring
MaybeHandle<String> TemporalZonedDateTimeToString(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time,
    Precision precision, ShowCalendar show_calendar,
    ShowTimeZone show_time_zone, ShowOffset show_offset, double increment,
    Unit unit, RoundingMode rounding_mode) {
  Maybe<std::string> maybe_result = TemporalZonedDateTimeToStdString(
      isolate, zoned_date_time, precision, show_calendar, show_time_zone,
      show_offset, increment, unit, rounding_mode);
  MAYBE_RETURN(maybe_result, Handle<String>());
  return isolate->factory()->NewStringFromAsciiChecked(
      maybe_result.FromJust().c_str());
}

Maybe<std::string> TemporalZonedDateTimeToStdString(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time,
    Precision precision, ShowCalendar show_calendar,
    ShowTimeZone show_time_zone, ShowOffset show_offset, double increment,
    Unit unit, RoundingMode rounding_mode) {
  std::ostringstream output;
  // 5. Let ns be ? RoundTemporalInstant(zonedDateTime.[[Nanoseconds]],
  // increment, unit, roundingMode).
  Handle<BigInt> ns;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, ns,
      RoundTemporalInstant(
          isolate, Handle<BigInt>(zoned_date_time->nanoseconds(), isolate),
          increment, unit, rounding_mode),
      Nothing<std::string>());

  // 6. Let timeZone be zonedDateTime.[[TimeZone]].
  Handle<JSReceiver> time_zone =
      Handle<JSReceiver>(zoned_date_time->time_zone(), isolate);
  // 7. Let instant be ! CreateTemporalInstant(ns).
  Handle<JSTemporalInstant> instant;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(isolate, instant,
                                   CreateTemporalInstant(isolate, ns),
                                   Nothing<std::string>());

  // 8. Let isoCalendar be ! GetISO8601Calendar().
  Handle<JSTemporalCalendar> iso_calendar;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, iso_calendar, JSTemporalCalendar::GetISO8601Calendar(isolate),
      Nothing<std::string>());

  // 9. Let temporalDateTime be ? BuiltinTimeZoneGetPlainDateTimeFor(timeZone,
  // instant, isoCalendar).
  Handle<JSTemporalPlainDateTime> temporal_date_time;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, temporal_date_time,
      BuiltinTimeZoneGetPlainDateTimeFor(isolate, time_zone, instant,
                                         iso_calendar),
      Nothing<std::string>());
  // 10. Let dateTimeString be ?
  // TemporalDateTimeToString(temporalDateTime.[[ISOYear]],
  // temporalDateTime.[[ISOMonth]], temporalDateTime.[[ISODay]],
  // temporalDateTime.[[ISOHour]], temporalDateTime.[[ISOMinute]],
  // temporalDateTime.[[ISOSecond]], temporalDateTime.[[ISOMillisecond]],
  // temporalDateTime.[[ISOMicrosecond]], temporalDateTime.[[ISONanosecond]],
  // isoCalendar, precision, "never").
  Maybe<std::string> maybe_date_time_string = TemporalDateTimeToStdString(
      isolate, temporal_date_time->iso_year(), temporal_date_time->iso_month(),
      temporal_date_time->iso_day(), temporal_date_time->iso_hour(),
      temporal_date_time->iso_minute(), temporal_date_time->iso_second(),
      temporal_date_time->iso_millisecond(),
      temporal_date_time->iso_microsecond(),
      temporal_date_time->iso_nanosecond(), iso_calendar, precision,
      ShowCalendar::kNever);
  MAYBE_RETURN(maybe_date_time_string, Nothing<std::string>());
  output << maybe_date_time_string.FromJust();

  // 11. If showOffset is "never", then
  if (show_offset == ShowOffset::kNever) {
    // a. Let offsetString be the empty String.
    // 12. Else,
  } else {
    // a. Let offsetString be ? BuiltinTimeZoneGetOffsetStringFor(timeZone,
    // instant).
    Maybe<std::string> maybe_offset_string =
        BuiltinTimeZoneGetOffsetStdStringFor(isolate, time_zone, instant);
    MAYBE_RETURN(maybe_offset_string, Nothing<std::string>());
    output << maybe_offset_string.FromJust();
  }

  // 13. If showTimeZone is "never", then
  if (show_time_zone == ShowTimeZone::kNever) {
    // a. Let timeZoneString be the empty String.
    // 14. Else,
  } else {
    // a. Let timeZoneID be ? ToString(timeZone).
    Handle<String> time_zone_id;
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(isolate, time_zone_id,
                                     Object::ToString(isolate, time_zone),
                                     Nothing<std::string>());
    // b. Let timeZoneString be the string-concatenation of the code unit 0x005B
    // (LEFT SQUARE BRACKET), timeZoneID, and the code unit 0x005D (RIGHT SQUARE
    // BRACKET).
    output << "[" << time_zone_id->ToCString().get() << "]";
  }
  // 15. Let calendarID be ? ToString(zonedDateTime.[[Calendar]]).
  Handle<String> calendar_id;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, calendar_id,
      Object::ToString(
          isolate, Handle<JSReceiver>(zoned_date_time->calendar(), isolate)),
      Nothing<std::string>());
  // 16. Let calendarString be ! FormatCalendarAnnotation(calendarID,
  // showCalendar).
  output << FormatCalendarAnnotation(calendar_id->ToCString().get(),
                                     show_calendar);
  // 17. Return the string-concatenation of dateTimeString, offsetString,
  // timeZoneString, and calendarString.
  return Just(output.str());
}

// #sec-temporal-temporalzoneddatetimetostring
MaybeHandle<String> TemporalZonedDateTimeToString(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time,
    Precision precision, ShowCalendar show_calendar,
    ShowTimeZone show_time_zone, ShowOffset show_offset) {
  // 1. Assert: Type(zonedDateTime) is Object and zonedDateTime has an
  // [[InitializedTemporalZonedDateTime]] internal slot.
  // 2. If increment is not present, set it to 1.
  // 3. If unit is not present, set it to "nanosecond".
  // 4. If roundingMode is not present, set it to "trunc".
  return TemporalZonedDateTimeToString(
      isolate, zoned_date_time, precision, show_calendar, show_time_zone,
      show_offset, 1, Unit::kNanosecond, RoundingMode::kTrunc);
}

// #sec-temporal-formattimezoneoffsetstring
std::string FormatTimeZoneOffsetString(int64_t offset_nanoseconds) {
  // 1. Assert: offsetNanoseconds is an integer.
  // 2. If offsetNanoseconds ≥ 0, let sign be "+"; otherwise, let sign be "-".
  char sign = (offset_nanoseconds >= 0) ? '+' : '-';
  // 3. Let nanoseconds be abs(offsetNanoseconds) modulo 109.
  int64_t nanoseconds = abs(offset_nanoseconds) % 1000000000;
  // 4. Let seconds be floor(offsetNanoseconds / 109) modulo 60.
  int64_t seconds = (offset_nanoseconds / 1000000000) % 60;
  // 5. Let minutes be floor(offsetNanoseconds / (6 × 1010)) modulo 60.
  int64_t minutes = (offset_nanoseconds / 60000000000) % 60;
  // 6. Let hours be floor(offsetNanoseconds / (3.6 × 1012)).
  int64_t hours = offset_nanoseconds / 3600000000000;
  // 7. Let h be hours, formatted as a two-digit decimal number, padded to the
  // left with a zero if necessary.
  // 8. Let m be minutes, formatted as a two-digit decimal number, padded to the
  // left with a zero if necessary.
  // 9. Let s be seconds, formatted as a two-digit decimal number, padded to the
  // left with a zero if necessary.
  // 10. If nanoseconds ≠ 0, then
  std::ostringstream post;
  if (nanoseconds != 0) {
    // a. Let fraction be nanoseconds, formatted as a nine-digit decimal number,
    // padded to the left with zeroes if necessary.
    std::ostringstream fraction_oss;
    int32_t precision_len = 9;
    fraction_oss << std::setfill('0') << std::setw(precision_len)
                 << std::to_string(nanoseconds);
    std::string fraction_str = fraction_oss.str();
    // b. Set fraction to the longest possible substring of fraction starting at
    // position 0 and not ending with the code unit 0x0030 (DIGIT ZERO).
    while (precision_len > 0 && fraction_str[precision_len - 1] == '0') {
      precision_len--;
    }
    // c. Let post be the string-concatenation of the code unit 0x003A (COLON),
    // s, the code unit 0x002E (FULL STOP), and fraction.
    post << ':' << std::setfill('0') << std::setw(2) << seconds << '.'
         << fraction_str.substr(0, precision_len);
    // 11. Else if seconds ≠ 0, then
  } else if (seconds != 0) {
    // a. Let post be the string-concatenation of the code unit 0x003A (COLON)
    // and s.
    post << ':' << std::setfill('0') << std::setw(2) << seconds;
  }
  // 12. Return the string-concatenation of sign, h, the code unit 0x003A
  // (COLON), m, and post.
  std::ostringstream result;
  result << sign << std::setfill('0') << std::setw(2) << hours << ':'
         << std::setfill('0') << std::setw(2) << minutes << post.str();
  return result.str();
}

// #sec-temporal-builtintimezonegetoffsetstringfor
MaybeHandle<String> BuiltinTimeZoneGetOffsetStringFor(
    Isolate* isolate, Handle<JSReceiver> time_zone,
    Handle<JSTemporalInstant> instant) {
  Maybe<std::string> maybe_result =
      BuiltinTimeZoneGetOffsetStdStringFor(isolate, time_zone, instant);
  MAYBE_RETURN(maybe_result, Handle<String>());
  return isolate->factory()->NewStringFromAsciiChecked(
      maybe_result.FromJust().c_str());
}

Maybe<std::string> BuiltinTimeZoneGetOffsetStdStringFor(
    Isolate* isolate, Handle<JSReceiver> time_zone,
    Handle<JSTemporalInstant> instant) {
  // 1. Let offsetNanoseconds be ? GetOffsetNanosecondsFor(timeZone, instant).
  Maybe<int64_t> maybe_offset_nanoseconds =
      GetOffsetNanosecondsFor(isolate, time_zone, instant);
  MAYBE_RETURN(maybe_offset_nanoseconds, Nothing<std::string>());
  int64_t offset_nanoseconds = maybe_offset_nanoseconds.FromJust();

  // 2. Return ! FormatTimeZoneOffsetString(offsetNanoseconds).
  return Just(FormatTimeZoneOffsetString(offset_nanoseconds));
}

}  // namespace writer
}  // namespace temporal
}  // namespace internal
}  // namespace v8
