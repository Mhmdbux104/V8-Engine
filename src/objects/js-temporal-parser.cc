// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/common/globals.h"
#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-objects-inl.h"
#include "src/objects/js-temporal-operations.h"

namespace v8 {
namespace internal {
namespace temporal {
namespace {

int32_t StringToInt(const std::string& str) {
  TEMPORAL_ENTER_FUNC

  int32_t digits = 0;
  int32_t sign = 1;
  for (size_t i = 0; i < str.length(); i++) {
    char c = str[i];
    if (c == '-') {
      sign = -1;
    }
    if (c == '+') {
      // do nothing
    } else if ('0' <= c && c <= '9') {
      digits = digits * 10 + (c - '0');
    } else {
      UNREACHABLE();
    }
  }
  return digits * sign;
}

struct ParsedResult {
  std::string date_year;
  std::string date_month;
  std::string date_day;
  std::string time_hour;
  std::string time_minute;
  std::string time_second;
  std::string time_fractional_part;
  std::string calendar_name;
  std::string utc_designator;
  std::string tzuo_sign;             // TimeZoneUTCOffsetSign
  std::string tzuo_hour;             // TimeZoneUTCOffsetHour
  std::string tzuo_minute;           // TimeZoneUTCOffsetMinute
  std::string tzuo_second;           // TimeZoneUTCOffsetSecond
  std::string tzuo_fractional_part;  // TimeZoneUTCOffsetFractionalPart
  std::string tzi_name;              // TimeZoneIANAName

  void clear() {
    date_year.clear();
    date_month.clear();
    date_day.clear();
    time_hour.clear();
    time_minute.clear();
    time_second.clear();
    time_fractional_part.clear();
    calendar_name.clear();
    utc_designator.clear();
    tzuo_sign.clear();
    tzuo_hour.clear();
    tzuo_minute.clear();
    tzuo_second.clear();
    tzuo_fractional_part.clear();
  }
};

struct ParsedDuration {
  std::string sign;
  std::string years;
  std::string months;
  std::string weeks;
  std::string days;
  std::string whole_hours;
  std::string hours_fraction;
  std::string whole_minutes;
  std::string minutes_fraction;
  std::string whole_seconds;
  std::string seconds_fraction;

