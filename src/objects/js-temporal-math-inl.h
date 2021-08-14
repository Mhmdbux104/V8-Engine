// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_JS_TEMPORAL_MATH_INL_H_
#define V8_OBJECTS_JS_TEMPORAL_MATH_INL_H_

#include "src/date/date.h"
#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-temporal.h"

namespace v8 {
namespace internal {
namespace temporal {
namespace math {

// #sec-temporal-durationsign
inline int32_t DurationSign(Isolate* isolaet, int32_t years, int32_t months,
                            int32_t weeks, int32_t days, int32_t hours,
                            int32_t minutes, int32_t seconds,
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

// #sec-temporal-isvalidduration
inline bool IsValidDuration(Isolate* isolate, int32_t years, int32_t months,
                            int32_t weeks, int32_t days, int32_t hours,
                            int32_t minutes, int32_t seconds,
                            int32_t milliseconds, int32_t microseconds,
                            int32_t nanoseconds) {
  // 1. Let sign be ! DurationSign(years, months, weeks, days, hours, minutes,
  // seconds, milliseconds, microseconds, nanoseconds).
  int32_t sign =
      DurationSign(isolate, years, months, weeks, days, hours, minutes, seconds,
                   milliseconds, microseconds, nanoseconds);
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

// #sec-temporal-isisoleapyear
inline bool IsISOLeapYear(Isolate* isolate, int32_t year) {
  // 1. Assert: year is an integer.
  // 2. If year modulo 4 ≠ 0, return false.
  // 3. If year modulo 400 = 0, return true.
  // 4. If year modulo 100 = 0, return false.
  // 5. Return true.
  return isolate->date_cache()->IsLeap(year);
}

// #sec-temporal-isodaysinmonth
inline int32_t ISODaysInMonth(Isolate* isolate, int32_t year, int32_t month) {
  // 1. Assert: year is an integer.
  // 2. Assert: month is an integer, month ≥ 1, and month ≤ 12.
  DCHECK_GE(month, 1);
  DCHECK_LE(month, 12);
  // 3. If month is 1, 3, 5, 7, 8, 10, or 12, return 31.
  if (month % 2 == ((month < 8) ? 1 : 0)) return 31;
  // 4. If month is 4, 6, 9, or 11, return 30.
  DCHECK(month == 2 || month == 4 || month == 6 || month == 9 || month == 11);
  if (month != 2) return 30;
  // 5. If ! IsISOLeapYear(year) is true, return 29.
  return IsISOLeapYear(isolate, year) ? 29 : 28;
  // 6. Return 28.
}

// #sec-temporal-isodaysinyear
inline int32_t ISODaysInYear(Isolate* isolate, int32_t year) {
  // 1. Assert: year is an integer.
  // 2. If ! IsISOLeapYear(year) is true, then
  // a. Return 366.
  // 3. Return 365.
  return IsISOLeapYear(isolate, year) ? 366 : 365;
}

// #sec-temporal-toisodayofweek
inline int32_t ToISODayOfWeek(Isolate* isolate, int32_t year, int32_t month,
                              int32_t day) {
  // 1. Assert: year is an integer.
  // 2. Assert: month is an integer.
  // 3. Assert: day is an integer.
  // 4. Let date be the date given by year, month, and day.
  // 5. Return date's day of the week according to ISO-8601.
  int32_t weekday = isolate->date_cache()->Weekday(
      isolate->date_cache()->DaysFromYearMonth(year, month - 1) + day - 1);
  return weekday == 0 ? 7 : weekday;
}

// #sec-temporal-toisodayofyear
inline int32_t ToISODayOfYear(Isolate* isolate, int32_t year, int32_t month,
                              int32_t day) {
  // 1. Assert: year is an integer.
  // 2. Assert: month is an integer.
  // 3. Assert: day is an integer.
  // 4. Let date be the date given by year, month, and day.
  // 5. Return date's ordinal date in the year according to ISO-8601.
  return day + isolate->date_cache()->DaysFromYearMonth(year, month - 1) -
         isolate->date_cache()->DaysFromYearMonth(year, 0);
}

// #sec-temporal-toisoweekofyear
inline int32_t ToISOWeekOfYear(Isolate* isolate, int32_t year, int32_t month,
                               int32_t day) {
  // 1. Assert: year is an integer.
  // 2. Assert: month is an integer.
  // 3. Assert: day is an integer.
  // 4. Let date be the date given by year, month, and day.
  // 5. Return date's week number according to ISO-8601.
  int32_t first_day_in_month =
      isolate->date_cache()->DaysFromYearMonth(year, month - 1);
  int32_t weekday =
      isolate->date_cache()->Weekday(first_day_in_month + day - 1);
  int32_t w = (10 + day + first_day_in_month -
               isolate->date_cache()->DaysFromYearMonth(year, 0) -
               (weekday == 0 ? 7 : weekday)) /
              7;
  int32_t p = (year + year / 4 - year / 100 + year / 400) % 7;
  int32_t p1 =
      (year - 1 + (year - 1) / 4 - (year - 1) / 100 + (year - 1) / 400) % 7;
  int32_t p2 =
      (year - 2 + (year - 2) / 4 - (year - 2) / 100 + (year - 2) / 400) % 7;
  int32_t weeks = 52 + ((p == 4 || p1 == 3) ? 1 : 0);
  int32_t weeks1 = 52 + ((p1 == 4 || p2 == 3) ? 1 : 0);
  return (w < 1) ? weeks1 : ((w > weeks) ? 1 : w);
}

inline bool IsValidTime(Isolate* isolate, int32_t hour, int32_t minute,
                        int32_t second, int32_t millisecond,
                        int32_t microsecond, int32_t nanosecond) {
  return
      // 2. If hour < 0 or hour > 23, then
      // a. Return false.
      hour >= 0 && hour <= 23 &&
      // 3. If minute < 0 or minute > 59, then
      // a. Return false.
      minute >= 0 && minute <= 59 &&
      // 4. If second < 0 or second > 59, then
      // a. Return false.
      second >= 0 && second <= 59 &&
      // 5. If millisecond < 0 or millisecond > 999, then
      // a. Return false.
      millisecond >= 0 && millisecond <= 999 &&
      // 6. If microsecond < 0 or microsecond > 999, then
      // a. Return false.
      microsecond >= 0 && microsecond <= 999 &&
      // 7. If nanosecond < 0 or nanosecond > 999, then
      // a. Return false.
      nanosecond >= 0 && nanosecond <= 999;
  // 8. Return true.
}

// #sec-temporal-isvalidisodate
inline bool IsValidISODate(Isolate* isolate, int32_t year, int32_t month,
                           int32_t day) {
  // 1. Assert: year, month, and day are integers.
  // 2. If month < 1 or month > 12, then
  if (month < 1 || month > 12) return false;
  // a. Return false.
  // 3. Let daysInMonth be ! ISODaysInMonth(year, month).
  // 4. If day < 1 or day > daysInMonth, then
  if (day < 1 || day > ISODaysInMonth(isolate, year, month)) return false;
  // 5. Return true.
  return true;
}

inline bool IsValidISOMonth(Isolate* isolate, int32_t month) {
  // 1. Assert: month is an integer.
  // 2. If month < 1 or month > 12, then
  // a. Return false.
  // 3. Return true.
  return 1 <= month && month <= 12;
}

// #sec-temporal-compareisodate
inline int32_t CompareISODate(Isolate* isolate, int32_t y1, int32_t m1,
                              int32_t d1, int32_t y2, int32_t m2, int32_t d2) {
  // 1. Assert: y1, m1, d1, y2, m2, and d2 are integers.
  // 2. If y1 > y2, return 1.
  if (y1 > y2) return 1;
  // 3. If y1 < y2, return -1.
  if (y1 < y2) return -1;
  // 4. If m1 > m2, return 1.
  if (m1 > m2) return 1;
  // 5. If m1 < m2, return -1.
  if (m1 < m2) return -1;
  // 6. If d1 > d2, return 1.
  if (d1 > d2) return 1;
  // 7. If d1 < d2, return -1.
  if (d1 < d2) return -1;
  // 8. Return 0.
  return 0;
}

// #sec-temporal-comparetemporaltime
inline int32_t CompareTemporalTime(Isolate* isolate, int32_t h1, int32_t min1,
                                   int32_t s1, int32_t ms1, int32_t mus1,
                                   int32_t ns1, int32_t h2, int32_t min2,
                                   int32_t s2, int32_t ms2, int32_t mus2,
                                   int32_t ns2) {
  // 1. Assert: h1, min1, s1, ms1, mus1, ns1, h2, min2, s2, ms2, mus2, and ns2
  // are integers.
  // 2. If h1 > h2, return 1.
  if (h1 > h2) return 1;
  // 3. If h1 < h2, return -1.
  if (h1 < h2) return -1;
  // 4. If min1 > min2, return 1.
  if (min1 > min2) return 1;
  // 5. If min1 < min2, return -1.
  if (min1 < min2) return -1;
  // 6. If s1 > s2, return 1.
  if (s1 > s2) return 1;
  // 7. If s1 < s2, return -1.
  if (s1 < s2) return -1;
  // 8. If ms1 > ms2, return 1.
  if (ms1 > ms2) return 1;
  // 9. If ms1 < ms2, return -1.
  if (ms1 < ms2) return -1;
  // 10. If mus1 > mus2, return 1.
  if (mus1 > mus2) return 1;
  // 11. If mus1 < mus2, return -1.
  if (mus1 < mus2) return -1;
  // 12. If ns1 > ns2, return 1.
  if (ns1 > ns2) return 1;
  // 13. If ns1 < ns2, return -1.
  if (ns1 < ns2) return -1;
  // 14. Return 0.
  return 0;
}

// #sec-temporal-compareisodatetime
inline int32_t CompareISODateTime(Isolate* isolate, int32_t y1, int32_t mon1,
                                  int32_t d1, int32_t h1, int32_t min1,
                                  int32_t s1, int32_t ms1, int32_t mus1,
                                  int32_t ns1, int32_t y2, int32_t mon2,
                                  int32_t d2, int32_t h2, int32_t min2,
                                  int32_t s2, int32_t ms2, int32_t mus2,
                                  int32_t ns2) {
  // 1. Assert: y1, mon1, d1, h1, min1, s1, ms1, mus1, ns1, y2, mon2, d2, h2,
  // min2, s2, ms2, mus2, and ns2 are integers.
  // 2. Let dateResult be ! CompareISODate(y1, mon1, d1, y2, mon2, d2).
  int32_t date_result = CompareISODate(isolate, y1, mon1, d1, y2, mon2, d2);
  // 3. If dateResult is not 0, then
  if (date_result != 0) {
    // a. Return dateResult.
    return date_result;
  }
  // 4. Return ! CompareTemporalTime(h1, min1, s1, ms1, mus1, ns1, h2, min2, s2,
  // ms2, mus2, ns2).
  return CompareTemporalTime(isolate, h1, min1, s1, ms1, mus1, ns1, h2, min2,
                             s2, ms2, mus2, ns2);
}

// #sec-temporal-balanceisoyearmonth
inline void BalanceISOYearMonth(Isolate* isolate, int32_t* year,
                                int32_t* month) {
  // 1. Assert: year and month are integers.
  // 2. Set year to year + floor((month - 1) / 12).
  int32_t sign = ((*month - 1) < 0) ? -1 : 1;
  *year += (*month - 1 - ((sign == -1) ? 11 : 0)) / 12;
  // 3. Set month to (month − 1) modulo 12 + 1.
  //
  if (sign > 0) {
    *month = ((*month - 1) % 12) + 1;
  } else {
    *month = (((*month - 1) + 12) % 12) + 1;
  }
  // 4. Return the new Record { [[Year]]: year, [[Month]]: month }.
}

// #sec-temporal-balancetime
inline DateTimeRecordCommon BalanceTime(Isolate* isolate, int32_t hour,
                                        int32_t minute, int32_t second,
                                        int32_t millisecond,
                                        int32_t microsecond,
                                        int32_t nanosecond) {
  DateTimeRecordCommon ret;
  ret.year = ret.month = ret.day = 0;
  // 1. Assert: hour, minute, second, millisecond, microsecond, and nanosecond
  // are integers.
  // 2. Set microsecond to microsecond + floor(nanosecond / 1000).
  ret.microsecond =
      microsecond + nanosecond / 1000 + ((nanosecond < 0) ? -1 : 0);
  // 3. Set nanosecond to nanosecond modulo 1000.
  ret.nanosecond = ((nanosecond % 1000) + 1000) % 1000;
  // 4. Set millisecond to millisecond + floor(microsecond / 1000).
  ret.millisecond =
      millisecond + ret.microsecond / 1000 + ((ret.microsecond < 0) ? -1 : 0);
  // 5. Set microsecond to microsecond modulo 1000.
  ret.microsecond = ((ret.microsecond % 1000) + 1000) % 1000;
  // 6. Set second to second + floor(millisecond / 1000).
  ret.second =
      second + ret.millisecond / 1000 + ((ret.millisecond < 0) ? -1 : 0);
  // 7. Set millisecond to millisecond modulo 1000.
  ret.millisecond = ((ret.millisecond % 1000) + 1000) % 1000;
  // 8. Set minute to minute + floor(second / 60).
  ret.minute = minute + ret.second / 60 + ((ret.second < 0) ? -1 : 0);
  // 9. Set second to second modulo 60.
  ret.second = ((ret.second % 60) + 60) % 60;
  // 10. Set hour to hour + floor(minute / 60).
  ret.hour = hour + ret.minute / 60 + ((ret.minute < 0) ? -1 : 0);
  // 11. Set minute to minute modulo 60.
  ret.minute = ((ret.minute % 60) + 60) % 60;
  // 12. Let days be floor(hour / 24).
  ret.day = ret.hour / 24 + ((ret.hour < 0) ? -1 : 0);
  // 13. Set hour to hour modulo 24.
  ret.hour = ((ret.hour % 24) + 24) % 24;
  // 14. Return the new Record { [[Days]]: days, [[Hour]]: hour, [[Minute]]:
  // minute, [[Second]]: second, [[Millisecond]]: millisecond, [[Microsecond]]:
  // microsecond, [[Nanosecond]]: nanosecond }.
  return ret;
}

// #sec-temporal-differencetime
inline DateTimeRecordCommon DifferenceTime(
    Isolate* isolate, int32_t h1, int32_t min1, int32_t s1, int32_t ms1,
    int32_t mus1, int32_t ns1, int32_t h2, int32_t min2, int32_t s2,
    int32_t ms2, int32_t mus2, int32_t ns2) {
  // 1. Assert: h1, min1, s1, ms1, mus1, ns1, h2, min2, s2, ms2, mus2, and ns2
  // are integers.
  // 2. Let hours be h2 − h1.
  h2 -= h1;
  // 3. Let minutes be min2 − min1.
  min2 -= min1;
  // 4. Let seconds be s2 − s1.
  s2 -= s1;
  // 5. Let milliseconds be ms2 − ms1.
  ms2 -= ms1;
  // 6. Let microseconds be mus2 − mus1.
  mus2 -= mus1;
  // 7. Let nanoseconds be ns2 − ns1.
  ns2 -= ns1;
  // 8. Let sign be ! DurationSign(0, 0, 0, 0, hours, minutes, seconds,
  // milliseconds, microseconds, nanoseconds).
  int32_t sign =
      DurationSign(isolate, 0, 0, 0, 0, h2, min2, s2, ms2, mus2, ns2);
  // 9. Let bt be ! BalanceTime(hours, minutes, seconds, milliseconds,
  // microseconds, nanoseconds).
  DateTimeRecordCommon bt = BalanceTime(isolate, h2, min2, s2, ms2, mus2, ns2);
  // 10. Return the new Record { [[Days]]: bt.[[Days]] × sign, [[Hours]]:
  // bt.[[Hour]] × sign, [[Minutes]]: bt.[[Minute]] × sign, [[Seconds]]:
  // bt.[[Second]] × sign, [[Milliseconds]]: bt.[[Millisecond]] × sign,
  // [[Microseconds]]: bt.[[Microsecond]] × sign, [[Nanoseconds]]:
  // bt.[[Nanosecond]] × sign }.
  bt.day *= sign;
  bt.hour *= sign;
  bt.minute *= sign;
  bt.second *= sign;
  bt.millisecond *= sign;
  bt.microsecond *= sign;
  bt.nanosecond *= sign;
  return bt;
}

// #sec-temporal-addtime
inline DateTimeRecordCommon AddTime(Isolate* isolate, int32_t hour,
                                    int32_t minute, int32_t second,
                                    int32_t millisecond, int32_t microsecond,
                                    int32_t nanosecond, int32_t hours,
                                    int32_t minutes, int32_t seconds,
                                    int32_t milliseconds, int32_t microseconds,
                                    int32_t nanoseconds) {
  // 1. Assert: hour, minute, second, millisecond, microsecond, nanosecond,
  // hours, minutes, seconds, milliseconds, microseconds, and nanoseconds are
  // integers.
  // 2. Let hour be hour + hours.
  return BalanceTime(isolate, hour + hours,
                     // 3. Let minute be minute + minutes.
                     minute + minutes,
                     // 4. Let second be second + seconds.
                     second + seconds,
                     // 5. Let millisecond be millisecond + milliseconds.
                     millisecond + milliseconds,
                     // 6. Let microsecond be microsecond + microseconds.
                     microsecond + microseconds,
                     // 7. Let nanosecond be nanosecond + nanoseconds.
                     nanosecond + nanoseconds);
  // 8. Return ! BalanceTime(hour, minute, second, millisecond, microsecond,
  // nanosecond).
}

// #sec-temporal-totaldurationnanoseconds
inline double TotalDurationNanoseconds(Isolate* isolate, double days,
                                       double hours, double minutes,
                                       double seconds, double milliseconds,
                                       double microseconds, double nanoseconds,
                                       int64_t offset_shift) {
  // 1. Assert: offsetShift is an integer.
  // 2. Set nanoseconds to ℝ(nanoseconds).
  nanoseconds = static_cast<int>(nanoseconds);
  // 3. If days ≠ 0, then
  if (days != 0) {
    // a. Set nanoseconds to nanoseconds − offsetShift.
    nanoseconds -= offset_shift;
  }
  // 4. Set hours to ℝ(hours) + ℝ(days) × 24.
  hours = static_cast<int>(hours) * static_cast<int>(days) * 24;
  // 5. Set minutes to ℝ(minutes) + hours × 60.
  minutes = static_cast<int>(minutes) * hours * 60;
  // 6. Set seconds to ℝ(seconds) + minutes × 60.
  seconds = static_cast<int>(seconds) * minutes * 60;
  // 7. Set milliseconds to ℝ(milliseconds) + seconds × 1000.
  milliseconds = static_cast<int>(milliseconds) * seconds * 1000;
  // 8. Set microseconds to ℝ(microseconds) + milliseconds × 1000.
  microseconds = static_cast<int>(microseconds) * milliseconds * 1000;
  // 9. Return nanoseconds + microseconds × 1000.
  return nanoseconds + microseconds * 1000;
}

}  // namespace math
}  // namespace temporal
}  // namespace internal
}  // namespace v8
#endif  // V8_OBJECTS_JS_TEMPORAL_MATH_INL_H_
