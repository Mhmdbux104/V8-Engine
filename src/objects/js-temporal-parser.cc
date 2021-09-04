// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/common/globals.h"
#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-objects-inl.h"
#include "src/objects/js-temporal-macros.h"
#include "src/objects/js-temporal-operations.h"

namespace v8 {
namespace internal {
namespace temporal {
namespace {

int32_t StringToInt(const std::string& str) {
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

Maybe<DateTimeRecord> ParseISODateTime(Isolate* isolate,
                                       const ParsedResult& parsed) {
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
    THROW_NEW_ERROR_RETURN_VALUE(
        isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
        Nothing<DateTimeRecord>());
  }
  // 17. If ! IsValidTime(hour, minute, second, millisecond, microsecond,
  // nanosecond) is false, throw a RangeError exception.
  if (!IsValidTime(isolate, result.hour, result.minute, result.second,
                   result.millisecond, result.microsecond, result.nanosecond)) {
    THROW_NEW_ERROR_RETURN_VALUE(
        isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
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
#define IS_DECIMAL_SEPARATOR(ch) (((ch) == '.') || ((ch) == ','))
#define IS_DATE_TIME_SEPARATOR(ch) \
  (((ch) == ' ') || ((ch) == 't') || ((ch) == 'T'))
#define IS_ASCII_SIGN(ch) (((ch) == '-') || ((ch) == '+'))
#define IS_SIGN(ch) (IS_ASCII_SIGN(ch) || IS_MINUS_SIGN(ch))
#define IS_UTC_DESIGNATOR(ch) (((ch) == 'z') || ((ch) == 'Z'))
#define IS_TIME_ZONE_UTC_OFFSET_SIGN(ch) IS_SIGN(ch)
#define IS_TZ_LEADING_CHAR(ch) (IS_ALPHA(ch) || ((ch) == '.') || ((ch) == '_'))
#define IS_TZ_CHAR(ch) (IS_TZ_LEADING_CHAR(ch) || ((ch) == '-'))
#define CANONICAL_SIGN(ch) (static_cast<char>(IS_MINUS_SIGN(ch) ? '-' : (ch)))

// Hour:
//   [0 1] Digit
//   2 [0 1 2 3]
template <typename Char>
bool ScanHour(base::Vector<Char> str, int32_t start, std::string* out_hour,
              int32_t* out_length) {
  if (str.length() < (start + 2)) return false;
  Char ch1 = str[start];
  Char ch2 = str[start + 1];
  if (!((IN_RANGE('0', ch1, '1') && IS_DIGIT(ch2)) ||
        ((ch1 == '2') && IN_RANGE('0', ch2, '3'))))
    return false;
  (*out_hour) += str[start];
  (*out_hour) += str[start + 1];
  *out_length = 2;
  return true;
}
// MinuteSecond:
//   [0 1 2 3 4 5] Digit
template <typename Char>
bool ScanMinuteSecond(base::Vector<Char> str, int32_t start, std::string* out,
                      int32_t* out_length) {
  if (str.length() < (start + 2)) return false;
  Char ch1 = str[start];
  Char ch2 = str[start + 1];
  if (!(IN_RANGE('0', ch1, '5') && IS_DIGIT(ch2))) return false;
  (*out) += str[start];
  (*out) += str[start + 1];
  *out_length = 2;
  return true;
}

// TimeHour: Hour
template <typename Char>
bool ScanTimeHour(base::Vector<Char> str, int32_t start, ParsedResult* result,
                  int32_t* out_length) {
  return ScanHour(str, start, &(result->time_hour), out_length);
}
// TimeMinute: MinuteSecond
template <typename Char>
bool ScanTimeMinute(base::Vector<Char> str, int32_t start, ParsedResult* result,
                    int32_t* out_length) {
  return ScanMinuteSecond(str, start, &(result->time_minute), out_length);
}
// TimeSecond:
//   MinuteSecond
//   60
template <typename Char>
bool ScanTimeSecond(base::Vector<Char> str, int32_t start, ParsedResult* result,
                    int32_t* out_length) {
  if (ScanMinuteSecond(str, start, &(result->time_second), out_length)) {
    // MinuteSecond
    return true;
  }
  if (str.length() < (start + 2)) return false;
  if (('6' != str[start] || str[start + 1] != '0')) return false;
  // 60
  result->time_second = str[start];
  result->time_second += str[start + 1];
  *out_length = 2;
  return true;
}

// See PR1796
// FractionalPart : Digit{1,9}
template <typename Char>
bool ScanFractionalPart(base::Vector<Char> str, int32_t start, std::string* out,
                        int32_t* out_length) {
  if (str.length() < (start + 1)) return false;
  if (!IS_DIGIT(str[start])) return false;
  *out = str[start];
  int32_t len = 1;
  while (((start + len) < str.length()) && (len < 9) &&
         IS_DIGIT(str[start + len])) {
    *out += str[start + len];
    len++;
  }
  *out_length = len;
  return true;
}

// See PR1796
// TimeFraction: FractionalPart
template <typename Char>
bool ScanTimeFractionalPart(base::Vector<Char> str, int32_t start,
                            ParsedResult* result, int32_t* out_length) {
  return ScanFractionalPart(str, start, &(result->time_fractional_part),
                            out_length);
}

// Fraction: DecimalSeparator TimeFractionalPart
// DecimalSeparator: one of , .
template <typename Char>
bool ScanFraction(base::Vector<Char> str, int32_t start, ParsedResult* result,
                  int32_t* out_length) {
  if (str.length() < (start + 2)) return false;
  if (!(IS_DECIMAL_SEPARATOR(str[start]))) return false;
  if (!ScanTimeFractionalPart(str, start + 1, result, out_length)) return false;
  *out_length += 1;
  return true;
}

// TimeFraction: Fraction
template <typename Char>
bool ScanTimeFraction(base::Vector<Char> str, int32_t start,
                      ParsedResult* result, int32_t* out_length) {
  return ScanFraction(str, start, result, out_length);
}

// TimeSpec:
//  TimeHour
//  TimeHour : TimeMinute
//  TimeHour : TimeMinute : TimeSecond [TimeFraction]
//  TimeHour TimeMinute
//  TimeHour TimeMinute TimeSecond [TimeFraction]
template <typename Char>
bool ScanTimeSpec(base::Vector<Char> str, int32_t start, ParsedResult* result,
                  int32_t* out_length) {
  int32_t hour_len = 0;
  if (!ScanTimeHour(str, start, result, &hour_len)) return false;
  if ((start + hour_len) == str.length()) {
    // TimeHour
    *out_length = hour_len;
    return true;
  }
  if (str[start + hour_len] == ':') {
    int32_t minute_len = 0;
    if (!ScanTimeMinute(str, start + hour_len + 1, result, &minute_len)) {
      result->time_hour.clear();
      return false;
    }
    if ((start + hour_len + 1 + minute_len) == str.length() ||
        (str[start + hour_len + 1 + minute_len] != ':')) {
      // TimeHour : TimeMinute
      *out_length = hour_len + 1 + minute_len;
      return true;
    }
    int32_t second_len = 0;
    if (!ScanTimeSecond(str, start + hour_len + 1 + minute_len + 1, result,
                        &second_len)) {
      result->time_hour.clear();
      result->time_minute.clear();
      return false;
    }
    int32_t fraction_len = 0;
    ScanTimeFraction(str, start + hour_len + 1 + minute_len + 1 + second_len,
                     result, &fraction_len);
    // TimeHour : TimeMinute : TimeSecond [TimeFraction]
    *out_length = hour_len + 1 + minute_len + 1 + second_len + fraction_len;
    return true;
  } else {
    int32_t minute_len;
    if (!ScanTimeMinute(str, start + hour_len, result, &minute_len)) {
      // TimeHour
      *out_length = hour_len;
      return true;
    }
    int32_t second_len = 0;
    if (!ScanTimeSecond(str, start + hour_len + minute_len, result,
                        &second_len)) {
      // TimeHour TimeMinute
      *out_length = hour_len + minute_len;
      return true;
    }
    int32_t fraction_len = 0;
    ScanTimeFraction(str, start + hour_len + minute_len + second_len, result,
                     &fraction_len);
    // TimeHour TimeMinute TimeSecond [TimeFraction]
    *out_length = hour_len + minute_len + second_len + fraction_len;
    return true;
  }
}

// TimeSpecSeparator: DateTimeSeparator TimeSpec
// DateTimeSeparator: SPACE, 't', or 'T'
template <typename Char>
bool ScanTimeSpecSeparator(base::Vector<Char> str, int32_t start,
                           ParsedResult* result, int32_t* out_length) {
  if (!(((start + 1) < str.length()) && IS_DATE_TIME_SEPARATOR(str[start])))
    return false;
  int32_t len = 0;
  if (!ScanTimeSpec(str, start + 1, result, &len)) return false;
  *out_length = 1 + len;
  return true;
}

// DateExtendedYear: Sign Digit Digit Digit Digit Digit Digit
template <typename Char>
bool ScanDateExtendedYear(base::Vector<Char> str, int32_t start,
                          std::string* out_year, int32_t* out_length) {
  if (str.length() < (start + 7)) return false;
  if (IS_SIGN(str[start]) && IS_DIGIT(str[start + 1]) &&
      IS_DIGIT(str[start + 2]) && IS_DIGIT(str[start + 3]) &&
      IS_DIGIT(str[start + 4]) && IS_DIGIT(str[start + 5]) &&
      IS_DIGIT(str[start + 6])) {
    *out_length = 7;
    (*out_year) += (IS_MINUS_SIGN(str[start]) ? '-' : str[start]);
    (*out_year) += str[start + 1];
    (*out_year) += str[start + 2];
    (*out_year) += str[start + 3];
    (*out_year) += str[start + 4];
    (*out_year) += str[start + 5];
    (*out_year) += str[start + 6];
    return true;
  }
  return false;
}

// DateFourDigitYear: Digit Digit Digit Digit
template <typename Char>
bool ScanDateFourDigitYear(base::Vector<Char> str, int32_t start,
                           std::string* out_year, int32_t* out_length) {
  if (str.length() < (start + 4)) return false;
  if (IS_DIGIT(str[start]) && IS_DIGIT(str[start + 1]) &&
      IS_DIGIT(str[start + 2]) && IS_DIGIT(str[start + 3])) {
    *out_length = 4;
    (*out_year) += str[start];
    (*out_year) += str[start + 1];
    (*out_year) += str[start + 2];
    (*out_year) += str[start + 3];
    return true;
  }
  return false;
}
// DateYear:
//   DateFourDigitYear
//   DateExtendedYear
template <typename Char>
bool ScanDateYear(base::Vector<Char> str, int32_t start, ParsedResult* result,
                  int32_t* out_length) {
  return ScanDateFourDigitYear(str, start, &(result->date_year), out_length) ||
         ScanDateExtendedYear(str, start, &(result->date_year), out_length);
}

// DateMonth:
//   0 NonzeroDigit
//   10
//   11
//   12
template <typename Char>
bool ScanDateMonth(base::Vector<Char> str, int32_t start, ParsedResult* result,
                   int32_t* out_length) {
  if (str.length() < (start + 2)) return false;
  Char ch1 = str[start];
  Char ch2 = str[start + 1];
  if (((ch1 == '0') && IS_NON_ZERO_DIGIT(ch2)) ||
      ((ch1 == '1') && IN_RANGE('0', ch2, '2'))) {
    *out_length = 2;
    result->date_month = str[start];
    result->date_month += str[start + 1];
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
bool ScanDateDay(base::Vector<Char> str, int32_t start, ParsedResult* result,
                 int32_t* out_length) {
  if (str.length() < (start + 2)) return false;
  Char ch1 = str[start];
  Char ch2 = str[start + 1];
  if (((ch1 == '0') && IS_NON_ZERO_DIGIT(ch2)) ||
      (IN_RANGE('1', ch1, '2') && IS_DIGIT(ch2)) ||
      ((ch1 == '3') && IN_RANGE('0', ch2, '1'))) {
    *out_length = 2;
    result->date_day = str[start];
    result->date_day += str[start + 1];
    return true;
  }
  return false;
}

// Date:
//   DateYear - DateMonth - DateDay
//   DateYear DateMonth DateDay
template <typename Char>
bool ScanDate(base::Vector<Char> str, int32_t start, ParsedResult* result,
              int32_t* out_length) {
  int32_t year_len = 0;
  if (!ScanDateYear(str, start, result, &year_len)) return false;
  if ((start + year_len) == str.length()) return false;
  if (str[start + year_len] == '-') {
    int32_t month_len;
    if (!ScanDateMonth(str, start + year_len + 1, result, &month_len)) {
      result->date_year.clear();
      return false;
    }
    if (((start + year_len + 1 + month_len) == str.length()) ||
        (str[start + year_len + 1 + month_len] != '-')) {
      result->date_year.clear();
      result->date_month.clear();
      return false;
    }
    int32_t day_len;
    if (!ScanDateDay(str, start + year_len + 1 + month_len + 1, result,
                     &day_len)) {
      result->date_year.clear();
      result->date_month.clear();
      return false;
    }
    // DateYear - DateMonth - DateDay
    *out_length = year_len + 1 + month_len + 1 + day_len;
    return true;
  } else {
    int32_t month_len;
    if (!ScanDateMonth(str, start + year_len, result, &month_len)) {
      result->date_year.clear();
      return false;
    }
    int32_t day_len;
    if (!ScanDateDay(str, start + year_len + month_len, result, &day_len)) {
      result->date_year.clear();
      result->date_month.clear();
      return false;
    }
    // DateYear DateMonth DateDay
    *out_length = year_len + month_len + day_len;
    return true;
  }
}

// TimeZoneUTCOffsetHour: Hour
template <typename Char>
bool ScanTimeZoneUTCOffsetHour(base::Vector<Char> str, int32_t start,
                               ParsedResult* result, int32_t* out_length) {
  return ScanHour(str, start, &(result->tzuo_hour), out_length);
}

// TimeZoneUTCOffsetMinute
template <typename Char>
bool ScanTimeZoneUTCOffsetMinute(base::Vector<Char> str, int32_t start,
                                 ParsedResult* result, int32_t* out_length) {
  return ScanMinuteSecond(str, start, &(result->tzuo_minute), out_length);
}

// TimeZoneUTCOffsetSecond
template <typename Char>
bool ScanTimeZoneUTCOffsetSecond(base::Vector<Char> str, int32_t start,
                                 ParsedResult* result, int32_t* out_length) {
  return ScanMinuteSecond(str, start, &(result->tzuo_second), out_length);
}

// TimeZoneUTCOffsetFractionalPart: FractionalPart
// See PR1796
template <typename Char>
bool ScanTimeZoneUTCOffsetFractionalPart(base::Vector<Char> str, int32_t start,
                                         ParsedResult* result,
                                         int32_t* out_length) {
  return ScanFractionalPart(str, start, &(result->tzuo_fractional_part),
                            out_length);
}

// TimeZoneUTCOffsetFraction: DecimalSeparator TimeZoneUTCOffsetFractionalPart
// See PR1796
template <typename Char>
bool ScanTimeZoneUTCOffsetFraction(base::Vector<Char> str, int32_t start,
                                   ParsedResult* result, int32_t* out_length) {
  if (str.length() < (start + 2)) return false;
  if (!(IS_DECIMAL_SEPARATOR(str[start]))) return false;
  if (!ScanTimeZoneUTCOffsetFractionalPart(str, start + 1, result, out_length))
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
bool ScanTimeZoneNumericUTCOffset(base::Vector<Char> str, int32_t start,
                                  ParsedResult* result, int32_t* out_length) {
  if (str.length() < (start + 1)) return false;
  if (!IS_TIME_ZONE_UTC_OFFSET_SIGN(str[start])) return false;
  std::string sign({CANONICAL_SIGN(str[start])});
  int32_t sign_len = 1;
  int32_t hour_len;
  if (!ScanTimeZoneUTCOffsetHour(str, start + sign_len, result, &hour_len)) {
    return false;
  }
  if ((start + sign_len + hour_len) == str.length()) {
    result->tzuo_sign = sign;
    *out_length = sign_len + hour_len;
    // TZUOSign TZUOHour
    return true;
  }
  if (str[start + sign_len + hour_len] == ':') {
    int32_t minute_len;
    if (!ScanTimeZoneUTCOffsetMinute(str, start + sign_len + hour_len + 1,
                                     result, &minute_len)) {
      result->tzuo_hour.clear();
      return false;
    }
    if ((start + sign_len + hour_len + 1 + minute_len) == str.length()) {
      // TZUOSign TZUOHour : TZUOMinute
      result->tzuo_sign = sign;
      *out_length = sign_len + hour_len + 1 + minute_len;
      return true;
    }
    if (str[start + sign_len + hour_len + 1 + minute_len] != ':') return false;
    int32_t second_len;
    if (!ScanTimeZoneUTCOffsetSecond(
            str, start + sign_len + hour_len + 1 + minute_len + 1, result,
            &second_len)) {
      result->tzuo_hour.clear();
      result->tzuo_minute.clear();
      return false;
    }
    int32_t fraction_len = 0;
    ScanTimeZoneUTCOffsetFraction(
        str, start + sign_len + hour_len + 1 + minute_len + 1 + second_len,
        result, &fraction_len);
    // TZUOSign TZUOHour : TZUOMinute : TZUOSecond [TZUOFraction]
    result->tzuo_sign = sign;
    *out_length =
        sign_len + hour_len + 1 + minute_len + 1 + second_len + fraction_len;
    return true;
  } else {
    int32_t minute_len;
    if (!ScanTimeZoneUTCOffsetMinute(str, start + sign_len + hour_len, result,
                                     &minute_len)) {
      // TZUOSign TZUOHour
      result->tzuo_sign = sign;
      *out_length = sign_len + hour_len;
      return true;
    }
    int32_t second_len;
    if (!ScanTimeZoneUTCOffsetSecond(str,
                                     start + sign_len + hour_len + minute_len,
                                     result, &second_len)) {
      // TZUOSign TZUOHour TZUOMinute
      result->tzuo_sign = sign;
      *out_length = 1 + hour_len + minute_len;
      return true;
    }
    int32_t fraction_len = 0;
    ScanTimeZoneUTCOffsetFraction(
        str, start + sign_len + hour_len + minute_len + second_len, result,
        &fraction_len);
    // TZUOSign TZUOHour TZUOMinute TZUOSecond [TZUOFraction]
    result->tzuo_sign = sign;
    *out_length = sign_len + hour_len + minute_len + second_len + fraction_len;
    return true;
  }
}

// TimeZoneUTCOffset:
//   TimeZoneNumericUTCOffset
//   UTCDesignator
template <typename Char>
bool ScanTimeZoneUTCOffset(base::Vector<Char> str, int32_t start,
                           ParsedResult* result, int32_t* out_length) {
  if (str.length() < (start + 1)) {
    return false;
  }
  if (IS_UTC_DESIGNATOR(str[start])) {
    // UTCDesignator
    *out_length = 1;
    result->utc_designator = str[start];
    return true;
  }
  // TimeZoneNumericUTCOffset
  if (ScanTimeZoneNumericUTCOffset(str, start, result, out_length)) {
    return true;
  }
  return false;
}

// TimeZoneIANANameComponent
//   TZLeadingChar TZChar{0,13} but not one of . or ..
template <typename Char>
bool ScanTimeZoneIANANameComponent(base::Vector<Char> str, int32_t start,
                                   std::string* out, int32_t* out_length) {
  if (str.length() < (start + 1)) return false;
  if (!IS_TZ_LEADING_CHAR(str[start])) return false;
  // Not '.'
  if (((start + 1) == str.length()) && (str[start] == '.')) return false;
  // Not '..'
  if (((start + 2) == str.length()) && (str[start] == '.') &&
      (str[start + 1] == '.'))
    return false;
  *out += str[start];
  int32_t len = 1;
  while (((start + len) < str.length()) && (len < 14) &&
         IS_TZ_CHAR(str[start + len])) {
    *out += str[start + len];
    len++;
  }
  *out_length = len;
  return true;
}

// TimeZoneIANAName
//   TimeZoneIANANameComponent
//   TimeZoneIANANameComponent / TimeZoneIANAName
template <typename Char>
bool ScanTimeZoneIANAName(base::Vector<Char> str, int32_t start,
                          std::string* out, int32_t* out_length) {
  int32_t len1;
  if (!ScanTimeZoneIANANameComponent(str, start, out, &len1)) {
    out->clear();
    *out_length = 0;
    return false;
  }
  if ((str.length() < (start + len1 + 2)) || (str[start + len1] != '/')) {
    // TimeZoneIANANameComponent
    *out_length = len1;
    return true;
  }
  std::string part2;
  int32_t len2;
  if (!ScanTimeZoneIANANameComponent(str, start + len1 + 1, &part2, &len2)) {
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
bool ScanTimeZoneIANAName(base::Vector<Char> str, int32_t start,
                          ParsedResult* result, int32_t* out_length) {
  return ScanTimeZoneIANAName(str, start, &(result->tzi_name), out_length);
}

// TimeZoneUTCOffsetName
//   Sign Hour
//   Sign Hour : MinuteSecond
//   Sign Hour MinuteSecond
//   Sign Hour : MinuteSecond : MinuteSecond [Fraction]
//   Sign Hour MinuteSecond MinuteSecond [Fraction]
//
template <typename Char>
bool ScanTimeZoneUTCOffsetName(base::Vector<Char> str, int32_t start,
                               std::string* out, int32_t* out_length) {
  if (str.length() < (start + 1)) return false;
  if (!IS_SIGN(str[start])) return false;
  std::string sign({CANONICAL_SIGN(str[start])});
  int32_t sign_len = 1;
  int32_t hour_len = 0;
  std::string hour;
  if (!ScanHour(str, start + sign_len, &hour, &hour_len)) return false;
  if ((start + sign_len + hour_len) == str.length()) {
    // Sign Hour
    *out = sign + hour;
    *out_length = sign_len + hour_len;
    return true;
  }
  if (str[start + sign_len + hour_len] == ':') {
    int32_t minute_len = 0;
    std::string minute;
    if (!ScanMinuteSecond(str, start + sign_len + hour_len + 1, &minute,
                          &minute_len))
      return false;
    if ((start + sign_len + hour_len + 1 + minute_len) == str.length() ||
        (str[start + sign_len + hour_len + 1 + minute_len] != ':')) {
      // Sign Hour : MinuteSecond
      *out = sign + hour + ":" + minute;
      *out_length = sign_len + hour_len + 1 + minute_len;
      return true;
    }
    int32_t second_len = 0;
    std::string second;
    if (!ScanMinuteSecond(str, start + sign_len + hour_len + 1 + minute_len + 1,
                          &second, &second_len))
      return false;
    int32_t fraction_len = 0;
    std::string fraction;
    // TODO(ftang) Problem See Issue 1794
    // ScanFraction(str, start + hour_len + 1 + minute_len + 1 + second_len, ??,
    // &fraction_len);
    // Sign Hour : MinuteSecond : MinuteSecond [Fraction]
    *out = sign + hour + ":" + minute + ":" + second + fraction;
    *out_length =
        sign_len + hour_len + 1 + minute_len + 1 + second_len + fraction_len;
    return true;
  } else {
    int32_t minute_len = 0;
    std::string minute;
    if (!ScanMinuteSecond(str, start + hour_len, &minute, &minute_len)) {
      // Sign Hour
      *out = sign + hour;
      *out_length = sign_len + hour_len;
      return true;
    }
    int32_t second_len = 0;
    std::string second;
    if (!ScanMinuteSecond(str, start + hour_len + minute_len, &second,
                          &second_len)) {
      // Sign Hour MinuteSecond
      *out = sign + hour + minute;
      *out_length = sign_len + hour_len + minute_len;
      return true;
    }
    int32_t fraction_len = 0;
    std::string fraction;
    // TODO(ftang) Problem See Issue 1794
    // ScanFraction(str, start + hour_len + minute_len + second_len, ??,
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
bool ScanTimeZoneBrackedName(base::Vector<Char> str, int32_t start,
                             ParsedResult* result, int32_t* out_length) {
  if (ScanTimeZoneIANAName(str, start, &(result->tzi_name), out_length)) {
    // TimeZoneIANAName
    return true;
  }
  if (ScanTimeZoneUTCOffsetName(str, start, &(result->tzi_name), out_length)) {
    // TimeZoneUTCOffsetName
    return true;
  }
  if ((start + 10) != str.length()) return false;
  if ((str[start] != 'E') || (str[start + 1] != 't') ||
      (str[start + 2] != 'c') || (str[start + 3] != '/') ||
      (str[start + 4] != 'G') || (str[start + 5] != 'M') ||
      (str[start + 6] != 'T') || IS_ASCII_SIGN(str[start + 7]))
    return false;
  if (!ScanHour(str, start + 8, &(result->tzi_name), out_length)) return false;
  //   "Etc/GMT" ASCIISign Hour
  std::string etc_gmt = "Etc/GMT";
  etc_gmt += static_cast<char>(str[start + 7]);
  result->tzi_name = etc_gmt + result->tzi_name;
  *out_length += etc_gmt.length();
  return true;
}

// TimeZoneBrackedAnnotation: '[' TimeZoneBrackedName ']'
template <typename Char>
bool ScanTimeZoneBrackedAnnotation(base::Vector<Char> str, int32_t start,
                                   ParsedResult* result, int32_t* out_length) {
  if (str.length() < (start + 3)) return false;
  if (str[start] != '[') return false;
  if (!ScanTimeZoneBrackedName(str, start + 1, result, out_length)) {
    return false;
  }
  if (str[start + (*out_length) + 1] != ']') return false;
  *out_length += 2;
  return true;
}

// TimeZoneOffsetRequired:
//   TimeZoneUTCOffset [TimeZoneBrackedAnnotation]
template <typename Char>
bool ScanTimeZoneOffsetRequired(base::Vector<Char> str, int32_t start,
                                ParsedResult* result, int32_t* out_length) {
  int32_t len1;
  if (!ScanTimeZoneUTCOffset(str, start, result, &len1)) return false;
  int32_t len2 = 0;
  ScanTimeZoneBrackedAnnotation(str, start + len1, result, &len2);
  *out_length = len1 + len2;
  return true;
}

//   TimeZoneNameRequired:
//   [TimeZoneUTCOffset] TimeZoneBrackedAnnotation
template <typename Char>
bool ScanTimeZoneNameRequired(base::Vector<Char> str, int32_t start,
                              ParsedResult* result, int32_t* out_length) {
  int32_t len1 = 0;
  ScanTimeZoneUTCOffset(str, start, result, &len1);
  int32_t len2;
  if (!ScanTimeZoneBrackedAnnotation(str, start + len1, result, &len2))
    return false;
  *out_length = len1 + len2;
  return true;
}

#define SCAN_FORWARD(A, B)                                         \
  template <typename Char>                                         \
  bool Scan##A(base::Vector<Char> str, int32_t s, ParsedResult* r, \
               int32_t* l) {                                       \
    return Scan##B(str, s, r, l);                                  \
  }

#define SCAN_OR(A, B, C)                                           \
  template <typename Char>                                         \
  bool Scan##A(base::Vector<Char> str, int32_t s, ParsedResult* r, \
               int32_t* l) {                                       \
    return Scan##B(str, s, r, l) || Scan##C(str, s, r, l);         \
  }

// TimeZone:
//   TimeZoneOffsetRequired
//   TimeZoneNameRequired
SCAN_OR(TimeZone, TimeZoneOffsetRequired, TimeZoneNameRequired)

// Time: TimeSpec [TimeZone]
template <typename Char>
bool ScanTime(base::Vector<Char> str, int32_t start, ParsedResult* result,
              int32_t* out_length) {
  if (!ScanTimeSpec(str, start, result, out_length)) {
    return false;
  }
  int32_t time_zone_len = 0;
  ScanTimeZone(str, start, result, &time_zone_len);
  *out_length += time_zone_len;
  return true;
}

// DateTime: Date [TimeSpecSeparator][TimeZone]
template <typename Char>
bool ScanDateTime(base::Vector<Char> str, int32_t start, ParsedResult* result,
                  int32_t* out_length) {
  int32_t len1 = 0;
  if (!ScanDate(str, start, result, &len1)) return false;
  int32_t len2 = 0;
  ScanTimeSpecSeparator(str, start + len1, result, &len2);
  int32_t len3 = 0;
  ScanTimeZone(str, start + len1 + len2, result, &len3);
  *out_length = len1 + len2 + len3;
  return true;
}

// DateSpecYearMonth: DateYear ['-'] DateMonth
template <typename Char>
bool ScanDateSpecYearMonth(base::Vector<Char> str, int32_t start,
                           ParsedResult* result, int32_t* out_length) {
  int32_t year_len;
  if (!ScanDateYear(str, start, result, &year_len)) return false;
  int32_t sep_len = (str[start + year_len] == '-') ? 1 : 0;
  int32_t month_len;
  if (!ScanDateMonth(str, start + year_len + sep_len, result, &month_len)) {
    result->date_year.clear();
    return false;
  }
  *out_length = year_len + sep_len + month_len;
  return true;
}

// TODO(ftang) See Issue 1800
// DateSpecMonthDay:
//  --opt DateMonth -opt DateDay
template <typename Char>
bool ScanDateSpecMonthDay(base::Vector<Char> str, int32_t start,
                          ParsedResult* result, int32_t* out_length) {
  if (str.length() < (start + 4)) return false;
  int32_t prefix_len = 0;
  if (str[start] == '-') {
    // assume the first two dash are opt together
    if (str[start + 1] != '-') return false;
    prefix_len = 2;
  }
  int32_t month_len;
  if (!ScanDateMonth(str, start + prefix_len, result, &month_len)) return false;
  if (str.length() < (start + prefix_len + month_len)) return false;
  int32_t delim_len = (str[start + prefix_len + month_len] == '-') ? 1 : 0;
  int32_t day_len;
  if (!ScanDateDay(str, start + prefix_len + month_len + delim_len, result,
                   &day_len)) {
    result->date_month.clear();
    return false;
  }
  *out_length = prefix_len + month_len + delim_len + day_len;
  return true;
}

// CalendarNameComponent:
//   CalChar CalChar CalChar [CalChar CalChar CalChar CalChar CalChar]
template <typename Char>
bool ScanCalendarNameComponent(base::Vector<Char> str, int32_t start,
                               std::string* out, int32_t* out_length) {
  if (str.length() < (start + 3)) return false;
  if (IS_CAL_CHAR(str[start]) && IS_CAL_CHAR(str[start + 1]) &&
      IS_CAL_CHAR(str[start + 2])) {
    *out_length = 0;
    return false;
  }
  (*out) += str[start];
  (*out) += str[start + 1];
  (*out) += str[start + 2];
  int32_t length = 3;

  while ((length < str.length()) && (length < 8) &&
         IS_CAL_CHAR(str[start + length])) {
    (*out) += str[start + length];
    length++;
  }
  *out_length = length;
  return true;
}

// CalendarName:
//   CalendarNameComponent
//   CalendarNameComponent - CalendarName
template <typename Char>
bool ScanCalendarName(base::Vector<Char> str, int32_t start,
                      ParsedResult* result, int32_t* out_length) {
  int32_t len1;
  if (!ScanCalendarNameComponent(str, start, &(result->calendar_name), &len1)) {
    result->calendar_name.clear();
    return false;
  }
  if ((str.length() < (start + 1)) || (str[len1] != '-')) {
    // CalendarNameComponent
    *out_length = len1;
    return true;
  }
  result->calendar_name += '-';
  int32_t len2;
  if (!ScanCalendarName(str, start + len1 + 1, result, &len2)) {
    result->calendar_name.clear();
    *out_length = 0;
    return false;
  }
  // CalendarNameComponent - CalendarName
  *out_length = len1 + 1 + len2;
  return true;
}

// Calendar: '[u-ca=' CalendarName ']'
template <typename Char>
bool ScanCalendar(base::Vector<Char> str, int32_t start, ParsedResult* result,
                  int32_t* out_length) {
  if (str.length() < (start + 7)) return false;
  int32_t cur = start;
  // "[u-ca="
  if ((str[cur++] != '[') || (str[cur++] != 'u') || (str[cur++] != '-') ||
      (str[cur++] != 'c') || (str[cur++] != 'a') || (str[cur++] != '='))
    return false;
  int32_t calendar_name_len;
  if (!ScanCalendarName(str, cur, result, &calendar_name_len)) return false;
  if ((str.length() < (cur + calendar_name_len + 1)) ||
      (str[cur + calendar_name_len] != ']'))
    return false;
  *out_length = cur + calendar_name_len + 1;
  return true;
}

// TemporalTimeZoneIdentifier:
//   TimeZoneNumericUTCOffset
//   TimeZoneIANAName
template <typename Char>
bool ScanTemporalTimeZoneIdentifier(base::Vector<Char> str, int32_t start,
                                    ParsedResult* result, int32_t* out_length) {
  return ScanTimeZoneNumericUTCOffset(str, start, result, out_length) ||
         ScanTimeZoneIANAName(str, start, &(result->tzi_name), out_length);
}

// CalendarDateTime: DateTime [Calendar]
template <typename Char>
bool ScanCalendarDateTime(base::Vector<Char> str, int32_t start,
                          ParsedResult* result, int32_t* out_length) {
  int32_t date_time_len = 0;
  if (!ScanDateTime(str, 0, result, &date_time_len)) return false;
  int32_t calendar_len = 0;
  ScanCalendar(str, date_time_len, result, &calendar_len);
  *out_length = date_time_len + calendar_len;
  return true;
}

// TemporalZonedDateTimeString:
//   Date [TimeSpecSeparator] TimeZoneNameRequired [Calendar]
template <typename Char>
bool ScanTemporalZonedDateTimeString(base::Vector<Char> str, int32_t start,
                                     ParsedResult* result,
                                     int32_t* out_length) {
  // Date
  int32_t date_len = 0;
  if (!ScanDate(str, start, result, &date_len)) return false;

  // TimeSpecSeparator
  int32_t time_spec_separator_len = 0;
  ScanTimeSpecSeparator(str, start + date_len, result,
                        &time_spec_separator_len);

  // TimeZoneNameRequired
  int32_t time_zone_name_len = 0;
  if (!ScanTimeZoneNameRequired(str, start + date_len + time_spec_separator_len,
                                result, &time_zone_name_len))
    return false;

  // Calendar
  int32_t calendar_len = 0;
  ScanCalendar(str,
               start + date_len + time_spec_separator_len + time_zone_name_len,
               result, &calendar_len);
  *out_length =
      date_len + time_spec_separator_len + time_zone_name_len + calendar_len;
  return true;
}

SCAN_FORWARD(TemporalDateString, CalendarDateTime)
SCAN_FORWARD(TemporalDateTimeString, CalendarDateTime)

// TemporalTimeZoneString:
//   TemporalTimeZoneIdentifier
//   Date [TimeSpecSeparator] TimeZone [Calendar]
template <typename Char>
bool ScanDate_TimeSpecSeparator_TimeZone_Calendar(base::Vector<Char> str,
                                                  int32_t start,
                                                  ParsedResult* result,
                                                  int32_t* out_length) {
  int32_t date_len = 0;
  if (!ScanDate(str, start, result, &date_len)) return false;
  int32_t time_spec_len = 0;
  ScanTimeSpecSeparator(str, start + date_len, result, &time_spec_len);
  int32_t time_zone_len = 0;
  if (!ScanTimeZone(str, start + date_len + time_spec_len, result,
                    &time_zone_len))
    return false;
  int32_t calendar_len = 0;
  ScanCalendar(str, start + date_len + time_spec_len + time_zone_len, result,
               &calendar_len);
  *out_length = date_len + time_spec_len + time_zone_len + calendar_len;
  return true;
}

SCAN_OR(TemporalTimeZoneString, TemporalTimeZoneIdentifier,
        Date_TimeSpecSeparator_TimeZone_Calendar)

//   Time
//   DateTime
SCAN_OR(TemporalTimeString, Time, DateTime)

// TemporalYearMonthString:
//   DateSpecYearMonth
//   DateTime
SCAN_OR(TemporalYearMonthString, DateSpecYearMonth, DateTime)

// TemporalMonthDayString
//   DateSpecMonthDay
//   DateTime
SCAN_OR(TemporalMonthDayString, DateSpecMonthDay, DateTime)

// TemporalRelativeToString:
//   TemporalDateTimeString
//   TemporalZonedDateTimeString
SCAN_OR(TemporalRelativeToString, TemporalDateTimeString,
        TemporalZonedDateTimeString)

// TemporalInstantString
//   Date TimeZoneOffsetRequired
//   Date DateTimeSeparator TimeSpec TimeZoneOffsetRequired
template <typename Char>
bool ScanTemporalInstantString(base::Vector<Char> str, int32_t start,
                               ParsedResult* result, int32_t* out_length) {
  // Date
  int32_t date_len = 0;
  if (!ScanDate(str, start, result, &date_len)) return false;

  // TimeZoneOffsetRequired
  int32_t time_zone_offset_len;
  if (ScanTimeZoneOffsetRequired(str, start + date_len, result,
                                 &time_zone_offset_len)) {
    *out_length = date_len + time_zone_offset_len;
    return true;
  }

  // DateTimeSeparator
  if (!((date_len < str.length()) && IS_DATE_TIME_SEPARATOR(str[date_len])))
    return false;
  int32_t date_time_separator_len = 1;

  // TimeSpec
  int32_t time_spec_len;
  if (!ScanTimeSpec(str, date_len + date_time_separator_len, result,
                    &time_spec_len))
    return false;

  // TimeZoneOffsetRequired
  if (!ScanTimeZoneOffsetRequired(str, date_len, result, &time_zone_offset_len))
    return false;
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
  return ScanCalendarName(str, s, r, len) ||
         ScanTemporalInstantString(str, s, r, len) ||
         ScanCalendarDateTime(str, s, r, len) || ScanTime(str, s, r, len) ||
         ScanDateSpecYearMonth(str, s, r, len) ||
         ScanDateSpecMonthDay(str, s, r, len);
}

// ==============================================================================
#define SATISIFY(N)                                                          \
  template <typename Char>                                                   \
  bool Satisfy##N(base::Vector<Char> str, ParsedResult* result) {            \
    int32_t len;                                                             \
    if (Scan##N(str, 0, result, &len) && (len == str.length())) return true; \
    result->clear();                                                         \
    return false;                                                            \
  }

#define IF_SATISFY_RETURN(A)                  \
  {                                           \
    if (Satisfy##A(str, result)) return true; \
  }

#define SATISIFY_OR(N, A, B)                                      \
  template <typename Char>                                        \
  bool Satisfy##N(base::Vector<Char> str, ParsedResult* result) { \
    IF_SATISFY_RETURN(A)                                          \
    IF_SATISFY_RETURN(B)                                          \
    return false;                                                 \
  }

SATISIFY(TemporalDateTimeString)
SATISIFY(TemporalDateString)
SATISIFY(Time)
SATISIFY(DateTime)
SATISIFY(DateSpecYearMonth)
SATISIFY(DateSpecMonthDay)
SATISIFY(Date_TimeSpecSeparator_TimeZone_Calendar)
SATISIFY_OR(TemporalTimeString, Time, DateTime)
SATISIFY_OR(TemporalYearMonthString, DateSpecYearMonth, DateTime)
SATISIFY_OR(TemporalMonthDayString, DateSpecMonthDay, DateTime)
SATISIFY(TimeZoneNumericUTCOffset)
SATISIFY(TimeZoneIANAName)
SATISIFY_OR(TemporalTimeZoneIdentifier, TimeZoneNumericUTCOffset,
            TimeZoneIANAName)
SATISIFY_OR(TemporalTimeZoneString, TemporalTimeZoneIdentifier,
            Date_TimeSpecSeparator_TimeZone_Calendar)
SATISIFY(TemporalInstantString)
SATISIFY(TemporalZonedDateTimeString)

SATISIFY_OR(TemporalRelativeToString, TemporalDateTimeString,
            TemporalZonedDateTimeString)

SATISIFY(CalendarName)
SATISIFY(CalendarDateTime)

template <typename Char>
bool SatisfyTemporalCalendarString(base::Vector<Char> str,
                                   ParsedResult* result) {
  IF_SATISFY_RETURN(CalendarName)
  IF_SATISFY_RETURN(TemporalInstantString)
  IF_SATISFY_RETURN(CalendarDateTime)
  IF_SATISFY_RETURN(Time)
  IF_SATISFY_RETURN(DateSpecYearMonth)
  IF_SATISFY_RETURN(DateSpecMonthDay)
  return false;
}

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

#define SATISFY_STRING_OR_THROW(N, R, parsed)                         \
  {                                                                   \
    bool valid;                                                       \
    SATISFY_STRING(N, parsed, valid)                                  \
    if (!valid) {                                                     \
      /* a. Throw a RangeError exception. */                          \
      THROW_NEW_ERROR_RETURN_VALUE(                                   \
          isolate, NewRangeError(MessageTemplate::kInvalidTimeValue), \
          Nothing<R>());                                              \
    }                                                                 \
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

  // 5. Assert: timeZoneResult.[[OffsetString]] is not undefined.
  CHECK(!time_zone_result.offset_string.empty());

  // 6. Return the new Record { [[Year]]: result.[[Year]],
  // [[Month]]: result.[[Month]], [[Day]]: result.[[Day]],
  // [[Hour]]: result.[[Hour]], [[Minute]]: result.[[Minute]],
  // [[Second]]: result.[[Second]],
  // [[Millisecond]]: result.[[Millisecond]],
  // [[Microsecond]]: result.[[Microsecond]],
  // [[Nanosecond]]: result.[[Nanosecond]],
  // [[TimeZoneOffsetString]]: timeZoneResult.[[OffsetString]] }.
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
  record.offset_string = time_zone_result.offset_string;
  return Just(record);
}

}  // namespace

// #sec-temporal-parsetemporalzoneddatetimestring
Maybe<ZonedDateTimeRecord> ParseTemporalZonedDateTimeString(
    Isolate* isolate, Handle<String> iso_string) {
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
  record.offset_string = time_zone_result.offset_string;
  record.time_zone_name = time_zone_result.name;
  record.time_zone_z = time_zone_result.z;
  return Just(record);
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
    if (str[cur] == '-' || IS_MINUS_SIGN(str[cur])) {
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
  ParsedDuration parsed;
  bool valid;
  {
    DisallowGarbageCollection no_gc;
    String::FlatContent str_content = iso_string->GetFlatContent(no_gc);
    if (str_content.IsOneByte()) {
      valid =
          ParseTemporalDurationString(str_content.ToOneByteVector(), &parsed);
    } else {
      valid = ParseTemporalDurationString(str_content.ToUC16Vector(), &parsed);
    }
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

// #sec-temporal-parsetemporaltimezonestring
Maybe<TimeZoneRecord> ParseTemporalTimeZoneString(Isolate* isolate,
                                                  Handle<String> iso_string) {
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
  if (parsed.utc_designator.empty()) {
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
        sign * ((hours * 60 + minutes) * 60 + seconds) * 1000000000 +
        nanoseconds;
    // j. Let offsetString be ! FormatTimeZoneOffsetString(offsetNanoseconds).
    offset_string = FormatTimeZoneOffsetString(offset_nanoseconds);
  }
  // 7. If name is not undefined, then
  std::string name;
  if (!parsed.tzi_name.empty()) {
    // a. If ! IsValidTimeZoneName(name) is false, throw a RangeError exception.
    if (IsValidTimeZoneName(isolate, parsed.tzi_name)) {
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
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
  // 2. Let result be ? ParseTemporalTimeZoneString(string).
  Maybe<TimeZoneRecord> maybe_result =
      ParseTemporalTimeZoneString(isolate, string);
  MAYBE_RETURN(maybe_result, Nothing<std::string>());

  // 3. If result.[[Z]] is not undefined, return "UTC".
  if (maybe_result.FromJust().z) return Just(std::string("UTC"));

  // 4. Return result.[[Name]].
  return Just(maybe_result.FromJust().name);
}

Maybe<int64_t> ParseTimeZoneOffsetString(Isolate* isolate,
                                         Handle<String> iso_string) {
  // 1. Assert: Type(offsetString) is String.
  // 2. If offsetString does not satisfy the syntax of a
  // TimeZoneNumericUTCOffset (see 13.33), then
  ParsedResult parsed;
  SATISFY_STRING_OR_THROW(TimeZoneNumericUTCOffset, int64_t, parsed)
  // 3. Let sign, hours, minutes, seconds, and fraction be the parts of
  // offsetString produced respectively by the TimeZoneUTCOffsetSign,
  // TimeZoneUTCOffsetHour, TimeZoneUTCOffsetMinute, TimeZoneUTCOffsetSecond,
  // and TimeZoneUTCOffsetFraction productions, or undefined if not present.
  // 4. If either hours or sign are undefined, throw a RangeError exception.
  if (parsed.tzuo_hour.empty() || parsed.tzuo_sign.empty()) {
    THROW_NEW_ERROR_RETURN_VALUE(
        isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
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
  bool valid = false;
  ParsedResult parsed;
  SATISFY_STRING(TimeZoneNumericUTCOffset, parsed, valid);
  return valid;
}

MaybeHandle<BigInt> ParseTemporalInstant(Isolate* isolate,
                                         Handle<String> iso_string) {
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
    THROW_NEW_ERROR(isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
                    BigInt);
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
Maybe<ZonedDateTimeWithCalendarRecord> ParseTemporalRelativeToString(
    Isolate* isolate, Handle<String> iso_string) {
  // 1. Assert: Type(isoString) is String.
  // 2. If isoString does not satisfy the syntax of a TemporalRelativeToString
  // (see 13.33), then
  ParsedResult parsed;
  SATISFY_STRING_OR_THROW(TemporalRelativeToString,
                          ZonedDateTimeWithCalendarRecord, parsed)

  // 3. Let result be ! ParseISODateTime(isoString).
  Maybe<DateTimeRecord> maybe_result = ParseISODateTime(isolate, parsed);

  MAYBE_RETURN(maybe_result, Nothing<ZonedDateTimeWithCalendarRecord>());
  DateTimeRecord result = maybe_result.FromJust();
  // 4. If isoString satisfies the syntax of a TemporalZonedDateTimeString
  // (see 13.33), then
  //
  ParsedResult parsed_time_zone;
  bool valid_temporal_zoned_date_time_string = false;
  SATISFY_STRING(TemporalZonedDateTimeString, parsed_time_zone,
                 valid_temporal_zoned_date_time_string);

  ZonedDateTimeWithCalendarRecord record;
  if (valid_temporal_zoned_date_time_string) {
    // a. Let timeZoneResult be ! ParseTemporalTimeZoneString(isoString).
    Maybe<TimeZoneRecord> maybe_time_zone_result =
        ParseTemporalTimeZoneString(isolate, iso_string);
    MAYBE_RETURN(maybe_time_zone_result,
                 Nothing<ZonedDateTimeWithCalendarRecord>());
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