  void clear() {
    years.clear();
    months.clear();
    weeks.clear();
    days.clear();
    whole_hours.clear();
    hours_fraction.clear();
    whole_minutes.clear();
    minutes_fraction.clear();
    whole_seconds.clear();
    seconds_fraction.clear();
  }
};

Maybe<DateTimeRecord> ParseISODateTime(Isolate* isolate,
                                       const ParsedResult& parsed) {
  TEMPORAL_ENTER_FUNC

  DateTimeRecord result;
  // 5. Set year to ! ToIntegerOrInfinity(year).
  result.year = StringToInt(parsed.date_year);
  // 6. If month is undefined, then
  if (parsed.date_month.empty()) {
    // a. Set month to 1.
    result.month = 1;
    // 7. Else,
  } else {
    // a. Set month to ! ToIntegerOrInfinity(month).
    result.month = StringToInt(parsed.date_month);
  }

  // 8. If day is undefined, then
  if (parsed.date_day.empty()) {
    // a. Set day to 1.
    result.day = 1;
    // 9. Else,
  } else {
    // a. Set day to ! ToIntegerOrInfinity(day).
    result.day = StringToInt(parsed.date_day);
  }
  // 10. Set hour to ! ToIntegerOrInfinity(hour).
  result.hour = StringToInt(parsed.time_hour);
  // 11. Set minute to ! ToIntegerOrInfinity(minute).
  result.minute = StringToInt(parsed.time_minute);
  // 12. Set second to ! ToIntegerOrInfinity(second).
  result.second = StringToInt(parsed.time_second);
  // 13. If second is 60, then
  if (result.second == 60) {
    // a. Set second to 59.
    result.second = 59;
  }
  // 14. If fraction is not undefined, then
  if (!parsed.time_fractional_part.empty()) {
    // a. Set fraction to the string-concatenation of the previous value of
    // fraction and the string "000000000".
    std::string fraction = parsed.time_fractional_part + "000000000";
    // b. Let millisecond be the String value equal to the substring of fraction
    // from 0 to 3. c. Set millisecond to ! ToIntegerOrInfinity(millisecond).
    result.millisecond = StringToInt(fraction.substr(0, 3));
    // d. Let microsecond be the String value equal to the substring of fraction
    // from 3 to 6. e. Set microsecond to ! ToIntegerOrInfinity(microsecond).
    result.microsecond = StringToInt(fraction.substr(3, 3));
    // f. Let nanosecond be the String value equal to the substring of fraction
    // from 6 to 9. g. Set nanosecond to ! ToIntegerOrInfinity(nanosecond).
    result.nanosecond = StringToInt(fraction.substr(6, 3));
    // 15. Else,
  } else {
    // a. Let millisecond be 0.
    result.millisecond = 0;
    // b. Let microsecond be 0.
    result.microsecond = 0;
    // c. Let nanosecond be 0.
    result.nanosecond = 0;
  }
  // 16. If ! IsValidISODate(year, month, day) is false, throw a RangeError
  // exception.
  if (!IsValidISODate(isolate, result.year, result.month, result.day)) {
    THROW_NEW_ERROR_RETURN_VALUE(isolate, NEW_TEMPORAL_INVALD_ARG_RANGE_ERROR(),
                                 Nothing<DateTimeRecord>());
  }
  // 17. If ! IsValidTime(hour, minute, second, millisecond, microsecond,
  // nanosecond) is false, throw a RangeError exception.
  if (!IsValidTime(isolate, result.hour, result.minute, result.second,
                   result.millisecond, result.microsecond, result.nanosecond)) {
    THROW_NEW_ERROR_RETURN_VALUE(isolate, NEW_TEMPORAL_INVALD_ARG_RANGE_ERROR(),
                                 Nothing<DateTimeRecord>());
  }
  // 18. Return the Record { [[Year]]: year, [[Month]]: month, [[Day]]: day,
  // [[Hour]]: hour, [[Minute]]: minute, [[Second]]: second, [[Millisecond]]:
  // millisecond, [[Microsecond]]: microsecond, [[Nanosecond]]: nanosecond,
  // [[Calendar]]: calendar }.
  result.calendar = parsed.calendar_name;
  return Just(result);
}

#define MINUS_SIGN (0x2212)
#define IN_RANGE(a, b, c) (((a) <= (b)) && ((b) <= (c)))
#define IS_MINUS_SIGN(ch) ((ch) == MINUS_SIGN)
#define IS_ALPHA(ch) (IN_RANGE('a', ch, 'z') || IN_RANGE('A', ch, 'Z'))
#define IS_DIGIT(ch) IN_RANGE('0', ch, '9')
#define IS_NON_ZERO_DIGIT(ch) IN_RANGE('1', ch, '9')
#define IS_CAL_CHAR(ch) (IS_ALPHA(ch) || IS_DIGIT(ch))

#define IS_OR(a, b, c) (((a) == (b)) || ((a) == (c)))
#define IS_TIME_ZONE_UTC_OFFSET_SIGN(ch) IS_SIGN(ch)
#define IS_TZ_LEADING_CHAR(ch) (IS_ALPHA(ch) || IS_OR(ch, '.', '_'))
#define IS_TZ_CHAR(ch) (IS_TZ_LEADING_CHAR(ch) || ((ch) == '-'))
#define CANONICAL_SIGN(ch) (static_cast<char>(IS_MINUS_SIGN(ch) ? '-' : (ch)))

#define IS_DECIMAL_SEPARATOR(ch) IS_OR(ch, '.', ',')
#define IS_ASCII_SIGN(ch) IS_OR(ch, '-', '+')
#define IS_SIGN(ch) (IS_ASCII_SIGN(ch) || IS_MINUS_SIGN(ch))
#define IS_TIME_DESIGNATOR(ch) IS_OR(ch, 'T', 't')
#define IS_DAYS_DESIGNATOR(ch) IS_OR(ch, 'D', 'd')
#define IS_HOURS_DESIGNATOR(ch) IS_OR(ch, 'H', 'h')
#define IS_MINUTES_DESIGNATOR(ch) IS_OR(ch, 'M', 'm')
#define IS_MONTHS_DESIGNATOR(ch) IS_OR(ch, 'M', 'm')
#define IS_DURATION_DESIGNATOR(ch) IS_OR(ch, 'P', 'p')
#define IS_SECONDS_DESIGNATOR(ch) IS_OR(ch, 'S', 's')
#define IS_WEEKS_DESIGNATOR(ch) IS_OR(ch, 'W', 'w')
#define IS_YEARS_DESIGNATOR(ch) IS_OR(ch, 'Y', 'y')
#define IS_UTC_DESIGNATOR(ch) IS_OR(ch, 'Z', 'z')
#define IS_DATE_TIME_SEPARATOR(ch) (((ch) == ' ') || IS_TIME_DESIGNATOR(ch))

// Hour:
//   [0 1] Digit
//   2 [0 1 2 3]
template <typename Char>
bool ScanHour(base::Vector<Char> str, int32_t s, std::string* out,
              int32_t* out_length) {
  TEMPORAL_ENTER_FUNC

  if (str.length() < (s + 2)) return false;
  if (!((IN_RANGE('0', str[s], '1') && IS_DIGIT(str[s + 1])) ||
        ((str[s] == '2') && IN_RANGE('0', str[s + 1], '3'))))
    return false;
  (*out) += str[s];
  (*out) += str[s + 1];
  *out_length = 2;
  return true;
}
// MinuteSecond:
//   [0 1 2 3 4 5] Digit
template <typename Char>
bool ScanMinuteSecond(base::Vector<Char> str, int32_t s, std::string* out,
                      int32_t* out_length) {
  TEMPORAL_ENTER_FUNC

  if (str.length() < (s + 2)) return false;
  if (!(IN_RANGE('0', str[s], '5') && IS_DIGIT(str[s + 1]))) return false;
  (*out) += str[s];
  (*out) += str[s + 1];
  *out_length = 2;
  return true;
}

#define SCAN_FORWARD(T1, T2, R)                          \
  template <typename Char>                               \
  bool Scan##T1(base::Vector<Char> str, int32_t s, R* r, \
                int32_t* out_length) {                   \
    TEMPORAL_ENTER_FUNC                                  \
    bool ret = Scan##T2(str, s, r, out_length);          \
    return ret;                                          \
  }

#define SCAN_EITHER_FORWARD(T1, T2, T3, R)                             \
  template <typename Char>                                             \
  bool Scan##T1(base::Vector<Char> str, int32_t s, R* r, int32_t* l) { \
    TEMPORAL_ENTER_FUNC                                                \
    if (Scan##T2(str, s, r, l)) return true;                           \
    return Scan##T3(str, s, r, l);                                     \
  }

#define SCAN_FORWARD_TO_FIELD(T1, T2, field, R)          \
  template <typename Char>                               \
  bool Scan##T1(base::Vector<Char> str, int32_t s, R* r, \
                int32_t* out_length) {                   \
    TEMPORAL_ENTER_FUNC                                  \
    return Scan##T2(str, s, &(r->field), out_length);    \
  }

#define SCAN_EITHER_FORWARD_TO_FIELD(T1, T2, T3, field, R) \
  template <typename Char>                                 \
  bool Scan##T1(base::Vector<Char> str, int32_t s, R* r,   \
                int32_t* out_length) {                     \
    TEMPORAL_ENTER_FUNC                                    \
    return Scan##T2(str, s, &(r->field), out_length) ||    \
           Scan##T3(str, s, &(r->field), out_length);      \
  }

// TimeHour: Hour
SCAN_FORWARD_TO_FIELD(TimeHour, Hour, time_hour, ParsedResult)

// TimeMinute: MinuteSecond
SCAN_FORWARD_TO_FIELD(TimeMinute, MinuteSecond, time_minute, ParsedResult)

// TimeSecond:
//   MinuteSecond
//   60
template <typename Char>
bool ScanTimeSecond(base::Vector<Char> str, int32_t s, ParsedResult* r,
                    int32_t* out_length) {
  TEMPORAL_ENTER_FUNC

  if (ScanMinuteSecond(str, s, &(r->time_second), out_length)) {
    // MinuteSecond
    return true;
  }
  if (str.length() < (s + 2)) return false;
  if (('6' != str[s] || str[s + 1] != '0')) return false;
  // 60
  r->time_second = str[s];
  r->time_second += str[s + 1];
  *out_length = 2;
  return true;
}

// See PR1796
// FractionalPart : Digit{1,9}
template <typename Char>
bool ScanFractionalPart(base::Vector<Char> str, int32_t s, std::string* out,
                        int32_t* out_length) {
  TEMPORAL_ENTER_FUNC

  if (str.length() < (s + 1)) return false;
  if (!IS_DIGIT(str[s])) return false;
  *out = str[s];
  int32_t len = 1;
  while (((s + len) < str.length()) && (len < 9) && IS_DIGIT(str[s + len])) {
    *out += str[s + len];
    len++;
  }
  *out_length = len;
  return true;
}

// See PR1796
// TimeFraction: FractionalPart
SCAN_FORWARD_TO_FIELD(TimeFractionalPart, FractionalPart, time_fractional_part,
                      ParsedResult)

// Fraction: DecimalSeparator TimeFractionalPart
// DecimalSeparator: one of , .
template <typename Char>
bool ScanFraction(base::Vector<Char> str, int32_t s, ParsedResult* r,
                  int32_t* out_length) {
  TEMPORAL_ENTER_FUNC

  if (str.length() < (s + 2)) return false;
  if (!(IS_DECIMAL_SEPARATOR(str[s]))) return false;
  if (!ScanTimeFractionalPart(str, s + 1, r, out_length)) return false;
  *out_length += 1;
  return true;
}

// TimeFraction: Fraction
SCAN_FORWARD(TimeFraction, Fraction, ParsedResult)

// TimeSpec:
//  TimeHour
//  TimeHour : TimeMinute
//  TimeHour : TimeMinute : TimeSecond [TimeFraction]
//  TimeHour TimeMinute
//  TimeHour TimeMinute TimeSecond [TimeFraction]
template <typename Char>
bool ScanTimeSpec(base::Vector<Char> str, int32_t s, ParsedResult* r,
                  int32_t* out_length) {
  TEMPORAL_ENTER_FUNC

  int32_t hour_len = 0;
  if (!ScanTimeHour(str, s, r, &hour_len)) return false;
  if ((s + hour_len) == str.length()) {
    // TimeHour
    *out_length = hour_len;
    return true;
  }
  if (str[s + hour_len] == ':') {
    int32_t minute_len = 0;
    if (!ScanTimeMinute(str, s + hour_len + 1, r, &minute_len)) {
      r->time_hour.clear();
      return false;
    }
    if ((s + hour_len + 1 + minute_len) == str.length() ||
        (str[s + hour_len + 1 + minute_len] != ':')) {
      // TimeHour : TimeMinute
      *out_length = hour_len + 1 + minute_len;
      return true;
    }
    int32_t second_len = 0;
    if (!ScanTimeSecond(str, s + hour_len + 1 + minute_len + 1, r,
                        &second_len)) {
      r->time_hour.clear();
      r->time_minute.clear();
      return false;
    }
    int32_t fraction_len = 0;
    ScanTimeFraction(str, s + hour_len + 1 + minute_len + 1 + second_len, r,
                     &fraction_len);
    // TimeHour : TimeMinute : TimeSecond [TimeFraction]
    *out_length = hour_len + 1 + minute_len + 1 + second_len + fraction_len;
    return true;
  } else {
    int32_t minute_len;
    if (!ScanTimeMinute(str, s + hour_len, r, &minute_len)) {
      // TimeHour
      *out_length = hour_len;
      return true;
    }
    int32_t second_len = 0;
    if (!ScanTimeSecond(str, s + hour_len + minute_len, r, &second_len)) {
      // TimeHour TimeMinute
      *out_length = hour_len + minute_len;
      return true;
    }
    int32_t fraction_len = 0;
    ScanTimeFraction(str, s + hour_len + minute_len + second_len, r,
                     &fraction_len);
    // TimeHour TimeMinute TimeSecond [TimeFraction]
    *out_length = hour_len + minute_len + second_len + fraction_len;
    return true;
  }
}

// TimeSpecSeparator: DateTimeSeparator TimeSpec
// DateTimeSeparator: SPACE, 't', or 'T'
template <typename Char>
bool ScanTimeSpecSeparator(base::Vector<Char> str, int32_t s, ParsedResult* r,
                           int32_t* out_length) {
  TEMPORAL_ENTER_FUNC

  if (!(((s + 1) < str.length()) && IS_DATE_TIME_SEPARATOR(str[s])))
    return false;
  int32_t len = 0;
  if (!ScanTimeSpec(str, s + 1, r, &len)) return false;
  *out_length = 1 + len;
  return true;
}

// DateExtendedYear: Sign Digit Digit Digit Digit Digit Digit
template <typename Char>
bool ScanDateExtendedYear(base::Vector<Char> str, int32_t s,
                          std::string* out_year, int32_t* out_length) {
  TEMPORAL_ENTER_FUNC

  if (str.length() < (s + 7)) {
    return false;
  }
  if (IS_SIGN(str[s]) && IS_DIGIT(str[s + 1]) && IS_DIGIT(str[s + 2]) &&
      IS_DIGIT(str[s + 3]) && IS_DIGIT(str[s + 4]) && IS_DIGIT(str[s + 5]) &&
      IS_DIGIT(str[s + 6])) {
    *out_length = 7;
    (*out_year) += (IS_MINUS_SIGN(str[s]) ? '-' : str[s]);
    (*out_year) += str[s + 1];
    (*out_year) += str[s + 2];
    (*out_year) += str[s + 3];
    (*out_year) += str[s + 4];
    (*out_year) += str[s + 5];
    (*out_year) += str[s + 6];
    return true;
  }
  return false;
}

// DateFourDigitYear: Digit Digit Digit Digit
template <typename Char>
bool ScanDateFourDigitYear(base::Vector<Char> str, int32_t s,
                           std::string* out_year, int32_t* out_length) {
  TEMPORAL_ENTER_FUNC

  if (str.length() < (s + 4)) return false;
  if (IS_DIGIT(str[s]) && IS_DIGIT(str[s + 1]) && IS_DIGIT(str[s + 2]) &&
      IS_DIGIT(str[s + 3])) {
    *out_length = 4;
    (*out_year) += str[s];
    (*out_year) += str[s + 1];
    (*out_year) += str[s + 2];
    (*out_year) += str[s + 3];
    return true;
  }
  return false;
}

// DateYear:
//   DateFourDigitYear
//   DateExtendedYear
SCAN_EITHER_FORWARD_TO_FIELD(DateYear, DateFourDigitYear, DateExtendedYear,
                             date_year, ParsedResult)

// DateMonth:
//   0 NonzeroDigit
//   10
//   11
//   12
template <typename Char>
bool ScanDateMonth(base::Vector<Char> str, int32_t s, ParsedResult* r,
                   int32_t* out_length) {
  TEMPORAL_ENTER_FUNC

  if (str.length() < (s + 2)) return false;
  if (((str[s] == '0') && IS_NON_ZERO_DIGIT(str[s + 1])) ||
      ((str[s] == '1') && IN_RANGE('0', str[s + 1], '2'))) {
    *out_length = 2;
    r->date_month = str[s];
    r->date_month += str[s + 1];
    return true;
  }
  return false;
}

// DateDay:
//   0 NonzeroDigit
//   1 Digit
//   2 Digit
//   30
//   31
template <typename Char>
bool ScanDateDay(base::Vector<Char> str, int32_t s, ParsedResult* r,
                 int32_t* out_length) {
  TEMPORAL_ENTER_FUNC

  if (str.length() < (s + 2)) return false;
  if (((str[s] == '0') && IS_NON_ZERO_DIGIT(str[s + 1])) ||
      (IN_RANGE('1', str[s], '2') && IS_DIGIT(str[s + 1])) ||
      ((str[s] == '3') && IN_RANGE('0', str[s + 1], '1'))) {
    *out_length = 2;
    r->date_day = str[s];
    r->date_day += str[s + 1];
    return true;
  }
  return false;
}

// Date:
//   DateYear - DateMonth - DateDay
//   DateYear DateMonth DateDay
template <typename Char>
bool ScanDate(base::Vector<Char> str, int32_t s, ParsedResult* r,
              int32_t* out_length) {
  TEMPORAL_ENTER_FUNC

  int32_t year_len = 0;
  if (!ScanDateYear(str, s, r, &year_len)) {
    return false;
  }
  if ((s + year_len) == str.length()) {
    return false;
  }
  if (str[s + year_len] == '-') {
    int32_t month_len;
    if (!ScanDateMonth(str, s + year_len + 1, r, &month_len)) {
      r->date_year.clear();
      return false;
    }
    if (((s + year_len + 1 + month_len) == str.length()) ||
        (str[s + year_len + 1 + month_len] != '-')) {
      r->date_year.clear();
      r->date_month.clear();
      return false;
    }
    int32_t day_len;
    if (!ScanDateDay(str, s + year_len + 1 + month_len + 1, r, &day_len)) {
      r->date_year.clear();
      r->date_month.clear();
      return false;
    }
    // DateYear - DateMonth - DateDay
    *out_length = year_len + 1 + month_len + 1 + day_len;
    return true;
  } else {
    int32_t month_len;
    if (!ScanDateMonth(str, s + year_len, r, &month_len)) {
      r->date_year.clear();
      return false;
    }
    int32_t day_len;
    if (!ScanDateDay(str, s + year_len + month_len, r, &day_len)) {
      r->date_year.clear();
      r->date_month.clear();
      return false;
    }
    // DateYear DateMonth DateDay
    *out_length = year_len + month_len + day_len;
    return true;
  }
}

// TimeZoneUTCOffsetHour: Hour
SCAN_FORWARD_TO_FIELD(TimeZoneUTCOffsetHour, Hour, tzuo_hour, ParsedResult)

// TimeZoneUTCOffsetMinute
SCAN_FORWARD_TO_FIELD(TimeZoneUTCOffsetMinute, MinuteSecond, tzuo_minute,
                      ParsedResult)

// TimeZoneUTCOffsetSecond
SCAN_FORWARD_TO_FIELD(TimeZoneUTCOffsetSecond, MinuteSecond, tzuo_second,
                      ParsedResult)

// TimeZoneUTCOffsetFractionalPart: FractionalPart
// See PR1796
SCAN_FORWARD_TO_FIELD(TimeZoneUTCOffsetFractionalPart, FractionalPart,
                      tzuo_fractional_part, ParsedResult)

// TimeZoneUTCOffsetFraction: DecimalSeparator TimeZoneUTCOffsetFractionalPart
// See PR1796
template <typename Char>
bool ScanTimeZoneUTCOffsetFraction(base::Vector<Char> str, int32_t s,
                                   ParsedResult* r, int32_t* out_length) {
  TEMPORAL_ENTER_FUNC

  if (str.length() < (s + 2)) return false;
  if (!(IS_DECIMAL_SEPARATOR(str[s]))) return false;
  if (!ScanTimeZoneUTCOffsetFractionalPart(str, s + 1, r, out_length))
    return false;
  *out_length += 1;
  return true;
}

// Note: "TimeZoneUTCOffset" is abbreviated as "TZUO" below
// TimeZoneNumericUTCOffset:
//   TZUOSign TZUOHour
//   TZUOSign TZUOHour : TZUOMinute
//   TZUOSign TZUOHour : TZUOMinute : TZUOSecond [TZUOFraction]
//   TZUOSign TZUOHour TZUOMinute
//   TZUOSign TZUOHour TZUOMinute TZUOSecond [TZUOFraction]
template <typename Char>
bool ScanTimeZoneNumericUTCOffset(base::Vector<Char> str, int32_t s,
                                  ParsedResult* r, int32_t* out_length) {
  TEMPORAL_ENTER_FUNC

  if (str.length() < (s + 1)) return false;
  if (!IS_TIME_ZONE_UTC_OFFSET_SIGN(str[s])) return false;
  std::string sign({CANONICAL_SIGN(str[s])});
  int32_t sign_len = 1;
  int32_t hour_len;
  if (!ScanTimeZoneUTCOffsetHour(str, s + sign_len, r, &hour_len)) return false;
  if ((s + sign_len + hour_len) == str.length()) {
    r->tzuo_sign = sign;
    *out_length = sign_len + hour_len;
    // TZUOSign TZUOHour
    return true;
  }
  if (str[s + sign_len + hour_len] == ':') {
    int32_t minute_len;
    if (!ScanTimeZoneUTCOffsetMinute(str, s + sign_len + hour_len + 1, r,
                                     &minute_len)) {
      r->tzuo_hour.clear();
      return false;
    }
    if ((s + sign_len + hour_len + 1 + minute_len) == str.length()) {
      // TZUOSign TZUOHour : TZUOMinute
      r->tzuo_sign = sign;
      *out_length = sign_len + hour_len + 1 + minute_len;
      return true;
    }
    if (str[s + sign_len + hour_len + 1 + minute_len] != ':') {
      r->tzuo_sign = sign;
      *out_length = sign_len + hour_len + 1 + minute_len;
      return true;
    }
    int32_t second_len;
    if (!ScanTimeZoneUTCOffsetSecond(
            str, s + sign_len + hour_len + 1 + minute_len + 1, r,
            &second_len)) {
      r->tzuo_hour.clear();
      r->tzuo_minute.clear();
      return false;
    }
    int32_t fraction_len = 0;
    ScanTimeZoneUTCOffsetFraction(
        str, s + sign_len + hour_len + 1 + minute_len + 1 + second_len, r,
        &fraction_len);
    // TZUOSign TZUOHour : TZUOMinute : TZUOSecond [TZUOFraction]
    r->tzuo_sign = sign;
    *out_length =
        sign_len + hour_len + 1 + minute_len + 1 + second_len + fraction_len;
    return true;
  } else {
    int32_t minute_len;
    if (!ScanTimeZoneUTCOffsetMinute(str, s + sign_len + hour_len, r,
                                     &minute_len)) {
      // TZUOSign TZUOHour
      r->tzuo_sign = sign;
      *out_length = sign_len + hour_len;
      return true;
    }
    int32_t second_len;
    if (!ScanTimeZoneUTCOffsetSecond(str, s + sign_len + hour_len + minute_len,
                                     r, &second_len)) {
      // TZUOSign TZUOHour TZUOMinute
      r->tzuo_sign = sign;
      *out_length = 1 + hour_len + minute_len;
      return true;
    }
    int32_t fraction_len = 0;
    ScanTimeZoneUTCOffsetFraction(
        str, s + sign_len + hour_len + minute_len + second_len, r,
        &fraction_len);
    // TZUOSign TZUOHour TZUOMinute TZUOSecond [TZUOFraction]
    r->tzuo_sign = sign;
    *out_length = sign_len + hour_len + minute_len + second_len + fraction_len;
    return true;
  }
}

// TimeZoneUTCOffset:
//   TimeZoneNumericUTCOffset
//   UTCDesignator
template <typename Char>
bool ScanTimeZoneUTCOffset(base::Vector<Char> str, int32_t s, ParsedResult* r,
                           int32_t* out_length) {
  TEMPORAL_ENTER_FUNC

  if (str.length() < (s + 1)) return false;
  if (IS_UTC_DESIGNATOR(str[s])) {
    // UTCDesignator
    *out_length = 1;
    r->utc_designator = str[s];
    return true;
  }
  // TimeZoneNumericUTCOffset
  return ScanTimeZoneNumericUTCOffset(str, s, r, out_length);
}

// TimeZoneIANANameComponent
//   TZLeadingChar TZChar{0,13} but not one of . or ..
template <typename Char>
bool ScanTimeZoneIANANameComponent(base::Vector<Char> str, int32_t s,
                                   std::string* out, int32_t* out_length) {
  TEMPORAL_ENTER_FUNC

  if (str.length() < (s + 1)) return false;
  if (!IS_TZ_LEADING_CHAR(str[s])) return false;
  // Not '.'
  if (((s + 1) == str.length()) && (str[s] == '.')) return false;
  // Not '..'
  if (((s + 2) == str.length()) && (str[s] == '.') && (str[s + 1] == '.'))
    return false;
  *out += str[s];
  int32_t len = 1;
  while (((s + len) < str.length()) && (len < 14) && IS_TZ_CHAR(str[s + len])) {
    *out += str[s + len];
    len++;
  }
  *out_length = len;
  return true;
}

// TimeZoneIANAName
//   TimeZoneIANANameComponent
//   TimeZoneIANANameComponent / TimeZoneIANAName
template <typename Char>
bool ScanTimeZoneIANAName(base::Vector<Char> str, int32_t s, std::string* out,
                          int32_t* out_length) {
  TEMPORAL_ENTER_FUNC

  int32_t len1;
  if (!ScanTimeZoneIANANameComponent(str, s, out, &len1)) {
    out->clear();
    *out_length = 0;
    return false;
  }
  if ((str.length() < (s + len1 + 2)) || (str[s + len1] != '/')) {
    // TimeZoneIANANameComponent
    *out_length = len1;
    return true;
  }
  std::string part2;
  int32_t len2;
  if (!ScanTimeZoneIANANameComponent(str, s + len1 + 1, &part2, &len2)) {
    out->clear();
    *out_length = 0;
    return false;
  }
  // TimeZoneIANANameComponent / TimeZoneIANAName
  *out += '/' + part2;
  *out_length = len1 + 1 + len2;
  return true;
}

template <typename Char>
bool ScanTimeZoneIANAName(base::Vector<Char> str, int32_t s, ParsedResult* r,
                          int32_t* out_length) {
  TEMPORAL_ENTER_FUNC

  return ScanTimeZoneIANAName(str, s, &(r->tzi_name), out_length);
}

// TimeZoneUTCOffsetName
//   Sign Hour
//   Sign Hour : MinuteSecond
//   Sign Hour MinuteSecond
//   Sign Hour : MinuteSecond : MinuteSecond [Fraction]
//   Sign Hour MinuteSecond MinuteSecond [Fraction]
//
template <typename Char>
bool ScanTimeZoneUTCOffsetName(base::Vector<Char> str, int32_t s,
                               std::string* out, int32_t* out_length) {
  TEMPORAL_ENTER_FUNC

  if (str.length() < (s + 1)) return false;
  if (!IS_SIGN(str[s])) return false;
  std::string sign({CANONICAL_SIGN(str[s])});
  int32_t sign_len = 1;
  int32_t hour_len = 0;
  std::string hour;
  if (!ScanHour(str, s + sign_len, &hour, &hour_len)) return false;
  if ((s + sign_len + hour_len) == str.length()) {
    // Sign Hour
    *out = sign + hour;
    *out_length = sign_len + hour_len;
    return true;
  }
  if (str[s + sign_len + hour_len] == ':') {
    int32_t minute_len = 0;
    std::string minute;
    if (!ScanMinuteSecond(str, s + sign_len + hour_len + 1, &minute,
                          &minute_len))
      return false;
    if ((s + sign_len + hour_len + 1 + minute_len) == str.length() ||
        (str[s + sign_len + hour_len + 1 + minute_len] != ':')) {
      // Sign Hour : MinuteSecond
      *out = sign + hour + ":" + minute;
      *out_length = sign_len + hour_len + 1 + minute_len;
      return true;
    }
    int32_t second_len = 0;
    std::string second;
    if (!ScanMinuteSecond(str, s + sign_len + hour_len + 1 + minute_len + 1,
                          &second, &second_len))
      return false;
    int32_t fraction_len = 0;
    std::string fraction;
    // TODO(ftang) Problem See Issue 1794
    // ScanFraction(str, s + hour_len + 1 + minute_len + 1 + second_len, ??,
    // &fraction_len);
    // Sign Hour : MinuteSecond : MinuteSecond [Fraction]
    *out = sign + hour + ":" + minute + ":" + second + fraction;
    *out_length =
        sign_len + hour_len + 1 + minute_len + 1 + second_len + fraction_len;
    return true;
  } else {
    int32_t minute_len = 0;
    std::string minute;
    if (!ScanMinuteSecond(str, s + hour_len, &minute, &minute_len)) {
      // Sign Hour
      *out = sign + hour;
      *out_length = sign_len + hour_len;
      return true;
    }
    int32_t second_len = 0;
    std::string second;
    if (!ScanMinuteSecond(str, s + hour_len + minute_len, &second,
                          &second_len)) {
      // Sign Hour MinuteSecond
      *out = sign + hour + minute;
      *out_length = sign_len + hour_len + minute_len;
      return true;
    }
    int32_t fraction_len = 0;
    std::string fraction;
    // TODO(ftang) Problem See Issue 1794
    // ScanFraction(str, s + hour_len + minute_len + second_len, ??,
    // &fraction_len); Sign Hour MinuteSecond MinuteSecond [Fraction]
    *out = sign + hour + minute + second + fraction;
    *out_length = sign_len + hour_len + minute_len + second_len + fraction_len;
    return true;
  }
}

// TimeZoneBrackedName
//   TimeZoneIANAName
//   "Etc/GMT" ASCIISign Hour
//   TimeZoneUTCOffsetName
template <typename Char>
bool ScanTimeZoneBrackedName(base::Vector<Char> str, int32_t s, ParsedResult* r,
                             int32_t* out_length) {
  TEMPORAL_ENTER_FUNC

  if (ScanTimeZoneIANAName(str, s, &(r->tzi_name), out_length)) {
    // TimeZoneIANAName
    return true;
  }
  if (ScanTimeZoneUTCOffsetName(str, s, &(r->tzi_name), out_length)) {
    // TimeZoneUTCOffsetName
    return true;
  }
  if ((s + 10) != str.length()) return false;
  if ((str[s] != 'E') || (str[s + 1] != 't') || (str[s + 2] != 'c') ||
      (str[s + 3] != '/') || (str[s + 4] != 'G') || (str[s + 5] != 'M') ||
      (str[s + 6] != 'T') || IS_ASCII_SIGN(str[s + 7]))
    return false;
  if (!ScanHour(str, s + 8, &(r->tzi_name), out_length)) return false;
  //   "Etc/GMT" ASCIISign Hour
  std::string etc_gmt = "Etc/GMT";
  etc_gmt += static_cast<char>(str[s + 7]);
  r->tzi_name = etc_gmt + r->tzi_name;
  *out_length += etc_gmt.length();
  return true;
}

// TimeZoneBrackedAnnotation: '[' TimeZoneBrackedName ']'
template <typename Char>
bool ScanTimeZoneBrackedAnnotation(base::Vector<Char> str, int32_t s,
                                   ParsedResult* r, int32_t* out_length) {
  TEMPORAL_ENTER_FUNC

  if (str.length() < (s + 3)) return false;
  if (str[s] != '[') return false;
  if (!ScanTimeZoneBrackedName(str, s + 1, r, out_length)) return false;
  if (str[s + (*out_length) + 1] != ']') return false;
  *out_length += 2;
  return true;
}

// TimeZoneOffsetRequired:
//   TimeZoneUTCOffset [TimeZoneBrackedAnnotation]
template <typename Char>
bool ScanTimeZoneOffsetRequired(base::Vector<Char> str, int32_t s,
                                ParsedResult* r, int32_t* out_length) {
  TEMPORAL_ENTER_FUNC

  int32_t len1;
  if (!ScanTimeZoneUTCOffset(str, s, r, &len1)) return false;
  int32_t len2 = 0;
  ScanTimeZoneBrackedAnnotation(str, s + len1, r, &len2);
  *out_length = len1 + len2;
  return true;
}

//   TimeZoneNameRequired:
//   [TimeZoneUTCOffset] TimeZoneBrackedAnnotation
template <typename Char>
bool ScanTimeZoneNameRequired(base::Vector<Char> str, int32_t s,
                              ParsedResult* r, int32_t* out_length) {
  TEMPORAL_ENTER_FUNC

  int32_t len1 = 0;
  ScanTimeZoneUTCOffset(str, s, r, &len1);
  int32_t len2;
  if (!ScanTimeZoneBrackedAnnotation(str, s + len1, r, &len2)) return false;
  *out_length = len1 + len2;
  return true;
}

// TimeZone:
//   TimeZoneOffsetRequired
//   TimeZoneNameRequired
SCAN_EITHER_FORWARD(TimeZone, TimeZoneOffsetRequired, TimeZoneNameRequired,
                    ParsedResult)

// Time: TimeSpec [TimeZone]
template <typename Char>
bool ScanTime(base::Vector<Char> str, int32_t s, ParsedResult* r,
              int32_t* out_length) {
  TEMPORAL_ENTER_FUNC

  if (!ScanTimeSpec(str, s, r, out_length)) {
    return false;
  }
  int32_t time_zone_len = 0;
  ScanTimeZone(str, s, r, &time_zone_len);
  *out_length += time_zone_len;
  return true;
}

// DateTime: Date [TimeSpecSeparator][TimeZone]
template <typename Char>
bool ScanDateTime(base::Vector<Char> str, int32_t s, ParsedResult* r,
                  int32_t* out_length) {
  TEMPORAL_ENTER_FUNC

  int32_t len1 = 0;
  if (!ScanDate(str, s, r, &len1)) return false;
  int32_t len2 = 0;
  ScanTimeSpecSeparator(str, s + len1, r, &len2);
  int32_t len3 = 0;
  ScanTimeZone(str, s + len1 + len2, r, &len3);
  *out_length = len1 + len2 + len3;
  return true;
}

// DateSpecYearMonth: DateYear ['-'] DateMonth
template <typename Char>
bool ScanDateSpecYearMonth(base::Vector<Char> str, int32_t s, ParsedResult* r,
                           int32_t* out_length) {
  TEMPORAL_ENTER_FUNC

  int32_t year_len;
  if (!ScanDateYear(str, s, r, &year_len)) return false;
  int32_t sep_len = (str[s + year_len] == '-') ? 1 : 0;
  int32_t month_len;
  if (!ScanDateMonth(str, s + year_len + sep_len, r, &month_len)) {
    r->date_year.clear();
    return false;
  }
  *out_length = year_len + sep_len + month_len;
  return true;
}

// DateSpecMonthDay:
//  --opt DateMonth -opt DateDay
template <typename Char>
bool ScanDateSpecMonthDay(base::Vector<Char> str, int32_t s, ParsedResult* r,
                          int32_t* out_length) {
  TEMPORAL_ENTER_FUNC

  if (str.length() < (s + 4)) return false;
  int32_t prefix_len = 0;
  if (str[s] == '-') {
    // The first two dash are optional together
    if (str[s + 1] != '-') return false;
    prefix_len = 2;
  }
  int32_t month_len;
  if (!ScanDateMonth(str, s + prefix_len, r, &month_len)) return false;
  if (str.length() < (s + prefix_len + month_len)) return false;
  int32_t delim_len = (str[s + prefix_len + month_len] == '-') ? 1 : 0;
  int32_t day_len;
  if (!ScanDateDay(str, s + prefix_len + month_len + delim_len, r, &day_len)) {
    r->date_month.clear();
    return false;
  }
  *out_length = prefix_len + month_len + delim_len + day_len;
  return true;
}

// CalendarNameComponent:
//   CalChar CalChar CalChar [CalChar CalChar CalChar CalChar CalChar]
template <typename Char>
bool ScanCalendarNameComponent(base::Vector<Char> str, int32_t s,
                               std::string* out, int32_t* out_length) {
  TEMPORAL_ENTER_FUNC

  if (str.length() < (s + 3)) {
    *out_length = 0;
    return false;
  }
  if (!(IS_CAL_CHAR(str[s]) && IS_CAL_CHAR(str[s + 1]) &&
        IS_CAL_CHAR(str[s + 2]))) {
    *out_length = 0;
    return false;
  }
  (*out) += str[s];
  (*out) += str[s + 1];
  (*out) += str[s + 2];
  int32_t length = 3;

  while ((length < str.length()) && (length < 8) &&
         IS_CAL_CHAR(str[s + length])) {
    (*out) += str[s + length];
    length++;
  }
  *out_length = length;
  return true;
}

// CalendarName:
//   CalendarNameComponent
//   CalendarNameComponent - CalendarName
template <typename Char>
bool ScanCalendarName(base::Vector<Char> str, int32_t s, ParsedResult* r,
                      int32_t* out_length) {
  TEMPORAL_ENTER_FUNC

  int32_t len1;
  if (!ScanCalendarNameComponent(str, s, &(r->calendar_name), &len1)) {
    r->calendar_name.clear();
    return false;
  }
  if ((str.length() < (s + len1 + 1)) || (str[s + len1] != '-')) {
    // CalendarNameComponent
    *out_length = len1;
    return true;
  }
  r->calendar_name += '-';
  int32_t len2;
  if (!ScanCalendarName(str, s + len1 + 1, r, &len2)) {
    r->calendar_name.clear();
    *out_length = 0;
    return false;
  }
  // CalendarNameComponent - CalendarName
  *out_length = len1 + 1 + len2;
  return true;
}

// Calendar: '[u-ca=' CalendarName ']'
template <typename Char>
bool ScanCalendar(base::Vector<Char> str, int32_t s, ParsedResult* r,
                  int32_t* out_length) {
  TEMPORAL_ENTER_FUNC

  if (str.length() < (s + 7)) return false;
  int32_t cur = s;
  // "[u-ca="
  if ((str[cur++] != '[') || (str[cur++] != 'u') || (str[cur++] != '-') ||
      (str[cur++] != 'c') || (str[cur++] != 'a') || (str[cur++] != '=')) {
    return false;
  }
  int32_t calendar_name_len;
  if (!ScanCalendarName(str, s + 6, r, &calendar_name_len)) {
    return false;
  }
  if ((str.length() < (s + 6 + calendar_name_len + 1)) ||
      (str[cur + calendar_name_len] != ']')) {
    return false;
  }
  *out_length = 6 + calendar_name_len + 1;
  return true;
}

// TemporalTimeZoneIdentifier:
//   TimeZoneNumericUTCOffset
//   TimeZoneIANAName
template <typename Char>
bool ScanTemporalTimeZoneIdentifier(base::Vector<Char> str, int32_t s,
                                    ParsedResult* r, int32_t* out_length) {
  TEMPORAL_ENTER_FUNC

  return ScanTimeZoneNumericUTCOffset(str, s, r, out_length) ||
         ScanTimeZoneIANAName(str, s, &(r->tzi_name), out_length);
}

// CalendarDateTime: DateTime [Calendar]
template <typename Char>
bool ScanCalendarDateTime(base::Vector<Char> str, int32_t s, ParsedResult* r,
                          int32_t* out_length) {
  TEMPORAL_ENTER_FUNC

  int32_t date_time_len = 0;
  if (!ScanDateTime(str, 0, r, &date_time_len)) return false;
  int32_t calendar_len = 0;
  ScanCalendar(str, date_time_len, r, &calendar_len);
  *out_length = date_time_len + calendar_len;
  return true;
}

// TemporalZonedDateTimeString:
//   Date [TimeSpecSeparator] TimeZoneNameRequired [Calendar]
template <typename Char>
bool ScanTemporalZonedDateTimeString(base::Vector<Char> str, int32_t s,
                                     ParsedResult* r, int32_t* out_length) {
  TEMPORAL_ENTER_FUNC

  // Date
  int32_t date_len = 0;
  if (!ScanDate(str, s, r, &date_len)) {
    return false;
  }

  // TimeSpecSeparator
  int32_t time_spec_separator_len = 0;
  ScanTimeSpecSeparator(str, s + date_len, r, &time_spec_separator_len);

  // TimeZoneNameRequired
  int32_t time_zone_name_len = 0;
  if (!ScanTimeZoneNameRequired(str, s + date_len + time_spec_separator_len, r,
                                &time_zone_name_len)) {
    return false;
  }

  // Calendar
  int32_t calendar_len = 0;
  ScanCalendar(str, s + date_len + time_spec_separator_len + time_zone_name_len,
               r, &calendar_len);
  *out_length =
      date_len + time_spec_separator_len + time_zone_name_len + calendar_len;
  return true;
}

SCAN_FORWARD(TemporalDateString, CalendarDateTime, ParsedResult)
SCAN_FORWARD(TemporalDateTimeString, CalendarDateTime, ParsedResult)

// TemporalTimeZoneString:
//   TemporalTimeZoneIdentifier
//   Date [TimeSpecSeparator] TimeZone [Calendar]
template <typename Char>
bool ScanDate_TimeSpecSeparator_TimeZone_Calendar(base::Vector<Char> str,
                                                  int32_t s, ParsedResult* r,
                                                  int32_t* out_length) {
  TEMPORAL_ENTER_FUNC

  int32_t date_len = 0;
  if (!ScanDate(str, s, r, &date_len)) return false;
  int32_t time_spec_len = 0;
  ScanTimeSpecSeparator(str, s + date_len, r, &time_spec_len);
  int32_t time_zone_len = 0;
  if (!ScanTimeZone(str, s + date_len + time_spec_len, r, &time_zone_len))
    return false;
  int32_t calendar_len = 0;
  ScanCalendar(str, s + date_len + time_spec_len + time_zone_len, r,
               &calendar_len);
  *out_length = date_len + time_spec_len + time_zone_len + calendar_len;
  return true;
}

SCAN_EITHER_FORWARD(TemporalTimeZoneString, TemporalTimeZoneIdentifier,
                    Date_TimeSpecSeparator_TimeZone_Calendar, ParsedResult)

//   Time
//   DateTime
SCAN_EITHER_FORWARD(TemporalTimeString, Time, DateTime, ParsedResult)

// TemporalYearMonthString:
//   DateSpecYearMonth
//   DateTime
SCAN_EITHER_FORWARD(TemporalYearMonthString, DateSpecYearMonth, DateTime,
                    ParsedResult)

// TemporalMonthDayString
//   DateSpecMonthDay
//   DateTime
SCAN_EITHER_FORWARD(TemporalMonthDayString, DateSpecMonthDay, DateTime,
                    ParsedResult)

// TemporalRelativeToString:
//   TemporalDateTimeString
//   TemporalZonedDateTimeString
SCAN_EITHER_FORWARD(TemporalRelativeToString, TemporalDateTimeString,
                    TemporalZonedDateTimeString, ParsedResult)

// TemporalInstantString
//   Date TimeZoneOffsetRequired
//   Date DateTimeSeparator TimeSpec TimeZoneOffsetRequired
template <typename Char>
bool ScanTemporalInstantString(base::Vector<Char> str, int32_t s,
                               ParsedResult* r, int32_t* out_length) {
  TEMPORAL_ENTER_FUNC

  // Date
  int32_t date_len = 0;
  if (!ScanDate(str, s, r, &date_len)) return false;

  // TimeZoneOffsetRequired
  int32_t time_zone_offset_len;
  if (ScanTimeZoneOffsetRequired(str, s + date_len, r, &time_zone_offset_len)) {
    *out_length = date_len + time_zone_offset_len;
    return true;
  }

  // DateTimeSeparator
  if (!((date_len < str.length()) && IS_DATE_TIME_SEPARATOR(str[date_len]))) {
    return false;
  }
  int32_t date_time_separator_len = 1;

  // TimeSpec
  int32_t time_spec_len;
  if (!ScanTimeSpec(str, date_len + date_time_separator_len, r,
                    &time_spec_len)) {
    return false;
  }

  // TimeZoneOffsetRequired
  if (!ScanTimeZoneOffsetRequired(
          str, date_len + date_time_separator_len + time_spec_len, r,
          &time_zone_offset_len)) {
    return false;
  }
  *out_length =
      date_len + date_time_separator_len + time_spec_len + time_zone_offset_len;
  return true;
}

// TemporalCalendarString:
//   CalendarName
//   TemporalInstantString
//   CalendarDateTime
//   Time
//   DateSpecYearMonth
//   DateSpecMonthDay
template <typename Char>
bool ScanTemporalCalendarString(base::Vector<Char> str, int32_t s,
                                ParsedResult* r, int32_t* len) {
  TEMPORAL_ENTER_FUNC

  return ScanCalendarName(str, s, r, len) ||
         ScanTemporalInstantString(str, s, r, len) ||
         ScanCalendarDateTime(str, s, r, len) || ScanTime(str, s, r, len) ||
         ScanDateSpecYearMonth(str, s, r, len) ||
         ScanDateSpecMonthDay(str, s, r, len);
}

// ==============================================================================
#define SATISIFY(T, R)                                                  \
  template <typename Char>                                              \
  bool Satisfy##T(base::Vector<Char> str, R* r) {                       \
    TEMPORAL_ENTER_FUNC                                                 \
    int32_t len;                                                        \
    if (Scan##T(str, 0, r, &len) && (len == str.length())) return true; \
    r->clear();                                                         \
    return false;                                                       \
  }

#define IF_SATISFY_RETURN(T)             \
  {                                      \
    if (Satisfy##T(str, r)) return true; \
  }

#define SATISIFY_EITHER(T1, T2, T3, R)             \
  template <typename Char>                         \
  bool Satisfy##T1(base::Vector<Char> str, R* r) { \
    TEMPORAL_ENTER_FUNC                            \
    IF_SATISFY_RETURN(T2)                          \
    IF_SATISFY_RETURN(T3)                          \
    return false;                                  \
  }

SATISIFY(TemporalDateTimeString, ParsedResult)
SATISIFY(TemporalDateString, ParsedResult)
SATISIFY(Time, ParsedResult)
SATISIFY(DateTime, ParsedResult)
SATISIFY(DateSpecYearMonth, ParsedResult)
SATISIFY(DateSpecMonthDay, ParsedResult)
SATISIFY(Date_TimeSpecSeparator_TimeZone_Calendar, ParsedResult)
SATISIFY_EITHER(TemporalTimeString, Time, DateTime, ParsedResult)
SATISIFY_EITHER(TemporalYearMonthString, DateSpecYearMonth, DateTime,
                ParsedResult)
SATISIFY_EITHER(TemporalMonthDayString, DateSpecMonthDay, DateTime,
                ParsedResult)
SATISIFY(TimeZoneNumericUTCOffset, ParsedResult)
SATISIFY(TimeZoneIANAName, ParsedResult)
SATISIFY_EITHER(TemporalTimeZoneIdentifier, TimeZoneNumericUTCOffset,
                TimeZoneIANAName, ParsedResult)
SATISIFY_EITHER(TemporalTimeZoneString, TemporalTimeZoneIdentifier,
                Date_TimeSpecSeparator_TimeZone_Calendar, ParsedResult)
SATISIFY(TemporalInstantString, ParsedResult)
SATISIFY(TemporalZonedDateTimeString, ParsedResult)

SATISIFY_EITHER(TemporalRelativeToString, TemporalDateTimeString,
                TemporalZonedDateTimeString, ParsedResult)

SATISIFY(CalendarName, ParsedResult)
SATISIFY(CalendarDateTime, ParsedResult)

template <typename Char>
bool SatisfyTemporalCalendarString(base::Vector<Char> str, ParsedResult* r) {
  TEMPORAL_ENTER_FUNC

  IF_SATISFY_RETURN(CalendarName)
  IF_SATISFY_RETURN(TemporalInstantString)
  IF_SATISFY_RETURN(CalendarDateTime)
  IF_SATISFY_RETURN(Time)
  IF_SATISFY_RETURN(DateSpecYearMonth)
  IF_SATISFY_RETURN(DateSpecMonthDay)
  return false;
}

// Duration
//

SCAN_FORWARD(TimeFractionalPart, FractionalPart, std::string)

template <typename Char>
bool ScanFraction(base::Vector<Char> str, int32_t s, std::string* out,
                  int32_t* out_length) {
  TEMPORAL_ENTER_FUNC

  if (str.length() < (s + 2)) return false;
  if (!(IS_DECIMAL_SEPARATOR(str[s]))) return false;
  std::string part;
  if (!ScanTimeFractionalPart(str, s + 1, &part, out_length)) return false;
  *out = str[s];
  *out += part;
  *out_length += 1;
  return true;
}

SCAN_FORWARD(TimeFraction, Fraction, std::string)

// Digits :
//   Digit [Digits]
template <typename Char>
bool ScanDigits(base::Vector<Char> str, int32_t s, std::string* out,
                int32_t* len) {
  TEMPORAL_ENTER_FUNC

  int32_t l = 0;
  if (str.length() < (s + 1)) return false;
  if (!IS_DIGIT(str[s])) return false;
  *out = str[s];
  l++;
  while (s + l + 1 <= str.length() && IS_DIGIT(str[s + l])) {
    *out += str[s + l];
    l++;
  }
  *len = l;
  return true;
}

SCAN_FORWARD_TO_FIELD(DurationYears, Digits, years, ParsedDuration)
SCAN_FORWARD_TO_FIELD(DurationMonths, Digits, months, ParsedDuration)
SCAN_FORWARD_TO_FIELD(DurationWeeks, Digits, weeks, ParsedDuration)
SCAN_FORWARD_TO_FIELD(DurationDays, Digits, days, ParsedDuration)

// DurationWholeHours :
//  Digits
SCAN_FORWARD_TO_FIELD(DurationWholeHours, Digits, whole_hours, ParsedDuration)
// DurationWholeMinutes :
//  Digits
SCAN_FORWARD_TO_FIELD(DurationWholeMinutes, Digits, whole_minutes,
                      ParsedDuration)
// DurationWholeSeconds :
//  Digits
SCAN_FORWARD_TO_FIELD(DurationWholeSeconds, Digits, whole_seconds,
                      ParsedDuration)

// DurationHoursFraction :
//   TimeFraction
SCAN_FORWARD_TO_FIELD(DurationHoursFraction, TimeFraction, hours_fraction,
                      ParsedDuration)
// DurationMinutesFraction :
//   TimeFraction
SCAN_FORWARD_TO_FIELD(DurationMinutesFraction, TimeFraction, minutes_fraction,
                      ParsedDuration)
// DurationSecondsFraction :
//   TimeFraction
SCAN_FORWARD_TO_FIELD(DurationSecondsFraction, TimeFraction, seconds_fraction,
                      ParsedDuration)

// DurationSecondsPart :
//   DurationWholeSeconds DurationSecondsFractionopt SecondsDesignator
template <typename Char>
bool ScanDurationSecondsPart(base::Vector<Char> str, int32_t s,
                             ParsedDuration* r, int32_t* len) {
  TEMPORAL_ENTER_FUNC

  int32_t first_len = 0;
  if (!ScanDurationWholeSeconds(str, s, r, &first_len)) return false;
  int32_t second_len = 0;
  ScanDurationSecondsFraction(str, s + first_len, r, &second_len);
  if (str.length() < (s + first_len + second_len + 1)) return false;
  if (!IS_SECONDS_DESIGNATOR(str[s + first_len + second_len])) return false;
  *len = first_len + second_len + 1;
  return true;
}
// DurationMinutesPart :
//   DurationWholeMinutes DurationMinutesFractionopt MinutesDesignator
//   [DurationSecondsPart]
template <typename Char>
bool ScanDurationMinutesPart(base::Vector<Char> str, int32_t s,
                             ParsedDuration* r, int32_t* len) {
  TEMPORAL_ENTER_FUNC

  int32_t first_len = 0;
  if (!ScanDurationWholeMinutes(str, s, r, &first_len)) return false;
  int32_t second_len = 0;
  ScanDurationMinutesFraction(str, s + first_len, r, &second_len);
  if (str.length() < (s + first_len + second_len + 1)) return false;
  if (!IS_MINUTES_DESIGNATOR(str[s + first_len + second_len])) return false;
  int32_t part_len = 0;
  ScanDurationSecondsPart(str, s + first_len + second_len + 1, r, &part_len);
  *len = first_len + second_len + 1 + part_len;
  return true;
}
// DurationHoursPart :
//   DurationWholeHours DurationHoursFractionopt HoursDesignator
//   DurationMinutesPart
//
//   DurationWholeHours DurationHoursFractionopt HoursDesignator
//   [DurationSecondsPart]
template <typename Char>
bool ScanDurationHoursPart(base::Vector<Char> str, int32_t s, ParsedDuration* r,
                           int32_t* len) {
  TEMPORAL_ENTER_FUNC

  int32_t first_len = 0;
  if (!ScanDurationWholeHours(str, s, r, &first_len)) return false;
  int32_t second_len = 0;
  ScanDurationHoursFraction(str, s + first_len, r, &second_len);
  if (str.length() < (s + first_len + second_len + 1)) return false;
  if (!IS_HOURS_DESIGNATOR(str[s + first_len + second_len])) return false;
  int32_t part_len = 0;
  if (ScanDurationMinutesPart(str, s + first_len + second_len + 1, r,
                              &part_len)) {
    *len = first_len + second_len + 1 + part_len;
    return true;
  }
  r->whole_minutes = r->minutes_fraction = r->whole_seconds =
      r->seconds_fraction = "";
  part_len = 0;
  ScanDurationSecondsPart(str, s + first_len + second_len + 1, r, &part_len);
  *len = first_len + second_len + 1 + part_len;
  return true;
}

// DurationTime :
//   DurationTimeDesignator DurationHoursPart
//   DurationTimeDesignator DurationMinutesPart
//   DurationTimeDesignator DurationSecondsPart
template <typename Char>
bool ScanDurationTime(base::Vector<Char> str, int32_t s, ParsedDuration* r,
                      int32_t* len) {
  TEMPORAL_ENTER_FUNC

  int32_t part_len = 0;
  if (str.length() < (s + 1)) return false;
  if (!IS_TIME_DESIGNATOR(str[s])) return false;
  do {
    if (ScanDurationHoursPart(str, s + 1, r, &part_len)) break;
    r->whole_hours = r->hours_fraction = r->whole_minutes =
        r->minutes_fraction = r->whole_seconds = r->seconds_fraction = "";

    if (ScanDurationMinutesPart(str, s + 1, r, &part_len)) break;
    r->whole_minutes = r->minutes_fraction = r->whole_seconds =
        r->seconds_fraction = "";

    if (ScanDurationSecondsPart(str, s + 1, r, &part_len)) break;
    r->whole_seconds = r->seconds_fraction = "";
    return false;
  } while (1);
  *len = 1 + part_len;
  return true;
}

// DurationDaysPart :
//   DurationDays DaysDesignator
template <typename Char>
bool ScanDurationDaysPart(base::Vector<Char> str, int32_t s, ParsedDuration* r,
                          int32_t* len) {
  TEMPORAL_ENTER_FUNC

  int32_t first_len = 0;
  if (!ScanDurationDays(str, s, r, &first_len)) return false;
  if (str.length() < (s + first_len + 1)) return false;
  if (!IS_DAYS_DESIGNATOR(str[s + first_len])) return false;
  *len = first_len + 1;
  return true;
}

// DurationWeeksPart :
//   DurationWeeks WeeksDesignator [DurationDaysPart]
template <typename Char>
bool ScanDurationWeeksPart(base::Vector<Char> str, int32_t s, ParsedDuration* r,
                           int32_t* len) {
  TEMPORAL_ENTER_FUNC

  int32_t first_len = 0;
  if (!ScanDurationWeeks(str, s, r, &first_len)) return false;
  if (str.length() < (s + first_len + 1)) return false;
  if (!IS_WEEKS_DESIGNATOR(str[s + first_len])) return false;
  int32_t second_len = 0;
  ScanDurationDaysPart(str, s + first_len + 1, r, &second_len);
  *len = first_len + 1 + second_len;
  return true;
}

// DurationMonthsPart :
//   DurationMonths MonthsDesignator DurationWeeksPart
//   DurationMonths MonthsDesignator [DurationDaysPart]
template <typename Char>
bool ScanDurationMonthsPart(base::Vector<Char> str, int32_t s,
                            ParsedDuration* r, int32_t* len) {
  TEMPORAL_ENTER_FUNC

  int32_t first_len = 0;
  if (!ScanDurationMonths(str, s, r, &first_len)) return false;

  if (str.length() < (s + first_len + 1)) return false;
  if (!IS_MONTHS_DESIGNATOR(str[s + first_len])) return false;
  int32_t second_len = 0;
  if (ScanDurationWeeksPart(str, s + first_len + 1, r, &second_len)) {
    *len = first_len + 1 + second_len;
    return true;
  }
  r->weeks = r->days = "";
  second_len = 0;
  ScanDurationDaysPart(str, s + first_len + 1, r, &second_len);
  *len = first_len + 1 + second_len;
  return true;
}

// DurationYearsPart :
//   DurationYears YearsDesignator DurationMonthsPart
//   DurationYears YearsDesignator DurationWeeksPart
//   DurationYears YearsDesignator [DurationDaysPart]
template <typename Char>
bool ScanDurationYearsPart(base::Vector<Char> str, int32_t s, ParsedDuration* r,
                           int32_t* len) {
  TEMPORAL_ENTER_FUNC

  int32_t first_len = 0;
  if (!ScanDurationYears(str, s, r, &first_len)) return false;
  if (str.length() < (s + first_len + 1)) return false;
  if (!IS_YEARS_DESIGNATOR(str[s + first_len])) return false;
  int32_t second_len = 0;
  if (ScanDurationMonthsPart(str, s + 1 + first_len, r, &second_len)) {
    *len = first_len + 1 + second_len;
    return true;
  }
  // Reset failed attempt above.
  r->months = r->weeks = r->days = "";
  if (ScanDurationWeeksPart(str, s + 1 + first_len, r, &second_len)) {
    *len = first_len + 1 + second_len;
    return true;
  }
  // Reset failed attempt above.
  r->weeks = r->days = "";
  second_len = 0;
  ScanDurationDaysPart(str, s + 1 + first_len, r, &second_len);
  *len = first_len + 1 + second_len;
  return true;
}

// DurationDate :
//   DurationYearsPart [DurationTime]
//   DurationMonthsPart [DurationTime]
//   DurationWeeksPart [DurationTime]
//   DurationDaysPart [DurationTime]
template <typename Char>
bool ScanDurationDate(base::Vector<Char> str, int32_t s, ParsedDuration* r,
                      int32_t* len) {
  TEMPORAL_ENTER_FUNC

  int32_t first_len;

  do {
    if (ScanDurationYearsPart(str, s, r, &first_len)) break;
    r->years = r->months = r->weeks = r->days = "";
    if (ScanDurationMonthsPart(str, s, r, &first_len)) break;
    r->months = r->weeks = r->days = "";
    if (ScanDurationWeeksPart(str, s, r, &first_len)) break;
    r->weeks = r->days = "";
    if (ScanDurationDaysPart(str, s, r, &first_len)) break;
    r->days = "";
    return false;
  } while (1);

  int32_t second_len = 0;
  ScanDurationTime(str, s + first_len, r, &second_len);
  *len = first_len + second_len;
  return true;
}

// Duration :
//   Signopt DurationDesignator DurationDate
//   Signopt DurationDesignator DurationTime
template <typename Char>
bool ScanDuration(base::Vector<Char> str, int32_t s, ParsedDuration* r,
                  int32_t* len) {
  TEMPORAL_ENTER_FUNC

  int32_t first_len = 0;
  if (str.length() < (s + 2)) return false;
  std::string sign;
  if (IS_SIGN(str[s])) {
    sign = {CANONICAL_SIGN(str[s])};
    first_len++;
  }
  if (!IS_DURATION_DESIGNATOR(str[s + first_len])) return false;
  int32_t second_len = 0;
  if (ScanDurationDate(str, s + first_len + 1, r, &second_len)) {
    *len = first_len + 1 + second_len;
    r->sign = sign;
    return true;
  }
  // Reset the parsed years, months, weeks, and days in the above failed
  // attempt.
  r->years = r->months = r->weeks = r->days = "";
  if (ScanDurationTime(str, s + first_len + 1, r, &second_len)) {
    *len = first_len + 1 + second_len;
    r->sign = sign;
    return true;
  }
  return false;
}
SCAN_FORWARD(TemporalDurationString, Duration, ParsedDuration)

SATISIFY(TemporalDurationString, ParsedDuration)
}  // namespace

