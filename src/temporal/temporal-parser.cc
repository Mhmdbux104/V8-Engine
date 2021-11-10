// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/temporal/temporal-parser.h"

#include "src/strings/string-builder-inl.h"

namespace v8 {
namespace internal {

namespace {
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
#define CHAR_TO_INT(c) ((c) - '0')
#define TWO_CHARS_IN_STR_TO_INT(str, s) \
  (CHAR_TO_INT((str)[s]) * 10 + CHAR_TO_INT((str)[(s) + 1]))

/**
 * The TemporalParser use two types of internal routine:
 * - Scan routines: Follow the function signature below:
 *   template <typename Char> int32_t Scan$ProductionName(
 *   base::Vector<Char> str, int32_t s, R* out)
 *
 *   These routine scan the next item from position s in str and stored the
 *   parsed result into out if successfully scan the expected string.
 *   It return the length of text from s or 0 to indicate no expected item
 *   matched.
 *
 * - Satisfy routines: Follow the function sigature below:
 *   template <typename Char>
 *   bool Satisfy$ProductionName(base::Vector<Char> str, R* r);
 *   It scan from the beginning of the str by calling Scan routines to put
 *   parsed result into r and return true if the entire str satisfy the
 *   production. It internally use Scan routines.
 *
 */

// For Hour Production
// Hour:
//   [0 1] Digit
//   2 [0 1 2 3]

// We have a special std::string version of ScanHour for a special case usage of
// Hour in
// TimeZoneBracketedName :
//    Etc/GMT ASCIISign Hour
template <typename Char>
bool IsHour(base::Vector<Char> str, int32_t s) {
  return (str.length() >= (s + 2)) &&
         ((IN_RANGE('0', str[s], '1') && IS_DIGIT(str[s + 1])) ||
          ((str[s] == '2') && IN_RANGE('0', str[s + 1], '3')));
}

template <typename Char>
int32_t ScanHour(base::Vector<Char> str, int32_t s, std::string* out) {
  if (!IsHour(str, s)) return 0;
  (*out) = str[s];
  (*out) += str[s + 1];
  return 2;
}

template <typename Char>
int32_t ScanHour(base::Vector<Char> str, int32_t s, int32_t* out) {
  if (!IsHour(str, s)) return 0;
  *out = TWO_CHARS_IN_STR_TO_INT(str, s);
  return 2;
}

// MinuteSecond:
//   [0 1 2 3 4 5] Digit
template <typename Char>
bool IsMinuteSecond(base::Vector<Char> str, int32_t s) {
  return (str.length() >= (s + 2)) &&
         (IN_RANGE('0', str[s], '5') && IS_DIGIT(str[s + 1]));
}

template <typename Char>
int32_t ScanMinuteSecond(base::Vector<Char> str, int32_t s, std::string* out) {
  if (!IsMinuteSecond(str, s)) return 0;
  (*out) = str[s];
  (*out) += str[s + 1];
  return 2;
}

template <typename Char>
int32_t ScanMinuteSecond(base::Vector<Char> str, int32_t s, int32_t* out) {
  if (!IsMinuteSecond(str, s)) return 0;
  *out = TWO_CHARS_IN_STR_TO_INT(str, s);
  return 2;
}

// For the forward production in the grammar such as
// ProductionB:
//   ProductionT
#define SCAN_FORWARD(B, T, R)                                \
  template <typename Char>                                   \
  int32_t Scan##B(base::Vector<Char> str, int32_t s, R* r) { \
    return Scan##T(str, s, r);                               \
  }

// Same as above but store the result into a particular field in R
#define SCAN_FORWARD_TO_FIELD(B, T, field, R)                \
  template <typename Char>                                   \
  int32_t Scan##B(base::Vector<Char> str, int32_t s, R* r) { \
    return Scan##T(str, s, &(r->field));                     \
  }

// For the forward production in the grammar such as
// ProductionB:
//   ProductionT1
//   ProductionT2
#define SCAN_EITHER_FORWARD(B, T1, T2, R)                    \
  template <typename Char>                                   \
  int32_t Scan##B(base::Vector<Char> str, int32_t s, R* r) { \
    int32_t len = Scan##T1(str, s, r);                       \
    if (len > 0) return len;                                 \
    return Scan##T2(str, s, r);                              \
  }

// Same as above but store the result into a particular field in R
#define SCAN_EITHER_FORWARD_TO_FIELD(B, T1, T2, field, R)    \
  template <typename Char>                                   \
  int32_t Scan##B(base::Vector<Char> str, int32_t s, R* r) { \
    int32_t len = Scan##T1(str, s, &(r->field));             \
    if (len > 0) return len;                                 \
    return Scan##T2(str, s, &(r->field));                    \
  }

// TimeHour: Hour
SCAN_FORWARD_TO_FIELD(TimeHour, Hour, time_hour, ParsedResult)

// TimeMinute: MinuteSecond
SCAN_FORWARD_TO_FIELD(TimeMinute, MinuteSecond, time_minute, ParsedResult)

// TimeSecond:
//   MinuteSecond
//   60
template <typename Char>
int32_t ScanTimeSecond(base::Vector<Char> str, int32_t s, ParsedResult* r) {
  int32_t len = ScanMinuteSecond(str, s, &(r->time_second));
  // MinuteSecond
  if (len > 0) return len;
  if ((str.length() < (s + 2)) || ('6' != str[s]) || (str[s + 1] != '0'))
    return 0;
  // 60
  r->time_second = 60;
  return 2;
}

// FractionalPart : Digit{1,9}
template <typename Char>
int32_t ScanFractionalPart(base::Vector<Char> str, int32_t s, int32_t* out) {
  if ((str.length() < (s + 1)) || !IS_DIGIT(str[s])) return 0;
  *out = CHAR_TO_INT(str[s]);
  int32_t len = 1;
  while (((s + len) < str.length()) && (len < 9) && IS_DIGIT(str[s + len])) {
    *out = 10 * (*out) + CHAR_TO_INT(str[s + len]);
    len++;
  }
  for (int32_t i = len; i < 9; i++) {
    *out *= 10;
  }
  return len;
}

