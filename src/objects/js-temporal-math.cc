// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-temporal-math.h"

#include <iomanip>
#include <sstream>

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-objects-inl.h"
#include "src/objects/js-temporal-calendar-op.h"
#include "src/objects/js-temporal-calendar.h"
#include "src/objects/js-temporal-create-object.h"
#include "src/objects/js-temporal-duration-inl.h"
#include "src/objects/js-temporal-inl.h"
#include "src/objects/js-temporal-math-inl.h"
#include "src/objects/js-temporal-options.h"
#include "src/objects/js-temporal-plain-date-inl.h"
#include "src/objects/js-temporal-plain-date-time-inl.h"
#include "src/objects/js-temporal-zoned-date-time-inl.h"
#include "src/objects/js-temporal.h"

namespace v8 {
namespace internal {
namespace temporal {
using calendar_op::CalendarDateAdd;
using calendar_op::CalendarDateUntil;
using creator::CreateTemporalDate;
using creator::CreateTemporalDuration;
using options::DefaultTemporalLargestUnit;
using options::Increment;
using options::RoundingMode;
using options::ShowOverflow;
using options::Unit;
using options::UnitToString;

namespace math {
// #sec-temporal-regulateisodate
Maybe<bool> RegulateISODate(Isolate* isolate, int32_t* year, int32_t* month,
                            int32_t* day, ShowOverflow overflow) {
  // 1. Assert: year, month, and day are integers.
  // 2. Assert: overflow is either "constrain" or "reject".
  switch (overflow) {
    // 3. If overflow is "reject", then
    case ShowOverflow::kReject:
      // a. If ! IsValidISODate(year, month, day) is false, throw a RangeError
      // exception.
      if (!IsValidISODate(isolate, *year, *month, *day)) {
        THROW_NEW_ERROR_RETURN_VALUE(
            isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
            Nothing<bool>());
      }
      // b. Return the Record { [[Year]]: year, [[Month]]: month, [[Day]]: day
      // }.
      return Just(true);
    // 4. If overflow is "constrain", then
    case ShowOverflow::kConstrain:
      // a. Set month to ! ConstrainToRange(month, 1, 12).
      *month = std::max(std::min(*month, 12), 1);
      // b. Set day to ! ConstrainToRange(day, 1, ! ISODaysInMonth(year,
      // month)).
      *day =
          std::max(std::min(*day, ISODaysInMonth(isolate, *year, *month)), 1);
      // c. Return the Record { [[Year]]: year, [[Month]]: month, [[Day]]: day
      // }.
      return Just(true);
    default:
      UNREACHABLE();
  }
}

Maybe<bool> RegulateTime(Isolate* isolate, int32_t* hour, int32_t* minute,
                         int32_t* second, int32_t* millisecond,
                         int32_t* microsecond, int32_t* nanosecond,
                         options::ShowOverflow overflow) {
  // 1. Assert: hour, minute, second, millisecond, microsecond and nanosecond
  // are integers.
  // 2. Assert: overflow is either "constrain" or "reject".
  switch (overflow) {
    case ShowOverflow::kConstrain:
      // 3. If overflow is "constrain", then
      // a. Return ! ConstrainTime(hour, minute, second, millisecond,
      // microsecond, nanosecond).
      *hour = std::max(std::min(*hour, 23), 0);
      *minute = std::max(std::min(*minute, 59), 0);
      *second = std::max(std::min(*second, 59), 0);
      *millisecond = std::max(std::min(*millisecond, 999), 0);
      *microsecond = std::max(std::min(*microsecond, 999), 0);
      *nanosecond = std::max(std::min(*nanosecond, 999), 0);
      return Just(true);
    case ShowOverflow::kReject:
      // 4. If overflow is "reject", then
      // a. If ! IsValidTime(hour, minute, second, millisecond, microsecond,
      // nanosecond) is false, throw a RangeError exception.
      if (!IsValidTime(isolate, *hour, *minute, *second, *millisecond,
                       *microsecond, *nanosecond)) {
        THROW_NEW_ERROR_RETURN_VALUE(
            isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
            Nothing<bool>());
      }
      // b. Return the new Record { [[Hour]]: hour, [[Minute]]: minute,
      // [[Second]]: second, [[Millisecond]]: millisecond, [[Microsecond]]:
      // microsecond, [[Nanosecond]]: nanosecond }.
      return Just(true);
    default:
      UNREACHABLE();
  }
}

Maybe<bool> DifferenceISODate(Isolate* isolate, int32_t y1, int32_t m1,
                              int32_t d1, int32_t y2, int32_t m2, int32_t d2,
                              options::Unit largest_unit, double* out_years,
                              double* out_months, double* out_weeks,
                              double* out_days, const char* service) {
  // 1. Assert: largestUnit is one of "year", "month", "week", or "day".
  CHECK(largest_unit == Unit::kYear || largest_unit == Unit::kMonth ||
        largest_unit == Unit::kWeek || largest_unit == Unit::kDay);
  // 2. If largestUnit is "year" or "month", then
  if (largest_unit == Unit::kYear || largest_unit == Unit::kMonth) {
    // a. Let sign be -(! CompareISODate(y1, m1, d1, y2, m2, d2)).
    int32_t sign = -CompareISODate(isolate, y1, m1, d1, y2, m2, d2);
    // b. If sign is 0, return the new Record { [[Years]]: 0, [[Months]]: 0,
    // [[Weeks]]: 0, [[Days]]: 0 }.
    if (sign == 0) {
      *out_years = *out_months = *out_weeks = *out_days = 0;
      return Just(true);
    }
    // c. Let start be the new Record { [[Year]]: y1, [[Month]]: m1, [[Day]]: d1
    // }. d. Let end be the new Record { [[Year]]: y2, [[Month]]: m2, [[Day]]:
    // d2 }. e. Let years be end.[[Year]] − start.[[Year]].
    double years = y2 - y1;
    // f. Let mid be ! AddISODate(y1, m1, d1, years, 0, 0, 0, "constrain").
    int32_t mid_year, mid_month, mid_day;
    Maybe<bool> maybe_mid =
        AddISODate(isolate, y1, m1, d1, years, 0, 0, 0,
                   ShowOverflow::kConstrain, &mid_year, &mid_month, &mid_day);
    MAYBE_RETURN(maybe_mid, Nothing<bool>());

    // g. Let midSign be -(! CompareISODate(mid.[[Year]], mid.[[Month]],
    // mid.[[Day]], y2, m2, d2)).
    int32_t mid_sign =
        -CompareISODate(isolate, mid_year, mid_month, mid_day, y2, m2, d2);

    // h. If midSign is 0, then
    if (mid_sign == 0) {
      // i. If largestUnit is "year", return the new Record { [[Years]]: years,
      // [[Months]]: 0, [[Weeks]]: 0, [[Days]]: 0 }.
      if (largest_unit == Unit::kYear) {
        *out_years = years;
        *out_months = *out_weeks = *out_days = 0;
        return Just(true);
      }
      // ii. Return the new Record { [[Years]]: 0, [[Months]]: years × 12,
      // [[Weeks]]: 0, [[Days]]: 0 }.
      *out_years = *out_weeks = *out_days = 0;
      *out_months = years * 12;
      return Just(true);
    }
    // i. Let months be end.[[Month]] − start.[[Month]].
    double months = m2 - m1;
    // j. If midSign is not equal to sign, then
    if (mid_sign != sign) {
      // i. Set years to years - sign.
      years -= sign;
      // ii. Set months to months + sign × 12.
      months += sign * 12;
    }
    // k. Set mid be ! AddISODate(y1, m1, d1, years, months, 0, 0, "constrain").
    maybe_mid =
        AddISODate(isolate, y1, m1, d1, years, months, 0, 0,
                   ShowOverflow::kConstrain, &mid_year, &mid_month, &mid_day);
    MAYBE_RETURN(maybe_mid, Nothing<bool>());
    // l. Let midSign be -(! CompareISODate(mid.[[Year]], mid.[[Month]],
    // mid.[[Day]], y2, m2, d2)).
    mid_sign =
        -CompareISODate(isolate, mid_year, mid_month, mid_day, y2, m2, d2);
    // m. If midSign is 0, then
    if (mid_sign == 0) {
      // i. If largestUnit is "year", return the new Record { [[Years]]: years,
      // [[Months]]: months, [[Weeks]]: 0, [[Days]]: 0 }.
      if (largest_unit == Unit::kYear) {
        *out_years = years;
        *out_months = months;
        *out_weeks = *out_days = 0;
        return Just(true);
      }
      // ii. Return the new Record { [[Years]]: 0, [[Months]]: months + years ×
      // 12, [[Weeks]]: 0, [[Days]]: 0 }.
      *out_years = *out_weeks = *out_days = 0;
      *out_months = months + years * 12;
      return Just(true);
    }
    // n. If midSign is not equal to sign, then
    if (mid_sign != sign) {
      // i. Set months to months - sign.
      months -= sign;
      // ii. If months is equal to -sign, then
      if (months == -sign) {
        // 1. Set years to years - sign.
        years -= sign;
        // 2. Set months to 11 × sign.
        months = 11 * sign;
      }
      // iii. Set mid be ! AddISODate(y1, m1, d1, years, months, 0, 0,
      // "constrain").
      maybe_mid =
          AddISODate(isolate, y1, m1, d1, years, months, 0, 0,
                     ShowOverflow::kConstrain, &mid_year, &mid_month, &mid_day);
      MAYBE_RETURN(maybe_mid, Nothing<bool>());
      // iv. Let midSign be -(! CompareISODate(mid.[[Year]], mid.[[Month]],
      // mid.[[Day]], y2, m2, d2)).
      mid_sign =
          -CompareISODate(isolate, mid_year, mid_month, mid_day, y2, m2, d2);
    }
    // o. Let days be 0.
    double days = 0;
    // p. If mid.[[Month]] is equal to end.[[Month]] and mid.[[Year]] is equal
    // to mid.[[Year]], set days to end.[[Day]] - mid.[[Day]].
    if (mid_month == m2 && mid_year == y2) {
      days = d2 - mid_day;
    } else if (sign < 0) {
      // q. Else if sign < 0, set days to -mid.[[Day]] - (!
      // ISODaysInMonth(end.[[Year]], end.[[Month]]) - end.[[Day]]).
      days = -mid_day - (ISODaysInMonth(isolate, y2, m2) - d2);
    } else {
      // r. Else, set days to end.[[Day]] + (! ISODaysInMonth(mid.[[Year]],
      // mid.[[Month]]) - mid.[[Day]]).
      days = d2 + (ISODaysInMonth(isolate, mid_year, mid_month) - mid_day);
    }
    // s. If largestUnit is "month", then
    if (largest_unit == Unit::kMonth) {
      // i. Set months to months + years × 12.
      months += years * 12;
      // ii. Set years to 0.
      years = 0;
    }
    // t. Return the new Record { [[Years]]: years, [[Months]]: months,
    // [[Weeks]]: 0, [[Days]]: days }.
    *out_years = years;
    *out_months = months;
    *out_weeks = 0;
    *out_days = days;
    return Just(true);
  }
  // 3. If largestUnit is "day" or "week", then
  if (largest_unit == Unit::kDay || largest_unit == Unit::kWeek) {
    // a. If ! CompareISODate(y1, m1, d1, y2, m2, d2) < 0, then
    int32_t smaller_y, smaller_m, smaller_d, greater_y, greater_m, greater_d;
    int32_t sign;
    if (CompareISODate(isolate, y1, m1, d1, y2, m2, d2) < 0) {
      // i. Let smaller be the new Record { [[Year]]: y1, [[Month]]: m1,
      // [[Day]]: d1 }.
      smaller_y = y1;
      smaller_m = m1;
      smaller_d = d1;
      // ii. Let greater be the new Record { [[Year]]: y2, [[Month]]: m2,
      // [[Day]]: d2 }.
      greater_y = y2;
      greater_m = m2;
      greater_d = d2;
      // iii. Let sign be 1.
      sign = 1;
    } else {
      // b. Else,
      // i. Let smaller be the new Record { [[Year]]: y2, [[Month]]: m2,
      // [[Day]]: d2 }.
      smaller_y = y2;
      smaller_m = m2;
      smaller_d = d2;
      // ii. Let greater be the new Record { [[Year]]: y1, [[Month]]: m1,
      // [[Day]]: d1 }.
      greater_y = y1;
      greater_m = m1;
      greater_d = d1;
      // iii. Let sign be −1.
      sign = -1;
    }
    // c. Let days be ! ToISODayOfYear(greater.[[Year]], greater.[[Month]],
    // greater.[[Day]]) − ! ToISODayOfYear(smaller.[[Year]], smaller.[[Month]],
    // smaller.[[Day]]).
    double days = ToISODayOfYear(isolate, greater_y, greater_m, greater_d) -
                  ToISODayOfYear(isolate, smaller_y, smaller_m, smaller_d);
    // d. Let year be smaller.[[Year]].
    double year = smaller_y;
    // e. Repeat, while year < greater.[[Year]],
    while (year < greater_y) {
      // i. Set days to days + ! ISODaysInYear(year).
      // ii. Set year to year + 1.
      days += ISODaysInYear(isolate, year++);
    }
    // f. Let weeks be 0.
    double weeks = 0;
    // g. If largestUnit is "week", then
    if (largest_unit == Unit::kWeek) {
      // i. Set weeks to floor(days / 7).
      weeks = static_cast<int>(days / 7);
      // ii. Set days to days mod 7.
      days = static_cast<int>(days) % 7;
    }
    // h. Return the Record { [[Years]]: 0, [[Months]]: 0, [[Weeks]]: weeks ×
    // sign, [[Days]]: days × sign }.
    *out_years = *out_months = 0;
    *out_weeks = weeks * sign;
    *out_days = days * sign;
    return Just(true);
  }
  UNREACHABLE();
}

// #sec-temporal-addisodate
Maybe<bool> AddISODate(Isolate* isolate, int32_t year, int32_t month,
                       int32_t day, double years, double months, double weeks,
                       double days, ShowOverflow overflow, int32_t* out_year,
                       int32_t* out_month, int32_t* out_day) {
  // 1. Assert: year, month, day, years, months, weeks, and days are integers.
  // 2. Assert: overflow is either "constrain" or "reject".
  // 3. Let intermediate be ! BalanceISOYearMonth(year + years, month + months).
  *out_year = year + years;
  *out_month = month + months;
  BalanceISOYearMonth(isolate, out_year, out_month);
  // 4. Let intermediate be ? RegulateISODate(intermediate.[[Year]],
  // intermediate.[[Month]], day, overflow).
  *out_day = day;
  Maybe<bool> maybe_intermediate =
      RegulateISODate(isolate, out_year, out_month, out_day, overflow);
  MAYBE_RETURN(maybe_intermediate, Nothing<bool>());
  // 5. Set days to days + 7 × weeks.
  days += 7 * weeks;
  // 6. Let d be intermediate.[[Day]] + days.
  *out_day += days;
  // 7. Let intermediate be ! BalanceISODate(intermediate.[[Year]],
  // intermediate.[[Month]], d).
  BalanceISODate(isolate, out_year, out_month, out_day);
  // 8. Return ? RegulateISODate(intermediate.[[Year]], intermediate.[[Month]],
  // intermediate.[[Day]], overflow).
  Maybe<bool> ret =
      RegulateISODate(isolate, out_year, out_month, out_day, overflow);
  return ret;
}

// #sec-temporal-balanceisodate
void BalanceISODate(Isolate* isolate, int32_t* year, int32_t* month,
                    int32_t* day) {
  // 1. Assert: year, month, and day are integers.
  // 2. Let balancedYearMonth be ! BalanceISOYearMonth(year, month).
  // 3. Set month to balancedYearMonth.[[Month]].
  // 4. Set year to balancedYearMonth.[[Year]].
  BalanceISOYearMonth(isolate, year, month);
  // 5. NOTE: To deal with negative numbers of days whose absolute value is
  // greater than the number of days in a year, the following section subtracts
  // years and adds days until the number of days is greater than −366 or −365.
  // 6. If month > 2, then
  // a. Let testYear be year.
  // 7. Else,
  // a. Let testYear be year − 1.
  int32_t test_year = (*month > 2) ? *year : *year - 1;
  // 8. Repeat, while day < −1 × ! ISODaysInYear(testYear),
  int32_t iso_days_in_year;
  while (*day < -(iso_days_in_year = ISODaysInYear(isolate, test_year))) {
    // a. Set day to day + ! ISODaysInYear(testYear).
    *day += iso_days_in_year;
    // b. Set year to year − 1.
    (*year)--;
    // c. Set testYear to testYear − 1.
    test_year--;
  }
  // 9. NOTE: To deal with numbers of days greater than the number of days in a
  // year, the following section adds years and subtracts days until the number
  // of days is less than 366 or 365.
  // 10. Let testYear be year + 1.
  test_year = (*year) + 1;
  // 11. Repeat, while day > ! ISODaysInYear(testYear),
  while (*day > (iso_days_in_year = ISODaysInYear(isolate, test_year))) {
    // a. Set day to day − ! ISODaysInYear(testYear).
    *day -= iso_days_in_year;
    // b. Set year to year + 1.
    (*year)++;
    // c. Set testYear to testYear + 1.
    test_year++;
  }
  // 12. NOTE: To deal with negative numbers of days whose absolute value is
  // greater than the number of days in the current month, the following section
  // subtracts months and adds days until the number of days is greater than 0.
  // 13. Repeat, while day < 1,
  while (*day < 1) {
    // a. Set balancedYearMonth to ! BalanceISOYearMonth(year, month − 1).
    // b. Set year to balancedYearMonth.[[Year]].
    // c. Set month to balancedYearMonth.[[Month]].
    *month -= 1;
    BalanceISOYearMonth(isolate, year, month);
    // d. Set day to day + ! ISODaysInMonth(year, month).
    *day += ISODaysInMonth(isolate, *year, *month);
  }
  // 14. NOTE: To deal with numbers of days greater than the number of days in
  // the current month, the following section adds months and subtracts days
  // until the number of days is less than the number of days in the month.
  // 15. Repeat, while day > ! ISODaysInMonth(year, month),
  int32_t iso_days_in_month;
  while (*day > (iso_days_in_month = ISODaysInMonth(isolate, *year, *month))) {
    // a. Set day to day − ! ISODaysInMonth(year, month).
    *day -= iso_days_in_month;
    // b. Set balancedYearMonth to ! BalanceISOYearMonth(year, month + 1).
    // c. Set year to balancedYearMonth.[[Year]].
    // d. Set month to balancedYearMonth.[[Month]].
    *month += 1;
    BalanceISOYearMonth(isolate, year, month);
  }
  // 16. Return the new Record { [[Year]]: year, [[Month]]: month, [[Day]]: day
  // }.
  return;
}

// #sec-temporal-adddatetime
Maybe<DateTimeRecordCommon> AddDateTime(
    Isolate* isolate, int32_t year, int32_t month, int32_t day, int32_t hour,
    int32_t minute, int32_t second, int32_t millisecond, int32_t microsecond,
    int32_t nanosecond, Handle<JSReceiver> calendar, double years,
    double months, double weeks, double days, double hours, double minutes,
    double seconds, double milliseconds, double microseconds,
    double nanoseconds, Handle<JSReceiver> options) {
  // 1. Assert: year, month, day, hour, minute, second, millisecond,
  // microsecond, and nanosecond are integers.
  // 2. Let timeResult be ! AddTime(hour, minute, second, millisecond,
  // microsecond, nanosecond, hours, minutes, seconds, milliseconds,
  // microseconds, nanoseconds).
  DateTimeRecordCommon time_result = AddTime(
      isolate, hour, minute, second, millisecond, microsecond, nanosecond,
      hours, minutes, seconds, milliseconds, microseconds, nanoseconds);
  // 3. Let datePart be ? CreateTemporalDate(year, month, day, calendar).
  Handle<JSTemporalPlainDate> date_part;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, date_part,
      CreateTemporalDate(isolate, year, month, day, calendar),
      Nothing<DateTimeRecordCommon>());
  // 4. Let dateDuration be ? CreateTemporalDuration(years, months, weeks, days
  // + timeResult.[[Days]], 0, 0, 0, 0, 0, 0).
  Handle<JSTemporalDuration> date_duration;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, date_duration,
      CreateTemporalDuration(isolate, years, months, weeks,
                             days + time_result.day, 0, 0, 0, 0, 0, 0),
      Nothing<DateTimeRecordCommon>());
  // 5. Let addedDate be ? CalendarDateAdd(calendar, datePart, dateDuration,
  // options).
  Handle<JSTemporalPlainDate> added_date;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, added_date,
      CalendarDateAdd(isolate, calendar, date_part, date_duration, options,
                      isolate->factory()->undefined_value()),
      Nothing<DateTimeRecordCommon>());
  // 6. Return the new Record { [[Year]]: addedDate.[[ISOYear]], [[Month]]:
  // addedDate.[[ISOMonth]], [[Day]]: addedDate.[[ISODay]], [[Hour]]:
  // timeResult.[[Hour]], [[Minute]]: timeResult.[[Minute]], [[Second]]:
  // timeResult.[[Second]], [[Millisecond]]: timeResult.[[Millisecond]],
  // [[Microsecond]]: timeResult.[[Microsecond]], [[Nanosecond]]:
  // timeResult.[[Nanosecond]], }.
  time_result.year = added_date->iso_year();
  time_result.month = added_date->iso_month();
  time_result.day = added_date->iso_day();
  return Just(time_result);
}

Maybe<bool> BalanceDuration(Isolate* isolate, double* days, double* hours,
                            double* minutes, double* seconds,
                            double* milliseconds, double* microseconds,
                            double* nanoseconds, Unit largest_unit) {
  // 1. If relativeTo is not present, set relativeTo to undefined.
  return BalanceDuration(isolate, days, hours, minutes, seconds, milliseconds,
                         microseconds, nanoseconds, largest_unit,
                         isolate->factory()->undefined_value());
}

Maybe<bool> BalanceDuration(Isolate* isolate, double* days, double* hours,
                            double* minutes, double* seconds,
                            double* milliseconds, double* microseconds,
                            double* nanoseconds, Unit largest_unit,
                            Handle<Object> relative_to) {
  UNIMPLEMENTED();
}

Maybe<DurationRecord> AddDuration(Isolate* isolate, double y1, double mon1,
                                  double w1, double d1, double h1, double min1,
                                  double s1, double ms1, double mus1,
                                  double ns1, double y2, double mon2, double w2,
                                  double d2, double h2, double min2, double s2,
                                  double ms2, double mus2, double ns2,
                                  Handle<Object> relative_to_obj) {
  Factory* factory = isolate->factory();
  DurationRecord ret;
  // 1. Assert: y1, mon1, w1, d1, h1, min1, s1, ms1, mus1, ns1, y2, mon2, w2,
  // d2, h2, min2, s2, ms2, mus2, ns2 are integer Number values.
  // 2. Let largestUnit1 be ! DefaultTemporalLargestUnit(y1, mon1, w1, d1, h1,
  // min1, s1, ms1, mus1).
  Unit largest_unit1 = DefaultTemporalLargestUnit(isolate, y1, mon1, w1, d1, h1,
                                                  min1, s1, ms1, mus1);

  // 3. Let largestUnit2 be ! DefaultTemporalLargestUnit(y2, mon2, w2, d2, h2,
  // min2, s2, ms2, mus2).
  Unit largest_unit2 = DefaultTemporalLargestUnit(isolate, y2, mon2, w2, d2, h2,
                                                  min2, s2, ms2, mus2);
  // 4. Let largestUnit be ! LargerOfTwoTemporalUnits(largestUnit1,
  // largestUnit2).
  Unit largest_unit =
      LargerOfTwoTemporalUnits(isolate, largest_unit1, largest_unit2);
  // 5. If relativeTo is undefined, then
  if (relative_to_obj->IsUndefined()) {
    // a. If largestUnit is one of "year", "month", or "week", then
    if (largest_unit == Unit::kYear || largest_unit == Unit::kMonth ||
        largest_unit == Unit::kWeek) {
      // i. Throw a RangeError exception.
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
          Nothing<DurationRecord>());
    }
    // b. Let result be ! BalanceDuration(d1 + d2, h1 + h2, min1 + min2, s1 +
    // s2, ms1 + ms2, mus1 + mus2, ns1 + ns2, largestUnit).
    ret.days = d1 + d2;
    ret.hours = h1 + h2;
    ret.minutes = min1 + min2;
    ret.seconds = s1 + s2;
    ret.milliseconds = ms1 + ms2;
    ret.microseconds = mus1 + mus2;
    ret.nanoseconds = ns1 + ns2;
    Maybe<bool> maybe_result = BalanceDuration(
        isolate, &ret.days, &ret.hours, &ret.minutes, &ret.seconds,
        &ret.milliseconds, &ret.microseconds, &ret.nanoseconds, largest_unit);
    MAYBE_RETURN(maybe_result, Nothing<DurationRecord>());
    CHECK(maybe_result.FromJust());
    // c. Let years be 0.
    ret.years = 0;
    // d. Let months be 0.
    ret.months = 0;
    // e. Let weeks be 0.
    ret.weeks = 0;
    // f. Let days be result.[[Days]].

    // g. Let hours be result.[[Hours]].

    // h. Let minutes be result.[[Minutes]].

    // i. Let seconds be result.[[Seconds]].

    // j. Let milliseconds be result.[[Milliseconds]].

    // k. Let microseconds be result.[[Microseconds]].

    // l. Let nanoseconds be result.[[Nanoseconds]].

    // 6. Else if relativeTo has an [[InitializedTemporalPlainDateTime]]
    // internal slot, then
  } else if (relative_to_obj->IsJSTemporalPlainDateTime()) {
    // a. Let calendar be relativeTo.[[Calendar]].
    Handle<JSTemporalPlainDateTime> relative_to =
        Handle<JSTemporalPlainDateTime>::cast(relative_to_obj);
    Handle<JSReceiver> calendar =
        Handle<JSReceiver>(relative_to->calendar(), isolate);
    // b. Let datePart be ? CreateTemporalDate(relativeTo.[[ISOYear]],
    // relativeTo.[[ISOMonth]], relativeTo.[[ISODay]], calendar).
    Handle<JSTemporalPlainDate> date_part;
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(
        isolate, date_part,
        CreateTemporalDate(isolate, relative_to->iso_year(),
                           relative_to->iso_month(), relative_to->iso_day(),
                           calendar),
        Nothing<DurationRecord>());
    // c. Let dateDuration1 be ? CreateTemporalDuration(y1, mon1, w1, d1, 0, 0,
    // 0, 0, 0, 0).
    Handle<JSTemporalDuration> date_duration1;
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(
        isolate, date_duration1,
        CreateTemporalDuration(isolate, y1, mon1, w1, d1, 0, 0, 0, 0, 0, 0),
        Nothing<DurationRecord>());
    // d. Let dateDuration2 be ? CreateTemporalDuration(y2, mon2, w2, d2, 0, 0,
    // 0, 0, 0, 0).
    Handle<JSTemporalDuration> date_duration2;
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(
        isolate, date_duration2,
        CreateTemporalDuration(isolate, y2, mon2, w2, d2, 0, 0, 0, 0, 0, 0),
        Nothing<DurationRecord>());
    // e. Let dateAdd be ? GetMethod(calendar, "dateAdd").
    Handle<Object> date_add;
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(
        isolate, date_add,
        Object::GetProperty(isolate, calendar,
                            isolate->factory()->dateAdd_string()),
        Nothing<DurationRecord>());
    // f. Let firstAddOptions be ! OrdinaryObjectCreate(null).
    Handle<JSObject> first_add_options = factory->NewJSObjectWithNullProto();
    // g. Let intermediate be ? CalendarDateAdd(calendar, datePart,
    // dateDuration1, firstAddOptions, dateAdd).
    Handle<JSTemporalPlainDate> intermediate;
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(
        isolate, intermediate,
        CalendarDateAdd(isolate, calendar, date_part, date_duration1,
                        first_add_options, date_add),
        Nothing<DurationRecord>());
    // h. Let secondAddOptions be ! OrdinaryObjectCreate(null).
    Handle<JSObject> second_add_options = factory->NewJSObjectWithNullProto();
    // i. Let end be ? CalendarDateAdd(calendar, intermediate, dateDuration2,
    // secondAddOptions, dateAdd).
    Handle<JSTemporalPlainDate> end;
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(
        isolate, end,
        CalendarDateAdd(isolate, calendar, intermediate, date_duration2,
                        second_add_options, date_add),
        Nothing<DurationRecord>());
    // j. Let dateLargestUnit be ! LargerOfTwoTemporalUnits("day", largestUnit).
    Unit date_largest_unit =
        LargerOfTwoTemporalUnits(isolate, Unit::kDay, largest_unit);
    // k. Let differenceOptions be ! OrdinaryObjectCreate(null).
    Handle<JSObject> difference_options = factory->NewJSObjectWithNullProto();
    // l. Perform ! CreateDataPropertyOrThrow(differenceOptions, "largestUnit",
    // dateLargestUnit).
    JSObject::AddProperty(isolate, difference_options,
                          factory->largestUnit_string(),
                          UnitToString(isolate, date_largest_unit), NONE);

    // m. Let dateDifference be ? CalendarDateUntil(calendar, datePart, end,
    // differenceOptions).
    Handle<JSTemporalDuration> date_difference;
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(
        isolate, date_difference,
        CalendarDateUntil(isolate, calendar, date_part, end, difference_options,
                          isolate->factory()->undefined_value()),
        Nothing<DurationRecord>());
    // n. Let result be ! BalanceDuration(dateDifference.[[Days]], h1 + h2, min1
    // + min2, s1 + s2, ms1 + ms2, mus1 + mus2, ns1 + ns2, largestUnit).
    ret.days = date_difference->days().Number();
    ret.hours = h1 + h2;
    ret.minutes = min1 + min2;
    ret.seconds = s1 + s2;
    ret.milliseconds = ms1 + ms2;
    ret.microseconds = mus1 + mus2;
    ret.nanoseconds = ns1 + ns2;
    Maybe<bool> maybe_result = BalanceDuration(
        isolate, &ret.days, &ret.hours, &ret.minutes, &ret.seconds,
        &ret.milliseconds, &ret.microseconds, &ret.nanoseconds, largest_unit);
    MAYBE_RETURN(maybe_result, Nothing<DurationRecord>());
    CHECK(maybe_result.FromJust());
    // o. Let years be dateDifference.[[Years]].
    ret.years = date_difference->years().Number();
    // p. Let months be dateDifference.[[Months]].
    ret.months = date_difference->months().Number();
    // q. Let weeks be dateDifference.[[Weeks]].
    ret.weeks = date_difference->weeks().Number();
    // r. Let days be result.[[Days]].

    // s. Let hours be result.[[Hours]].

    // t. Let minutes be result.[[Minutes]].

    // u. Let seconds be result.[[Seconds]].

    // v. Let milliseconds be result.[[Milliseconds]].

    // w. Let microseconds be result.[[Microseconds]].

    // x. Let nanoseconds be result.[[Nanoseconds]].

    // 7. Else,
  } else {
    // a. Assert: relativeTo has an [[InitializedTemporalZonedDateTime]]
    // internal slot.
    CHECK(relative_to_obj->IsJSTemporalZonedDateTime());
    Handle<JSTemporalZonedDateTime> relative_to =
        Handle<JSTemporalZonedDateTime>::cast(relative_to_obj);
    // b. Let timeZone be relativeTo.[[TimeZone]].
    Handle<JSReceiver> time_zone =
        Handle<JSReceiver>(relative_to->time_zone(), isolate);
    // c. Let calendar be relativeTo.[[Calendar]].
    Handle<JSReceiver> calendar =
        Handle<JSReceiver>(relative_to->calendar(), isolate);
    // d. Let intermediateNs be ? AddZonedDateTime(relativeTo.[[Nanoseconds]],
    // timeZone, calendar, y1, mon1, w1, d1, h1, min1, s1, ms1, mus1, ns1).
    Handle<BigInt> intermediate_ns;
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(
        isolate, intermediate_ns,
        AddZonedDateTime(isolate,
                         Handle<BigInt>(relative_to->nanoseconds(), isolate),
                         time_zone, calendar, y1, mon1, w1, d1, h1, min1, s1,
                         ms1, mus1, ns1, isolate->factory()->undefined_value()),
        Nothing<DurationRecord>());
    // e. Let endNs be ? AddZonedDateTime(intermediateNs, timeZone, calendar,
    // y2, mon2, w2, d2, h2, min2, s2, ms2, mus2, ns2).
    Handle<BigInt> end_ns;
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(
        isolate, end_ns,
        AddZonedDateTime(isolate, intermediate_ns, time_zone, calendar, y2,
                         mon2, w2, d2, h2, min2, s2, ms2, mus2, ns2,
                         isolate->factory()->undefined_value()),
        Nothing<DurationRecord>());
    // f. If largestUnit is not one of "year", "month", "week", or "day", then
    if (largest_unit != Unit::kYear && largest_unit != Unit::kMonth &&
        largest_unit != Unit::kWeek && largest_unit != Unit::kDay) {
      // i. Let diffNs be ! DifferenceInstant(relativeTo.[[Nanoseconds]], endNs,
      // 1, "nanosecond", "halfExpand").
      Handle<BigInt> diff_ns;
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, diff_ns,
          DifferenceInstant(isolate,
                            Handle<BigInt>(relative_to->nanoseconds(), isolate),
                            end_ns, Increment::k1, Unit::kNanosecond,
                            RoundingMode::kHalfExpand),
          Nothing<DurationRecord>());
      // ii. Let result be ! BalanceDuration(0, 0, 0, 0, 0, 0, diffNs,
      // largestUnit).
      ret.days = 0;
      ret.hours = 0;
      ret.minutes = 0;
      ret.seconds = 0;
      ret.milliseconds = 0;
      ret.microseconds = 0;
      ret.nanoseconds = diff_ns->AsInt64();
      Maybe<bool> maybe_result = BalanceDuration(
          isolate, &ret.days, &ret.hours, &ret.minutes, &ret.seconds,
          &ret.milliseconds, &ret.microseconds, &ret.nanoseconds, largest_unit);
      MAYBE_RETURN(maybe_result, Nothing<DurationRecord>());
      CHECK(maybe_result.FromJust());
      // iii. Let years be 0.
      ret.years = 0;
      // iv. Let months be 0.
      ret.months = 0;
      // v. Let weeks be 0.
      ret.weeks = 0;
      // vi. Let days be 0.
      ret.days = 0;
      // vii. Let hours be result.[[Hours]].

      // viii. Let minutes be result.[[Minutes]].

      // ix. Let seconds be result.[[Seconds]].

      // x. Let milliseconds be result.[[Milliseconds]].

      // xi. Let microseconds be result.[[Microseconds]].

      // xii. Let nanoseconds be result.[[Nanoseconds]].

      // g. Else,
    } else {
      // i. Let result be ? DifferenceZonedDateTime(relativeTo.[[Nanoseconds]],
      // endNs, timeZone, calendar, largestUnit).
      Maybe<DurationRecord> maybe_result = DifferenceZonedDateTime(
          isolate, Handle<BigInt>(relative_to->nanoseconds(), isolate), end_ns,
          time_zone, calendar, largest_unit,
          isolate->factory()->undefined_value());
      MAYBE_RETURN(maybe_result, Nothing<DurationRecord>());
      ret = maybe_result.FromJust();
      // ii. Let years be result.[[Years]].

      // iii. Let months be result.[[Months]].

      // iv. Let weeks be result.[[Weeks]].

      // v. Let days be result.[[Days]].

      // vi. Let hours be result.[[Hours]].

      // vii. Let minutes be result.[[Minutes]].

      // viii. Let seconds be result.[[Seconds]].

      // ix. Let milliseconds be result.[[Milliseconds]].

      // x. Let microseconds be result.[[Microseconds]].

      // xi. Let nanoseconds be result.[[Nanoseconds]].
    }
  }
  // 8. If ! IsValidDuration(years, months, weeks, days, hours, minutes,
  // seconds, milliseconds, microseconds, nanoseconds) is false, throw a
  // RangeError exception.
  if (!IsValidDuration(isolate, ret.years, ret.months, ret.weeks, ret.days,
                       ret.hours, ret.minutes, ret.seconds, ret.milliseconds,
                       ret.microseconds, ret.nanoseconds)) {
    THROW_NEW_ERROR_RETURN_VALUE(
        isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
        Nothing<DurationRecord>());
  }
  // 9. Return the new Record { [[Years]]: years, [[Months]]: months, [[Weeks]]:
  // weeks, [[Days]]: days, [[Hours]]: hours, [[Minutes]]: minutes, [[Seconds]]:
  // seconds, [[Milliseconds]]: milliseconds, [[Microseconds]]: microseconds,
  // [[Nanoseconds]]: nanoseconds }.
  return Just(ret);
}

MaybeHandle<BigInt> AddZonedDateTime(
    Isolate* isolate, Handle<BigInt> eopch_nanoseconds,
    Handle<JSReceiver> time_zone, Handle<JSReceiver> calendar, double years,
    double months, double weeks, double days, double hours, double minutes,
    double seconds, double milliseconds, double microseconds,
    double nanoseconds, Handle<Object> options){TEMPORAL_UNIMPLEMENTED(BigInt)}

// #sec-temporal-differenceinstant
MaybeHandle<BigInt> DifferenceInstant(Isolate* isolate, Handle<BigInt> ns1,
                                      Handle<BigInt> ns2, Increment increment,
                                      Unit unit, RoundingMode rounding_mode){
    TEMPORAL_UNIMPLEMENTED(BigInt)}

// #sec-temporal-differencezoneddatetime
Maybe<DurationRecord> DifferenceZonedDateTime(
    Isolate* isolate, Handle<BigInt> ns1, Handle<BigInt> ns2,
    Handle<JSReceiver> time_zone, Handle<JSReceiver> calendar,
    options::Unit largest_unit, Handle<Object> options) {
  UNIMPLEMENTED();
}

}  // namespace math
}  // namespace temporal
}  // namespace internal
}  // namespace v8