#define SATISFY_STRING(N, parsed, valid)                                   \
  {                                                                        \
    iso_string = String::Flatten(isolate, iso_string);                     \
    {                                                                      \
      DisallowGarbageCollection no_gc;                                     \
      String::FlatContent str_content = iso_string->GetFlatContent(no_gc); \
      if (str_content.IsOneByte()) {                                       \
        valid = Satisfy##N(str_content.ToOneByteVector(), &parsed);        \
      } else {                                                             \
        valid = Satisfy##N(str_content.ToUC16Vector(), &parsed);           \
      }                                                                    \
    }                                                                      \
  }

#define SATISFY_STRING_OR_THROW(N, R, parsed)                            \
  {                                                                      \
    bool valid;                                                          \
    SATISFY_STRING(N, parsed, valid)                                     \
    if (!valid) {                                                        \
      /* a. Throw a RangeError exception. */                             \
      THROW_NEW_ERROR_RETURN_VALUE(                                      \
          isolate, NEW_TEMPORAL_INVALD_ARG_RANGE_ERROR(), Nothing<R>()); \
    }                                                                    \
  }

// #sec-temporal-parsetemporaldatetimestring
Maybe<DateTimeRecord> ParseTemporalDateTimeString(Isolate* isolate,
                                                  Handle<String> iso_string) {
  // 1. Assert: Type(isoString) is String.
  // 2. If isoString does not satisfy the syntax of a TemporalDateTimeString
  // (see 13.33), then
  ParsedResult parsed;
  SATISFY_STRING_OR_THROW(TemporalDateTimeString, DateTimeRecord, parsed)
  // 3. Let result be ? ParseISODateTime(isoString).
  // 4. Return result.
  return ParseISODateTime(isolate, parsed);
}