template <typename Char>
int32_t ScanFractionalPart(base::Vector<Char> str, int32_t s, int64_t* out) {
  int32_t out32;
  int32_t len = ScanFractionalPart(str, s, &out32);
  *out = out32;
  return len;
}

template <typename Char>
int32_t ScanTimeFractionalPart(base::Vector<Char> str, int32_t s,
                               std::string* out) {
  if ((str.length() < (s + 2)) || !IS_DIGIT(str[s])) return 0;
  *out = str[s];
  int32_t len = 1;
  while (((s + len) < str.length()) && (len < 9) && IS_DIGIT(str[s + len])) {
    *out += str[s + len];
    len++;
  }
  return len;
}

// TimeFraction: FractionalPart
SCAN_FORWARD_TO_FIELD(TimeFractionalPart, FractionalPart, time_nanosecond,
                      ParsedResult)

// Fraction: DecimalSeparator TimeFractionalPart
// DecimalSeparator: one of , .
template <typename Char>
int32_t ScanFraction(base::Vector<Char> str, int32_t s, ParsedResult* r) {
  if ((str.length() < (s + 2)) || (!(IS_DECIMAL_SEPARATOR(str[s])))) return 0;
  int32_t len = ScanTimeFractionalPart(str, s + 1, r);
  return (len == 0) ? 0 : len + 1;
}

