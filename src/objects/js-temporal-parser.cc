// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-temporal-parser.h"

#include <iomanip>
#include <sstream>

#include "src/date/dateparser-inl.h"
#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-objects-inl.h"
#include "src/objects/js-temporal-math-inl.h"
#include "src/objects/js-temporal.h"

namespace v8 {
namespace internal {
using temporal::math::IsValidISODate;
using temporal::math::IsValidTime;

#define PARSER_UNIMPLEMENTED UNIMPLEMENTED

namespace temporal {
namespace parser {
// #sec-temporal-parsetemporalinstantstring
Maybe<InstantRecord> ParseTemporalInstantString(Isolate* isolate,
                                                Handle<String> iso_string) {
  // 1. Assert: Type(isoString) is String.
  // 2. If isoString does not satisfy the syntax of a TemporalInstantString
  // (see 13.33), then
  //  a. Throw a RangeError exception.
  // 3. Let result be ! ParseISODateTime(isoString).
  Maybe<DateTimeRecord> maybe_result = ParseISODateTime(isolate, iso_string);
  MAYBE_RETURN(maybe_result, Nothing<InstantRecord>());
  DateTimeRecord parsed = maybe_result.FromJust();
  // 4. Let timeZoneResult be ? ParseTemporalTimeZoneString(isoString).
  Maybe<TimeZoneRecord> maybe_time_zone_result =
      ParseTemporalTimeZoneString(isolate, iso_string);
  MAYBE_RETURN(maybe_time_zone_result, Nothing<InstantRecord>());
  TimeZoneRecord time_zone_result = maybe_time_zone_result.FromJust();
  // 5. Assert: timeZoneResult.[[OffsetString]] is not undefined.
  // 6. Return the new Record { [[Year]]: result.[[Year]],
  // [[Month]]: result.[[Month]], [[Day]]: result.[[Day]],
  // [[Hour]]: result.[[Hour]], [[Minute]]: result.[[Minute]],
  // [[Second]]: result.[[Second]],
  // [[Millisecond]]: result.[[Millisecond]],
  // [[Microsecond]]: result.[[Microsecond]],
  // [[Nanosecond]]: result.[[Nanosecond]],
  // [[TimeZoneOffsetString]]: timeZoneResult.[[OffsetString]] }.
  InstantRecord result;
  result.year = parsed.year;
  result.month = parsed.month;
  result.day = parsed.day;
  result.hour = parsed.hour;
  result.minute = parsed.minute;
  result.second = parsed.second;
  result.millisecond = parsed.millisecond;
  result.microsecond = parsed.microsecond;
  result.nanosecond = parsed.nanosecond;
  result.offset_string = time_zone_result.offset_string;
  return Just(result);
}

// #sec-temporal-parsetemporalzoneddatetimestring
Maybe<ZonedDateTimeRecord> ParseTemporalZonedDateTimeString(
    Isolate* isolate, Handle<String> iso_string) {
  ZonedDateTimeRecord result;
  result.year = result.month = result.day = result.hour = result.minute =
      result.second = result.millisecond = result.microsecond =
          result.nanosecond = 2;
  PARSER_UNIMPLEMENTED();
  return Just(result);
}

// #sec-temporal-parsetemporalcalendarstring
Maybe<std::string> ParseTemporalCalendarString(Isolate* isolate,
                                               Handle<String> iso_string) {
  // 1. Assert: Type(isoString) is String.
  // 2. If isoString does not satisfy the syntax of a TemporalCalendarString
  // (see 13.33), then a. Throw a RangeError exception.
  // 3. Let id be the part of isoString produced by the CalendarName production,
  // or undefined if not present.
  // 4. If id is undefined, then
  // a. Return "iso8601".
  // 5. Return id.
  std::string result;
  result = "iso8601";
  PARSER_UNIMPLEMENTED();
  return Just(result);
}

namespace {
Maybe<DateRecord> ParseTemporalDateStringCommon(Isolate* isolate,
                                                Handle<String> iso_string) {
  // 3. Let result be ? ParseISODateTime(isoString).
  Maybe<DateTimeRecord> maybe_result = ParseISODateTime(isolate, iso_string);
  MAYBE_RETURN(maybe_result, Nothing<DateRecord>());
  DateTimeRecord parsed = maybe_result.FromJust();

  DateRecord result;
  result.year = parsed.year;
  result.month = parsed.month;
  result.day = parsed.day;
  result.calendar = parsed.calendar;
  // 4. Return the new Record { [[Year]]: result.[[Year]], [[Month]]:
  // result.[[Month]], [[Day]]: result.[[Day]], [[Calendar]]:
  // result.[[Calendar]] }.
  return Just(result);
}
}  // namespace
// #sec-temporal-parsetemporaldatestring
Maybe<DateRecord> ParseTemporalDateString(Isolate* isolate,
                                          Handle<String> iso_string) {
  // 2. If isoString does not satisfy the syntax of a TemporalDateString
  // (see 13.33), then a. Throw a RangeError exception.
  if (iso_string->length() < 8) {
    // TODO(ftang) remove above hack
    THROW_NEW_ERROR_RETURN_VALUE(
        isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
        Nothing<DateRecord>());
  }
  return ParseTemporalDateStringCommon(isolate, iso_string);
}

// #sec-temporal-parsetemporalyearmonthstring
Maybe<DateRecord> ParseTemporalYearMonthString(Isolate* isolate,
                                               Handle<String> iso_string) {
  // 2. If isoString does not satisfy the syntax of a TemporalYearMonthString
  // (see 13.33), then a. Throw a RangeError exception.
  return ParseTemporalDateStringCommon(isolate, iso_string);
}
// #sec-temporal-parsetemporalmonthdaystring
Maybe<DateRecord> ParseTemporalMonthDayString(Isolate* isolate,
                                              Handle<String> iso_string) {
  // 2. If isoString does not satisfy the syntax of a TemporalMonthDayString
  // (see 13.33), then a. Throw a RangeError exception.
  return ParseTemporalDateStringCommon(isolate, iso_string);
}

// #sec-temporal-parseisodatetime
Maybe<DateTimeRecord> ParseISODateTime(Isolate* isolate,
                                       Handle<String> iso_string) {
  iso_string = String::Flatten(isolate, iso_string);
  double out[DateParser::OUTPUT_SIZE];
  DisallowGarbageCollection no_gc;
  String::FlatContent str_content = iso_string->GetFlatContent(no_gc);
  bool valid;
  if (str_content.IsOneByte()) {
    valid = DateParser::Parse(isolate, str_content.ToOneByteVector(), out);
  } else {
    valid = DateParser::Parse(isolate, str_content.ToUC16Vector(), out);
  }
  if (!valid) {
    THROW_NEW_ERROR_RETURN_VALUE(
        isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
        Nothing<DateTimeRecord>());
  }

  DateTimeRecord result;
  result.year = out[DateParser::YEAR];
  result.month = out[DateParser::MONTH] + 1;
  result.day = out[DateParser::DAY];
  // 16. If ! IsValidISODate(year, month, day) is false, throw a RangeError
  // exception.
  if (!IsValidISODate(isolate, result.year, result.month, result.day)) {
    return Nothing<DateTimeRecord>();
  }
  result.hour = out[DateParser::HOUR];
  result.minute = out[DateParser::MINUTE];
  result.second = out[DateParser::SECOND];
  result.millisecond = out[DateParser::MILLISECOND];
  result.microsecond =
      static_cast<int32_t>(std::floor(out[DateParser::MILLISECOND] * 1e3)) %
      1000;
  result.nanosecond =
      static_cast<int32_t>(std::floor(out[DateParser::MILLISECOND] * 1e6)) %
      1000000;
  // TODO(ftang) result.calendar = ...
  //
  // 17. If ! IsValidTime(hour, minute, second, millisecond, microsecond,
  // nanosecond) is false, throw a RangeError exception.
  if (!IsValidTime(isolate, result.hour, result.minute, result.second,
                   result.millisecond, result.microsecond, result.nanosecond)) {
    return Nothing<DateTimeRecord>();
  }
  // 18. Return the new Record { [[Year]]: year, [[Month]]: month, [[Day]]: day,
  // [[Hour]]: hour, [[Minute]]: minute, [[Second]]: second, [[Millisecond]]:
  // millisecond, [[Microsecond]]: microsecond, [[Nanosecond]]: nanosecond,
  // [[Calendar]]: calendar }.
  return Just(result);
}
// #sec-temporal-parsetemporaldatetimestring
Maybe<DateTimeRecord> ParseTemporalDateTimeString(Isolate* isolate,
                                                  Handle<String> iso_string) {
  // 1. Assert: Type(isoString) is String.
  // 2. If isoString does not satisfy the syntax of a TemporalDateTimeString
  // (see 13.33), then a. Throw a RangeError exception.
  // 3. Let result be ? ParseISODateTime(isoString).
  // 4. Return result.
  return ParseISODateTime(isolate, iso_string);
}

namespace {
struct ParsedDuration {
  int32_t years;
  int32_t months;
  int32_t weeks;
  int32_t days;
  int32_t hours;
  int32_t minutes;
  int32_t seconds;
  double hours_fraction;
  double minutes_fraction;
  double seconds_fraction;
};

template <typename Char>
bool ParseDurationDate(base::Vector<Char> str, size_t cur, int sign,
                       ParsedDuration* output) {
  bool accept_years = true;
  bool accept_months = true;
  bool accept_weeks = true;
  bool accept_days = true;
  while (cur < str.size()) {
    if (str[cur] == 'T' || str[cur] == 't') {
      return ParseDurationTime(str, cur, sign, output);
    }
    int number = 0;
    int digits = 0;
    while ((cur < str.size()) && ('0' <= str[cur]) && (str[cur] <= '9')) {
      number = number * 10 + static_cast<int>(str[cur] - '0');
      digits++;
      cur++;
    }
    if (digits == 0) {
      return false;
    }
    if (cur >= str.size()) {
      return false;
    }
    switch (str[cur]) {
      case 'Y':
      case 'y':
        if (!accept_years) {
          return false;
        }
        output->years = sign * number;
        cur++;
        accept_years = false;
        if (cur == str.size()) {
          return true;
        }
        continue;
      case 'M':
      case 'm':
        if (!accept_months) {
          return false;
        }
        output->months = sign * number;
        cur++;
        accept_years = accept_months = false;
        if (cur == str.size()) {
          return true;
        }
        continue;
      case 'W':
      case 'w':
        if (!accept_weeks) {
          return false;
        }
        output->weeks = sign * number;
        cur++;
        accept_years = accept_months = accept_weeks = false;
        if (cur == str.size()) {
          return true;
        }
        continue;
      case 'D':
      case 'd':
        if (!accept_days) {
          return false;
        }
        output->days = sign * number;
        cur++;
        accept_years = accept_months = accept_weeks = accept_days = false;
        if (cur == str.size()) {
          return true;
        }
        continue;
      default:
        return false;
    }
  }
  return false;
}

template <typename Char>
bool ParseDurationTime(base::Vector<Char> str, size_t cur, int sign,
                       ParsedDuration* output) {
  if (cur < str.size()) {
    if (str[cur] == 'T' || str[cur] == 't') {
      cur++;
    } else {
      return false;
    }
  }
  bool accept_hours = true;
  bool accept_minutes = true;
  bool accept_seconds = true;
  while (cur < str.size()) {
    int number = 0;
    int digits = 0;
    int fraction = 0;
    int fraction_digits = 0;
    while ((cur < str.size()) && ('0' <= str[cur]) && (str[cur] <= '9')) {
      number = number * 10 + static_cast<int>(str[cur] - '0');
      digits++;
      cur++;
    }
    if (digits == 0) {
      return false;
    }
    if (cur >= str.size()) {
      return false;
    }
    if (str[cur] == '.' || str[cur] == ',') {
      cur++;
      while ((cur < str.size()) && ('0' <= str[cur]) && (str[cur] <= '9')) {
        fraction = fraction * 10 + static_cast<int>(str[cur] - '0');
        fraction_digits++;
        cur++;
      }
      if (fraction_digits < 1 || fraction_digits > 9) {
        return false;
      }
      if (cur >= str.size()) {
        return false;
      }
    }
    switch (str[cur]) {
      case 'H':
      case 'h':
        if (!accept_hours) {
          return false;
        }
        output->hours = sign * number;
        output->hours_fraction = sign * fraction;
        while (fraction_digits++ < 9) {
          output->hours_fraction *= 10.0;
        }
        cur++;
        accept_hours = false;
        if (cur == str.size()) {
          return true;
        }
        continue;
      case 'M':
      case 'm':
        if (!accept_minutes) {
          return false;
        }
        output->minutes = sign * number;
        output->minutes_fraction = sign * fraction;
        while (fraction_digits++ < 9) {
          output->minutes_fraction *= 10.0;
        }
        cur++;
        accept_hours = accept_minutes = false;
        if (cur == str.size()) {
          return true;
        }
        continue;
      case 'S':
      case 's':
        if (!accept_seconds) {
          return false;
        }
        output->seconds = sign * number;
        output->seconds_fraction = sign * fraction;
        while (fraction_digits++ < 9) {
          output->seconds_fraction *= 10.0;
        }
        cur++;
        if (cur == str.size()) {
          return true;
        }
        return false;
      default:
        return false;
    }
  }
  return false;
}

template <typename Char>
bool ParseTemporalDurationString(base::Vector<Char> str,
                                 ParsedDuration* output) {
  output->years = output->months = output->weeks = output->days =
      output->hours = output->minutes = output->seconds = 0;
  output->hours_fraction = output->minutes_fraction = output->seconds_fraction =
      0.0;
  size_t cur = 0;
  int sign = 1;
  if (cur < str.size()) {
    if (str[cur] == '-' || str[cur] == 0x2212) {
      sign = -1;
      cur++;
    } else if (str[cur] == '+') {
      cur++;
    }
  }
  if (cur < str.size()) {
    if (str[cur] == 'P' || str[cur] == 'p') {
      cur++;
      if (cur < str.size()) {
        return ParseDurationDate(str, cur, sign, output);
      }
    }
  }
  return false;
}

// #sec-temporal-durationhandlefractions
bool DurationHandleFraction(const ParsedDuration& parsed,
                            DurationRecord* result) {
  double f_minutes = parsed.minutes_fraction / 1e9;
  // 1. If fHours is not equal to 0, then
  if (parsed.hours_fraction != 0.0) {
    // a. If any of minutes, fMinutes, seconds, milliseconds, microseconds,
    // nanoseconds is not 0, throw a RangeError exception.
    if (result->minutes != 0 || f_minutes != 0.0 || result->seconds != 0 ||
        result->milliseconds != 0.0 || result->microseconds != 0.0 ||
        result->nanoseconds != 0.0) {
      return false;
    }
    // b. Let mins be fHours × 60.
    int mins = parsed.hours_fraction * 60.0 / 1e9;
    // c. Set minutes to floor(mins).
    result->minutes = mins;
    // d. Set fMinutes to mins modulo 1.
    f_minutes = (parsed.hours_fraction * 60.0 / 1e9) - mins;
  }
  // 2. If fMinutes is not equal to 0, then
  if (f_minutes != 0.0) {
    // a. If any of seconds, fSeconds, milliseconds, fMilliseconds,
    // microseconds, fMicroseconds, nanoseconds, fNanoseconds is not 0, throw a
    // RangeError exception.
    if (result->seconds != 0 || result->milliseconds != 0.0 ||
        result->microseconds != 0.0 || result->nanoseconds != 0.0) {
      return false;
    }
    // b. Let secs be fMinutes × 60.
    int sec = f_minutes * 60;
    // c. Set seconds to floor(secs).
    result->seconds = sec;
    // d. Set fSeconds to secs modulo 1.
    double f_seconds = (f_minutes * 60.0) - sec;

    // 3. If fSeconds is not equal to 0, then
    if (f_seconds != 0.0) {
      // a. If any of milliseconds, microseconds, nanoseconds is not 0, throw a
      // RangeError exception.
      if (result->milliseconds != 0.0 || result->microseconds != 0.0 ||
          result->nanoseconds != 0.0) {
        return false;
      }
      // b. Let mils be fSeconds × 1000.
      int mils = f_seconds * 1000;
      // c. Set milliseconds floor(mils).
      result->milliseconds = mils;
      // d. Set fMilliseconds to mils modulo 1.
      double f_milliseconds = (f_seconds * 1000.0) - mils;

      // 4. If fMilliseconds is not equal to 0, then
      if (f_milliseconds != 0.0) {
        // a. If either microseconds or nanoseconds is not 0, throw a RangeError
        // exception.
        if (result->microseconds != 0.0 || result->nanoseconds != 0.0) {
          return false;
        }
        // b. Let mics be fMilliseconds × 1000.
        int mics = f_milliseconds * 1000;
        // c. Set microseconds to floor(mics).
        result->microseconds = mics;
        // d. Set fMicroseconds to mils modulo 1.
        double f_microseconds = (f_milliseconds * 1000.0) - mics;

        // 5. If fMicroseconds is not equal to 0, then
        if (f_microseconds != 0.0) {
          // a. If either of nanoseconds, fNanoseconds is not 0, throw a
          // RangeError exception.
          if (result->nanoseconds != 0.0) {
            return false;
          }
          // b. Let nans be fMicroseconds × 1000.
          int nans = f_microseconds * 1000;
          // c. Set nanoseconds to floor(nans).
          result->nanoseconds = nans;
        }
      }
    }
  }
  return true;
}

}  // namespace

// #sec-temporal-parsetemporaldurationstring
Maybe<DurationRecord> ParseTemporalDurationString(Isolate* isolate,
                                                  Handle<String> iso_string) {
  DurationRecord result;
  result.years = result.months = result.weeks = result.days = result.hours =
      result.minutes = result.seconds = result.milliseconds =
          result.microseconds = result.nanoseconds = 6;
  // 1. Assert: Type(isoString) is String.
  // 2. If isoString does not satisfy the syntax of a TemporalDurationString
  // (see 13.33), then
  iso_string = String::Flatten(isolate, iso_string);
  DisallowGarbageCollection no_gc;
  String::FlatContent str_content = iso_string->GetFlatContent(no_gc);
  ParsedDuration parsed;
  bool valid;
  if (str_content.IsOneByte()) {
    valid = ParseTemporalDurationString(str_content.ToOneByteVector(), &parsed);
  } else {
    valid = ParseTemporalDurationString(str_content.ToUC16Vector(), &parsed);
  }
  if (!valid) {
    // a. Throw a RangeError exception.
    THROW_NEW_ERROR_RETURN_VALUE(
        isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
        Nothing<DurationRecord>());
  }

  // 3. Let sign, years, months, weeks, days, hours, fHours, minutes, fMinutes,
  // seconds, and fSeconds be the parts of isoString produced respectively by
  // the Sign, DurationYears, DurationMonths, DurationWeeks, DurationDays,
  // DurationWholeHours, DurationHoursFraction, DurationWholeMinutes,
  // DurationMinutesFraction, DurationWholeSeconds, and DurationSecondsFraction
  // productions, or undefined if not present.
  // 4. If sign is the code unit 0x002D (HYPHEN-MINUS) or 0x2212 (MINUS SIGN),
  // then a. Let factor be −1.
  // 5. Else,
  // a. Let factor be 1.
  // 6. Set years to ? ToIntegerOrInfinity(years) × factor.
  result.years = parsed.years;
  // 7. Set months to ? ToIntegerOrInfinity(months) × factor.
  result.months = parsed.months;
  // 8. Set weeks to ? ToIntegerOrInfinity(weeks) × factor.
  result.weeks = parsed.weeks;
  // 9. Set days to ? ToIntegerOrInfinity(days) × factor.
  result.days = parsed.days;
  // 10. Set hours to ? ToIntegerOrInfinity(hours) × factor.
  result.hours = parsed.hours;
  // 11. Set minutes to ? ToIntegerOrInfinity(minutes) × factor.
  result.minutes = parsed.minutes;
  // 12. Set seconds to ? ToIntegerOrInfinity(seconds) × factor.
  result.seconds = parsed.seconds;

  // 13. If fSeconds is not undefined, then
  if (parsed.seconds_fraction != 0.0) {
    // a. Let fraction be the part of isoString produced by the
    // TimeFractionalPart production. b. Set fraction to the
    // string-concatenation of the previous value of fraction and the string
    // "000000000". c. Let milliseconds be the String value equal to the
    // substring of fraction from 0 to 3.
    result.milliseconds = static_cast<int>(parsed.seconds_fraction / 1000000.0);
    // d. Set milliseconds to ! ToIntegerOrInfinity(milliseconds) × factor.
    // e. Let microseconds be the String value equal to the substring of
    // fraction from 3 to 6.
    result.microseconds =
        static_cast<int>(parsed.seconds_fraction / 1000.0) % 1000;
    // f. Set microseconds to ! ToIntegerOrInfinity(microseconds) × factor.
    // g. Let nanoseconds be the String value equal to the substring of fraction
    // from 6 to 9.
    result.nanoseconds = static_cast<int>(parsed.seconds_fraction) % 1000;
    // h. Set nanoseconds to ! ToIntegerOrInfinity(nanoseconds) × factor.
  } else {
    // 14. Else,
    // a. Let milliseconds be 0.
    result.milliseconds = 0;
    // b. Let microseconds be 0.
    result.microseconds = 0;
    // c. Let nanoseconds be 0.
    result.nanoseconds = 0;
  }
  // 15. If fHours is not undefined, then
  // a. Let fraction be the part of isoString produced by the TimeFractionalPart
  // production. b. Set fHours to ! ToIntegerOrInfinity(fraction) × factor / 10
  // raised to the power of the length of fHours.
  // 16. Else,
  // a. Set fHours to 0.
  // 17. If fMinutes is not undefined, then
  // a. Let fraction be the part of isoString produced by the TimeFractionalPart
  // production. b. Set fMinutes to ! ToIntegerOrInfinity(fraction) × factor /
  // 10 raised to the power of the length of fMinutes.
  // 18. Else,
  // a. Set fMinutes to 0.
  // 19. Let result be ? DurationHandleFractions(fHours, minutes, fMinutes,
  // seconds, 0, milliseconds, 0, microseconds, 0, nanoseconds, 0).
  bool fraction_result = DurationHandleFraction(parsed, &result);
  if (!fraction_result) {
    // a. Throw a RangeError exception.
    THROW_NEW_ERROR_RETURN_VALUE(
        isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
        Nothing<DurationRecord>());
  }

  // 20. Return the new Record { [[Years]]: years, [[Months]]: months,
  // [[Weeks]]: weeks, [[Days]]: days, [[Hours]]: hours, [[Minutes]]:
  // result.[[Minutes]], [[Seconds]]: result.[[Seconds]], [[Milliseconds]]:
  // result.[[Milliseconds]], [[Microseconds]]: result.[[Microseconds]],
  // [[Nanoseconds]]: result.[[Nanoseconds]] }.
  return Just(result);
}

// #sec-temporal-parsetemporaltimestring
Maybe<TimeRecord> ParseTemporalTimeString(Isolate* isolate,
                                          Handle<String> iso_string) {
  // 1. Assert: Type(isoString) is String.
  // TODO(ftang)
  // 2. If isoString does not satisfy the syntax of a TemporalTimeString
  // (see 13.33), then a. Throw a RangeError exception.
  // 3. Let result be ? ParseISODateTime(isoString).
  Maybe<DateTimeRecord> maybe_result = ParseISODateTime(isolate, iso_string);
  MAYBE_RETURN(maybe_result, Nothing<TimeRecord>());
  DateTimeRecord parsed = maybe_result.FromJust();

  // 4. Return the new Record { [[Hour]]: result.[[Hour]], [[Minute]]:
  // result.[[Minute]], [[Second]]: result.[[Second]], [[Millisecond]]:
  // result.[[Millisecond]], [[Microsecond]]: result.[[Microsecond]],
  // [[Nanosecond]]: result.[[Nanosecond]], [[Calendar]]: result.[[Calendar]] }.
  TimeRecord result;
  result.hour = parsed.hour;
  result.minute = parsed.minute;
  result.second = parsed.second;
  result.millisecond = parsed.millisecond;
  result.microsecond = parsed.microsecond;
  result.nanosecond = parsed.nanosecond;
  result.calendar = parsed.calendar;
  return Just(result);
}

// #sec-temporal-parsetemporaltimezonestring
Maybe<TimeZoneRecord> ParseTemporalTimeZoneString(Isolate* isolate,
                                                  Handle<String> iso_string) {
  TimeZoneRecord result;
  result.z = true;
  result.offset_string = "+00:00";
  result.name = "";
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  PARSER_UNIMPLEMENTED();
  return Just(result);
}

// #sec-temporal-parsetemporaltimezone
Maybe<std::string> ParseTemporalTimeZone(Isolate* isolate,
                                         Handle<String> string) {
  // 2. Let result be ? ParseTemporalTimeZoneString(string).
  Maybe<TimeZoneRecord> maybe_result =
      ParseTemporalTimeZoneString(isolate, string);
  MAYBE_RETURN(maybe_result, Nothing<std::string>());

  // 3. If result.[[Z]] is not undefined, return "UTC".
  if (maybe_result.FromJust().z) return Just(std::string("UTC"));

  // 4. Return result.[[Name]].
  return Just(maybe_result.FromJust().name);
}

MaybeHandle<BigInt> ParseTimeZoneOffsetString(Isolate* isolate,
                                              Handle<String> offset_string){
    TEMPORAL_UNIMPLEMENTED(BigInt)}

MaybeHandle<BigInt> ParseTemporalInstant(Isolate* isolate,
                                         Handle<String> iso_string) {
  TEMPORAL_UNIMPLEMENTED(BigInt)
}

}  // namespace parser
}  // namespace temporal

}  // namespace internal
}  // namespace v8