// #sec-temporal-parsetemporaldatestring
Maybe<DateRecord> ParseTemporalDateString(Isolate* isolate,
                                          Handle<String> iso_string) {
  TEMPORAL_ENTER_FUNC

  // 1. Assert: Type(isoString) is String.
  // 2. If isoString does not satisfy the syntax of a TemporalDateString
  // (see 13.33), then
  ParsedResult parsed;
  SATISFY_STRING_OR_THROW(TemporalDateString, DateRecord, parsed)
  // 3. Let result be ? ParseISODateTime(isoString).
  Maybe<DateTimeRecord> maybe_result = ParseISODateTime(isolate, parsed);

  MAYBE_RETURN(maybe_result, Nothing<DateRecord>());
  DateTimeRecord result = maybe_result.FromJust();
  // 4. Return the Record { [[Year]]: result.[[Year]], [[Month]]:
  // result.[[Month]], [[Day]]: result.[[Day]], [[Calendar]]:
  // result.[[Calendar]] }.
  DateRecord ret = {result.year, result.month, result.day, result.calendar};
  return Just(ret);
}

// #sec-temporal-parsetemporaltimestring
Maybe<TimeRecord> ParseTemporalTimeString(Isolate* isolate,
                                          Handle<String> iso_string) {
  TEMPORAL_ENTER_FUNC

  // 1. Assert: Type(isoString) is String.
  // 2. If isoString does not satisfy the syntax of a TemporalTimeString
  // (see 13.33), then
  ParsedResult parsed;
  SATISFY_STRING_OR_THROW(TemporalTimeString, TimeRecord, parsed)
  // 3. Let result be ? ParseISODateTime(isoString).
  Maybe<DateTimeRecord> maybe_result = ParseISODateTime(isolate, parsed);

  MAYBE_RETURN(maybe_result, Nothing<TimeRecord>());
  DateTimeRecord result = maybe_result.FromJust();
  // 4. Return the Record { [[Hour]]: result.[[Hour]], [[Minute]]:
  // result.[[Minute]], [[Second]]: result.[[Second]], [[Millisecond]]:
  // result.[[Millisecond]], [[Microsecond]]: result.[[Microsecond]],
  // [[Nanosecond]]: result.[[Nanosecond]], [[Calendar]]: result.[[Calendar]] }.
  TimeRecord ret = {result.hour,        result.minute,      result.second,
                    result.millisecond, result.microsecond, result.nanosecond,
                    result.calendar};
  return Just(ret);
}