template <typename Char>
int32_t ScanFraction(base::Vector<Char> str, int32_t s, std::string* out) {
  if ((str.length() < (s + 2)) || (!(IS_DECIMAL_SEPARATOR(str[s])))) return 0;
  std::string part;
  int32_t len = ScanTimeFractionalPart(str, s + 1, &part);
  *out = str[s];
  *out += part;
  return (len == 0) ? 0 : len + 1;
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
int32_t ScanTimeSpec(base::Vector<Char> str, int32_t s, ParsedResult* r) {
  int32_t len1 = ScanTimeHour(str, s, r);
  if (len1 == 0) return 0;
  if ((s + len1 + 1) > str.length()) return len1;  // TimeHour
  if (str[s + len1] == ':') {
    int32_t len2 = ScanTimeMinute(str, s + len1 + 1, r);
    if (len2 == 0) {
      r->clear_time_hour();
      return 0;
    }
    if ((s + len1 + 1 + len2 + 1) > str.length() ||
        (str[s + len1 + 1 + len2] != ':')) {
      // TimeHour : TimeMinute
      return len1 + 1 + len2;
    }
    int32_t len3 = ScanTimeSecond(str, s + len1 + 1 + len2 + 1, r);
    if (len3 == 0) {
      r->clear_time_hour();
      r->clear_time_minute();
      return 0;
    }
    int32_t len4 = ScanTimeFraction(str, s + len1 + 1 + len2 + 1 + len3, r);
    // TimeHour : TimeMinute : TimeSecond [TimeFraction]
    return len1 + 1 + len2 + 1 + len3 + len4;
  } else {
    int32_t len2 = ScanTimeMinute(str, s + len1, r);
    if (len2 == 0) {
      // TimeHour
      return len1;
    }
    int32_t len3 = ScanTimeSecond(str, s + len1 + len2, r);
    if (len3 == 0) {
      // TimeHour TimeMinute
      return len1 + len2;
    }
    int32_t len4 = ScanTimeFraction(str, s + len1 + len2 + len3, r);
    // TimeHour TimeMinute TimeSecond [TimeFraction]
    return len1 + len2 + len3 + len4;
  }
}

// TimeSpecSeparator: DateTimeSeparator TimeSpec
// DateTimeSeparator: SPACE, 't', or 'T'
template <typename Char>
int32_t ScanTimeSpecSeparator(base::Vector<Char> str, int32_t s,
                              ParsedResult* r) {
  if (!(((s + 1) < str.length()) && IS_DATE_TIME_SEPARATOR(str[s]))) return 0;
  int32_t len = ScanTimeSpec(str, s + 1, r);
  return (len == 0) ? 0 : len + 1;
}

// DateExtendedYear: Sign Digit Digit Digit Digit Digit Digit
template <typename Char>
int32_t ScanDateExtendedYear(base::Vector<Char> str, int32_t s, int32_t* out) {
  if (str.length() < (s + 7)) return 0;
  if (IS_SIGN(str[s]) && IS_DIGIT(str[s + 1]) && IS_DIGIT(str[s + 2]) &&
      IS_DIGIT(str[s + 3]) && IS_DIGIT(str[s + 4]) && IS_DIGIT(str[s + 5]) &&
      IS_DIGIT(str[s + 6])) {
    int32_t sign = (CANONICAL_SIGN(str[s]) == '-') ? -1 : 1;
    *out = sign *
           (CHAR_TO_INT(str[s + 1]) * 100000 + CHAR_TO_INT(str[s + 2]) * 10000 +
            CHAR_TO_INT(str[s + 3]) * 1000 + CHAR_TO_INT(str[s + 4]) * 100 +
            CHAR_TO_INT(str[s + 5]) * 10 + CHAR_TO_INT(str[s + 6]));
    return 7;
  }
  return 0;
}

// DateFourDigitYear: Digit Digit Digit Digit
template <typename Char>
int32_t ScanDateFourDigitYear(base::Vector<Char> str, int32_t s, int32_t* out) {
  if (str.length() < (s + 4)) return 0;
  if (IS_DIGIT(str[s]) && IS_DIGIT(str[s + 1]) && IS_DIGIT(str[s + 2]) &&
      IS_DIGIT(str[s + 3])) {
    *out = CHAR_TO_INT(str[s]) * 1000 + CHAR_TO_INT(str[s + 1]) * 100 +
           CHAR_TO_INT(str[s + 2]) * 10 + CHAR_TO_INT(str[s + 3]);
    return 4;
  }
  return 0;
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
int32_t ScanDateMonth(base::Vector<Char> str, int32_t s, ParsedResult* r) {
  if (str.length() < (s + 2)) return 0;
  if (((str[s] == '0') && IS_NON_ZERO_DIGIT(str[s + 1])) ||
      ((str[s] == '1') && IN_RANGE('0', str[s + 1], '2'))) {
    r->date_month = TWO_CHARS_IN_STR_TO_INT(str, s);
    return 2;
  }
  return 0;
}

// DateDay:
//   0 NonzeroDigit
//   1 Digit
//   2 Digit
//   30
//   31
template <typename Char>
int32_t ScanDateDay(base::Vector<Char> str, int32_t s, ParsedResult* r) {
  if (str.length() < (s + 2)) return 0;
  if (((str[s] == '0') && IS_NON_ZERO_DIGIT(str[s + 1])) ||
      (IN_RANGE('1', str[s], '2') && IS_DIGIT(str[s + 1])) ||
      ((str[s] == '3') && IN_RANGE('0', str[s + 1], '1'))) {
    r->date_day = TWO_CHARS_IN_STR_TO_INT(str, s);
    return 2;
  }
  return 0;
}

// Date:
//   DateYear - DateMonth - DateDay
//   DateYear DateMonth DateDay
template <typename Char>
int32_t ScanDate(base::Vector<Char> str, int32_t s, ParsedResult* r) {
  int32_t len1 = ScanDateYear(str, s, r);
  if (len1 == 0) return 0;
  if ((s + len1 + 1) > str.length()) {
    return 0;
  }
  if (str[s + len1] == '-') {
    int32_t len2 = ScanDateMonth(str, s + len1 + 1, r);
    if (len2 == 0) {
      r->clear_date_year();
      return 0;
    }
    if (((s + len1 + 1 + len2 + 1) > str.length()) ||
        (str[s + len1 + 1 + len2] != '-')) {
      r->clear_date_year();
      r->clear_date_month();
      return 0;
    }
    int32_t len3 = ScanDateDay(str, s + len1 + 1 + len2 + 1, r);
    if (len3 == 0) {
      r->clear_date_year();
      r->clear_date_month();
      return 0;
    }
    // DateYear - DateMonth - DateDay
    return len1 + 1 + len2 + 1 + len3;
  } else {
    int32_t len2 = ScanDateMonth(str, s + len1, r);
    if (len2 == 0) {
      r->clear_date_year();
      return 0;
    }
    int32_t len3 = ScanDateDay(str, s + len1 + len2, r);
    if (len3 == 0) {
      r->clear_date_year();
      r->clear_date_month();
      return 0;
    }
    // DateYear DateMonth DateDay
    return len1 + len2 + len3;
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
                      tzuo_nanosecond, ParsedResult)

// TimeZoneUTCOffsetFraction: DecimalSeparator TimeZoneUTCOffsetFractionalPart
// See PR1796
template <typename Char>
int32_t ScanTimeZoneUTCOffsetFraction(base::Vector<Char> str, int32_t s,
                                      ParsedResult* r) {
  if ((str.length() < (s + 2)) || (!(IS_DECIMAL_SEPARATOR(str[s])))) return 0;
  int32_t len = ScanTimeZoneUTCOffsetFractionalPart(str, s + 1, r);
  return (len == 0) ? 0 : len + 1;
}

// Note: "TimeZoneUTCOffset" is abbreviated as "TZUO" below
// TimeZoneNumericUTCOffset:
//   TZUOSign TZUOHour
//   TZUOSign TZUOHour : TZUOMinute
//   TZUOSign TZUOHour : TZUOMinute : TZUOSecond [TZUOFraction]
//   TZUOSign TZUOHour TZUOMinute
//   TZUOSign TZUOHour TZUOMinute TZUOSecond [TZUOFraction]
template <typename Char>
int32_t ScanTimeZoneNumericUTCOffset(base::Vector<Char> str, int32_t s,
                                     ParsedResult* r) {
  if ((str.length() < (s + 1)) || (!IS_TIME_ZONE_UTC_OFFSET_SIGN(str[s])))
    return 0;
  int32_t sign = (CANONICAL_SIGN(str[s]) == '-') ? -1 : 1;
  int32_t len1 = 1;
  int32_t len2 = ScanTimeZoneUTCOffsetHour(str, s + len1, r);
  if (len2 == 0) return 0;
  if ((s + len1 + len2 + 1) > str.length()) {
    r->tzuo_sign = sign;
    // TZUOSign TZUOHour
    return len1 + len2;
  }
  if (str[s + len1 + len2] == ':') {
    int32_t len3 = ScanTimeZoneUTCOffsetMinute(str, s + len1 + len2 + 1, r);
    if (len3 == 0) {
      r->clear_tzuo_hour();
      return 0;
    }
    if ((s + len1 + len2 + 1 + len3 + 1) > str.length()) {
      // TZUOSign TZUOHour : TZUOMinute
      r->tzuo_sign = sign;
      return len1 + len2 + 1 + len3;
    }
    if (str[s + len1 + len2 + 1 + len3] != ':') {
      r->tzuo_sign = sign;
      return len1 + len2 + 1 + len3;
    }
    int32_t len4 =
        ScanTimeZoneUTCOffsetSecond(str, s + len1 + len2 + 1 + len3 + 1, r);
    if (len4 == 0) {
      r->clear_tzuo_hour();
      r->clear_tzuo_minute();
      return 0;
    }
    int32_t len5 = ScanTimeZoneUTCOffsetFraction(
        str, s + len1 + len2 + 1 + len3 + 1 + len4, r);
    // TZUOSign TZUOHour : TZUOMinute : TZUOSecond [TZUOFraction]
    r->tzuo_sign = sign;
    return len1 + len2 + 1 + len3 + 1 + len4 + len5;
  } else {
    int32_t len3 = ScanTimeZoneUTCOffsetMinute(str, s + len1 + len2, r);
    if (len3 == 0) {
      // TZUOSign TZUOHour
      r->tzuo_sign = sign;
      return len1 + len2;
    }
    int32_t len4 = ScanTimeZoneUTCOffsetSecond(str, s + len1 + len2 + len3, r);
    if (len4 == 0) {
      // TZUOSign TZUOHour TZUOMinute
      r->tzuo_sign = sign;
      return 1 + len2 + len3;
    }
    int32_t len5 =
        ScanTimeZoneUTCOffsetFraction(str, s + len1 + len2 + len3 + len4, r);
    // TZUOSign TZUOHour TZUOMinute TZUOSecond [TZUOFraction]
    r->tzuo_sign = sign;
    return len1 + len2 + len3 + len4 + len5;
  }
}

// TimeZoneUTCOffset:
//   TimeZoneNumericUTCOffset
//   UTCDesignator
template <typename Char>
int32_t ScanTimeZoneUTCOffset(base::Vector<Char> str, int32_t s,
                              ParsedResult* r) {
  if (str.length() < (s + 1)) return 0;
  if (IS_UTC_DESIGNATOR(str[s])) {
    // UTCDesignator
    r->utc_designator = true;
    return 1;
  }
  // TimeZoneNumericUTCOffset
  return ScanTimeZoneNumericUTCOffset(str, s, r);
}

// TimeZoneIANANameComponent :
//   TZLeadingChar TZChar{0,13} but not one of . or ..
template <typename Char>
int32_t ScanTimeZoneIANANameComponent(base::Vector<Char> str, int32_t s,
                                      std::string* out) {
  if (str.length() < (s + 1)) return 0;
  if (!IS_TZ_LEADING_CHAR(str[s])) return 0;
  std::string result;
  result = str[s];
  int32_t len = 1;
  while (((s + len) < str.length()) && (len < 14) && IS_TZ_CHAR(str[s + len])) {
    result += str[s + len];
    len++;
  }
  if (result == "." || result == "..") return 0;
  *out += result;
  return len;
}

// TimeZoneIANANameTail :
//   TimeZoneIANANameComponent
//   TimeZoneIANANameComponent / TimeZoneIANANameTail
// TimeZoneIANAName :
//   TimeZoneIANANameTail
// The spec text use tail recusion with TimeZoneIANANameComponent and
// TimeZoneIANANameTail. In our implementation, we use an iteration loop
// instead.
template <typename Char>
int32_t ScanTimeZoneIANAName(base::Vector<Char> str, int32_t s,
                             std::string* out) {
  int32_t len1 = ScanTimeZoneIANANameComponent(str, s, out);
  if (len1 == 0) return 0;
  while ((str.length() > (s + len1 + 1)) && (str[s + len1] == '/')) {
    *out += '/';
    int32_t len2 = ScanTimeZoneIANANameComponent(str, s + len1 + 1, out);
    if (len2 == 0) {
      out->clear();
      return 0;
    }
    // TimeZoneIANANameComponent / TimeZoneIANAName
    len1 += 1 + len2;
  }
  return len1;
}

template <typename Char>
int32_t ScanTimeZoneIANAName(base::Vector<Char> str, int32_t s,
                             ParsedResult* r) {
  return ScanTimeZoneIANAName(str, s, &(r->tzi_name));
}

// TimeZoneUTCOffsetName
//   Sign Hour
//   Sign Hour : MinuteSecond
//   Sign Hour MinuteSecond
//   Sign Hour : MinuteSecond : MinuteSecond [Fraction]
//   Sign Hour MinuteSecond MinuteSecond [Fraction]
//
template <typename Char>
int32_t ScanTimeZoneUTCOffsetName(base::Vector<Char> str, int32_t s,
                                  std::string* out) {
  if ((str.length() < (s + 3)) || !IS_SIGN(str[s])) return 0;
  std::string sign({CANONICAL_SIGN(str[s])});
  int32_t len1 = 1;
  std::string hour;
  int32_t len2 = ScanHour(str, s + len1, &hour);
  if (len2 == 0) return 0;
  if ((s + len1 + len2 + 1) > str.length()) {
    // Sign Hour
    *out = sign + hour;
    return len1 + len2;
  }
  if (str[s + len1 + len2] == ':') {
    // Sign Hour :
    std::string minute;
    int32_t len3 = ScanMinuteSecond(str, s + len1 + len2 + 1, &minute);
    if (len3 == 0) return 0;
    if ((s + len1 + len2 + 1 + len3 + 1) > str.length() ||
        (str[s + len1 + len2 + 1 + len3] != ':')) {
      // Sign Hour : MinuteSecond
      *out = sign + hour + ":" + minute;
      return len1 + len2 + 1 + len3;
    }
    // Sign Hour : MinuteSecond :
    std::string second;
    int32_t len4 =
        ScanMinuteSecond(str, s + len1 + len2 + 1 + len3 + 1, &second);
    if (len4 == 0) return 0;
    std::string fraction;
    int32_t len5 =
        ScanFraction(str, s + len1 + len2 + 1 + len3 + 1 + len4, &fraction);
    // TODO(ftang) Problem See Issue 1794
    *out = sign + hour + ":" + minute + ":" + second + fraction;
    return len1 + len2 + 1 + len3 + 1 + len4 + len5;
  } else {
    std::string minute;
    int32_t len3 = ScanMinuteSecond(str, s + len1 + len2, &minute);
    if (len3 == 0) {
      // Sign Hour
      *out = sign + hour;
      return len1 + len2;
    }
    std::string second;
    int32_t len4 = ScanMinuteSecond(str, s + len1 + len2 + len3, &second);
    if (len4 == 0) {
      // Sign Hour MinuteSecond
      *out = sign + hour + minute;
      return len1 + len2 + len3;
    }
    // TODO(ftang) Problem See Issue 1794
    std::string fraction;
    int32_t len5 = ScanFraction(str, s + len1 + len2 + len3 + len4, &fraction);

    //  Sign Hour MinuteSecond MinuteSecond [Fraction]
    *out = sign + hour + minute + second + fraction;
    return len1 + len2 + len3 + len4 + len5;
  }
}

// TimeZoneBrackedName
//   TimeZoneIANAName
//   "Etc/GMT" ASCIISign Hour
//   TimeZoneUTCOffsetName
// Since "Etc/GMT" also fit TimeZoneIANAName so we need to try
// "Etc/GMT" ASCIISign Hour first.
template <typename Char>
int32_t ScanEtcGMTAsciiSignHour(base::Vector<Char> str, int32_t s,
                                std::string* out) {
  if ((s + 10) > str.length()) return 0;
  if ((str[s] != 'E') || (str[s + 1] != 't') || (str[s + 2] != 'c') ||
      (str[s + 3] != '/') || (str[s + 4] != 'G') || (str[s + 5] != 'M') ||
      (str[s + 6] != 'T') || !IS_ASCII_SIGN(str[s + 7]))
    return 0;
  std::string hour;
  int32_t len = ScanHour(str, s + 8, &hour);
  if (len == 0) return 0;
  //   "Etc/GMT" ASCIISign Hour
  *out = "Etc/GMT";
  *out += static_cast<char>(str[s + 7]);
  *out += hour;
  return static_cast<int32_t>(out->length());
}

template <typename Char>
int32_t ScanTimeZoneBrackedName(base::Vector<Char> str, int32_t s,
                                ParsedResult* r) {
  int32_t len = ScanEtcGMTAsciiSignHour(str, s, &(r->tzi_name));
  if (len > 0) return len;  // 'Etc/GMT' ASCIISign Hour
  len = ScanTimeZoneIANAName(str, s, &(r->tzi_name));

  if (len > 0) return len;  // TimeZoneIANAName
  return ScanTimeZoneUTCOffsetName(str, s, &(r->tzi_name));
}

// TimeZoneBrackedAnnotation: '[' TimeZoneBrackedName ']'
template <typename Char>
int32_t ScanTimeZoneBrackedAnnotation(base::Vector<Char> str, int32_t s,
                                      ParsedResult* r) {
  if ((str.length() < (s + 3)) || (str[s] != '[')) return 0;
  int32_t len = ScanTimeZoneBrackedName(str, s + 1, r);
  if ((len == 0) || str.length() < (s + len + 2) || (str[s + len + 1] != ']'))
    return 0;
  return len + 2;
}

// TimeZoneOffsetRequired:
//   TimeZoneUTCOffset [TimeZoneBrackedAnnotation]
template <typename Char>
int32_t ScanTimeZoneOffsetRequired(base::Vector<Char> str, int32_t s,
                                   ParsedResult* r) {
  int32_t len = ScanTimeZoneUTCOffset(str, s, r);
  if (len == 0) return 0;
  return len + ScanTimeZoneBrackedAnnotation(str, s + len, r);
}

//   TimeZoneNameRequired:
//   [TimeZoneUTCOffset] TimeZoneBrackedAnnotation
template <typename Char>
int32_t ScanTimeZoneNameRequired(base::Vector<Char> str, int32_t s,
                                 ParsedResult* r) {
  int32_t len1 = ScanTimeZoneUTCOffset(str, s, r);
  int32_t len2 = ScanTimeZoneBrackedAnnotation(str, s + len1, r);
  if (len2 == 0) return 0;
  return len1 + len2;
}

// TimeZone:
//   TimeZoneOffsetRequired
//   TimeZoneNameRequired
SCAN_EITHER_FORWARD(TimeZone, TimeZoneOffsetRequired, TimeZoneNameRequired,
                    ParsedResult)

// Time: TimeSpec [TimeZone]
template <typename Char>
int32_t ScanTime(base::Vector<Char> str, int32_t s, ParsedResult* r) {
  int32_t len = ScanTimeSpec(str, s, r);
  if (len == 0) return 0;
  return len + ScanTimeZone(str, s, r);
}

// DateTime: Date [TimeSpecSeparator][TimeZone]
template <typename Char>
int32_t ScanDateTime(base::Vector<Char> str, int32_t s, ParsedResult* r) {
  int32_t len1 = ScanDate(str, s, r);
  if (len1 == 0) return 0;
  int32_t len2 = ScanTimeSpecSeparator(str, s + len1, r);
  int32_t len3 = ScanTimeZone(str, s + len1 + len2, r);
  return len1 + len2 + len3;
}

// DateSpecYearMonth: DateYear ['-'] DateMonth
template <typename Char>
int32_t ScanDateSpecYearMonth(base::Vector<Char> str, int32_t s,
                              ParsedResult* r) {
  int32_t len1 = ScanDateYear(str, s, r);
  if (len1 == 0) return 0;
  if (str.length() < (s + len1 + 1)) return 0;
  int32_t len2 = (str[s + len1] == '-') ? 1 : 0;
  int32_t len3 = ScanDateMonth(str, s + len1 + len2, r);
  if (len3 == 0) {
    r->clear_date_year();
    return 0;
  }
  return len1 + len2 + len3;
}

// DateSpecMonthDay:
// TwoDashopt DateMonth -opt DateDay
template <typename Char>
int32_t ScanDateSpecMonthDay(base::Vector<Char> str, int32_t s,
                             ParsedResult* r) {
  if (str.length() < (s + 4)) return 0;
  int32_t len1 = 0;
  if (str[s] == '-') {
    // The first two dash are optional together
    if (str[s + 1] != '-') return 0;
    // TwoDash
    len1 = 2;
  }
  int32_t len2 = ScanDateMonth(str, s + len1, r);
  if (len2 == 0) return 0;
  if (str.length() < (s + len1 + len2 + 1)) return 0;
  // '-'
  int32_t len3 = (str[s + len1 + len2] == '-') ? 1 : 0;
  int32_t len4 = ScanDateDay(str, s + len1 + len2 + len3, r);
  if (len4 == 0) {
    r->clear_date_month();
    return 0;
  }
  return len1 + len2 + len3 + len4;
}

// CalendarNameComponent:
//   CalChar {3,8}
template <typename Char>
int32_t ScanCalendarNameComponent(base::Vector<Char> str, int32_t s,
                                  std::string* out) {
  if (str.length() < (s + 3)) return 0;
  if (!(IS_CAL_CHAR(str[s]) && IS_CAL_CHAR(str[s + 1]) &&
        IS_CAL_CHAR(str[s + 2]))) {
    return 0;
  }
  (*out) += str[s];
  (*out) += str[s + 1];
  (*out) += str[s + 2];
  int32_t len = 3;

  while ((s + len < str.length()) && (len < 8) && IS_CAL_CHAR(str[s + len])) {
    (*out) += str[s + len];
    len++;
  }
  return len;
}

// CalendarNameTail :
//   CalendarNameComponent
//   CalendarNameComponent - CalendarNameTail
// CalendarName :
//   CalendarNameTail
// The spec text use tail recusion with CalendarNameComponent and
// CalendarNameTail. In our implementation, we use an iteration loop instead.
template <typename Char>
int32_t ScanCalendarName(base::Vector<Char> str, int32_t s, ParsedResult* r) {
  int32_t len1 = ScanCalendarNameComponent(str, s, &(r->calendar_name));
  if (len1 == 0) return 0;
  while ((str.length() > (s + len1 + 1)) && (str[s + len1] == '-')) {
    r->calendar_name += '-';
    int32_t len2 =
        ScanCalendarNameComponent(str, s + len1 + 1, &(r->calendar_name));
    if (len2 == 0) {
      r->calendar_name.clear();
      return 0;
    }
    // CalendarNameComponent - CalendarName
    len1 += 1 + len2;
  }
  return len1;
}

// Calendar: '[u-ca=' CalendarName ']'
template <typename Char>
int32_t ScanCalendar(base::Vector<Char> str, int32_t s, ParsedResult* r) {
  if (str.length() < (s + 7)) return 0;
  int32_t cur = s;
  // "[u-ca="
  if ((str[cur++] != '[') || (str[cur++] != 'u') || (str[cur++] != '-') ||
      (str[cur++] != 'c') || (str[cur++] != 'a') || (str[cur++] != '=')) {
    return 0;
  }
  int32_t len = ScanCalendarName(str, s + 6, r);
  if (len == 0) return 0;
  if ((str.length() < (s + 6 + len + 1)) || (str[s + 6 + len] != ']')) {
    return 0;
  }
  return 6 + len + 1;
}

// TemporalTimeZoneIdentifier:
//   TimeZoneNumericUTCOffset
//   TimeZoneIANAName
template <typename Char>
int32_t ScanTemporalTimeZoneIdentifier(base::Vector<Char> str, int32_t s,
                                       ParsedResult* r) {
  int32_t len = ScanTimeZoneNumericUTCOffset(str, s, r);
  if (len > 0) return len;
  return ScanTimeZoneIANAName(str, s, &(r->tzi_name));
}

// CalendarDateTime: DateTime [Calendar]
template <typename Char>
int32_t ScanCalendarDateTime(base::Vector<Char> str, int32_t s,
                             ParsedResult* r) {
  int32_t len = ScanDateTime(str, 0, r);
  if (len == 0) return 0;
  return len + ScanCalendar(str, len, r);
}

// TemporalZonedDateTimeString:
//   Date [TimeSpecSeparator] TimeZoneNameRequired [Calendar]
template <typename Char>
int32_t ScanTemporalZonedDateTimeString(base::Vector<Char> str, int32_t s,
                                        ParsedResult* r) {
  // Date
  int32_t len1 = ScanDate(str, s, r);
  if (len1 == 0) return 0;

  // TimeSpecSeparator
  int32_t len2 = ScanTimeSpecSeparator(str, s + len1, r);

  // TimeZoneNameRequired
  int32_t len3 = ScanTimeZoneNameRequired(str, s + len1 + len2, r);
  if (len3 == 0) return 0;

  // Calendar
  return len1 + len2 + len3 + ScanCalendar(str, s + len1 + len2 + len3, r);
}

SCAN_FORWARD(TemporalDateString, CalendarDateTime, ParsedResult)
SCAN_FORWARD(TemporalDateTimeString, CalendarDateTime, ParsedResult)

// TemporalTimeZoneString:
//   TemporalTimeZoneIdentifier
//   Date [TimeSpecSeparator] TimeZone [Calendar]
template <typename Char>
int32_t ScanDate_TimeSpecSeparator_TimeZone_Calendar(base::Vector<Char> str,
                                                     int32_t s,
                                                     ParsedResult* r) {
  int32_t len1 = ScanDate(str, s, r);
  if (len1 == 0) return 0;
  int32_t len2 = ScanTimeSpecSeparator(str, s + len1, r);
  int32_t len3 = ScanTimeZone(str, s + len1 + len2, r);
  if (len3 == 0) return 0;
  return len1 + len2 + len3 + ScanCalendar(str, s + len1 + len2 + len3, r);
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
int32_t ScanTemporalInstantString(base::Vector<Char> str, int32_t s,
                                  ParsedResult* r) {
  // Date
  int32_t len1 = ScanDate(str, s, r);
  if (len1 == 0) return 0;

  // TimeZoneOffsetRequired
  int32_t len2 = ScanTimeZoneOffsetRequired(str, s + len1, r);
  if (len2 > 0) return len1 + len2;

  // DateTimeSeparator
  if (!((len1 < str.length()) && IS_DATE_TIME_SEPARATOR(str[len1]))) {
    return 0;
  }

  // TimeSpec
  len2 = ScanTimeSpec(str, len1 + 1, r);
  if (len2 == 0) return 0;

  // TimeZoneOffsetRequired
  int32_t len3 = ScanTimeZoneOffsetRequired(str, len1 + 1 + len2, r);
  if (len3 == 0) return 0;
  return len1 + 1 + len2 + len3;
}

// ==============================================================================
#define SATISIFY(T, R)                                   \
  template <typename Char>                               \
  bool Satisfy##T(base::Vector<Char> str, R* r) {        \
    int32_t len = Scan##T(str, 0, r);                    \
    if ((len > 0) && (len == str.length())) return true; \
    r->clear();                                          \
    return false;                                        \
  }

#define IF_SATISFY_RETURN(T)             \
  {                                      \
    if (Satisfy##T(str, r)) return true; \
  }

#define SATISIFY_EITHER(T1, T2, T3, R)             \
  template <typename Char>                         \
  bool Satisfy##T1(base::Vector<Char> str, R* r) { \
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

SCAN_FORWARD(TimeFractionalPart, FractionalPart, int64_t)

template <typename Char>
int32_t ScanFraction(base::Vector<Char> str, int32_t s, int64_t* out) {
  if (str.length() < (s + 2)) return 0;
  if (!(IS_DECIMAL_SEPARATOR(str[s]))) return 0;
  int32_t len = ScanTimeFractionalPart(str, s + 1, out);
  return (len == 0) ? 0 : len + 1;
}

SCAN_FORWARD(TimeFraction, Fraction, int64_t)

// Digits :
//   Digit [Digits]

template <typename Char>
int32_t ScanDigits(base::Vector<Char> str, int32_t s, int64_t* out) {
  if (str.length() < (s + 1)) return 0;
  if (!IS_DIGIT(str[s])) return 0;
  *out = CHAR_TO_INT(str[s]);
  int32_t len = 1;
  while (s + len + 1 <= str.length() && IS_DIGIT(str[s + len])) {
    *out = 10 * (*out) + CHAR_TO_INT(str[s + len]);
    len++;
  }
  return len;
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
int32_t ScanDurationSecondsPart(base::Vector<Char> str, int32_t s,
                                ParsedDuration* r) {
  int32_t len1 = ScanDurationWholeSeconds(str, s, r);
  if (len1 == 0) return 0;
  int32_t len2 = ScanDurationSecondsFraction(str, s + len1, r);
  if (str.length() < (s + len1 + len2 + 1)) return 0;
  if (!IS_SECONDS_DESIGNATOR(str[s + len1 + len2])) return 0;
  return len1 + len2 + 1;
}
// DurationMinutesPart :
//   DurationWholeMinutes DurationMinutesFractionopt MinutesDesignator
//   [DurationSecondsPart]
template <typename Char>
int32_t ScanDurationMinutesPart(base::Vector<Char> str, int32_t s,
                                ParsedDuration* r) {
  int32_t len1 = ScanDurationWholeMinutes(str, s, r);
  if (len1 == 0) return 0;
  int32_t len2 = ScanDurationMinutesFraction(str, s + len1, r);
  if (str.length() < (s + len1 + len2 + 1)) return 0;
  if (!IS_MINUTES_DESIGNATOR(str[s + len1 + len2])) return 0;
  return len1 + len2 + 1 + ScanDurationSecondsPart(str, s + len1 + len2 + 1, r);
}
// DurationHoursPart :
//   DurationWholeHours DurationHoursFractionopt HoursDesignator
//   DurationMinutesPart
//
//   DurationWholeHours DurationHoursFractionopt HoursDesignator
//   [DurationSecondsPart]
template <typename Char>
int32_t ScanDurationHoursPart(base::Vector<Char> str, int32_t s,
                              ParsedDuration* r) {
  int32_t len1 = ScanDurationWholeHours(str, s, r);
  if (len1 == 0) return 0;
  int32_t len2 = ScanDurationHoursFraction(str, s + len1, r);
  if (str.length() < (s + len1 + len2 + 1)) return 0;
  if (!IS_HOURS_DESIGNATOR(str[s + len1 + len2])) return 0;
  int32_t len3 = ScanDurationMinutesPart(str, s + len1 + len2 + 1, r);
  if (len3 > 0) {
    return len1 + len2 + 1 + len3;
  }
  r->whole_minutes = r->minutes_fraction = r->whole_seconds =
      r->seconds_fraction = 0;
  return len1 + len2 + 1 + ScanDurationSecondsPart(str, s + len1 + len2 + 1, r);
}

// DurationTime :
//   DurationTimeDesignator DurationHoursPart
//   DurationTimeDesignator DurationMinutesPart
//   DurationTimeDesignator DurationSecondsPart
template <typename Char>
int32_t ScanDurationTime(base::Vector<Char> str, int32_t s, ParsedDuration* r) {
  if (str.length() < (s + 1)) return 0;
  if (!IS_TIME_DESIGNATOR(str[s])) return 0;
  int32_t len = ScanDurationHoursPart(str, s + 1, r);
  if (len > 0) return len + 1;
  r->whole_hours = r->hours_fraction = r->whole_minutes = r->minutes_fraction =
      r->whole_seconds = r->seconds_fraction = 0;

  len = ScanDurationMinutesPart(str, s + 1, r);
  if (len > 0) return len + 1;
  r->whole_minutes = r->minutes_fraction = r->whole_seconds =
      r->seconds_fraction = 0;

  len = ScanDurationSecondsPart(str, s + 1, r);
  if (len > 0) return len + 1;
  r->whole_seconds = r->seconds_fraction = 0;
  return 0;
}

// DurationDaysPart :
//   DurationDays DaysDesignator
template <typename Char>
int32_t ScanDurationDaysPart(base::Vector<Char> str, int32_t s,
                             ParsedDuration* r) {
  int32_t len1 = ScanDurationDays(str, s, r);
  if (len1 == 0) return 0;
  if (str.length() < (s + len1 + 1)) return 0;
  if (!IS_DAYS_DESIGNATOR(str[s + len1])) return 0;
  return len1 + 1;
}

// DurationWeeksPart :
//   DurationWeeks WeeksDesignator [DurationDaysPart]
template <typename Char>
int32_t ScanDurationWeeksPart(base::Vector<Char> str, int32_t s,
                              ParsedDuration* r) {
  int32_t len1 = ScanDurationWeeks(str, s, r);
  if (len1 == 0) return 0;
  if (str.length() < (s + len1 + 1)) return 0;
  if (!IS_WEEKS_DESIGNATOR(str[s + len1])) return 0;
  return len1 + 1 + ScanDurationDaysPart(str, s + len1 + 1, r);
}

// DurationMonthsPart :
//   DurationMonths MonthsDesignator DurationWeeksPart
//   DurationMonths MonthsDesignator [DurationDaysPart]
template <typename Char>
int32_t ScanDurationMonthsPart(base::Vector<Char> str, int32_t s,
                               ParsedDuration* r) {
  int32_t len1 = ScanDurationMonths(str, s, r);
  if (len1 == 0) return 0;
  if (str.length() < (s + len1 + 1)) return 0;
  if (!IS_MONTHS_DESIGNATOR(str[s + len1])) return 0;
  int32_t len2 = ScanDurationWeeksPart(str, s + len1 + 1, r);
  if (len2 > 0) {
    return len1 + 1 + len2;
  }
  r->weeks = r->days = 0;
  return len1 + 1 + ScanDurationDaysPart(str, s + len1 + 1, r);
}

// DurationYearsPart :
//   DurationYears YearsDesignator DurationMonthsPart
//   DurationYears YearsDesignator DurationWeeksPart
//   DurationYears YearsDesignator [DurationDaysPart]
template <typename Char>
int32_t ScanDurationYearsPart(base::Vector<Char> str, int32_t s,
                              ParsedDuration* r) {
  int32_t len1 = ScanDurationYears(str, s, r);
  if (len1 == 0) return 0;
  if (str.length() < (s + len1 + 1)) return 0;
  if (!IS_YEARS_DESIGNATOR(str[s + len1])) return 0;
  int32_t len2 = ScanDurationMonthsPart(str, s + 1 + len1, r);
  if (len2 > 0) {
    return len1 + 1 + len2;
  }
  // Reset failed attempt above.
  r->months = r->weeks = r->days = 0;
  len2 = ScanDurationWeeksPart(str, s + 1 + len1, r);
  if (len2 > 0) {
    return len1 + 1 + len2;
  }
  // Reset failed attempt above.
  r->weeks = r->days = 0;
  return len1 + 1 + ScanDurationDaysPart(str, s + 1 + len1, r);
}

// DurationDate :
//   DurationYearsPart [DurationTime]
//   DurationMonthsPart [DurationTime]
//   DurationWeeksPart [DurationTime]
//   DurationDaysPart [DurationTime]
template <typename Char>
int32_t ScanDurationDate(base::Vector<Char> str, int32_t s, ParsedDuration* r) {
  int32_t len = ScanDurationYearsPart(str, s, r);
  if (len > 0) return len + ScanDurationTime(str, s + len, r);
  r->years = r->months = r->weeks = r->days = 0;
  len = ScanDurationMonthsPart(str, s, r);
  if (len > 0) return len + ScanDurationTime(str, s + len, r);
  r->months = r->weeks = r->days = 0;
  len = ScanDurationWeeksPart(str, s, r);
  if (len > 0) return len + ScanDurationTime(str, s + len, r);
  r->weeks = r->days = 0;
  len = ScanDurationDaysPart(str, s, r);
  if (len > 0) return len + ScanDurationTime(str, s + len, r);
  r->days = 0;
  return 0;
}

// Duration :
//   Signopt DurationDesignator DurationDate
//   Signopt DurationDesignator DurationTime
template <typename Char>
int32_t ScanDuration(base::Vector<Char> str, int32_t s, ParsedDuration* r) {
  int32_t len1 = 0;
  if (str.length() < (s + 2)) return 0;
  int32_t sign = 1;
  if (IS_SIGN(str[s])) {
    sign = (CANONICAL_SIGN(str[s]) == '-') ? -1 : 1;
    len1++;
  }
  if (!IS_DURATION_DESIGNATOR(str[s + len1])) return 0;
  int32_t len2 = ScanDurationDate(str, s + len1 + 1, r);
  if (len2 > 0) {
    r->sign = sign;
    return len1 + 1 + len2;
  }
  // Reset the parsed years, months, weeks, and days in the above failed
  // attempt.
  r->years = r->months = r->weeks = r->days = 0;
  len2 = ScanDurationTime(str, s + len1 + 1, r);
  if (len2 == 0) return 0;
  r->sign = sign;
  return len1 + 1 + len2;
}
SCAN_FORWARD(TemporalDurationString, Duration, ParsedDuration)

SATISIFY(TemporalDurationString, ParsedDuration)

}  // namespace

#define IMPL_PARSE_METHOD(R, NAME)                                         \
  Maybe<R> TemporalParser::Parse##NAME(                                    \
      Isolate* isolate, Handle<String> iso_string, bool* valid) {          \
    R parsed;                                                              \
    iso_string = String::Flatten(isolate, iso_string);                     \
    {                                                                      \
      DisallowGarbageCollection no_gc;                                     \
      String::FlatContent str_content = iso_string->GetFlatContent(no_gc); \
      if (str_content.IsOneByte()) {                                       \
        *valid = Satisfy##NAME(str_content.ToOneByteVector(), &parsed);    \
      } else {                                                             \
        *valid = Satisfy##NAME(str_content.ToUC16Vector(), &parsed);       \
      }                                                                    \
    }                                                                      \
    return Just(parsed);                                                   \
  }

IMPL_PARSE_METHOD(ParsedResult, TemporalDateTimeString)
IMPL_PARSE_METHOD(ParsedResult, TemporalDateString)
IMPL_PARSE_METHOD(ParsedResult, TemporalYearMonthString)
IMPL_PARSE_METHOD(ParsedResult, TemporalMonthDayString)
IMPL_PARSE_METHOD(ParsedResult, TemporalTimeString)
IMPL_PARSE_METHOD(ParsedResult, TemporalInstantString)
IMPL_PARSE_METHOD(ParsedResult, TemporalZonedDateTimeString)
IMPL_PARSE_METHOD(ParsedResult, TemporalTimeZoneString)
IMPL_PARSE_METHOD(ParsedResult, TemporalRelativeToString)
IMPL_PARSE_METHOD(ParsedResult, TemporalCalendarString)
IMPL_PARSE_METHOD(ParsedResult, TimeZoneNumericUTCOffset)
IMPL_PARSE_METHOD(ParsedDuration, TemporalDurationString)

}  // namespace internal
}  // namespace v8