// #sec-temporal-parsetemporalyearmonthstring
Maybe<DateRecord> ParseTemporalYearMonthString(Isolate* isolate,
                                               Handle<String> iso_string) {
  TEMPORAL_ENTER_FUNC

  // 1. Assert: Type(isoString) is String.
  // 2. If isoString does not satisfy the syntax of a TemporalYearMonthString
  // (see 13.33), then
  ParsedResult parsed;
  SATISFY_STRING_OR_THROW(TemporalYearMonthString, DateRecord, parsed)
  // 3. Let result be ? ParseISODateTime(isoString).
  Maybe<DateTimeRecord> maybe_result = ParseISODateTime(isolate, parsed);

  MAYBE_RETURN(maybe_result, Nothing<DateRecord>());
  DateTimeRecord result = maybe_result.FromJust();
  // 4. Return the Record { [[Year]]: result.[[Year]], [[Month]]:
  // result.[[Month]], [[Day]]: result.[[Day]], [[Calendar]]:
  // result.[[Calendar]] }.
  DateRecord ret = {result.year, result.month, result.day, result.calendar};
  return Just(ret);
}

// #sec-temporal-parsetemporalmonthdaystring
Maybe<DateRecord> ParseTemporalMonthDayString(Isolate* isolate,
                                              Handle<String> iso_string) {
  TEMPORAL_ENTER_FUNC

  // 1. Assert: Type(isoString) is String.
  // 2. If isoString does not satisfy the syntax of a TemporalMonthDayString
  // (see 13.33), then
  ParsedResult parsed;
  SATISFY_STRING_OR_THROW(TemporalMonthDayString, DateRecord, parsed)
  // 3. Let year, month and day be the parts of isoString produced respectively
  // by the DateYear, DateMonth and DateDay productions, or undefined if not
  // present.
  // 4. If year is not undefined, then
  // a. Set year to ! ToIntegerOrInfinity(year).
  int32_t year =
      (!parsed.date_year.empty()) ? StringToInt(parsed.date_year) : kMinInt31;

  // 5. If month is undefined, then
  // a. Set month to 1.
  // 6. Else,
  // a. Set month to ! ToIntegerOrInfinity(month).
  int32_t month =
      (parsed.date_month.empty()) ? 1 : StringToInt(parsed.date_month);

  // 7. If day is undefined, then
  // a. Set day to 1.
  // 8. Else,
  // a. Set day to ! ToIntegerOrInfinity(day).
  int32_t day = (parsed.date_day.empty()) ? 1 : StringToInt(parsed.date_day);
  // 9. Return the Record { [[Year]]: year, [[Month]]: month, [[Day]]: day }.
  DateRecord ret({year, month, day, ""});
  return Just(ret);
}

namespace {

// #sec-temporal-parsetemporalinstantstring
Maybe<InstantRecord> ParseTemporalInstantString(Isolate* isolate,
                                                Handle<String> iso_string) {
  TEMPORAL_ENTER_FUNC

  // 1. Assert: Type(isoString) is String.
  // 2. If isoString does not satisfy the syntax of a TemporalInstantString
  // (see 13.33), then
  ParsedResult parsed;
  SATISFY_STRING_OR_THROW(TemporalInstantString, InstantRecord, parsed)

  // 3. Let result be ! ParseISODateTime(isoString).
  Maybe<DateTimeRecord> maybe_result = ParseISODateTime(isolate, parsed);

  MAYBE_RETURN(maybe_result, Nothing<InstantRecord>());
  DateTimeRecord result = maybe_result.FromJust();

  // 4. Let timeZoneResult be ? ParseTemporalTimeZoneString(isoString).
  Maybe<TimeZoneRecord> maybe_time_zone_result =
      ParseTemporalTimeZoneString(isolate, iso_string);
  MAYBE_RETURN(maybe_time_zone_result, Nothing<InstantRecord>());
  TimeZoneRecord time_zone_result = maybe_time_zone_result.FromJust();
  // 5. Let offsetString be timeZoneResult.[[OffsetString]].
  std::string offset_string = time_zone_result.offset_string;
  // 6. If timeZoneResult.[[Z]] is true, then
  if (time_zone_result.z) {
    // a. Set offsetString to "+00:00".
    offset_string = "+00:00";
  }
  // 7. Assert: offsetString is not undefined.
  CHECK(!offset_string.empty());

  // 6. Return the new Record { [[Year]]: result.[[Year]],
  // [[Month]]: result.[[Month]], [[Day]]: result.[[Day]],
  // [[Hour]]: result.[[Hour]], [[Minute]]: result.[[Minute]],
  // [[Second]]: result.[[Second]],
  // [[Millisecond]]: result.[[Millisecond]],
  // [[Microsecond]]: result.[[Microsecond]],
  // [[Nanosecond]]: result.[[Nanosecond]],
  // [[TimeZoneOffsetString]]: offsetString }.
  InstantRecord record;
  record.year = result.year;
  record.month = result.month;
  record.day = result.day;
  record.hour = result.hour;
  record.minute = result.minute;
  record.second = result.second;
  record.millisecond = result.millisecond;
  record.microsecond = result.microsecond;
  record.nanosecond = result.nanosecond;
  record.offset_string = offset_string;
  return Just(record);
}

}  // namespace

// #sec-temporal-parsetemporalzoneddatetimestring
Maybe<ZonedDateTimeRecord> ParseTemporalZonedDateTimeString(
    Isolate* isolate, Handle<String> iso_string) {
  TEMPORAL_ENTER_FUNC

  // 1. Assert: Type(isoString) is String.
  // 2. If isoString does not satisfy the syntax of a
  // TemporalZonedDateTimeString (see 13.33), then
  ParsedResult parsed;
  SATISFY_STRING_OR_THROW(TemporalZonedDateTimeString, ZonedDateTimeRecord,
                          parsed)
  // 3. Let result be ! ParseISODateTime(isoString).
  Maybe<DateTimeRecord> maybe_result = ParseISODateTime(isolate, parsed);

  MAYBE_RETURN(maybe_result, Nothing<ZonedDateTimeRecord>());
  DateTimeRecord result = maybe_result.FromJust();
  // 4. Let timeZoneResult be ? ParseTemporalTimeZoneString(isoString).
  Maybe<TimeZoneRecord> maybe_time_zone_result =
      ParseTemporalTimeZoneString(isolate, iso_string);
  MAYBE_RETURN(maybe_time_zone_result, Nothing<ZonedDateTimeRecord>());
  TimeZoneRecord time_zone_result = maybe_time_zone_result.FromJust();
  // 5. Return the Record { [[Year]]: result.[[Year]], [[Month]]:
  // result.[[Month]], [[Day]]: result.[[Day]], [[Hour]]: result.[[Hour]],
  // [[Minute]]: result.[[Minute]], [[Second]]: result.[[Second]],
  // [[Millisecond]]: result.[[Millisecond]], [[Microsecond]]:
  // result.[[Microsecond]], [[Nanosecond]]: result.[[Nanosecond]],
  // [[Calendar]]: result.[[Calendar]],
  // [[TimeZoneZ]]: timeZoneResult.[[Z]], [[TimeZoneOffsetString]]:
  // timeZoneResult.[[OffsetString]], [[TimeZoneName]]: timeZoneResult.[[Name]]
  // }.
  ZonedDateTimeRecord record;
  record.year = result.year;
  record.month = result.month;
  record.day = result.day;
  record.hour = result.hour;
  record.minute = result.minute;
  record.second = result.second;
  record.millisecond = result.millisecond;
  record.microsecond = result.microsecond;
  record.nanosecond = result.nanosecond;
  record.calendar = result.calendar;
  record.offset_string = time_zone_result.offset_string;
  record.time_zone_name = time_zone_result.name;
  record.time_zone_z = time_zone_result.z;
  return Just(record);
}

namespace {

// #sec-temporal-durationhandlefractions
Maybe<bool> DurationHandleFraction(Isolate* isolate, double f_hours,
                                   double* out_minutes, double f_minutes,
                                   double* out_seconds,
                                   double* out_milliseconds,
                                   double* out_microseconds,
                                   double* out_nanoseconds) {
  TEMPORAL_ENTER_FUNC

  // 1. If fHours is not equal to 0, then
  if (f_hours != 0.0) {
    // a. If any of minutes, fMinutes, seconds, milliseconds, microseconds,
    // nanoseconds is not 0, throw a RangeError exception.
    if (*out_minutes != 0 || f_minutes != 0 || *out_seconds != 0 ||
        *out_milliseconds != 0 || *out_microseconds != 0 ||
        *out_nanoseconds != 0) {
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate, NEW_TEMPORAL_INVALD_ARG_RANGE_ERROR(), Nothing<bool>());
    }
    // b. Let mins be fHours × 60.
    double mins = f_hours * 60;
    // c. Set minutes to floor(mins).
    *out_minutes = FLOOR(mins);
    // d. Set fMinutes to remainder(mins, 1).
    // TODO(ftang) double check the math.
    f_minutes = mins - *out_minutes;
  }
  // 2. If fMinutes is not equal to 0, then
  if (f_minutes != 0.0) {
    // a. If any of seconds, milliseconds, microseconds, nanoseconds is not 0,
    // throw a RangeError exception.
    if (*out_seconds != 0 || *out_milliseconds != 0 || *out_microseconds != 0 ||
        *out_nanoseconds != 0) {
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate, NEW_TEMPORAL_INVALD_ARG_RANGE_ERROR(), Nothing<bool>());
    }
    // b. Let secs be fMinutes × 60.
    double secs = f_minutes * 60;
    // c. Set seconds to floor(secs).
    *out_seconds = FLOOR(secs);
    // d. Set fSeconds to secs modulo 1.
    // TODO(ftang) double check the math.
    double f_seconds = secs - *out_seconds;

    // e. If fSeconds is not equal to 0, then
    if (f_seconds != 0.0) {
      // i. Let mils be fSeconds × 1000.
      double mils = f_seconds * 1000;
      // ii. Set milliseconds to floor(mils).
      *out_milliseconds = FLOOR(mils);
      // iii. Let fMilliseconds be remainder(mils, 1).
      double f_milliseconds = mils - *out_milliseconds;

      // iv. If fMilliseconds is not equal to 0, then
      if (f_milliseconds != 0.0) {
        // 1. Let mics be fMilliseconds × 1000.
        double mics = f_milliseconds * 1000;
        // 2. Set microseconds to floor(mics).
        *out_microseconds = FLOOR(mics);
        // 3. Let fMicroseconds be remainder(mics, 1).
        double f_microseconds = mics - *out_microseconds;
        // 4. If fMicroseconds is not equal to 0, then
        if (f_microseconds != 0.0) {
          // a. Let nans be fMicroseconds × 1000.
          double nans = f_microseconds * 1000;
          // b. Set nanoseconds to floor(nans).
          *out_nanoseconds = FLOOR(nans);
        }
      }
    }
  }
  // 3. Return { [[Minutes]]: minutes, [[Seconds]]: seconds, [[Milliseconds]]:
  // milliseconds, [[Microseconds]]: microseconds, [[Nanoseconds]]: nanoseconds
  // }.
  return Just(true);
}

}  // namespace

// #sec-temporal-parsetemporaldurationstring
Maybe<DurationRecord> ParseTemporalDurationString(Isolate* isolate,
                                                  Handle<String> iso_string) {
  TEMPORAL_ENTER_FUNC

  DurationRecord result;
  result.years = result.months = result.weeks = result.days = result.hours =
      result.minutes = result.seconds = result.milliseconds =
          result.microseconds = result.nanoseconds = 6;
  // 1. Assert: Type(isoString) is String.
  // 2. If isoString does not satisfy the syntax of a TemporalDurationString
  // (see 13.33), then
  ParsedDuration parsed;
  SATISFY_STRING_OR_THROW(TemporalDurationString, DurationRecord, parsed)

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
  int32_t factor = (parsed.sign == "-") ? -1 : 1;
  // 6. Set years to ? ToIntegerOrInfinity(years) × factor.
  result.years = StringToInt(parsed.years) * factor;
  // 7. Set months to ? ToIntegerOrInfinity(months) × factor.
  result.months = StringToInt(parsed.months) * factor;
  // 8. Set weeks to ? ToIntegerOrInfinity(weeks) × factor.
  result.weeks = StringToInt(parsed.weeks) * factor;
  // 9. Set days to ? ToIntegerOrInfinity(days) × factor.
  result.days = StringToInt(parsed.days) * factor;
  // 10. Set hours to ? ToIntegerOrInfinity(hours) × factor.
  result.hours = StringToInt(parsed.whole_hours) * factor;
  // 11. Set minutes to ? ToIntegerOrInfinity(minutes) × factor.
  result.minutes = StringToInt(parsed.whole_minutes) * factor;
  // 12. Set seconds to ? ToIntegerOrInfinity(seconds) × factor.
  result.seconds = StringToInt(parsed.whole_seconds) * factor;

  // 13. If fSeconds is not undefined, then
  if (!parsed.seconds_fraction.empty()) {
    // See https://github.com/tc39/proposal-temporal/pull/1759
    // a. Let fSecondsDigits be the substring of fSeconds from 1.
    // b. Let fSecondsDigitsExtended be the string-concatenation of
    // fSecondsDigits and *"000000000"*.
    std::string f_seconds_digits_extended =
        parsed.seconds_fraction.substr(1) + "000000000";

    // c. Let milliseconds be the substring of fSecondsDigitsExtended from 0
    // to 3. d. Set milliseconds to ! ToIntegerOrInfinity(milliseconds) ×
    // factor.
    result.milliseconds =
        StringToInt(f_seconds_digits_extended.substr(0, 3)) * factor;

    // e. Let microseconds be the substring of fSecondsDigitsExtended from 3
    // to 6. f. Set microseconds to ! ToIntegerOrInfinity(microseconds) ×
    // factor.
    result.microseconds =
        StringToInt(f_seconds_digits_extended.substr(3, 3)) * factor;

    // g. Let nanoseconds be the substring of fSecondsDigitsExtended_ from 6
    // to 9. h. Set nanoseconds to ! ToIntegerOrInfinity(nanoseconds) × factor.
    result.nanoseconds =
        StringToInt(f_seconds_digits_extended.substr(6, 3)) * factor;
  } else {
    // 14. Else,
    // a. Let milliseconds be 0.
    result.milliseconds = 0;
    // b. Let microseconds be 0.
    result.microseconds = 0;
    // c. Let nanoseconds be 0.
    result.nanoseconds = 0;
  }
  double f_hours = 0.0;
  // 15. If fHours is not undefined, then
  if (!parsed.hours_fraction.empty()) {
    // a. Let fHoursDigits be the substring of fHours from 1.
    std::string f_hours_digits = parsed.hours_fraction.substr(1);
    // b. Let fHoursScale be the length of fHoursDigits.
    size_t f_hours_scale = f_hours_digits.length();
    // c. Set fHours_ to ! ToIntegerOrInfinity(fHoursDigits) × factor / 10 ^
    // fHoursScale.
    f_hours = StringToInt(f_hours_digits) * factor;
    for (size_t i = 0; i < f_hours_scale; i++) {
      f_hours /= 10.0;
    }
    // 16. Else,
    // a. Set fHours to 0.
  }
  double f_minutes = 0.0;
  // 17. If fMinutes is not *undefined*, then
  if (!parsed.minutes_fraction.empty()) {
    // a. Let fMinutesDigits be the substring of fMinutes from 1.
    std::string f_minutes_digits = parsed.minutes_fraction.substr(1);
    // b. Let fMinutesScale be the length of fMinutesDigits.
    size_t f_minutes_scale = f_minutes_digits.length();
    // c. Set fMinutes to ! ToIntegerOrInfinity(fMinutesDigits) × factor / 10 ^
    // fMinutesScale.
    f_minutes = StringToInt(f_minutes_digits) * factor;
    for (size_t i = 0; i < f_minutes_scale; i++) {
      f_minutes /= 10.0;
    }
    // 18. Else,
    // a. Set fMinutes to 0.
  }
  // 19. Let result be ? DurationHandleFractions(fHours, minutes, fMinutes,
  // seconds, milliseconds, microseconds, nanoseconds).

  Maybe<bool> maybe_fraction_result = DurationHandleFraction(
      isolate, f_hours, &(result.minutes), f_minutes, &(result.seconds),
      &result.milliseconds, &result.microseconds, &result.nanoseconds);
  MAYBE_RETURN(maybe_fraction_result, Nothing<DurationRecord>());
  CHECK(maybe_fraction_result.FromJust());

  // 20. Return the new Record { [[Years]]: years, [[Months]]: months,
  // [[Weeks]]: weeks, [[Days]]: days, [[Hours]]: hours, [[Minutes]]:
  // result.[[Minutes]], [[Seconds]]: result.[[Seconds]], [[Milliseconds]]:
  // result.[[Milliseconds]], [[Microseconds]]: result.[[Microseconds]],
  // [[Nanoseconds]]: result.[[Nanoseconds]] }.
  return Just(result);
}

// #sec-temporal-parsetemporaltimezonestring
Maybe<TimeZoneRecord> ParseTemporalTimeZoneString(Isolate* isolate,
                                                  Handle<String> iso_string) {
  TEMPORAL_ENTER_FUNC

  // 1. Assert: Type(isoString) is String.
  // 2. If isoString does not satisfy the syntax of a TemporalTimeZoneString
  // (see 13.33), then
  ParsedResult parsed;
  SATISFY_STRING_OR_THROW(TemporalTimeZoneString, TimeZoneRecord, parsed)
  // 3. Let z, sign, hours, minutes, seconds, fraction and name be the parts of
  // isoString produced respectively by the UTCDesignator,
  // TimeZoneUTCOffsetSign, TimeZoneUTCOffsetHour, TimeZoneUTCOffsetMinute,
  // TimeZoneUTCOffsetSecond, TimeZoneUTCOffsetFraction, and TimeZoneIANAName
  // productions, or undefined if not present.
  // 4. If z is not undefined, then
  if (!parsed.utc_designator.empty()) {
    // a. Return the Record { [[Z]]: true, [[OffsetString]]: undefined,
    // [[Name]]: name }.
    TimeZoneRecord ret({true, "", parsed.tzi_name});
    return Just(ret);
  }
  // 5. If hours is undefined, then
  // a. Let offsetString be undefined.
  // 6. Else,
  std::string offset_string;
  if (!parsed.tzuo_hour.empty()) {
    // a. Assert: sign is not undefined.
    CHECK(!parsed.tzuo_sign.empty());
    // b. Set hours to ! ToIntegerOrInfinity(hours).
    int32_t hours = StringToInt(parsed.tzuo_hour);
    // c. If sign is the code unit 0x002D (HYPHEN-MINUS) or the code unit 0x2212
    // (MINUS SIGN), then i. Set sign to −1. d. Else, i. Set sign to 1.
    int32_t sign = (parsed.tzuo_sign[0] == '-') ? -1 : 1;
    // e. Set minutes to ! ToIntegerOrInfinity(minutes).
    int32_t minutes = StringToInt(parsed.tzuo_minute);
    // f. Set seconds to ! ToIntegerOrInfinity(seconds).
    int32_t seconds = StringToInt(parsed.tzuo_second);
    // g. If fraction is not undefined, then
    int32_t nanoseconds;
    if (!parsed.tzuo_fractional_part.empty()) {
      // i. Set fraction to the string-concatenation of the previous value of
      // fraction and the string "000000000".
      std::string fraction = parsed.tzuo_fractional_part + "000000000";
      // ii. Let nanoseconds be the String value equal to the substring of
      // fraction from 0 to 9. iii. Set nanoseconds to !
      // ToIntegerOrInfinity(nanoseconds).
      nanoseconds = StringToInt(fraction.substr(0, 9));
      // h. Else,
    } else {
      // i. Let nanoseconds be 0.
      nanoseconds = 0;
    }
    // i. Let offsetNanoseconds be sign × (((hours × 60 + minutes) × 60 +
    // seconds) × 109 + nanoseconds).
    int64_t offset_nanoseconds =
        sign * ((hours * 60 + minutes) * 60 + seconds) * 1000000000L +
        nanoseconds;
    // j. Let offsetString be ! FormatTimeZoneOffsetString(offsetNanoseconds).
    offset_string = FormatTimeZoneOffsetString(offset_nanoseconds);
  }
  // 7. If name is not undefined, then
  std::string name;
  if (!parsed.tzi_name.empty()) {
    // a. If ! IsValidTimeZoneName(name) is false, throw a RangeError exception.
    if (!IsValidTimeZoneName(isolate, parsed.tzi_name)) {
      THROW_NEW_ERROR_RETURN_VALUE(isolate,
                                   NEW_TEMPORAL_INVALD_ARG_RANGE_ERROR(),
                                   Nothing<TimeZoneRecord>());
    }
    // b. Set name to ! CanonicalizeTimeZoneName(name).
    name = CanonicalizeTimeZoneName(isolate, parsed.tzi_name);
  }
  // 8. Return the Record { [[Z]]: false, [[OffsetString]]: offsetString,
  // [[Name]]: name }.
  TimeZoneRecord ret({false, offset_string, name});
  return Just(ret);
}

// #sec-temporal-parsetemporaltimezone
Maybe<std::string> ParseTemporalTimeZone(Isolate* isolate,
                                         Handle<String> string) {
  TEMPORAL_ENTER_FUNC

  // 2. Let result be ? ParseTemporalTimeZoneString(string).
  Maybe<TimeZoneRecord> maybe_result =
      ParseTemporalTimeZoneString(isolate, string);
  MAYBE_RETURN(maybe_result, Nothing<std::string>());
  TimeZoneRecord result = maybe_result.FromJust();

  // 3. If result.[[Name]] is not undefined, return result.[[Name]].
  if (!result.name.empty()) {
    return Just(result.name);
  }

  // 4. If result.[[Z]] is true, return "UTC".
  if (result.z) {
    return Just(std::string("UTC"));
  }

  // 5. Return result.[[OffsetString]].
  return Just(result.offset_string);
}

Maybe<int64_t> ParseTimeZoneOffsetString(Isolate* isolate,
                                         Handle<String> iso_string,
                                         bool throwIfNotSatisfy) {
  TEMPORAL_ENTER_FUNC

  // 1. Assert: Type(offsetString) is String.
  // 2. If offsetString does not satisfy the syntax of a
  // TimeZoneNumericUTCOffset (see 13.33), then
  ParsedResult parsed;
  bool valid;
  SATISFY_STRING(TimeZoneNumericUTCOffset, parsed, valid);
  if (throwIfNotSatisfy && !valid) {
    /* a. Throw a RangeError exception. */
    THROW_NEW_ERROR_RETURN_VALUE(isolate, NEW_TEMPORAL_INVALD_ARG_RANGE_ERROR(),
                                 Nothing<int64_t>());
  }
  // 3. Let sign, hours, minutes, seconds, and fraction be the parts of
  // offsetString produced respectively by the TimeZoneUTCOffsetSign,
  // TimeZoneUTCOffsetHour, TimeZoneUTCOffsetMinute, TimeZoneUTCOffsetSecond,
  // and TimeZoneUTCOffsetFraction productions, or undefined if not present.
  // 4. If either hours or sign are undefined, throw a RangeError exception.
  if (parsed.tzuo_hour.empty() || parsed.tzuo_sign.empty()) {
    THROW_NEW_ERROR_RETURN_VALUE(isolate, NEW_TEMPORAL_INVALD_ARG_RANGE_ERROR(),
                                 Nothing<int64_t>());
  }
  // 5. If sign is the code unit 0x002D (HYPHEN-MINUS) or 0x2212 (MINUS SIGN),
  // then a. Set sign to −1.
  // 6. Else,
  // a. Set sign to 1.
  int64_t sign = (parsed.tzuo_sign[0] == '-') ? -1 : 1;

  // 7. Set hours to ! ToIntegerOrInfinity(hours).
  int64_t hours = StringToInt(parsed.tzuo_hour);
  // 8. Set minutes to ! ToIntegerOrInfinity(minutes).
  int64_t minutes = StringToInt(parsed.tzuo_minute);
  // 9. Set seconds to ! ToIntegerOrInfinity(seconds).
  int64_t seconds = StringToInt(parsed.tzuo_second);
  // 10. If fraction is not undefined, then
  int64_t nanoseconds;
  if (!parsed.tzuo_fractional_part.empty()) {
    // a. Set fraction to the string-concatenation of the previous value of
    // fraction and the string "000000000".
    std::string fraction = parsed.tzuo_fractional_part + "000000000";
    // b. Let nanoseconds be the String value equal to the substring of fraction
    // consisting of the code units with indices 0 (inclusive) through 9
    // (exclusive). c. Set nanoseconds to ! ToIntegerOrInfinity(nanoseconds).
    nanoseconds = StringToInt(fraction.substr(0, 9));
    // 11. Else,
  } else {
    // a. Let nanoseconds be 0.
    nanoseconds = 0;
  }
  // 12. Return sign × (((hours × 60 + minutes) × 60 + seconds) × 109 +
  // nanoseconds).
  return Just(sign * (((hours * 60 + minutes) * 60 + seconds) * 1000000000 +
                      nanoseconds));
}

bool IsValidTimeZoneNumericUTCOffsetString(Isolate* isolate,
                                           Handle<String> iso_string) {
  TEMPORAL_ENTER_FUNC

  bool valid = false;
  ParsedResult parsed;
  SATISFY_STRING(TimeZoneNumericUTCOffset, parsed, valid);
  return valid;
}

MaybeHandle<BigInt> ParseTemporalInstant(Isolate* isolate,
                                         Handle<String> iso_string) {
  TEMPORAL_ENTER_FUNC

  Factory* factory = isolate->factory();
  // 1. Assert: Type(isoString) is String.
  // 2. Let result be ? ParseTemporalInstantString(isoString).
  Maybe<InstantRecord> maybe_result =
      ParseTemporalInstantString(isolate, iso_string);
  MAYBE_RETURN(maybe_result, Handle<BigInt>());
  InstantRecord result = maybe_result.FromJust();

  // 3. Let offsetString be result.[[TimeZoneOffsetString]].
  // 4. Assert: offsetString is not undefined.
  CHECK(!result.offset_string.empty());

  // 5. Let utc be ? GetEpochFromISOParts(result.[[Year]], result.[[Month]],
  // result.[[Day]], result.[[Hour]], result.[[Minute]], result.[[Second]],
  // result.[[Millisecond]], result.[[Microsecond]], result.[[Nanosecond]]).
  Handle<BigInt> utc;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, utc,
      GetEpochFromISOParts(isolate, result.year, result.month, result.day,
                           result.hour, result.minute, result.second,
                           result.millisecond, result.microsecond,
                           result.nanosecond),
      BigInt);

  // 6. If utc < −8.64 × 1021 or utc > 8.64 × 1021, then
  if ((BigInt::CompareToNumber(utc, factory->NewNumber(-8.64e21)) ==
       ComparisonResult::kLessThan) ||
      (BigInt::CompareToNumber(utc, factory->NewNumber(8.64e21)) ==
       ComparisonResult::kGreaterThan)) {
    // a. Throw a RangeError exception.
    THROW_NEW_ERROR(isolate, NEW_TEMPORAL_INVALD_ARG_RANGE_ERROR(), BigInt);
  }
  // 7. Let offsetNanoseconds be ? ParseTimeZoneOffsetString(offsetString).
  Maybe<int64_t> maybe_offset_nanoseconds = ParseTimeZoneOffsetString(
      isolate, isolate->factory()->NewStringFromAsciiChecked(
                   result.offset_string.c_str()));
  MAYBE_RETURN(maybe_offset_nanoseconds, Handle<BigInt>());
  int64_t offset_nanoseconds = maybe_offset_nanoseconds.FromJust();

  // 8. Return utc − offsetNanoseconds.
  return BigInt::Subtract(isolate, utc,
                          BigInt::FromInt64(isolate, offset_nanoseconds));
}

// #sec-temporal-parsetemporalcalendarstring
Maybe<std::string> ParseTemporalCalendarString(Isolate* isolate,
                                               Handle<String> iso_string) {
  TEMPORAL_ENTER_FUNC

  // 1. Assert: Type(isoString) is String.
  // 2. If isoString does not satisfy the syntax of a TemporalCalendarString
  // (see 13.33), then a. Throw a RangeError exception.
  ParsedResult parsed;
  SATISFY_STRING_OR_THROW(TemporalCalendarString, std::string, parsed)
  // 3. Let id be the part of isoString produced by the CalendarName production,
  // or undefined if not present.
  // 4. If id is undefined, then
  if (parsed.calendar_name.empty()) {
    // a. Return "iso8601".
    return Just(std::string("iso8601"));
  }
  // 5. Return id.
  return Just(parsed.calendar_name);
}

// #sec-temporal-parsetemporalrelativetostring
Maybe<ZonedDateTimeRecord> ParseTemporalRelativeToString(
    Isolate* isolate, Handle<String> iso_string) {
  TEMPORAL_ENTER_FUNC

  // 1. Assert: Type(isoString) is String.
  // 2. If isoString does not satisfy the syntax of a TemporalRelativeToString
  // (see 13.33), then
  ParsedResult parsed;
  SATISFY_STRING_OR_THROW(TemporalRelativeToString, ZonedDateTimeRecord, parsed)

  // 3. Let result be ! ParseISODateTime(isoString).
  Maybe<DateTimeRecord> maybe_result = ParseISODateTime(isolate, parsed);

  MAYBE_RETURN(maybe_result, Nothing<ZonedDateTimeRecord>());
  DateTimeRecord result = maybe_result.FromJust();
  // 4. If isoString satisfies the syntax of a TemporalZonedDateTimeString
  // (see 13.33), then
  //
  ParsedResult parsed_time_zone;
  bool valid_temporal_zoned_date_time_string = false;
  SATISFY_STRING(TemporalZonedDateTimeString, parsed_time_zone,
                 valid_temporal_zoned_date_time_string);

  ZonedDateTimeRecord record;
  if (valid_temporal_zoned_date_time_string) {
    // a. Let timeZoneResult be ! ParseTemporalTimeZoneString(isoString).
    Maybe<TimeZoneRecord> maybe_time_zone_result =
        ParseTemporalTimeZoneString(isolate, iso_string);
    MAYBE_RETURN(maybe_time_zone_result, Nothing<ZonedDateTimeRecord>());
    TimeZoneRecord time_zone_result = maybe_time_zone_result.FromJust();

    // b. Let z be timeZoneResult.[[Z]].
    record.time_zone_z = time_zone_result.z;
    // c. Let offset be timeZoneResult.[[Offset]].
    record.offset_string = time_zone_result.offset_string;
    // d. Let timeZone be timeZoneResult.[[Name]].
    record.time_zone_name = time_zone_result.name;
    // 5. Else,
  } else {
    // a. Let z be false.
    record.time_zone_z = false;
    // b. Let offset be undefined.
    record.offset_string = "";
    // c. Let timeZone be undefined.
    record.time_zone_name = "";
  }
  // 6. Return the Record { [[Year]]: result.[[Year]], [[Month]]:
  // result.[[Month]], [[Day]]: result.[[Day]], [[Hour]]: result.[[Hour]],
  // [[Minute]]: result.[[Minute]], [[Second]]: result.[[Second]],
  // [[Millisecond]]: result.[[Millisecond]], [[Microsecond]]:
  // result.[[Microsecond]], [[Nanosecond]]: result.[[Nanosecond]],
  // [[Calendar]]: result.[[Calendar]], [[TimeZoneZ]]: z, [[TimeZoneOffset]]:
  // offset, [[TimeZoneIANAName]]: timeZone }.
  record.year = result.year;
  record.month = result.month;
  record.day = result.day;
  record.hour = result.hour;
  record.minute = result.minute;
  record.second = result.second;
  record.millisecond = result.millisecond;
  record.microsecond = result.microsecond;
  record.nanosecond = result.nanosecond;
  record.calendar = result.calendar;

  return Just(record);
}

}  // namespace temporal
}  // namespace internal
}  // namespace v8
