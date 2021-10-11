// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <iomanip>
#include <sstream>

#include "src/date/date.h"
#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-objects-inl.h"
#include "src/objects/js-temporal-objects-inl.h"
#include "src/objects/js-temporal-objects.h"
#include "src/objects/js-temporal-operations.h"

namespace v8 {
namespace internal {
namespace temporal {

// #sec-temporal-regulateisodate
Maybe<bool> RegulateISODate(Isolate* isolate, int32_t* year, int32_t* month,
                            int32_t* day, ShowOverflow overflow) {
  TEMPORAL_ENTER_FUNC

  // 1. Assert: year, month, and day are integers.
  // 2. Assert: overflow is either "constrain" or "reject".
  switch (overflow) {
    // 3. If overflow is "reject", then
    case ShowOverflow::kReject:
      // a. If ! IsValidISODate(year, month, day) is false, throw a RangeError
      // exception.
      if (!IsValidISODate(isolate, *year, *month, *day)) {
        THROW_NEW_ERROR_RETURN_VALUE(
            isolate, NEW_TEMPORAL_INVALD_ARG_RANGE_ERROR(), Nothing<bool>());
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
                         ShowOverflow overflow) {
  TEMPORAL_ENTER_FUNC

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
            isolate, NEW_TEMPORAL_INVALD_ARG_RANGE_ERROR(), Nothing<bool>());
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
                              Unit largest_unit, double* out_years,
                              double* out_months, double* out_weeks,
                              double* out_days, const char* method) {
  TEMPORAL_ENTER_FUNC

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
    // p. If mid.[[Month]] = end.[[Month]], then
    if (mid_month == m2) {
      // i. Assert: mid.[[Year]] = end.[[Year]].
      CHECK_EQ(mid_year, y2);
      // ii. Set days to end.[[Day]] - mid.[[Day]].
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
      weeks = FLOOR(days / 7);
      // ii. Set days to days mod 7.
      days = MODULO(days, 7);
    }
    // See TODO(ftang) see PR 1802
    if (weeks != 0) {
      weeks *= sign;
    }
    if (days != 0) {
      days *= sign;
    }
    // h. Return the Record { [[Years]]: 0, [[Months]]: 0, [[Weeks]]: weeks ×
    // sign, [[Days]]: days × sign }.

    *out_years = *out_months = 0;
    *out_weeks = weeks;
    *out_days = days;
    return Just(true);
  }
  UNREACHABLE();
}

// #sec-temporal-addisodate
Maybe<bool> AddISODate(Isolate* isolate, int32_t year, int32_t month,
                       int32_t day, double years, double months, double weeks,
                       double days, ShowOverflow overflow, int32_t* out_year,
                       int32_t* out_month, int32_t* out_day) {
  TEMPORAL_ENTER_FUNC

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
  TEMPORAL_ENTER_FUNC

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
    int32_t nanosecond, Handle<JSReceiver> calendar, const DurationRecord& dur,
    Handle<Object> options) {
  TEMPORAL_ENTER_FUNC

  // 1. Assert: year, month, day, hour, minute, second, millisecond,
  // microsecond, and nanosecond are integers.
  // 2. Let timeResult be ! AddTime(hour, minute, second, millisecond,
  // microsecond, nanosecond, hours, minutes, seconds, milliseconds,
  // microseconds, nanoseconds).
  DateTimeRecordCommon time_result =
      AddTime(isolate, hour, minute, second, millisecond, microsecond,
              nanosecond, dur.hours, dur.minutes, dur.seconds, dur.milliseconds,
              dur.microseconds, dur.nanoseconds);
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
      CreateTemporalDuration(isolate, dur.years, dur.months, dur.weeks,
                             dur.days + time_result.day, 0, 0, 0, 0, 0, 0),
      Nothing<DateTimeRecordCommon>());
  // 5. Let addedDate be ? CalendarDateAdd(calendar, datePart, dateDuration,
  // options).
  Handle<JSTemporalPlainDate> added_date;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, added_date,
      CalendarDateAdd(isolate, calendar, date_part, date_duration, options),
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
  TEMPORAL_ENTER_FUNC

  // 1. If relativeTo is not present, set relativeTo to undefined.
  return BalanceDuration(isolate, days, hours, minutes, seconds, milliseconds,
                         microseconds, nanoseconds, largest_unit,
                         isolate->factory()->undefined_value());
}

Maybe<bool> BalanceDuration(Isolate* isolate, double* days, double* hours,
                            double* minutes, double* seconds,
                            double* milliseconds, double* microseconds,
                            double* nanoseconds, Unit largest_unit,
                            Handle<Object> relative_to_obj) {
  TEMPORAL_ENTER_FUNC

  // 2. If Type(relativeTo) is Object and relativeTo has an
  // [[InitializedTemporalZonedDateTime]] internal slot, then
  if (relative_to_obj->IsJSTemporalZonedDateTime()) {
    Handle<JSTemporalZonedDateTime> relative_to =
        Handle<JSTemporalZonedDateTime>::cast(relative_to_obj);
    // a. Let endNs be ? AddZonedDateTime(relativeTo.[[Nanoseconds]],
    // relativeTo.[[TimeZone]], relativeTo.[[Calendar]], 0, 0, 0, days, hours,
    // minutes, seconds, milliseconds, microseconds, nanoseconds).
    Handle<BigInt> end_ns;
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(
        isolate, end_ns,
        AddZonedDateTime(isolate,
                         Handle<BigInt>(relative_to->nanoseconds(), isolate),
                         Handle<JSReceiver>(relative_to->time_zone(), isolate),
                         Handle<JSReceiver>(relative_to->calendar(), isolate),
                         {0, 0, 0, *days, *hours, *minutes, *seconds,
                          *milliseconds, *microseconds, *nanoseconds}),
        Nothing<bool>());
    // b. Set nanoseconds to endNs − relativeTo.[[Nanoseconds]].
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(
        isolate, end_ns,
        BigInt::Subtract(isolate, end_ns,
                         Handle<BigInt>(relative_to->nanoseconds(), isolate)),
        Nothing<bool>());
    *nanoseconds = end_ns->AsInt64();
    // 3. Else,
  } else {
    // a. Set nanoseconds to ℤ(! TotalDurationNanoseconds(days, hours, minutes,
    // seconds, milliseconds, microseconds, nanoseconds, 0)).
    *nanoseconds =
        TotalDurationNanoseconds(isolate, *days, *hours, *minutes, *seconds,
                                 *milliseconds, *microseconds, *nanoseconds, 0);
  }
  // 4. If largestUnit is one of "year", "month", "week", or "day", then
  if (largest_unit == Unit::kYear || largest_unit == Unit::kMonth ||
      largest_unit == Unit::kWeek || largest_unit == Unit::kDay) {
    double result_day_length;
    // a. Let result be ? NanosecondsToDays(nanoseconds, relativeTo).
    Maybe<bool> maybe_result =
        NanosecondsToDays(isolate, *nanoseconds, relative_to_obj, days,
                          nanoseconds, &result_day_length);
    MAYBE_RETURN(maybe_result, Nothing<bool>());
    // b. Set days to result.[[Days]].
    // c. Set nanoseconds to result.[[Nanoseconds]].
    // 5. Else,
  } else {
    // a. Set days to 0.
    *days = 0;
  }
  // 6. Set hours, minutes, seconds, milliseconds, and microseconds to 0.
  *hours = *minutes = *seconds = *milliseconds = *microseconds = 0;
  // 7. Set nanoseconds to ℝ(nanoseconds).
  *nanoseconds = R(*nanoseconds);

  // 8. If nanoseconds < 0, let sign be −1; else, let sign be 1.
  int32_t sign = (*nanoseconds < 0) ? -1 : 1;
  // 9. Set nanoseconds to abs(nanoseconds).
  *nanoseconds = std::abs(*nanoseconds);
  // 10. If largestUnit is "year", "month", "week", "day", or "hour", then
  switch (largest_unit) {
    case Unit::kYear:
    case Unit::kMonth:
    case Unit::kWeek:
    case Unit::kDay:
    case Unit::kHour:
      // a. Set microseconds to floor(nanoseconds / 1000).
      *microseconds = FLOOR(*nanoseconds / 1000);
      // b. Set nanoseconds to nanoseconds modulo 1000.
      *nanoseconds = MODULO(*nanoseconds, 1000);
      // c. Set milliseconds to floor(microseconds / 1000).
      *milliseconds = FLOOR(*microseconds / 1000);
      // d. Set microseconds to microseconds modulo 1000.
      *microseconds = MODULO(*microseconds, 1000);
      // e. Set seconds to floor(milliseconds / 1000).
      *seconds = FLOOR(*milliseconds / 1000);
      // f. Set milliseconds to milliseconds modulo 1000.
      *milliseconds = MODULO(*milliseconds, 1000);
      // g. Set minutes to floor(seconds / 60).
      *minutes = FLOOR(*seconds / 60);
      // h. Set seconds to seconds modulo 60.
      *seconds = MODULO(*seconds, 60);
      // i. Set hours to floor(minutes / 60).
      *hours = FLOOR(*minutes / 60);
      // j. Set minutes to minutes modulo 60.
      *minutes = MODULO(*minutes, 60);
      break;
    // 11. Else if largestUnit is "minute", then
    case Unit::kMinute:
      // a. Set microseconds to floor(nanoseconds / 1000).
      *microseconds = FLOOR(*nanoseconds / 1000);
      // b. Set nanoseconds to nanoseconds modulo 1000.
      *nanoseconds = MODULO(*nanoseconds, 1000);
      // c. Set milliseconds to floor(microseconds / 1000).
      *milliseconds = FLOOR(*microseconds / 1000);
      // d. Set microseconds to microseconds modulo 1000.
      *microseconds = MODULO(*microseconds, 1000);
      // e. Set seconds to floor(milliseconds / 1000).
      *seconds = FLOOR(*milliseconds / 1000);
      // f. Set milliseconds to milliseconds modulo 1000.
      *milliseconds = MODULO(*milliseconds, 1000);
      // g. Set minutes to floor(seconds / 60).
      *minutes = FLOOR(*seconds / 60);
      // h. Set seconds to seconds modulo 60.
      *seconds = MODULO(*seconds, 60);
      break;
    // 12. Else if largestUnit is "second", then
    case Unit::kSecond:
      // a. Set microseconds to floor(nanoseconds / 1000).
      *microseconds = FLOOR(*nanoseconds / 1000);
      // b. Set nanoseconds to nanoseconds modulo 1000.
      *nanoseconds = MODULO(*nanoseconds, 1000);
      // c. Set milliseconds to floor(microseconds / 1000).
      *milliseconds = FLOOR(*microseconds / 1000);
      // d. Set microseconds to microseconds modulo 1000.
      *microseconds = MODULO(*microseconds, 1000);
      // e. Set seconds to floor(milliseconds / 1000).
      *seconds = FLOOR(*milliseconds / 1000);
      // f. Set milliseconds to milliseconds modulo 1000.
      *milliseconds = MODULO(*milliseconds, 1000);
      break;
    // 13. Else if largestUnit is "millisecond", then
    case Unit::kMillisecond:
      // a. Set microseconds to floor(nanoseconds / 1000).
      *microseconds = FLOOR(*nanoseconds / 1000);
      // b. Set nanoseconds to nanoseconds modulo 1000.
      *nanoseconds = MODULO(*nanoseconds, 1000);
      // c. Set milliseconds to floor(microseconds / 1000).
      *milliseconds = FLOOR(*microseconds / 1000);
      // d. Set microseconds to microseconds modulo 1000.
      *microseconds = MODULO(*microseconds, 1000);
      break;
    // 14. Else if largestUnit is "microsecond", then
    case Unit::kMicrosecond:
      // a. Set microseconds to floor(nanoseconds / 1000).
      *microseconds = FLOOR(*nanoseconds / 1000);
      // b. Set nanoseconds to nanoseconds modulo 1000.
      *nanoseconds = MODULO(*nanoseconds, 1000);
      break;
    // 15. Else,
    default:
      // a. Assert: largestUnit is "nanosecond".
      CHECK_EQ(largest_unit, Unit::kNanosecond);
  }
  // 16. Return the new Record { [[Days]]: 𝔽(days), [[Hours]]: 𝔽(hours × sign),
  // [[Minutes]]: 𝔽(minutes × sign), [[Seconds]]: 𝔽(seconds × sign),
  // [[Milliseconds]]: 𝔽(milliseconds × sign), [[Microseconds]]: 𝔽(microseconds
  // × sign), [[Nanoseconds]]: 𝔽(nanoseconds × sign) }.
  *hours *= sign;
  *minutes *= sign;
  *seconds *= sign;
  *milliseconds *= sign;
  *microseconds *= sign;
  *nanoseconds *= sign;
  return Just(true);
}

Maybe<DurationRecord> AddDuration(Isolate* isolate, const DurationRecord& dur1,
                                  const DurationRecord& dur2,
                                  Handle<Object> relative_to_obj) {
  TEMPORAL_ENTER_FUNC

  Factory* factory = isolate->factory();
  DurationRecord ret;
  // 1. Assert: y1, mon1, w1, d1, h1, min1, s1, ms1, mus1, ns1, y2, mon2, w2,
  // d2, h2, min2, s2, ms2, mus2, ns2 are integer Number values.
  // 2. Let largestUnit1 be ! DefaultTemporalLargestUnit(y1, mon1, w1, d1, h1,
  // min1, s1, ms1, mus1).
  Unit largest_unit1 = DefaultTemporalLargestUnit(isolate, dur1);

  // 3. Let largestUnit2 be ! DefaultTemporalLargestUnit(y2, mon2, w2, d2, h2,
  // min2, s2, ms2, mus2).
  Unit largest_unit2 = DefaultTemporalLargestUnit(isolate, dur2);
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
      THROW_NEW_ERROR_RETURN_VALUE(isolate,
                                   NEW_TEMPORAL_INVALD_ARG_RANGE_ERROR(),
                                   Nothing<DurationRecord>());
    }
    // b. Let result be ! BalanceDuration(d1 + d2, h1 + h2, min1 + min2, s1 +
    // s2, ms1 + ms2, mus1 + mus2, ns1 + ns2, largestUnit).
    ret.days = dur1.days + dur2.days;
    ret.hours = dur1.hours + dur2.hours;
    ret.minutes = dur1.minutes + dur2.minutes;
    ret.seconds = dur1.seconds + dur2.seconds;
    ret.milliseconds = dur1.milliseconds + dur2.milliseconds;
    ret.microseconds = dur1.microseconds + dur2.microseconds;
    ret.nanoseconds = dur1.nanoseconds + dur2.nanoseconds;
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
        CreateTemporalDuration(isolate, dur1.years, dur1.months, dur1.weeks,
                               dur1.days, 0, 0, 0, 0, 0, 0),
        Nothing<DurationRecord>());
    // d. Let dateDuration2 be ? CreateTemporalDuration(y2, mon2, w2, d2, 0, 0,
    // 0, 0, 0, 0).
    Handle<JSTemporalDuration> date_duration2;
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(
        isolate, date_duration2,
        CreateTemporalDuration(isolate, dur2.years, dur2.months, dur2.weeks,
                               dur2.days, 0, 0, 0, 0, 0, 0),
        Nothing<DurationRecord>());
    // e. Let dateAdd be ? GetMethod(calendar, "dateAdd").
    Handle<Object> date_add;
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(
        isolate, date_add,
        Object::GetMethod(calendar, factory->dateAdd_string()),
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
    CHECK(JSReceiver::CreateDataProperty(
              isolate, difference_options, factory->largestUnit_string(),
              UnitToString(isolate, date_largest_unit), Just(kThrowOnError))
              .FromJust());

    // m. Let dateDifference be ? CalendarDateUntil(calendar, datePart, end,
    // differenceOptions).
    Handle<JSTemporalDuration> date_difference;
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(
        isolate, date_difference,
        CalendarDateUntil(isolate, calendar, date_part, end,
                          difference_options),
        Nothing<DurationRecord>());
    // n. Let result be ! BalanceDuration(dateDifference.[[Days]], h1 + h2, min1
    // + min2, s1 + s2, ms1 + ms2, mus1 + mus2, ns1 + ns2, largestUnit).
    ret.days = date_difference->days().Number();
    ret.hours = dur1.hours + dur2.hours;
    ret.minutes = dur1.minutes + dur2.minutes;
    ret.seconds = dur1.seconds + dur2.seconds;
    ret.milliseconds = dur1.milliseconds + dur2.milliseconds;
    ret.microseconds = dur1.microseconds + dur2.microseconds;
    ret.nanoseconds = dur1.nanoseconds + dur2.nanoseconds;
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
                         time_zone, calendar, dur1),
        Nothing<DurationRecord>());
    // e. Let endNs be ? AddZonedDateTime(intermediateNs, timeZone, calendar,
    // y2, mon2, w2, d2, h2, min2, s2, ms2, mus2, ns2).
    Handle<BigInt> end_ns;
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(
        isolate, end_ns,
        AddZonedDateTime(isolate, intermediate_ns, time_zone, calendar, dur2),
        Nothing<DurationRecord>());
    // f. If largestUnit is not one of "year", "month", "week", or "day", then
    if (largest_unit != Unit::kYear && largest_unit != Unit::kMonth &&
        largest_unit != Unit::kWeek && largest_unit != Unit::kDay) {
      // i. Let diffNs be ! DifferenceInstant(relativeTo.[[Nanoseconds]], endNs,
      // 1, "nanosecond", "halfExpand").
      Handle<BigInt> diff_ns;
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, diff_ns,
          DifferenceInstant(
              isolate, Handle<BigInt>(relative_to->nanoseconds(), isolate),
              end_ns, 1, Unit::kNanosecond, RoundingMode::kHalfExpand),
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
          time_zone, calendar, largest_unit, factory->undefined_value());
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
  if (!IsValidDuration(isolate, ret)) {
    THROW_NEW_ERROR_RETURN_VALUE(isolate, NEW_TEMPORAL_INVALD_ARG_RANGE_ERROR(),
                                 Nothing<DurationRecord>());
  }
  // 9. Return the new Record { [[Years]]: years, [[Months]]: months, [[Weeks]]:
  // weeks, [[Days]]: days, [[Hours]]: hours, [[Minutes]]: minutes, [[Seconds]]:
  // seconds, [[Milliseconds]]: milliseconds, [[Microseconds]]: microseconds,
  // [[Nanoseconds]]: nanoseconds }.
  return Just(ret);
}

// #sec-temporal-adjustroundeddurationdays
Maybe<DurationRecord> AdjustRoundedDurationDays(
    Isolate* isolate, const DurationRecord& duration, double increment,
    Unit unit, RoundingMode rounding_mode, Handle<Object> relative_to_obj) {
  TEMPORAL_ENTER_FUNC

  Factory* factory = isolate->factory();
  // 1. If relativeTo is not present; or Type(relativeTo) is not Object; or
  // relativeTo does not have an [[InitializedTemporalZonedDateTime]] internal
  // slot; or unit is one of "year", "month", "week", or "day"; or unit is
  // "nanosecond" and increment is 1, then
  if (relative_to_obj->IsUndefined() ||
      (!relative_to_obj->IsJSTemporalZonedDateTime()) || unit == Unit::kYear ||
      unit == Unit::kMonth || unit == Unit::kWeek || unit == Unit::kDay ||
      (unit == Unit::kNanosecond && increment == 1)) {
    // a. Return the Record { [[Years]]: years, [[Months]]: months, [[Weeks]]:
    // weeks, [[Days]]: days, [[Hours]]: hours, [[Minutes]]: minutes,
    // [[Seconds]]: seconds, [[Milliseconds]]: milliseconds, [[Microseconds]]:
    // microseconds, [[Nanoseconds]]: nanoseconds }.
    return Just(duration);
  }
  Handle<JSTemporalZonedDateTime> relative_to =
      Handle<JSTemporalZonedDateTime>::cast(relative_to_obj);
  // 2. Let timeRemainderNs be ? TotalDurationNanoseconds(0, hours, minutes,
  // seconds, milliseconds, microseconds, nanoseconds, 0).
  double time_remainder_ns_double = TotalDurationNanoseconds(
      isolate, 0, duration.hours, duration.minutes, duration.seconds,
      duration.milliseconds, duration.microseconds, duration.nanoseconds, 0);
  // 3. Let direction be ! ℝ(Sign(𝔽(timeRemainderNs))).
  double direction = time_remainder_ns_double > 0
                         ? 1
                         : (time_remainder_ns_double == 0 ? 0 : -1);
  // 4. Let dayStart be ? AddZonedDateTime(relativeTo.[[Nanoseconds]],
  // relativeTo.[[TimeZone]], relativeTo.[[Calendar]], years, months, weeks,
  // days, 0, 0, 0, 0, 0, 0).
  Handle<BigInt> relative_to_nanoseconds =
      Handle<BigInt>(relative_to->nanoseconds(), isolate);
  Handle<JSReceiver> relative_to_time_zone =
      Handle<JSReceiver>(relative_to->time_zone(), isolate);
  Handle<JSReceiver> relative_to_calendar =
      Handle<JSReceiver>(relative_to->calendar(), isolate);
  Handle<BigInt> day_start;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, day_start,
      AddZonedDateTime(isolate, relative_to_nanoseconds, relative_to_time_zone,
                       relative_to_calendar,
                       {duration.years, duration.months, duration.weeks,
                        duration.days, 0, 0, 0, 0, 0, 0}),
      Nothing<DurationRecord>());
  // 5. Let dayEnd be ? AddZonedDateTime(dayStart, relativeTo.[[TimeZone]],
  // relativeTo.[[Calendar]], 0, 0, 0, direction, 0, 0, 0, 0, 0, 0).
  Handle<BigInt> day_end;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, day_end,
      AddZonedDateTime(isolate, day_start, relative_to_time_zone,
                       relative_to_calendar,
                       {0, 0, 0, direction, 0, 0, 0, 0, 0, 0}),
      Nothing<DurationRecord>());
  // 6. Let dayLengthNs be ℝ(dayEnd − dayStart).
  Handle<BigInt> day_length_ns;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, day_length_ns, BigInt::Subtract(isolate, day_end, day_start),
      Nothing<DurationRecord>());
  // 7. If (timeRemainderNs − dayLengthNs) × direction < 0, then
  Handle<BigInt> time_remainder_ns;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, time_remainder_ns,
      BigInt::FromNumber(isolate, factory->NewNumber(time_remainder_ns_double)),
      Nothing<DurationRecord>());

  Handle<BigInt> diff;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, diff,
      BigInt::Subtract(isolate, time_remainder_ns, day_length_ns),
      Nothing<DurationRecord>());
  if (diff->AsInt64() * direction < 0) {
    // a. Return the Record { [[Years]]: years, [[Months]]: months, [[Weeks]]:
    // weeks, [[Days]]: days, [[Hours]]: hours, [[Minutes]]: minutes,
    // [[Seconds]]: seconds, [[Milliseconds]]: milliseconds, [[Microseconds]]:
    // microseconds, [[Nanoseconds]]: nanoseconds }.
    return Just(duration);
  }
  // 8. Set timeRemainderNs to ? RoundTemporalInstant(ℤ(timeRemainderNs −
  // dayLengthNs), increment, unit, roundingMode).
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, time_remainder_ns,
      RoundTemporalInstant(isolate, diff, increment, unit, rounding_mode),
      Nothing<DurationRecord>());

  // 9. Let adjustedDateDuration be ? AddDuration(years, months, weeks, days, 0,
  // 0, 0, 0, 0, 0, 0, 0, 0, direction, 0, 0, 0, 0, 0, 0, relativeTo).
  Maybe<DurationRecord> maybe_adjusted_date_duration =
      AddDuration(isolate,
                  {duration.years, duration.months, duration.weeks,
                   duration.days, 0, 0, 0, 0, 0, 0},
                  {0, 0, 0, direction, 0, 0, 0, 0, 0, 0}, relative_to_obj);
  MAYBE_RETURN(maybe_adjusted_date_duration, Nothing<DurationRecord>());
  DurationRecord adjusted = maybe_adjusted_date_duration.FromJust();

  // 10. Let adjustedTimeDuration be ? BalanceDuration(0, 0, 0, 0, 0, 0,
  // timeRemainderNs, "hour").
  adjusted.days = adjusted.hours = adjusted.minutes = adjusted.seconds =
      adjusted.milliseconds = adjusted.microseconds = 0;
  adjusted.nanoseconds = time_remainder_ns->AsInt64();
  Maybe<bool> maybe_adjusted_time_duration = BalanceDuration(
      isolate, &adjusted.days, &adjusted.hours, &adjusted.minutes,
      &adjusted.seconds, &adjusted.milliseconds, &adjusted.microseconds,
      &adjusted.nanoseconds, Unit::kHour);
  MAYBE_RETURN(maybe_adjusted_time_duration, Nothing<DurationRecord>());
  CHECK(maybe_adjusted_time_duration.FromJust());
  // 11. Return the Record { [[Years]]: adjustedDateDuration.[[Years]],
  // [[Months]]: adjustedDateDuration.[[Months]], [[Weeks]]:
  // adjustedDateDuration.[[Weeks]], [[Days]]: adjustedDateDuration.[[Days]],
  // [[Hours]]: adjustedTimeDuration.[[Hours]], [[Minutes]]:
  // adjustedTimeDuration.[[Minutes]], [[Seconds]]:
  // adjustedTimeDuration.[[Seconds]], [[Milliseconds]]:
  // adjustedTimeDuration.[[Milliseconds]], [[Microseconds]]:
  // adjustedTimeDuration.[[Microseconds]], [[Nanoseconds]]:
  // adjustedTimeDuration.[[Nanoseconds]] }.
  return Just(adjusted);
}

// #sec-temporal-addinstant
MaybeHandle<BigInt> AddZonedDateTime(Isolate* isolate,
                                     Handle<BigInt> epoch_nanoseconds,
                                     Handle<JSReceiver> time_zone,
                                     Handle<JSReceiver> calendar,
                                     const DurationRecord& duration) {
  TEMPORAL_ENTER_FUNC

  // 1. If options is not present, set options to ! OrdinaryObjectCreate(null).
  Handle<JSReceiver> options = isolate->factory()->NewJSObjectWithNullProto();
  return AddZonedDateTime(isolate, epoch_nanoseconds, time_zone, calendar,
                          duration, options);
}

// #sec-temporal-addzoneddatetime
MaybeHandle<BigInt> AddZonedDateTime(Isolate* isolate,
                                     Handle<BigInt> epoch_nanoseconds,
                                     Handle<JSReceiver> time_zone,
                                     Handle<JSReceiver> calendar,
                                     const DurationRecord& duration,
                                     Handle<JSReceiver> options) {
  TEMPORAL_ENTER_FUNC

  // 2. If all of years, months, weeks, and days are 0, then
  if (duration.years == 0 && duration.months == 0 && duration.weeks == 0 &&
      duration.days == 0) {
    // a. Return ! AddInstant(epochNanoseconds, hours, minutes, seconds,
    // milliseconds, microseconds, nanoseconds).
    return AddInstant(isolate, epoch_nanoseconds, duration.hours,
                      duration.minutes, duration.seconds, duration.milliseconds,
                      duration.microseconds, duration.nanoseconds);
  }
  // 3. Let instant be ! CreateTemporalInstant(epochNanoseconds).
  Handle<JSTemporalInstant> instant;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, instant,
                             CreateTemporalInstant(isolate, epoch_nanoseconds),
                             BigInt);

  // 4. Let temporalDateTime be ? BuiltinTimeZoneGetPlainDateTimeFor(timeZone,
  // instant, calendar).
  Handle<JSTemporalPlainDateTime> temporal_date_time;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, temporal_date_time,
      BuiltinTimeZoneGetPlainDateTimeFor(isolate, time_zone, instant, calendar),
      BigInt);
  // 5. Let datePart be ? CreateTemporalDate(temporalDateTime.[[ISOYear]],
  // temporalDateTime.[[ISOMonth]], temporalDateTime.[[ISODay]], calendar).
  Handle<JSTemporalPlainDate> date_part;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, date_part,
      CreateTemporalDate(isolate, temporal_date_time->iso_year(),
                         temporal_date_time->iso_month(),
                         temporal_date_time->iso_day(), calendar),
      BigInt);
  // 6. Let dateDuration be ? CreateTemporalDuration(years, months, weeks, days,
  // 0, 0, 0, 0, 0, 0).
  Handle<JSTemporalDuration> date_duration;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, date_duration,
      CreateTemporalDuration(isolate, duration.years, duration.months,
                             duration.weeks, duration.days, 0, 0, 0, 0, 0, 0),
      BigInt);
  // 7. Let addedDate be ? CalendarDateAdd(calendar, datePart, dateDuration,
  // options).
  Handle<JSTemporalPlainDate> added_date;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, added_date,
      CalendarDateAdd(isolate, calendar, date_part, date_duration, options),
      BigInt);
  // 8. Let intermediateDateTime be ?
  // CreateTemporalDateTime(addedDate.[[ISOYear]], addedDate.[[ISOMonth]],
  // addedDate.[[ISODay]], temporalDateTime.[[ISOHour]],
  // temporalDateTime.[[ISOMinute]], temporalDateTime.[[ISOSecond]],
  // temporalDateTime.[[ISOMillisecond]], temporalDateTime.[[ISOMicrosecond]],
  // temporalDateTime.[[ISONanosecond]], calendar).
  Handle<JSTemporalPlainDateTime> intermediate_date_time;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, intermediate_date_time,
      CreateTemporalDateTime(
          isolate, added_date->iso_year(), added_date->iso_month(),
          added_date->iso_day(), temporal_date_time->iso_hour(),
          temporal_date_time->iso_minute(), temporal_date_time->iso_second(),
          temporal_date_time->iso_millisecond(),
          temporal_date_time->iso_microsecond(),
          temporal_date_time->iso_nanosecond(), calendar),
      BigInt);
  // 9. Let intermediateInstant be ? BuiltinTimeZoneGetInstantFor(timeZone,
  // intermediateDateTime, "compatible").
  Handle<JSTemporalInstant> intermediate_instant;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, intermediate_instant,
      BuiltinTimeZoneGetInstantFor(isolate, time_zone, intermediate_date_time,
                                   Disambiguation::kCompatible),
      BigInt);
  // 10. Return ! AddInstant(intermediateInstant.[[Nanoseconds]], hours,
  // minutes, seconds, milliseconds, microseconds, nanoseconds).
  return AddInstant(
      isolate, Handle<BigInt>(intermediate_instant->nanoseconds(), isolate),
      duration.hours, duration.minutes, duration.seconds, duration.milliseconds,
      duration.microseconds, duration.nanoseconds);
}

// #sec-temporal-differenceinstant
MaybeHandle<BigInt> DifferenceInstant(Isolate* isolate, Handle<BigInt> ns1,
                                      Handle<BigInt> ns2,
                                      double rounding_increment,
                                      Unit smallest_unit,
                                      RoundingMode rounding_mode) {
  TEMPORAL_ENTER_FUNC

  // 1. Assert: Type(ns1) is BigInt.
  // 2. Assert: Type(ns2) is BigInt.
  // 3. Return ! RoundTemporalInstant(ns2 − ns1, roundingIncrement,
  // smallestUnit, roundingMode).
  Handle<BigInt> diff;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, diff, BigInt::Subtract(isolate, ns1, ns2),
                             BigInt);

  return RoundTemporalInstant(isolate, diff, rounding_increment, smallest_unit,
                              rounding_mode);
}

// #sec-temporal-differencezoneddatetime
Maybe<DurationRecord> DifferenceZonedDateTime(
    Isolate* isolate, Handle<BigInt> ns1, Handle<BigInt> ns2,
    Handle<JSReceiver> time_zone, Handle<JSReceiver> calendar,
    Unit largest_unit, Handle<Object> options) {
  TEMPORAL_ENTER_FUNC

  Factory* factory = isolate->factory();
  DurationRecord result;
  // 1. Assert: Type(ns1) is BigInt.
  // 2. Assert: Type(ns2) is BigInt.
  // 3. If ns1 is ns2, then
  if (BigInt::CompareToBigInt(ns1, ns2) == ComparisonResult::kEqual) {
    // a. Return the new Record { [[Years]]: 0, [[Months]]: 0, [[Weeks]]: 0,
    // [[Days]]: 0, [[Hours]]: 0, [[Minutes]]: 0, [[Seconds]]: 0,
    // [[Milliseconds]]: 0, [[Microseconds]]: 0, [[Nanoseconds]]: 0 }.
    result.years = result.months = result.weeks = result.days = result.hours =
        result.minutes = result.seconds = result.milliseconds =
            result.microseconds = result.nanoseconds = 0;
    return Just(result);
  }
  // 4. Let startInstant be ! CreateTemporalInstant(ns1).
  Handle<JSTemporalInstant> start_instant;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(isolate, start_instant,
                                   CreateTemporalInstant(isolate, ns1),
                                   Nothing<DurationRecord>());
  // 5. Let startDateTime be ? BuiltinTimeZoneGetPlainDateTimeFor(timeZone,
  // startInstant, calendar).
  Handle<JSTemporalPlainDateTime> start_date_time;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, start_date_time,
      BuiltinTimeZoneGetPlainDateTimeFor(isolate, time_zone, start_instant,
                                         calendar),
      Nothing<DurationRecord>());
  // 6. Let endInstant be ! CreateTemporalInstant(ns2).
  Handle<JSTemporalInstant> end_instant;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(isolate, end_instant,
                                   CreateTemporalInstant(isolate, ns2),
                                   Nothing<DurationRecord>());
  // 7. Let endDateTime be ? BuiltinTimeZoneGetPlainDateTimeFor(timeZone,
  // endInstant, calendar).
  Handle<JSTemporalPlainDateTime> end_date_time;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, end_date_time,
      BuiltinTimeZoneGetPlainDateTimeFor(isolate, time_zone, end_instant,
                                         calendar),
      Nothing<DurationRecord>());
  // 8. Let dateDifference be ? DifferenceISODateTime(startDateTime.[[ISOYear]],
  // startDateTime.[[ISOMonth]], startDateTime.[[ISODay]],
  // startDateTime.[[ISOHour]], startDateTime.[[ISOMinute]],
  // startDateTime.[[ISOSecond]], startDateTime.[[ISOMillisecond]],
  // startDateTime.[[ISOMicrosecond]], startDateTime.[[ISONanosecond]],
  // endDateTime.[[ISOYear]], endDateTime.[[ISOMonth]], endDateTime.[[ISODay]],
  // endDateTime.[[ISOHour]], endDateTime.[[ISOMinute]],
  // endDateTime.[[ISOSecond]], endDateTime.[[ISOMillisecond]],
  // endDateTime.[[ISOMicrosecond]], endDateTime.[[ISONanosecond]], calendar,
  // largestUnit, options).
  Maybe<DurationRecord> maybe_date_difference = DifferenceISODateTime(
      isolate, start_date_time->iso_year(), start_date_time->iso_month(),
      start_date_time->iso_day(), start_date_time->iso_hour(),
      start_date_time->iso_minute(), start_date_time->iso_second(),
      start_date_time->iso_millisecond(), start_date_time->iso_microsecond(),
      start_date_time->iso_nanosecond(), end_date_time->iso_year(),
      end_date_time->iso_month(), end_date_time->iso_day(),
      end_date_time->iso_hour(), end_date_time->iso_minute(),
      end_date_time->iso_second(), end_date_time->iso_millisecond(),
      end_date_time->iso_microsecond(), end_date_time->iso_nanosecond(),
      calendar, Unit::kDay, factory->undefined_value());
  MAYBE_RETURN(maybe_date_difference, Nothing<DurationRecord>());

  result = maybe_date_difference.FromJust();

  // 9. Let intermediateNs be ? AddZonedDateTime(ns1, timeZone, calendar,
  // dateDifference.[[Years]], dateDifference.[[Months]],
  // dateDifference.[[Weeks]], 0, 0, 0, 0, 0, 0, 0).
  Handle<BigInt> intermediate_ns;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, intermediate_ns,
      AddZonedDateTime(
          isolate, ns1, time_zone, calendar,
          {result.years, result.months, result.weeks, 0, 0, 0, 0, 0, 0, 0}),
      Nothing<DurationRecord>());
  // 10. Let timeRemainderNs be ns2 − intermediateNs.
  Handle<BigInt> time_remainder_ns;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, time_remainder_ns,
      BigInt::Subtract(isolate, ns2, intermediate_ns),
      Nothing<DurationRecord>());

  // 11. Let intermediate be ? CreateTemporalZonedDateTime(intermediateNs,
  // timeZone, calendar).
  Handle<JSTemporalZonedDateTime> intermediate;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, intermediate,
      CreateTemporalZonedDateTime(isolate, intermediate_ns, time_zone,
                                  calendar),
      Nothing<DurationRecord>());

  // 12. Let result be ? NanosecondsToDays(timeRemainderNs, intermediate).
  double result_day_length;
  double result_days;
  Maybe<bool> maybe_result =
      NanosecondsToDays(isolate, time_remainder_ns, intermediate, &result_days,
                        &(result.nanoseconds), &result_day_length);
  MAYBE_RETURN(maybe_result, Nothing<DurationRecord>());

  // 13. Let timeDifference be ! BalanceDuration(0, 0, 0, 0, 0, 0,
  // result.[[Nanoseconds]], "hour").
  result.days = result.hours = result.minutes = result.seconds =
      result.milliseconds = result.microseconds = 0;
  Maybe<bool> maybe_time_difference = BalanceDuration(
      isolate, &(result.days), &(result.hours), &(result.minutes),
      &(result.seconds), &(result.milliseconds), &(result.microseconds),
      &(result.nanoseconds), Unit::kHour);
  MAYBE_RETURN(maybe_time_difference, Nothing<DurationRecord>());
  CHECK(maybe_time_difference.FromJust());

  // 14. Return the new Record { [[Years]]: dateDifference.[[Years]],
  // [[Months]]: dateDifference.[[Months]], [[Weeks]]: dateDifference.[[Weeks]],
  // [[Days]]: result.[[Days]], [[Hours]]: timeDifference.[[Hours]],
  // [[Minutes]]: timeDifference.[[Minutes]], [[Seconds]]:
  // timeDifference.[[Seconds]], [[Milliseconds]]:
  // timeDifference.[[Milliseconds]], [[Microseconds]]:
  // timeDifference.[[Microseconds]], [[Nanoseconds]]:
  // timeDifference.[[Nanoseconds]] }.
  result.days = result_days;
  return Just(result);
}

// #sec-temporal-nanosecondstodays
Maybe<bool> NanosecondsToDays(Isolate* isolate, double nanoseconds,
                              Handle<Object> relative_to_obj,
                              double* result_days, double* result_nanoseconds,
                              double* result_day_length) {
  TEMPORAL_ENTER_FUNC

  Factory* factory = isolate->factory();
  Handle<BigInt> ns;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, ns, BigInt::FromNumber(isolate, factory->NewNumber(nanoseconds)),
      Nothing<bool>());
  return NanosecondsToDays(isolate, ns, relative_to_obj, result_days,
                           result_nanoseconds, result_day_length);
}

Maybe<bool> NanosecondsToDays(Isolate* isolate, Handle<BigInt> nanoseconds,
                              Handle<Object> relative_to_obj,
                              double* result_days, double* result_nanoseconds,
                              double* result_day_length) {
  TEMPORAL_ENTER_FUNC

  Factory* factory = isolate->factory();
  // 1. Assert: Type(nanoseconds) is BigInt.
  // 2. Set nanoseconds to ℝ(nanoseconds).
  // 3. Let sign be ! ℝ(Sign(𝔽(nanoseconds))).
  ComparisonResult sign =
      BigInt::CompareToBigInt(nanoseconds, BigInt::FromInt64(isolate, 0));
  // 4. Let dayLengthNs be 8.64 × 1013.
  Handle<BigInt> day_length_ns = BigInt::FromInt64(isolate, 86400000000000);
  // 5. If sign is 0, then
  if (sign == ComparisonResult::kEqual) {
    // a. Return the new Record { [[Days]]: 0, [[Nanoseconds]]: 0,
    // [[DayLength]]: dayLengthNs }.
    *result_days = 0;
    *result_nanoseconds = 0;
    *result_day_length = day_length_ns->AsInt64();
    return Just(true);
  }
  // 6. If Type(relativeTo) is not Object or relativeTo does not have an
  // [[InitializedTemporalZonedDateTime]] internal slot, then
  if (!relative_to_obj->IsJSTemporalZonedDateTime()) {
    // a. Return the new Record { [[Days]]: the integral part of nanoseconds /
    // dayLengthNs, [[Nanoseconds]]: nanoseconds modulo dayLengthNs,
    // [[DayLength]]: dayLengthNs }.
    Handle<BigInt> days_bigint;
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(
        isolate, days_bigint,
        BigInt::Divide(isolate, nanoseconds, day_length_ns), Nothing<bool>());
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(
        isolate, nanoseconds,
        BigInt::Remainder(isolate, nanoseconds, day_length_ns),
        Nothing<bool>());
    *result_days = days_bigint->AsInt64();
    *result_nanoseconds = nanoseconds->AsInt64();
    *result_day_length = day_length_ns->AsInt64();
    return Just(true);
  }
  Handle<JSTemporalZonedDateTime> relative_to =
      Handle<JSTemporalZonedDateTime>::cast(relative_to_obj);
  // 7. Let startNs be ℝ(relativeTo.[[Nanoseconds]]).
  Handle<BigInt> start_ns = Handle<BigInt>(relative_to->nanoseconds(), isolate);
  // 8. Let startInstant be ! CreateTemporalInstant(ℤ(sartNs)).
  Handle<JSTemporalInstant> start_instant;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, start_instant,
      CreateTemporalInstant(
          isolate, Handle<BigInt>(relative_to->nanoseconds(), isolate)),
      Nothing<bool>());

  // 9. Let startDateTime be ?
  // BuiltinTimeZoneGetPlainDateTimeFor(relativeTo.[[TimeZone]], startInstant,
  // relativeTo.[[Calendar]]).
  Handle<JSReceiver> time_zone =
      Handle<JSReceiver>(relative_to->time_zone(), isolate);
  Handle<JSReceiver> calendar =
      Handle<JSReceiver>(relative_to->calendar(), isolate);
  Handle<JSTemporalPlainDateTime> start_date_time;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, start_date_time,
      BuiltinTimeZoneGetPlainDateTimeFor(isolate, time_zone, start_instant,
                                         calendar),
      Nothing<bool>());

  // 10. Let endNs be startNs + nanoseconds.
  Handle<BigInt> end_ns;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(isolate, end_ns,
                                   BigInt::Add(isolate, start_ns, nanoseconds),
                                   Nothing<bool>());

  // 11. Let endInstant be ! CreateTemporalInstant(ℤ(endNs)).
  Handle<JSTemporalInstant> end_instant;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(isolate, end_instant,
                                   CreateTemporalInstant(isolate, end_ns),
                                   Nothing<bool>());
  // 12. Let endDateTime be ?
  // BuiltinTimeZoneGetPlainDateTimeFor(relativeTo.[[TimeZone]], endInstant,
  // relativeTo.[[Calendar]]).
  Handle<JSTemporalPlainDateTime> end_date_time;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, end_date_time,
      BuiltinTimeZoneGetPlainDateTimeFor(isolate, time_zone, end_instant,
                                         calendar),
      Nothing<bool>());

  // 13. Let dateDifference be ?
  // DifferenceISODateTime(startDateTime.[[ISOYear]],
  // startDateTime.[[ISOMonth]], startDateTime.[[ISODay]],
  // startDateTime.[[ISOHour]], startDateTime.[[ISOMinute]],
  // startDateTime.[[ISOSecond]], startDateTime.[[ISOMillisecond]],
  // startDateTime.[[ISOMicrosecond]], startDateTime.[[ISONanosecond]],
  // endDateTime.[[ISOYear]], endDateTime.[[ISOMonth]], endDateTime.[[ISODay]],
  // endDateTime.[[ISOHour]], endDateTime.[[ISOMinute]],
  // endDateTime.[[ISOSecond]], endDateTime.[[ISOMillisecond]],
  // endDateTime.[[ISOMicrosecond]], endDateTime.[[ISONanosecond]],
  // relativeTo.[[Calendar]], "day").
  Maybe<DurationRecord> maybe_date_difference = DifferenceISODateTime(
      isolate, start_date_time->iso_year(), start_date_time->iso_month(),
      start_date_time->iso_day(), start_date_time->iso_hour(),
      start_date_time->iso_minute(), start_date_time->iso_second(),
      start_date_time->iso_millisecond(), start_date_time->iso_microsecond(),
      start_date_time->iso_nanosecond(), end_date_time->iso_year(),
      end_date_time->iso_month(), end_date_time->iso_day(),
      end_date_time->iso_hour(), end_date_time->iso_minute(),
      end_date_time->iso_second(), end_date_time->iso_millisecond(),
      end_date_time->iso_microsecond(), end_date_time->iso_nanosecond(),
      calendar, Unit::kDay, factory->undefined_value());
  MAYBE_RETURN(maybe_date_difference, Nothing<bool>());

  DurationRecord date_difference = maybe_date_difference.FromJust();
  // 14. Let days be dateDifference.[[Days]].
  double days = date_difference.days;

  // 15. Let intermediateNs be ℝ(? AddZonedDateTime(ℤ(startNs),
  // relativeTo.[[TimeZone]], relativeTo.[[Calendar]], 0, 0, 0, days, 0, 0, 0,
  // 0, 0, 0)).
  Handle<BigInt> intermediate_ns;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, intermediate_ns,
      AddZonedDateTime(isolate, start_ns, time_zone, calendar,
                       {0, 0, 0, days, 0, 0, 0, 0, 0, 0}),
      Nothing<bool>());

  // 16. If sign is 1, then
  if (sign == ComparisonResult::kGreaterThan) {
    // a. Repeat, while days > 0 and intermediateNs > endNs,
    while (days > 0 && BigInt::CompareToBigInt(intermediate_ns, end_ns) ==
                           ComparisonResult::kGreaterThan) {
      // i. Set days to days − 1.
      days -= 1;
      // ii. Set intermediateNs to ℝ(? AddZonedDateTime(ℤ(startNs),
      // relativeTo.[[TimeZone]], relativeTo.[[Calendar]], 0, 0, 0, days, 0, 0,
      // 0, 0, 0, 0)).
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, intermediate_ns,
          AddZonedDateTime(isolate, start_ns, time_zone, calendar,
                           {0, 0, 0, days, 0, 0, 0, 0, 0, 0}),
          Nothing<bool>());
    }
  }

  // 17. Set nanoseconds to endNs − intermediateNs.
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, nanoseconds, BigInt::Subtract(isolate, end_ns, intermediate_ns),
      Nothing<bool>());

  // 18. Let done be false.
  bool done = false;

  // 19. Repeat, while done is false,
  double sign_double = (sign == ComparisonResult::kGreaterThan)
                           ? 1
                           : ((sign == ComparisonResult::kLessThan) ? -1 : 0);
  while (!done) {
    // a. Let oneDayFartherNs be ℝ(? AddZonedDateTime(ℤ(intermediateNs),
    // relativeTo.[[TimeZone]], relativeTo.[[Calendar]], 0, 0, 0, sign, 0, 0, 0,
    // 0, 0, 0)).
    Handle<BigInt> one_day_father_ns;
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(
        isolate, one_day_father_ns,
        AddZonedDateTime(isolate, intermediate_ns, time_zone, calendar,
                         {0, 0, 0, sign_double, 0, 0, 0, 0, 0, 0}),
        Nothing<bool>());

    // b. Set dayLengthNs to oneDayFartherNs − intermediateNs.
    Handle<BigInt> day_length_ns;
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(
        isolate, day_length_ns,
        BigInt::Subtract(isolate, one_day_father_ns, intermediate_ns),
        Nothing<bool>());

    // c. If (nanoseconds − dayLengthNs) × sign ≥ 0, then
    ComparisonResult diff = BigInt::CompareToBigInt(nanoseconds, day_length_ns);
    if (sign != diff && (sign == ComparisonResult::kLessThan ||
                         diff == ComparisonResult::kLessThan)) {
      // i. Set nanoseconds to nanoseconds − dayLengthNs.
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, nanoseconds,
          BigInt::Subtract(isolate, nanoseconds, day_length_ns),
          Nothing<bool>());

      // ii. Set intermediateNs to oneDayFartherNs.
      intermediate_ns = one_day_father_ns;

      // iii. Set days to days + sign.
      if (sign == ComparisonResult::kGreaterThan) {
        days += 1;
      } else if (sign == ComparisonResult::kLessThan) {
        days -= 1;
      }
      // d. Else,
    } else {
      // i. Set done to true.
      done = true;
    }
  }

  // 20. Return the new Record { [[Days]]: days, [[Nanoseconds]]: nanoseconds,
  // [[DayLength]]: abs(dayLengthNs) }.
  *result_days = days;
  *result_nanoseconds = nanoseconds->AsInt64();
  *result_day_length = day_length_ns->AsInt64();
  return Just(true);
}

Maybe<DurationRecord> DifferenceISODateTime(
    Isolate* isolate, double y1, double mon1, double d1, double h1, double min1,
    double s1, double ms1, double mus1, double ns1, double y2, double mon2,
    double d2, double h2, double min2, double s2, double ms2, double mus2,
    double ns2, Handle<JSReceiver> calendar, Unit largest_unit,
    Handle<Object> options_obj) {
  TEMPORAL_ENTER_FUNC

  Factory* factory = isolate->factory();
  DurationRecord result;
  // 1. Assert: y1, mon1, d1, h1, min1, s1, ms1, mus1, ns1, y2, mon2, d2, h2,
  // min2, s2, ms2, mus2, and ns2 are integers.
  // 2. If options is not present, set options to ! OrdinaryObjectCreate(null).
  Handle<JSReceiver> options;
  if (options_obj->IsUndefined()) {
    options = factory->NewJSObjectWithNullProto();
  } else {
    CHECK(options_obj->IsJSReceiver());
    options = Handle<JSReceiver>::cast(options_obj);
  }
  // 3. Let timeDifference be ! DifferenceTime(h1, min1, s1, ms1, mus1, ns1, h2,
  // min2, s2, ms2, mus2, ns2).
  DurationRecord time_difference = DifferenceTime(
      isolate, h1, min1, s1, ms1, mus1, ns1, h2, min2, s2, ms2, mus2, ns2);

  result.hours = time_difference.hours;
  result.minutes = time_difference.minutes;
  result.seconds = time_difference.seconds;
  result.milliseconds = time_difference.milliseconds;
  result.microseconds = time_difference.microseconds;
  result.nanoseconds = time_difference.nanoseconds;

  // 4. Let timeSign be ! DurationSign(0, 0, 0, timeDifference.[[Days]],
  // timeDifference.[[Hours]], timeDifference.[[Minutes]],
  // timeDifference.[[Seconds]], timeDifference.[[Milliseconds]],
  // timeDifference.[[Microseconds]], timeDifference.[[Nanoseconds]]).
  int32_t time_sign = DurationSign(isolate, time_difference);
  // 5. Let dateSign be ! CompareISODate(y2, mon2, d2, y1, mon1, d1).
  int32_t date_sign = CompareISODate(isolate, y2, mon2, d2, y1, mon1, d1);
  // 6. Let balanceResult be ! BalanceISODate(y1, mon1, d1 +
  // timeDifference.[[Days]]).
  int32_t balanced_year = y1;
  int32_t balanced_month = mon1;
  int32_t balanced_day = d1 + time_difference.days;
  BalanceISODate(isolate, &balanced_year, &balanced_month, &balanced_day);
  // 7. If timeSign is -dateSign, then
  if (time_sign == -date_sign) {
    // a. Set balanceResult be ! BalanceISODate(balanceResult.[[Year]],
    // balanceResult.[[Month]], balanceResult.[[Day]] - timeSign).
    balanced_day -= time_sign;
    BalanceISODate(isolate, &balanced_year, &balanced_month, &balanced_day);
    // b. Set timeDifference to ? BalanceDuration(-timeSign,
    // timeDifference.[[Hours]], timeDifference.[[Minutes]],
    // timeDifference.[[Seconds]], timeDifference.[[Milliseconds]],
    // timeDifference.[[Microseconds]], timeDifference.[[Nanoseconds]],
    // largestUnit).
    result.days = -time_sign;
    result.hours = time_difference.hours;
    result.minutes = time_difference.minutes;
    result.seconds = time_difference.seconds;
    result.milliseconds = time_difference.milliseconds;
    result.microseconds = time_difference.microseconds;
    result.nanoseconds = time_difference.nanoseconds;

    Maybe<bool> maybe_time_difference = BalanceDuration(
        isolate, &(result.days), &(result.hours), &(result.minutes),
        &(result.seconds), &(result.milliseconds), &(result.microseconds),
        &(result.nanoseconds), largest_unit);
    MAYBE_RETURN(maybe_time_difference, Nothing<DurationRecord>());
  }
  // 8. Let date1 be ? CreateTemporalDate(balanceResult.[[Year]],
  // balanceResult.[[Month]], balanceResult.[[Day]], calendar).
  Handle<JSTemporalPlainDate> date1;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, date1,
      CreateTemporalDate(isolate, balanced_year, balanced_month, balanced_day,
                         calendar),
      Nothing<DurationRecord>());
  // 9. Let date2 be ? CreateTemporalDate(y2, mon2, d2, calendar).
  Handle<JSTemporalPlainDate> date2;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, date2, CreateTemporalDate(isolate, y2, mon2, d2, calendar),
      Nothing<DurationRecord>());
  // 10. Let dateLargestUnit be ! LargerOfTwoTemporalUnits("day", largestUnit).
  Unit date_largest_unit =
      LargerOfTwoTemporalUnits(isolate, Unit::kDay, largest_unit);
  // 11. Let untilOptions be ? MergeLargestUnitOption(options, dateLargestUnit).
  Handle<JSObject> until_options;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, until_options,
      MergeLargestUnitOption(isolate, options, date_largest_unit),
      Nothing<DurationRecord>());
  // 12. Let dateDifference be ? CalendarDateUntil(calendar, date1, date2,
  // untilOptions).
  Handle<JSTemporalDuration> date_difference;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, date_difference,
      CalendarDateUntil(isolate, calendar, date1, date2, until_options),
      Nothing<DurationRecord>());
  // 13. Let balanceResult be ? BalanceDuration(dateDifference.[[Days]],
  // timeDifference.[[Hours]], timeDifference.[[Minutes]],
  // timeDifference.[[Seconds]], timeDifference.[[Milliseconds]],
  // timeDifference.[[Microseconds]], timeDifference.[[Nanoseconds]],
  // largestUnit).
  result.days = date_difference->days().Number();
  Maybe<bool> maybe_balance_result = BalanceDuration(
      isolate, &(result.days), &(result.hours), &(result.minutes),
      &(result.seconds), &(result.milliseconds), &(result.microseconds),
      &(result.nanoseconds), largest_unit);
  MAYBE_RETURN(maybe_balance_result, Nothing<DurationRecord>());
  // 14. Return the Record { [[Years]]: dateDifference.[[Years]], [[Months]]:
  // dateDifference.[[Months]], [[Weeks]]: dateDifference.[[Weeks]], [[Days]]:
  // balanceResult.[[Days]], [[Hours]]: balanceResult.[[Hours]], [[Minutes]]:
  // balanceResult.[[Minutes]], [[Seconds]]: balanceResult.[[Seconds]],
  // [[Milliseconds]]: balanceResult.[[Milliseconds]], [[Microseconds]]:
  // balanceResult.[[Microseconds]], [[Nanoseconds]]:
  // balanceResult.[[Nanoseconds]] }.
  result.years = date_difference->years().Number();
  result.months = date_difference->months().Number();
  result.weeks = date_difference->weeks().Number();
  return Just(result);
}

// #sec-temporal-addinstant
MaybeHandle<BigInt> AddInstant(Isolate* isolate,
                               Handle<BigInt> epoch_nanoseconds, int32_t hours,
                               int32_t minutes, int32_t seconds,
                               int32_t milliseconds, int32_t microseconds,
                               int32_t nanoseconds) {
  TEMPORAL_ENTER_FUNC

  // 1. Assert: hours, minutes, seconds, milliseconds, microseconds, and
  // nanoseconds are integer Number values.
  // 2. Let result be epochNanoseconds + ℤ(nanoseconds) +
  // ℤ(microseconds) × 1000ℤ + ℤ(milliseconds) × 106ℤ + ℤ(seconds) × 109ℤ +
  // ℤ(minutes) × 60ℤ × 109ℤ + ℤ(hours) × 3600ℤ × 109ℤ.
  Handle<BigInt> result;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, result,
      BigInt::Add(isolate, epoch_nanoseconds,
                  BigInt::FromInt64(isolate, nanoseconds)),
      BigInt);
  Handle<BigInt> temp;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, temp,
      BigInt::Multiply(isolate, BigInt::FromInt64(isolate, microseconds),
                       BigInt::FromInt64(isolate, 1000)),
      BigInt);
  ASSIGN_RETURN_ON_EXCEPTION(isolate, result,
                             BigInt::Add(isolate, result, temp), BigInt);

  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, temp,
      BigInt::Multiply(isolate, BigInt::FromInt64(isolate, milliseconds),
                       BigInt::FromInt64(isolate, 1000000)),
      BigInt);
  ASSIGN_RETURN_ON_EXCEPTION(isolate, result,
                             BigInt::Add(isolate, result, temp), BigInt);

  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, temp,
      BigInt::Multiply(isolate, BigInt::FromInt64(isolate, seconds),
                       BigInt::FromInt64(isolate, 1000000000)),
      BigInt);
  ASSIGN_RETURN_ON_EXCEPTION(isolate, result,
                             BigInt::Add(isolate, result, temp), BigInt);

  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, temp,
      BigInt::Multiply(isolate, BigInt::FromInt64(isolate, minutes),
                       BigInt::FromInt64(isolate, 1000000000)),
      BigInt);
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, temp,
      BigInt::Multiply(isolate, temp, BigInt::FromInt64(isolate, 60)), BigInt);
  ASSIGN_RETURN_ON_EXCEPTION(isolate, result,
                             BigInt::Add(isolate, result, temp), BigInt);

  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, temp,
      BigInt::Multiply(isolate, BigInt::FromInt64(isolate, hours),
                       BigInt::FromInt64(isolate, 1000000000)),
      BigInt);
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, temp,
      BigInt::Multiply(isolate, temp, BigInt::FromInt64(isolate, 3600)),
      BigInt);
  ASSIGN_RETURN_ON_EXCEPTION(isolate, result,
                             BigInt::Add(isolate, result, temp), BigInt);

  // 3. If ! IsValidEpochNanoseconds(result) is false, throw a RangeError
  // exception.
  if (!IsValidEpochNanoseconds(isolate, result)) {
    THROW_NEW_ERROR(isolate, NEW_TEMPORAL_INVALD_ARG_RANGE_ERROR(), BigInt);
  }
  // 4. Return result.
  return result;
}

// #sec-temporal-isvalidepochnanoseconds
bool IsValidEpochNanoseconds(Isolate* isolate,
                             Handle<BigInt> epoch_nanoseconds) {
  TEMPORAL_ENTER_FUNC

  // 1. Assert: Type(epochNanoseconds) is BigInt.
  // 2. If epochNanoseconds < −86400ℤ × 1017ℤ or epochNanoseconds > 86400ℤ ×
  // 1017ℤ, then a. Return false.
  // 3. Return true.
  Handle<BigInt> upper_bound =
      BigInt::Multiply(
          isolate, BigInt::FromUint64(isolate, 86400),
          BigInt::Exponentiate(isolate, BigInt::FromUint64(isolate, 10),
                               BigInt::FromUint64(isolate, 17))
              .ToHandleChecked())
          .ToHandleChecked();
  Handle<BigInt> lower_bound = BigInt::UnaryMinus(isolate, upper_bound);
  return !(BigInt::CompareToBigInt(epoch_nanoseconds, lower_bound) ==
               ComparisonResult::kLessThan ||
           BigInt::CompareToBigInt(epoch_nanoseconds, upper_bound) ==
               ComparisonResult::kGreaterThan);
}

MaybeHandle<BigInt> RoundTemporalInstant(Isolate* isolate, Handle<BigInt> ns,
                                         double increment, Unit unit,
                                         RoundingMode rounding_mode) {
  TEMPORAL_ENTER_FUNC

  double factor = increment;
  switch (unit) {
    case Unit::kHour:
      factor *= 3600000000000;
      break;
    case Unit::kMinute:
      factor *= 60000000000;
      break;
    case Unit::kSecond:
      factor *= 1000000000;
      break;
    case Unit::kMillisecond:
      factor *= 1000000;
      break;
    case Unit::kMicrosecond:
      factor *= 1000;
      break;
    case Unit::kNanosecond:
      break;
    default:
      UNREACHABLE();
  }
  return RoundNumberToIncrement(isolate, ns, factor, rounding_mode);
}

// #sec-temporal-calculateoffsetshift
Maybe<int64_t> CalculateOffsetShift(Isolate* isolate,
                                    Handle<Object> relative_to_obj,
                                    const DurationRecord& dur) {
  TEMPORAL_ENTER_FUNC

  // 1. If Type(relativeTo) is not Object or relativeTo does not have an
  // [[InitializedTemporalZonedDateTime]] internal slot, return 0.
  if (!relative_to_obj->IsJSTemporalZonedDateTime()) {
    int64_t zero = 0;
    return Just(zero);
  }
  Handle<JSTemporalZonedDateTime> relative_to =
      Handle<JSTemporalZonedDateTime>::cast(relative_to_obj);
  // 2. Let instant be ! CreateTemporalInstant(relativeTo.[[Nanoseconds]]).
  Handle<BigInt> relative_to_ns =
      Handle<BigInt>(relative_to->nanoseconds(), isolate);
  Handle<JSTemporalInstant> instant;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, instant, CreateTemporalInstant(isolate, relative_to_ns),
      Nothing<int64_t>());
  // 3. Let offsetBefore be ? GetOffsetNanosecondsFor(relativeTo.[[TimeZone]],
  // instant).
  Handle<JSReceiver> time_zone =
      Handle<JSReceiver>(relative_to->time_zone(), isolate);
  Maybe<int64_t> maybe_offset_before =
      GetOffsetNanosecondsFor(isolate, time_zone, instant);
  MAYBE_RETURN(maybe_offset_before, Nothing<int64_t>());
  // 4. Let after be ? AddZonedDateTime(relativeTo.[[Nanoseconds]],
  // relativeTo.[[TimeZone]], relativeTo.[[Calendar]], y, mon, w, d, h, min, s,
  // ms, mus, ns).
  Handle<JSReceiver> calendar =
      Handle<JSReceiver>(relative_to->calendar(), isolate);
  Handle<BigInt> after;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, after,
      AddZonedDateTime(isolate, relative_to_ns, time_zone, calendar, dur),
      Nothing<int64_t>());
  // 5. Let instantAfter be ! CreateTemporalInstant(after).
  Handle<JSTemporalInstant> instant_after;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(isolate, instant_after,
                                   CreateTemporalInstant(isolate, after),
                                   Nothing<int64_t>());
  // 6. Let offsetAfter be ? GetOffsetNanosecondsFor(relativeTo.[[TimeZone]],
  // instantAfter).
  Maybe<int64_t> maybe_offset_after =
      GetOffsetNanosecondsFor(isolate, time_zone, instant_after);
  MAYBE_RETURN(maybe_offset_after, Nothing<int64_t>());
  // 7. Return offsetAfter − offsetBefore.
  return Just(maybe_offset_after.FromJust() - maybe_offset_before.FromJust());
}

// #sec-temporal-unbalancedurationrelative
Maybe<bool> BalanceDurationRelative(Isolate* isolate, double* years,
                                    double* months, double* weeks, double* days,
                                    Unit largest_unit,
                                    Handle<Object> relative_to_obj,
                                    const char* method) {
  TEMPORAL_ENTER_FUNC

  Factory* factory = isolate->factory();
  // 1. If largestUnit is not one of "year", "month", or "week", or years,
  // months, weeks, and days are all 0, then
  if ((largest_unit != Unit::kYear && largest_unit != Unit::kMonth &&
       largest_unit != Unit::kWeek) ||
      (*years == 0 && *months == 0 && *weeks == 0 && *days == 0)) {
    // a. Return the Record { [[Years]]: years, [[Months]]: months, [[Weeks]]:
    // weeks, [[Days]]: days }.
    return Just(true);
  }

  // 2. Let sign be ! DurationSign(years, months, weeks, days, 0, 0, 0, 0, 0,
  // 0).
  int32_t sign =
      DurationSign(isolate, {*years, *months, *weeks, *days, 0, 0, 0, 0, 0, 0});

  // 3. Assert: sign ≠ 0.
  CHECK_NE(sign, 0);

  // 4. Let oneYear be ! CreateTemporalDuration(sign, 0, 0, 0, 0, 0, 0, 0, 0,
  // 0).
  Handle<JSTemporalDuration> one_year;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, one_year,
      CreateTemporalDuration(isolate, sign, 0, 0, 0, 0, 0, 0, 0, 0, 0),
      Nothing<bool>());

  // 5. Let oneMonth be ! CreateTemporalDuration(0, sign, 0, 0, 0, 0, 0, 0, 0,
  // 0).
  Handle<JSTemporalDuration> one_month;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, one_month,
      CreateTemporalDuration(isolate, 0, sign, 0, 0, 0, 0, 0, 0, 0, 0),
      Nothing<bool>());

  // 6. Let oneWeek be ! CreateTemporalDuration(0, 0, sign, 0, 0, 0, 0, 0, 0,
  // 0).
  Handle<JSTemporalDuration> one_week;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, one_week,
      CreateTemporalDuration(isolate, 0, 0, sign, 0, 0, 0, 0, 0, 0, 0),
      Nothing<bool>());

  // 7. Set relativeTo to ? ToTemporalDateTime(relativeTo).
  Handle<JSTemporalPlainDateTime> relative_to;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, relative_to,
      ToTemporalDateTime(isolate, relative_to_obj, method), Nothing<bool>());

  // 8. Let calendar be relativeTo.[[Calendar]].
  Handle<JSReceiver> calendar =
      Handle<JSReceiver>(relative_to->calendar(), isolate);

  double move_result_days;
  Handle<JSTemporalPlainDateTime> move_result;
  // 9. If largestUnit is "year", then
  if (largest_unit == Unit::kYear) {
    // a. Let moveResult be ? MoveRelativeDate(calendar, relativeTo, oneYear).
    CHECK(relative_to->IsJSTemporalPlainDateTime());
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(
        isolate, move_result,
        MoveRelativeDate(isolate, calendar,
                         Handle<JSTemporalPlainDateTime>::cast(relative_to),
                         one_year, &move_result_days, method),
        Nothing<bool>());

    // b. Set relativeTo to moveResult.[[RelativeTo]].
    relative_to = move_result;

    // c. Let oneYearDays be moveResult.[[Days]].
    double one_year_days = move_result_days;

    // d. Repeat, while abs(days) ≥ abs(oneYearDays),
    while (abs(*days) >= abs(one_year_days)) {
      // i. Set days to days − oneYearDays.
      *days -= one_year_days;

      // ii. Set years to years + sign.
      *years += sign;

      // iii. Set moveResult to ? MoveRelativeDate(calendar, relativeTo,
      // oneYear).
      CHECK(relative_to->IsJSTemporalPlainDateTime());
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, move_result,
          MoveRelativeDate(isolate, calendar,
                           Handle<JSTemporalPlainDateTime>::cast(relative_to),
                           one_year, &move_result_days, method),
          Nothing<bool>());

      // iv. Set relativeTo to moveResult.[[RelativeTo]].
      relative_to = move_result;

      // v. Set oneYearDays to moveResult.[[Days]].
      one_year_days = move_result_days;
    }
    // e. Let moveResult be ? MoveRelativeDate(calendar, relativeTo, oneMonth).
    CHECK(relative_to->IsJSTemporalPlainDateTime());
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(
        isolate, move_result,
        MoveRelativeDate(isolate, calendar,
                         Handle<JSTemporalPlainDateTime>::cast(relative_to),
                         one_month, &move_result_days, method),
        Nothing<bool>());

    // f. Set relativeTo to moveResult.[[RelativeTo]].
    relative_to = move_result;

    // g. Let oneMonthDays be moveResult.[[Days]].
    double one_month_days = move_result_days;

    // h. Repeat, while abs(days) ≥ abs(oneMonthDays),
    while (abs(*days) >= abs(one_month_days)) {
      // i. Set days to days − oneMonthDays.
      *days -= one_month_days;

      // ii. Set months to months + sign.
      *months += sign;

      // iii. Set moveResult to ? MoveRelativeDate(calendar, relativeTo,
      // oneMonth).
      CHECK(relative_to->IsJSTemporalPlainDateTime());
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, move_result,
          MoveRelativeDate(isolate, calendar,
                           Handle<JSTemporalPlainDateTime>::cast(relative_to),
                           one_month, &move_result_days, method),
          Nothing<bool>());

      // iv. Set relativeTo to moveResult.[[RelativeTo]].
      relative_to = move_result;

      // v. Set oneMonthDays to moveResult.[[Days]].
      one_month_days = move_result_days;
    }

    // i. Let dateAdd be ? GetMethod(calendar, "dateAdd").
    Handle<Object> date_add;
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(
        isolate, date_add,
        Object::GetMethod(calendar, factory->dateAdd_string()),
        Nothing<bool>());

    // j. Let addOptions be ! OrdinaryObjectCreate(null).
    Handle<JSObject> add_options = factory->NewJSObjectWithNullProto();

    // k. Let newRelativeTo be ? CalendarDateAdd(calendar, relativeTo, oneYear,
    // addOptions, dateAdd).
    Handle<JSTemporalPlainDate> new_relative_to;
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(
        isolate, new_relative_to,
        CalendarDateAdd(isolate, calendar, relative_to, one_year, add_options,
                        date_add),
        Nothing<bool>());

    // l. Let dateUntil be ? GetMethod(calendar, "dateUntil").
    Handle<Object> date_until;
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(
        isolate, date_until,
        Object::GetMethod(calendar, factory->dateUntil_string()),
        Nothing<bool>());

    // m. Let untilOptions be ! OrdinaryObjectCreate(null).
    Handle<JSObject> until_options = factory->NewJSObjectWithNullProto();

    // n. Perform ! CreateDataPropertyOrThrow(untilOptions, "largestUnit",
    // "month").
    CHECK(JSReceiver::CreateDataProperty(
              isolate, until_options, factory->largestUnit_string(),
              factory->month_string(), Just(kThrowOnError))
              .FromJust());

    // o. Let untilResult be ? CalendarDateUntil(calendar, relativeTo,
    // newRelativeTo, untilOptions, dateUntil).
    Handle<JSTemporalDuration> until_result;
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(
        isolate, until_result,
        CalendarDateUntil(isolate, calendar, relative_to, new_relative_to,
                          until_options, date_until),
        Nothing<bool>());

    // p. Let oneYearMonths be untilResult.[[Months]].
    double one_year_months = until_result->months().Number();

    // Because relative_to is PlainDateTime and new_relative_to is PlainDate
    // We use a relative_to_obj to hold it.
    relative_to_obj = relative_to;
    // q. Repeat, while abs(months) ≥ abs(oneYearMonths),
    while (abs(*months) >= abs(one_year_months)) {
      // i. Set months to months − oneYearMonths.
      *months -= one_year_months;

      // ii. Set years to years + sign.
      *years += sign;

      // iii. Set relativeTo to newRelativeTo.
      relative_to_obj = new_relative_to;
      // iv. Let addOptions be ! OrdinaryObjectCreate(null).
      add_options = factory->NewJSObjectWithNullProto();
      // v. Set newRelativeTo to ? CalendarDateAdd(calendar, relativeTo,
      // oneYear, addOptions, dateAdd).
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, new_relative_to,
          CalendarDateAdd(isolate, calendar, relative_to_obj, one_year,
                          add_options, date_add),
          Nothing<bool>());
      // vi. Let untilOptions be ! OrdinaryObjectCreate(null).
      until_options = factory->NewJSObjectWithNullProto();
      // vii. Perform ! CreateDataPropertyOrThrow(untilOptions, "largestUnit",
      // "month").
      CHECK(JSReceiver::CreateDataProperty(
                isolate, until_options, factory->largestUnit_string(),
                factory->month_string(), Just(kThrowOnError))
                .FromJust());
      // viii. Set untilResult to ? CalendarDateUntil(calendar, relativeTo,
      // newRelativeTo, untilOptions, dateUntil).
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, until_result,
          CalendarDateUntil(isolate, calendar, relative_to_obj, new_relative_to,
                            until_options, date_until),
          Nothing<bool>());

      // ix. Set oneYearMonths to untilResult.[[Months]].
      one_year_months = until_result->months().Number();
    }
    // 10. Else if largestUnit is "month", then
  } else if (largest_unit == Unit::kMonth) {
    // a. Let moveResult be ? MoveRelativeDate(calendar, relativeTo, oneMonth).
    CHECK(relative_to->IsJSTemporalPlainDateTime());
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(
        isolate, move_result,
        MoveRelativeDate(isolate, calendar,
                         Handle<JSTemporalPlainDateTime>::cast(relative_to),
                         one_month, &move_result_days, method),
        Nothing<bool>());

    // b. Set relativeTo to moveResult.[[RelativeTo]].
    relative_to = move_result;

    // c. Let oneMonthDays be moveResult.[[Days]].
    double one_month_days = move_result_days;

    // d. Repeat, while abs(days) ≥ abs(oneMonthDays),
    while (abs(*days) >= abs(one_month_days)) {
      // i. Set days to days − oneMonthDays.
      *days -= one_month_days;

      // ii. Set months to months + sign.
      *months += sign;

      // iii. Set moveResult to ? MoveRelativeDate(calendar, relativeTo,
      // oneMonth).
      CHECK(relative_to->IsJSTemporalPlainDateTime());
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, move_result,
          MoveRelativeDate(isolate, calendar,
                           Handle<JSTemporalPlainDateTime>::cast(relative_to),
                           one_month, &move_result_days, method),
          Nothing<bool>());

      // iv. Set relativeTo to moveResult.[[RelativeTo]].
      relative_to = move_result;

      // v. Set oneMonthDays to moveResult.[[Days]].
      one_month_days = move_result_days;
    }
    // 11. Else,
  } else {
    // a. Assert: largestUnit is "week".
    CHECK_EQ(largest_unit, Unit::kWeek);
    // b. Let moveResult be ? MoveRelativeDate(calendar, relativeTo, oneWeek).
    CHECK(relative_to->IsJSTemporalPlainDateTime());
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(
        isolate, move_result,
        MoveRelativeDate(isolate, calendar,
                         Handle<JSTemporalPlainDateTime>::cast(relative_to),
                         one_week, &move_result_days, method),
        Nothing<bool>());

    // c. Set relativeTo to moveResult.[[RelativeTo]].
    relative_to = move_result;

    // d. Let oneWeekDays be moveResult.[[Days]].
    double one_week_days = move_result_days;

    // e. Repeat, while abs(days) ≥ abs(oneWeekDays),
    while (abs(*days) >= abs(one_week_days)) {
      // i. Set days to days − oneWeekDays.
      *days -= one_week_days;

      // ii. Set weeks to weeks + sign.
      *weeks += sign;

      // iii. Set moveResult to ? MoveRelativeDate(calendar, relativeTo,
      // oneWeek).
      CHECK(relative_to->IsJSTemporalPlainDateTime());
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, move_result,
          MoveRelativeDate(isolate, calendar,
                           Handle<JSTemporalPlainDateTime>::cast(relative_to),
                           one_week, &move_result_days, method),
          Nothing<bool>());

      // iv. Set relativeTo to moveResult.[[RelativeTo]].
      relative_to = move_result;

      // v. Set oneWeekDays to moveResult.[[Days]].
      one_week_days = move_result_days;
    }
  }
  // 12. Return the Record { [[Years]]: years, [[Months]]: months, [[Weeks]]:
  // weeks, [[Days]]: days }.
  return Just(true);
}

// #sec-temporal-unbalancedurationrelative
Maybe<bool> UnbalanceDurationRelative(Isolate* isolate, double* years,
                                      double* months, double* weeks,
                                      double* days, Unit largest_unit,
                                      Handle<Object> relative_to,
                                      const char* method) {
  TEMPORAL_ENTER_FUNC

  Factory* factory = isolate->factory();
  // 1. If relativeTo is not present, set relativeTo to undefined.

  // 2. If largestUnit is "year", or years, months, weeks, and days are all 0,
  // then
  if (largest_unit == Unit::kYear ||
      ((*years == 0) && (*months == 0) && (*weeks == 0) && (*days == 0))) {
    // a. Return the new Record { [[Years]]: years, [[Months]]: months,
    // [[Weeks]]: weeks, [[Days]]: days }.
    return Just(true);
  }
  // 3. Let sign be ! DurationSign(years, months, weeks, days, 0, 0, 0, 0, 0,
  // 0).
  int32_t sign =
      DurationSign(isolate, {*years, *months, *weeks, *days, 0, 0, 0, 0, 0, 0});
  // 4. Assert: sign ≠ 0.
  CHECK_NE(sign, 0);
  // 5. Let oneYear be ! CreateTemporalDuration(sign, 0, 0, 0, 0, 0, 0, 0, 0,
  // 0).
  Handle<JSTemporalDuration> one_year;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, one_year,
      CreateTemporalDuration(isolate, sign, 0, 0, 0, 0, 0, 0, 0, 0, 0),
      Nothing<bool>());
  // 6. Let oneMonth be ! CreateTemporalDuration(0, sign, 0, 0, 0, 0, 0, 0, 0,
  // 0).
  Handle<JSTemporalDuration> one_month;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, one_month,
      CreateTemporalDuration(isolate, 0, sign, 0, 0, 0, 0, 0, 0, 0, 0),
      Nothing<bool>());
  // 7. Let oneWeek be ! CreateTemporalDuration(0, 0, sign, 0, 0, 0, 0, 0, 0,
  // 0).
  Handle<JSTemporalDuration> one_week;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, one_week,
      CreateTemporalDuration(isolate, 0, 0, sign, 0, 0, 0, 0, 0, 0, 0),
      Nothing<bool>());
  // 8. If relativeTo is not undefined, then
  Handle<Object> calendar_obj;
  if (!relative_to->IsUndefined()) {
    // a. Set relativeTo to ? ToTemporalDateTime(relativeTo).
    Handle<JSTemporalPlainDateTime> date_time;
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(
        isolate, date_time, ToTemporalDateTime(isolate, relative_to, method),
        Nothing<bool>());
    relative_to = date_time;
    // b. Let calendar be relativeTo.[[Calendar]].
    calendar_obj = Handle<Object>(date_time->calendar(), isolate);
    // 9. Else,
  } else {
    // a. Let calendar be undefined.
    calendar_obj = factory->undefined_value();
  }
  // 10. If largestUnit is "month", then
  if (largest_unit == Unit::kMonth) {
    // a. If calendar is undefined, then
    if (calendar_obj->IsUndefined()) {
      // i. Throw a RangeError exception.
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate, NEW_TEMPORAL_INVALD_ARG_RANGE_ERROR(), Nothing<bool>());
    }
    CHECK(calendar_obj->IsJSReceiver());
    Handle<JSReceiver> calendar = Handle<JSReceiver>::cast(calendar_obj);
    // b. Let dateAdd be ? GetMethod(calendar, "dateAdd").
    Handle<Object> date_add;
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(
        isolate, date_add,
        Object::GetMethod(calendar, factory->dateAdd_string()),
        Nothing<bool>());
    // c. Let dateUntil be ? GetMethod(calendar, "dateUntil").
    Handle<Object> date_until;
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(
        isolate, date_until,
        Object::GetMethod(calendar, factory->dateUntil_string()),
        Nothing<bool>());
    // d. Repeat, while years ≠ 0,
    while (*years != 0) {
      // i. Let addOptions be ! OrdinaryObjectCreate(null).
      Handle<JSObject> add_options = factory->NewJSObjectWithNullProto();
      // ii. Let newRelativeTo be ? CalendarDateAdd(calendar, relativeTo,
      // oneYear, addOptions, dateAdd).
      Handle<JSTemporalPlainDate> new_relative_to;
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, new_relative_to,
          CalendarDateAdd(isolate, calendar, relative_to, one_year, add_options,
                          date_add),
          Nothing<bool>());
      // iii. Let untilOptions be ! OrdinaryObjectCreate(null).
      Handle<JSObject> until_options = factory->NewJSObjectWithNullProto();
      // iv. Perform ! CreateDataPropertyOrThrow(untilOptions, "largestUnit",
      // "month").
      CHECK(JSReceiver::CreateDataProperty(
                isolate, until_options, factory->largestUnit_string(),
                factory->month_string(), Just(kThrowOnError))
                .FromJust());
      // v. Let untilResult be ? CalendarDateUntil(calendar, relativeTo,
      // newRelativeTo, untilOptions, dateUntil).
      Handle<JSTemporalDuration> until_result;
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, until_result,
          CalendarDateUntil(isolate, calendar, relative_to, new_relative_to,
                            until_options, date_until),
          Nothing<bool>());
      // vi. Let oneYearMonths be untilResult.[[Months]].
      double one_year_months = until_result->months().Number();

      // vii. Set relativeTo to newRelativeTo.
      relative_to = new_relative_to;

      // viii. Set years to years − sign.
      *years -= sign;

      // ix. Set months to months + oneYearMonths.
      *months += one_year_months;
    }
    // 11. Else if largestUnit is "week", then
  } else if (largest_unit == Unit::kWeek) {
    // a. If calendar is undefined, then
    if (calendar_obj->IsUndefined()) {
      // i. Throw a RangeError exception.
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate, NEW_TEMPORAL_INVALD_ARG_RANGE_ERROR(), Nothing<bool>());
    }
    CHECK(calendar_obj->IsJSReceiver());
    Handle<JSReceiver> calendar = Handle<JSReceiver>::cast(calendar_obj);
    double move_result_days;
    Handle<JSTemporalPlainDateTime> move_result;
    // b. Repeat, while years ≠ 0,
    while (*years != 0) {
      // i. Let moveResult be ? MoveRelativeDate(calendar, relativeTo, oneYear).
      CHECK(relative_to->IsJSTemporalPlainDateTime());
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, move_result,
          MoveRelativeDate(isolate, calendar,
                           Handle<JSTemporalPlainDateTime>::cast(relative_to),
                           one_year, &move_result_days, method),
          Nothing<bool>());
      // ii. Set relativeTo to moveResult.[[RelativeTo]].
      relative_to = move_result;
      // iii. Let oneYearDays be moveResult.[[Days]].

      // iv. Set years to years − sign.
      *years -= sign;
      // v. Set days to days + oneYearDays.
      *days += move_result_days;
    }
    // c. Repeat, while months ≠ 0,
    while (*months != 0) {
      // i. Let moveResult be ? MoveRelativeDate(calendar, relativeTo,
      // oneMonth).
      CHECK(relative_to->IsJSTemporalPlainDateTime());
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, move_result,
          MoveRelativeDate(isolate, calendar,
                           Handle<JSTemporalPlainDateTime>::cast(relative_to),
                           one_month, &move_result_days, method),
          Nothing<bool>());
      // ii. Set relativeTo to moveResult.[[RelativeTo]].
      relative_to = move_result;
      // iii. Let oneMonthDays be moveResult.[[Days]].

      // iv. Set months to months − sign.
      *months -= sign;
      // v. Set days to days + oneMonthDays.
      *days += move_result_days;
    }
    // 12. Else,
  } else {
    // a. If any of years, months, and weeks are not zero, then
    // I believe this is checking on weeks not days.
    // See https://github.com/tc39/proposal-temporal/pull/1728
    if ((*years != 0) || (*months != 0) || (*weeks != 0)) {
      // i. If calendar is undefined, then
      if (calendar_obj->IsUndefined()) {
        // i. Throw a RangeError exception.
        THROW_NEW_ERROR_RETURN_VALUE(
            isolate, NEW_TEMPORAL_INVALD_ARG_RANGE_ERROR(), Nothing<bool>());
      }
      CHECK(calendar_obj->IsJSReceiver());
      Handle<JSReceiver> calendar = Handle<JSReceiver>::cast(calendar_obj);
      double move_result_days;
      Handle<JSTemporalPlainDateTime> move_result;
      // ii. Repeat, while years ≠ 0,
      while (*years != 0) {
        // 1. Let moveResult be ? MoveRelativeDate(calendar, relativeTo,
        // oneYear).
        CHECK(relative_to->IsJSTemporalPlainDateTime());
        ASSIGN_RETURN_ON_EXCEPTION_VALUE(
            isolate, move_result,
            MoveRelativeDate(isolate, calendar,
                             Handle<JSTemporalPlainDateTime>::cast(relative_to),
                             one_year, &move_result_days, method),
            Nothing<bool>());
        // 2. Set relativeTo to moveResult.[[RelativeTo]].
        relative_to = move_result;
        // 3. Let oneYearDays be moveResult.[[Days]].

        // 4. Set years to years − sign.
        *years -= sign;
        // 5. Set days to days + oneYearDays.
        *days += move_result_days;
      }
      // iii. Repeat, while months ≠ 0,
      while (*months != 0) {
        // 1. Let moveResult be ? MoveRelativeDate(calendar, relativeTo,
        // oneMonth).
        CHECK(relative_to->IsJSTemporalPlainDateTime());
        ASSIGN_RETURN_ON_EXCEPTION_VALUE(
            isolate, move_result,
            MoveRelativeDate(isolate, calendar,
                             Handle<JSTemporalPlainDateTime>::cast(relative_to),
                             one_month, &move_result_days, method),
            Nothing<bool>());
        // 2. Set relativeTo to moveResult.[[RelativeTo]].
        relative_to = move_result;
        // 3. Let oneMonthDays be moveResult.[[Days]].

        // 4. Set months to months − sign.
        *months -= sign;
        // 5. Set days to days + oneMonthDays.
        *days += move_result_days;
      }
      // iv. Repeat, while weeks ≠ 0,
      while (*weeks != 0) {
        // 1. Let moveResult be ? MoveRelativeDate(calendar, relativeTo,
        // oneWeek).
        CHECK(relative_to->IsJSTemporalPlainDateTime());
        ASSIGN_RETURN_ON_EXCEPTION_VALUE(
            isolate, move_result,
            MoveRelativeDate(isolate, calendar,
                             Handle<JSTemporalPlainDateTime>::cast(relative_to),
                             one_week, &move_result_days, method),
            Nothing<bool>());
        // 2. Set relativeTo to moveResult.[[RelativeTo]].
        relative_to = move_result;
        // 3. Let oneWeekDays be moveResult.[[Days]].

        // 4. Set weeks to weeks − sign.
        *weeks -= sign;
        // 5. Set days to days + oneWeekDays.
        *days += move_result_days;
      }
    }
  }
  // 13. Return the new Record { [[Years]]: years, [[Months]]: months,
  // [[Weeks]]: weeks, [[Days]]: days }.
  return Just(true);
}

// #sec-temporal-roundduration
Maybe<DurationRecord> RoundDuration(Isolate* isolate, const DurationRecord& dur,
                                    double increment, Unit unit,
                                    RoundingMode rounding_mode,
                                    double* remainder, const char* method) {
  TEMPORAL_ENTER_FUNC

  // 1. If relativeTo is not present, set relativeTo to undefined.
  return RoundDuration(isolate, dur, increment, unit, rounding_mode,
                       isolate->factory()->undefined_value(), remainder,
                       method);
}

DateTimeRecordCommon RoundTime(Isolate* isolate, int32_t hour, int32_t minute,
                               int32_t second, int32_t millisecond,
                               int32_t microsecond, int32_t nanosecond,
                               double increment, Unit unit,
                               RoundingMode rounding_mode,
                               double day_length_ns) {
  TEMPORAL_ENTER_FUNC

  // 1. Assert: hour, minute, second, millisecond, microsecond, nanosecond, and
  // increment are integers.
  // 2. Let fractionalSecond be nanosecond × 10−9 + microsecond × 10−6 +
  // millisecond × 10−3 + second.
  double fractional_second = nanosecond / 100000000.0 +
                             microsecond / 1000000.0 + millisecond / 1000.0 +
                             second;
  double quantity;
  switch (unit) {
    // 3. If unit is "day", then
    case Unit::kDay:
      // a. If dayLengthNs is not present, set it to 8.64 × 1013.
      // b. Let quantity be (((((hour × 60 + minute) × 60 + second) × 1000 +
      // millisecond) × 1000 + microsecond) × 1000 + nanosecond) / dayLengthNs.
      quantity =
          (((((hour * 60.0 + minute) * 60.0 + second) * 1000.0 + millisecond) *
                1000.0 +
            microsecond) *
               1000.0 +
           nanosecond) /
          day_length_ns;
      break;
    // 4. Else if unit is "hour", then
    case Unit::kHour:
      // a. Let quantity be (fractionalSecond / 60 + minute) / 60 + hour.
      quantity = (fractional_second / 60.0 + minute) / 60.0 + hour;
      break;
    // 5. Else if unit is "minute", then
    case Unit::kMinute:
      // a. Let quantity be fractionalSecond / 60 + minute.
      quantity = fractional_second / 60.0 + minute;
      break;
    // 6. Else if unit is "second", then
    case Unit::kSecond:
      // a. Let quantity be fractionalSecond.
      quantity = fractional_second;
      break;
    // 7. Else if unit is "millisecond", then
    case Unit::kMillisecond:
      // a. Let quantity be nanosecond × 10−6 + microsecond × 10−3 +
      // millisecond.
      quantity = nanosecond / 1000000.0 + microsecond / 1000.0 + millisecond;
      break;
    // 8. Else if unit is "microsecond", then
    case Unit::kMicrosecond:
      // a. Let quantity be nanosecond × 10−3 + microsecond.
      quantity = nanosecond / 1000.0 + microsecond;
      break;
    // 9. Else,
    default:
      // a. Assert: unit is "nanosecond".
      CHECK_EQ(unit, Unit::kNanosecond);
      // b. Let quantity be nanosecond.
      quantity = nanosecond;
      break;
  }
  // 10. Let result be ! RoundNumberToIncrement(quantity, increment,
  // roundingMode).
  int32_t result =
      RoundNumberToIncrement(isolate, quantity, increment, rounding_mode);

  switch (unit) {
    // 11. If unit is "day", then
    case Unit::kDay:
      // a. Return the Record { [[Days]]: result, [[Hour]]: 0, [[Minute]]: 0,
      // [[Second]]: 0, [[Millisecond]]: 0, [[Microsecond]]: 0, [[Nanosecond]]:
      // 0 }.
      return {0, 0, result, 0, 0, 0, 0, 0, 0};
    // 12. If unit is "hour", then
    case Unit::kHour:
      // a. Return ! BalanceTime(result, 0, 0, 0, 0, 0).
      return BalanceTime(isolate, result, 0, 0, 0, 0, 0);
    // 13. If unit is "minute", then
    case Unit::kMinute:
      // a. Return ! BalanceTime(hour, result, 0, 0, 0, 0).
      return BalanceTime(isolate, hour, result, 0, 0, 0, 0);
    // 14. If unit is "second", then
    case Unit::kSecond:
      // a. Return ! BalanceTime(hour, minute, result, 0, 0, 0).
      return BalanceTime(isolate, hour, minute, result, 0, 0, 0);
    // 15. If unit is "millisecond", then
    case Unit::kMillisecond:
      // a. Return ! BalanceTime(hour, minute, second, result, 0, 0).
      return BalanceTime(isolate, hour, minute, second, result, 0, 0);
    // 16. If unit is "microsecond", then
    case Unit::kMicrosecond:
      // a. Return ! BalanceTime(hour, minute, second, millisecond, result, 0).
      return BalanceTime(isolate, hour, minute, second, millisecond, result, 0);
    default:
      // 17. Assert: unit is "nanosecond".
      CHECK_EQ(unit, Unit::kNanosecond);
      // 18. Return ! BalanceTime(hour, minute, second, millisecond,
      // microsecond, result).
      return BalanceTime(isolate, hour, minute, second, millisecond,
                         microsecond, result);
  }
}

DateTimeRecordCommon RoundTime(Isolate* isolate, int32_t hour, int32_t minute,
                               int32_t second, int32_t millisecond,
                               int32_t microsecond, int32_t nanosecond,
                               double increment, Unit unit,
                               RoundingMode rounding_mode) {
  TEMPORAL_ENTER_FUNC

  // 3-a. If dayLengthNs is not present, set it to 8.64 × 1013.
  return RoundTime(isolate, hour, minute, second, millisecond, microsecond,
                   nanosecond, increment, unit, rounding_mode, 86400000000000);
}

// #sec-temporal-roundisodatetime
DateTimeRecordCommon RoundISODateTime(Isolate* isolate, int32_t year,
                                      int32_t month, int32_t day, int32_t hour,
                                      int32_t minute, int32_t second,
                                      int32_t millisecond, int32_t microsecond,
                                      int32_t nanosecond, double increment,
                                      Unit unit, RoundingMode rounding_mode,
                                      double day_length_ns) {
  TEMPORAL_ENTER_FUNC

  // 3. Let roundedTime be ! RoundTime(hour, minute, second, millisecond,
  // microsecond, nanosecond, increment, unit, roundingMode, dayLength).
  DateTimeRecordCommon ret =
      RoundTime(isolate, hour, minute, second, millisecond, microsecond,
                nanosecond, increment, unit, rounding_mode, day_length_ns);
  // 4. Let balanceResult be ! BalanceISODate(year, month, day +
  // roundedTime.[[Days]]).
  ret.year = year;
  ret.month = month;
  ret.day += day;
  BalanceISODate(isolate, &(ret.year), &(ret.month), &(ret.day));
  // 5. Return the Record { [[Year]]: balanceResult.[[Year]], [[Month]]:
  // balanceResult.[[Month]], [[Day]]: balanceResult.[[Day]], [[Hour]]:
  // roundedTime.[[Hour]], [[Minute]]: roundedTime.[[Minute]], [[Second]]:
  // roundedTime.[[Second]], [[Millisecond]]: roundedTime.[[Millisecond]],
  // [[Microsecond]]: roundedTime.[[Microsecond]], [[Nanosecond]]:
  // roundedTime.[[Nanosecond]] }.
  return ret;
}
DateTimeRecordCommon RoundISODateTime(Isolate* isolate, int32_t year,
                                      int32_t month, int32_t day, int32_t hour,
                                      int32_t minute, int32_t second,
                                      int32_t millisecond, int32_t microsecond,
                                      int32_t nanosecond, double increment,
                                      Unit unit, RoundingMode rounding_mode) {
  TEMPORAL_ENTER_FUNC

  // 2. If dayLength is not present, set dayLength to 8.64 × 1013.
  return RoundISODateTime(isolate, year, month, day, hour, minute, second,
                          millisecond, microsecond, nanosecond, increment, unit,
                          rounding_mode, 86400000000000);
}

// #sec-temporal-moverelativezoneddatetime
MaybeHandle<JSTemporalZonedDateTime> MoveRelativeZonedDateTime(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time,
    double years, double months, double weeks, double days,
    const char* method) {
  TEMPORAL_ENTER_FUNC

  // 1. Let intermediateNs be ? AddZonedDateTime(zonedDateTime.[[Nanoseconds]],
  // zonedDateTime.[[TimeZone]], zonedDateTime.[[Calendar]], years, months,
  // weeks, days, 0, 0, 0, 0, 0, 0).
  Handle<BigInt> intermediate_ns;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, intermediate_ns,
      AddZonedDateTime(
          isolate, Handle<BigInt>(zoned_date_time->nanoseconds(), isolate),
          Handle<JSReceiver>(zoned_date_time->time_zone(), isolate),
          Handle<JSReceiver>(zoned_date_time->calendar(), isolate),
          {years, months, weeks, days, 0, 0, 0, 0, 0, 0}),
      JSTemporalZonedDateTime);
  // 2. Return ! CreateTemporalZonedDateTime(intermediateNs,
  // zonedDateTime.[[TimeZone]], zonedDateTime.[[Calendar]]).
  return CreateTemporalZonedDateTime(
      isolate, intermediate_ns,
      Handle<JSReceiver>(zoned_date_time->time_zone(), isolate),
      Handle<JSReceiver>(zoned_date_time->calendar(), isolate));
}

Maybe<DurationRecord> RoundDuration(Isolate* isolate,
                                    const DurationRecord& duration,
                                    double increment, Unit unit,
                                    RoundingMode rounding_mode,
                                    Handle<Object> relative_to,
                                    double* remainder, const char* method) {
  TEMPORAL_ENTER_FUNC

  Factory* factory = isolate->factory();
  DurationRecord dur = duration;
  // 1. If relativeTo is not present, set relativeTo to undefined.
  // 2. Let years, months, weeks, days, hours, minutes, seconds, milliseconds,
  // microseconds, nanoseconds, and increment each be the mathematical values of
  // themselves.
  // 3. If unit is "year", "month", or "week", and relativeTo is undefined, then
  if ((unit == Unit::kYear || unit == Unit::kMonth || unit == Unit::kWeek) &&
      relative_to->IsUndefined()) {
    // a. Throw a RangeError exception.
    THROW_NEW_ERROR_RETURN_VALUE(isolate, NEW_TEMPORAL_INVALD_ARG_RANGE_ERROR(),
                                 Nothing<DurationRecord>());
  }

  // 4. Let zonedRelativeTo be undefined.
  Handle<Object> zoned_relative_to = isolate->factory()->undefined_value();

  Handle<JSReceiver> calendar;
  // 5. If relativeTo is not undefined, then
  if (!relative_to->IsUndefined()) {
    // a. If relativeTo has an [[InitializedTemporalZonedDateTime]] internal
    // slot, then
    if (relative_to->IsJSTemporalZonedDateTime()) {
      // i. Let instant be ! CreateTemporalInstant(relativeTo.[[Nanoseconds]]).
      Handle<BigInt> relative_to_nanoseconds = Handle<BigInt>(
          Handle<JSTemporalZonedDateTime>::cast(relative_to)->nanoseconds(),
          isolate);
      Handle<JSTemporalInstant> instant;
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, instant,
          CreateTemporalInstant(isolate, relative_to_nanoseconds),
          Nothing<DurationRecord>());
      // ii. Set zonedRelativeTo to relativeTo.
      zoned_relative_to = relative_to;
      // iii. Set relativeTo to ?
      // BuiltinTimeZoneGetPlainDateTimeFor(relativeTo.[[TimeZone]], instant,
      // relativeTo.[[Calendar]]).
      Handle<JSReceiver> relative_to_time_zone = Handle<JSReceiver>(
          Handle<JSTemporalZonedDateTime>::cast(relative_to)->time_zone(),
          isolate);
      Handle<JSReceiver> relative_to_calendar = Handle<JSReceiver>(
          Handle<JSTemporalZonedDateTime>::cast(relative_to)->calendar(),
          isolate);

      Handle<JSTemporalPlainDateTime> created_date_time;
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, created_date_time,
          BuiltinTimeZoneGetPlainDateTimeFor(isolate, relative_to_time_zone,
                                             instant, relative_to_calendar),
          Nothing<DurationRecord>());
      relative_to = created_date_time;
      // b. Else,
    } else {
      // i. Assert: relativeTo has an [[InitializedTemporalDateTime]] internal
      // slot.
      CHECK(relative_to->IsJSTemporalPlainDateTime());
    }
    // c. Let calendar be relativeTo.[[Calendar]].
    CHECK(relative_to->IsJSTemporalPlainDateTime());
    calendar = Handle<JSReceiver>(
        Handle<JSTemporalPlainDateTime>::cast(relative_to)->calendar(),
        isolate);
  }
  double fractional_seconds;
  // 6. If unit is one of "year", "month", "week", or "day", then
  if (unit == Unit::kYear || unit == Unit::kMonth || unit == Unit::kWeek ||
      unit == Unit::kDay) {
    // a. Let nanoseconds be ! TotalDurationNanoseconds(0, hours, minutes,
    // seconds, milliseconds, microseconds, nanoseconds, 0).
    dur.nanoseconds = TotalDurationNanoseconds(
        isolate, 0, dur.hours, dur.minutes, dur.seconds, dur.milliseconds,
        dur.microseconds, dur.nanoseconds, 0);

    // b. Let intermediate be undefined.
    Handle<Object> intermediate = isolate->factory()->undefined_value();

    // c. If zonedRelativeTo is not undefined, then
    if (!zoned_relative_to->IsUndefined()) {
      CHECK(zoned_relative_to->IsJSTemporalZonedDateTime());
      // i. Let intermediate be ? MoveRelativeZonedDateTime(zonedRelativeTo,
      // years, months, weeks, days).
      Handle<JSTemporalZonedDateTime> zoned_date_time;
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, zoned_date_time,
          MoveRelativeZonedDateTime(
              isolate, Handle<JSTemporalZonedDateTime>::cast(zoned_relative_to),
              dur.years, dur.months, dur.weeks, dur.days, method),
          Nothing<DurationRecord>());
      intermediate = zoned_date_time;
    }

    // d. Let result be ? NanosecondsToDays(nanoseconds, intermediate).
    double result_days;
    double result_nanoseconds;
    double result_day_length;
    Maybe<bool> maybe_result =
        NanosecondsToDays(isolate, dur.nanoseconds, intermediate, &result_days,
                          &result_nanoseconds, &result_day_length);
    MAYBE_RETURN(maybe_result, Nothing<DurationRecord>());

    // e. Set days to days + result.[[Days]] + result.[[Nanoseconds]] /
    // result.[[DayLength]].
    dur.days += result_days + result_nanoseconds / result_day_length;

    // f. Set hours, minutes, seconds, milliseconds, microseconds, and
    // nanoseconds to 0.
    dur.hours = dur.minutes = dur.seconds = dur.milliseconds =
        dur.microseconds = dur.nanoseconds = 0;

    // 7. Else,
  } else {
    // a. Let fractionalSeconds be nanoseconds × 10−9 + microseconds × 10−6 +
    // milliseconds × 10−3 + seconds.
    fractional_seconds = dur.nanoseconds / 1000000000.0 +
                         dur.microseconds / 1000000.0 +
                         dur.milliseconds / 1000.0 + dur.seconds;
  }
  // 8. Let remainder be undefined.
  *remainder = 0;

  switch (unit) {
    // 9. If unit is "year", then
    case Unit::kYear: {
      // a. Let yearsDuration be ? CreateTemporalDuration(years, 0, 0, 0, 0, 0,
      // 0, 0, 0, 0).
      Handle<JSTemporalDuration> years_duration;
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, years_duration,
          CreateTemporalDuration(isolate, dur.years, 0, 0, 0, 0, 0, 0, 0, 0, 0),
          Nothing<DurationRecord>());

      // b. Let dateAdd be ? GetMethod(calendar, "dateAdd").
      Handle<Object> date_add;
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, date_add,
          Object::GetMethod(calendar, factory->dateAdd_string()),
          Nothing<DurationRecord>());

      // c. Let firstAddOptions be ! OrdinaryObjectCreate(null).
      Handle<JSObject> first_add_options = factory->NewJSObjectWithNullProto();

      // d. Let yearsLater be ? CalendarDateAdd(calendar, relativeTo,
      // yearsDuration, firstAddOptions, dateAdd).
      Handle<JSTemporalPlainDate> years_later;
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, years_later,
          CalendarDateAdd(isolate, calendar, relative_to, years_duration,
                          first_add_options, date_add),
          Nothing<DurationRecord>());

      // e. Let yearsMonthsWeeks be ? CreateTemporalDuration(years, months,
      // weeks, 0, 0, 0, 0, 0, 0, 0).
      Handle<JSTemporalDuration> years_months_weeks;
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, years_months_weeks,
          CreateTemporalDuration(isolate, dur.years, dur.months, dur.weeks, 0,
                                 0, 0, 0, 0, 0, 0),
          Nothing<DurationRecord>());

      // f. Let secondAddOptions be ! OrdinaryObjectCreate(null).
      Handle<JSObject> second_add_options = factory->NewJSObjectWithNullProto();

      // g. Let yearsMonthsWeeksLater be ? CalendarDateAdd(calendar, relativeTo,
      // yearsMonthsWeeks, secondAddOptions, dateAdd).
      Handle<JSTemporalPlainDate> years_months_weeks_later;
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, years_months_weeks_later,
          CalendarDateAdd(isolate, calendar, relative_to, years_months_weeks,
                          second_add_options, date_add),
          Nothing<DurationRecord>());

      // h. Let monthsWeeksInDays be ? DaysUntil(yearsLater,
      // yearsMonthsWeeksLater).
      Maybe<double> maybe_months_weeks_in_days =
          DaysUntil(isolate, years_later, years_months_weeks_later, method);
      MAYBE_RETURN(maybe_months_weeks_in_days, Nothing<DurationRecord>());
      double months_weeks_in_days = maybe_months_weeks_in_days.FromJust();

      // i. Set relativeTo to yearsLater.
      relative_to = years_later;

      // j. Let days be days + monthsWeeksInDays.
      dur.days += months_weeks_in_days;

      // k. Let daysDuration be ? CreateTemporalDuration(0, 0, 0, days, 0, 0, 0,
      // 0, 0, 0).
      Handle<JSTemporalDuration> days_duration;
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, days_duration,
          CreateTemporalDuration(isolate, 0, 0, 0, dur.days, 0, 0, 0, 0, 0, 0),
          Nothing<DurationRecord>());

      // l. Let thirdAddOptions be ! OrdinaryObjectCreate(null).
      Handle<JSObject> third_add_options = factory->NewJSObjectWithNullProto();

      // m. Let daysLater be ? CalendarDateAdd(calendar, relativeTo,
      // daysDuration, thirdAddOptions, dateAdd).
      Handle<JSTemporalPlainDate> days_later;
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, days_later,
          CalendarDateAdd(isolate, calendar, relative_to, days_duration,
                          third_add_options, date_add),
          Nothing<DurationRecord>());

      // n. Let untilOptions be ! OrdinaryObjectCreate(null).
      Handle<JSObject> until_options = factory->NewJSObjectWithNullProto();

      // o. Perform ! CreateDataPropertyOrThrow(untilOptions, "largestUnit",
      // "year").
      CHECK(JSReceiver::CreateDataProperty(
                isolate, until_options, factory->largestUnit_string(),
                factory->year_string(), Just(kThrowOnError))
                .FromJust());

      // p. Let timePassed be ? CalendarDateUntil(calendar, relativeTo,
      // daysLater, untilOptions).
      Handle<JSTemporalDuration> time_passed;
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, time_passed,
          CalendarDateUntil(isolate, calendar, relative_to, days_later,
                            until_options),
          Nothing<DurationRecord>());

      // q. Let yearsPassed be timePassed.[[Years]].
      double years_passed = time_passed->years().Number();

      // r. Set years to years + yearsPassed.
      dur.years += years_passed;

      // s. Let oldRelativeTo be relativeTo.
      Handle<Object> old_relative_to = relative_to;

      // t. Let yearsDuration be ? CreateTemporalDuration(yearsPassed, 0, 0, 0,
      // 0, 0, 0, 0, 0, 0).
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, years_duration,
          CreateTemporalDuration(isolate, years_passed, 0, 0, 0, 0, 0, 0, 0, 0,
                                 0),
          Nothing<DurationRecord>());

      // u. Let fourthAddOptions be ! OrdinaryObjectCreate(null).
      Handle<JSObject> fourth_add_options = factory->NewJSObjectWithNullProto();

      // v. Set relativeTo to ? CalendarDateAdd(calendar, relativeTo,
      // yearsDuration, fourthAddOptions, dateAdd).
      Handle<JSTemporalPlainDate> relative_to_date;
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, relative_to_date,
          CalendarDateAdd(isolate, calendar, relative_to, years_duration,
                          fourth_add_options, date_add),
          Nothing<DurationRecord>());

      // w. Let daysPassed be ? DaysUntil(oldRelativeTo, relativeTo).
      Maybe<double> maybe_days_passed =
          DaysUntil(isolate, old_relative_to, relative_to, method);
      MAYBE_RETURN(maybe_days_passed, Nothing<DurationRecord>());
      double days_passed = maybe_days_passed.FromJust();

      // x. Set days to days - daysPassed.
      dur.days -= days_passed;

      // y. Let sign be ! Sign(days).
      // z. If sign is 0, set sign to 1.
      double sign = dur.days >= 0 ? 1 : -1;

      // ab. Let oneYear be ? CreateTemporalDuration(sign, 0, 0, 0, 0, 0, 0, 0,
      // 0, 0).
      Handle<JSTemporalDuration> one_year;
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, one_year,
          CreateTemporalDuration(isolate, sign, 0, 0, 0, 0, 0, 0, 0, 0, 0),
          Nothing<DurationRecord>());

      // ac Set _relativeTo_ to !
      // CreateTemporalDateTime(_relativeTo_.[[ISOYear]],
      // _relativeTo_.[[ISOMonth]], _relativeTo_.[[ISODay]], 0, 0, 0, 0, 0, 0,
      // _relativeTo_.[[Calendar]]).
      Handle<JSReceiver> relative_to_date_calendar =
          Handle<JSReceiver>(relative_to_date->calendar(), isolate);
      Handle<JSTemporalPlainDateTime> relative_to_date_time;
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, relative_to_date_time,
          CreateTemporalDateTime(isolate, relative_to_date->iso_year(),
                                 relative_to_date->iso_month(),
                                 relative_to_date->iso_day(), 0, 0, 0, 0, 0, 0,
                                 relative_to_date_calendar),
          Nothing<DurationRecord>());
      relative_to = relative_to_date_time;

      // ac. Let moveResult be ? MoveRelativeDate(calendar, relativeTo,
      // oneYear).
      Handle<JSTemporalPlainDateTime> move_result;
      double one_year_days;
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, move_result,
          MoveRelativeDate(isolate, calendar, relative_to_date_time, one_year,
                           &one_year_days, method),
          Nothing<DurationRecord>());

      // ad. Let oneYearDays be moveResult.[[Days]].
      // ae. Let fractionalYears be years + days / abs(oneYearDays).
      double fractional_years = dur.years + dur.days / abs(one_year_days);

      // af. Set years to ! RoundNumberToIncrement(fractionalYears, increment,
      // roundingMode).
      dur.years = RoundNumberToIncrement(isolate, fractional_years, increment,
                                         rounding_mode);

      // ah. Set remainder to fractionalYears - years.
      *remainder = fractional_years - dur.years;

      // ai. Set months, weeks, and days to 0.
      dur.months = dur.weeks = dur.days = 0;
    } break;
    // 10. Else if unit is "month", then
    case Unit::kMonth: {
      // a. Let yearsMonths be ? CreateTemporalDuration(years, months, 0, 0, 0,
      // 0, 0, 0, 0, 0).
      Handle<JSTemporalDuration> years_months;
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, years_months,
          CreateTemporalDuration(isolate, dur.years, dur.months, 0, 0, 0, 0, 0,
                                 0, 0, 0),
          Nothing<DurationRecord>());

      // b. Let dateAdd be ? GetMethod(calendar, "dateAdd").
      Handle<Object> date_add;
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, date_add,
          Object::GetMethod(calendar, factory->dateAdd_string()),
          Nothing<DurationRecord>());

      // c. Let firstAddOptions be ! OrdinaryObjectCreate(null).
      Handle<JSObject> first_add_options = factory->NewJSObjectWithNullProto();

      // d. Let yearsMonthsLater be ? CalendarDateAdd(calendar, relativeTo,
      // yearsMonths, firstAddOptions, dateAdd).
      Handle<JSTemporalPlainDate> years_months_later;
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, years_months_later,
          CalendarDateAdd(isolate, calendar, relative_to, years_months,
                          first_add_options, date_add),
          Nothing<DurationRecord>());

      // e. Let yearsMonthsWeeks be ? CreateTemporalDuration(years, months,
      // weeks, 0, 0, 0, 0, 0, 0, 0).
      Handle<JSTemporalDuration> years_months_weeks;
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, years_months_weeks,
          CreateTemporalDuration(isolate, dur.years, dur.months, dur.weeks, 0,
                                 0, 0, 0, 0, 0, 0),
          Nothing<DurationRecord>());

      // f. Let secondAddOptions be ! OrdinaryObjectCreate(null).
      Handle<JSObject> second_add_options = factory->NewJSObjectWithNullProto();

      // g. Let yearsMonthsWeeksLater be ? CalendarDateAdd(calendar, relativeTo,
      // yearsMonthsWeeks, secondAddOptions, dateAdd).
      Handle<JSTemporalPlainDate> years_months_weeks_later;
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, years_months_weeks_later,
          CalendarDateAdd(isolate, calendar, relative_to, years_months_weeks,
                          second_add_options, date_add),
          Nothing<DurationRecord>());

      // h. Let weeksInDays be ? DaysUntil(yearsMonthsLater,
      // yearsMonthsWeeksLater).
      Maybe<double> maybe_weeks_in_days = DaysUntil(
          isolate, years_months_later, years_months_weeks_later, method);
      MAYBE_RETURN(maybe_weeks_in_days, Nothing<DurationRecord>());
      double weeks_in_days = maybe_weeks_in_days.FromJust();

      // i. Set relativeTo to yearsMonthsLater.

      // j. Let days be days + weeksInDays.
      dur.days += weeks_in_days;

      // k. Let sign be ! Sign(days).
      // l. If sign is 0, set sign to 1.
      double sign = dur.days >= 0 ? 1 : -1;

      // m. Let oneMonth be ? CreateTemporalDuration(0, sign, 0, 0, 0, 0, 0, 0,
      // 0, 0).
      Handle<JSTemporalDuration> one_month;
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, one_month,
          CreateTemporalDuration(isolate, 0, sign, 0, 0, 0, 0, 0, 0, 0, 0),
          Nothing<DurationRecord>());

      // n. Set relativeTo to ! CreateTemporalDateTime(relativeTo.[[ISOYear]],
      // relativeTo.[[ISOMonth]], relativeTo.[[ISODay]], 0, 0, 0, 0, 0, 0,
      // relativeTo.[[Calendar]]).
      Handle<JSReceiver> years_months_later_calendar =
          Handle<JSReceiver>(years_months_later->calendar(), isolate);
      Handle<JSTemporalPlainDateTime> relative_to_date_time;
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, relative_to_date_time,
          CreateTemporalDateTime(isolate, years_months_later->iso_year(),
                                 years_months_later->iso_month(),
                                 years_months_later->iso_day(), 0, 0, 0, 0, 0,
                                 0, years_months_later_calendar),
          Nothing<DurationRecord>());

      // n. Let moveResult be ? MoveRelativeDate(calendar, relativeTo,
      // oneMonth).
      Handle<JSTemporalPlainDateTime> move_result;
      double one_month_days;
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, move_result,
          MoveRelativeDate(isolate, calendar, relative_to_date_time, one_month,
                           &one_month_days, method),
          Nothing<DurationRecord>());

      // o. Set relativeTo to moveResult.[[RelativeTo]].
      relative_to = move_result;

      // p. Let oneMonthDays be moveResult.[[Days]].

      // q. Repeat, while abs(days) ≥ abs(oneMonthDays),
      while (abs(dur.days) >= abs(one_month_days)) {
        // i. Set months to months + sign.
        dur.months += sign;

        // ii. Set days to days − oneMonthDays.
        dur.days -= one_month_days;

        // iii. Set moveResult to ? MoveRelativeDate(calendar, relativeTo,
        // oneMonth).
        CHECK(relative_to->IsJSTemporalPlainDateTime());
        ASSIGN_RETURN_ON_EXCEPTION_VALUE(
            isolate, move_result,
            MoveRelativeDate(isolate, calendar,
                             Handle<JSTemporalPlainDateTime>::cast(relative_to),
                             one_month, &one_month_days, method),
            Nothing<DurationRecord>());

        // iv. Set relativeTo to moveResult.[[RelativeTo]].
        // v. Set oneMonthDays to moveResult.[[Days]].
      }
      // r. Let fractionalMonths be months + days / abs(oneMonthDays).
      double fractional_months =
          dur.months + dur.days / std::abs(one_month_days);

      // s. Set months to ! RoundNumberToIncrement(fractionalMonths, increment,
      // roundingMode).
      dur.months = RoundNumberToIncrement(isolate, fractional_months, increment,
                                          rounding_mode);

      // t. Set remainder to fractionalMonths - months.
      *remainder = fractional_months - dur.months;

      // u. Set weeks and days to 0.
      dur.weeks = dur.days = 0;
    } break;
    // 11. Else if unit is "week", then
    case Unit::kWeek: {
      // a. Let sign be ! Sign(days).
      // b. If sign is 0, set sign to 1.
      int32_t sign = dur.days >= 0 ? 1 : -1;

      // c. Let oneWeek be ? CreateTemporalDuration(0, 0, sign, 0, 0, 0, 0, 0,
      // 0, 0).
      Handle<JSTemporalDuration> one_week;
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, one_week,
          CreateTemporalDuration(isolate, 0, 0, sign, 0, 0, 0, 0, 0, 0, 0),
          Nothing<DurationRecord>());

      // d. Let moveResult be ? MoveRelativeDate(calendar, relativeTo, oneWeek).
      CHECK(relative_to->IsJSTemporalPlainDateTime());
      double one_week_days;
      Handle<JSTemporalPlainDateTime> move_result;
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(
          isolate, move_result,
          MoveRelativeDate(isolate, calendar,
                           Handle<JSTemporalPlainDateTime>::cast(relative_to),
                           one_week, &one_week_days, method),
          Nothing<DurationRecord>());

      // e. Set relativeTo to moveResult.[[RelativeTo]].
      relative_to = move_result;

      // f. Let oneWeekDays be moveResult.[[Days]].

      // g. Repeat, while abs(days) ≥ abs(oneWeekDays),
      while (std::abs(dur.days) >= std::abs(one_week_days)) {
        // i. Set weeks to weeks + sign.
        dur.weeks += sign;

        // ii. Set days to days − oneWeekDays.
        dur.days -= one_week_days;

        // iii. Set moveResult to ? MoveRelativeDate(calendar, relativeTo,
        // oneWeek).
        CHECK(relative_to->IsJSTemporalPlainDateTime());
        ASSIGN_RETURN_ON_EXCEPTION_VALUE(
            isolate, move_result,
            MoveRelativeDate(isolate, calendar,
                             Handle<JSTemporalPlainDateTime>::cast(relative_to),
                             one_week, &one_week_days, method),
            Nothing<DurationRecord>());

        // iv. Set relativeTo to moveResult.[[RelativeTo]].
        relative_to = move_result;
        // v. Set oneWeekDays to moveResult.[[Days]].
      }

      // h. Let fractionalWeeks be weeks + days / abs(oneWeekDays).
      double fractional_weeks = dur.weeks + dur.days / std::abs(one_week_days);

      // i. Set weeks to ! RoundNumberToIncrement(fractionalWeeks, increment,
      // roundingMode).
      dur.weeks = RoundNumberToIncrement(isolate, fractional_weeks, increment,
                                         rounding_mode);

      // j. Set remainder to fractionalWeeks - weeks.
      *remainder = fractional_weeks - dur.weeks;

      // k. Set days to 0.
      dur.days = 0;
    } break;
    // 12. Else if unit is "day", then
    case Unit::kDay: {
      // a. Let fractionalDays be days.
      double fractional_days = dur.days;

      // b. Set days to ! RoundNumberToIncrement(days, increment, roundingMode).
      dur.days =
          RoundNumberToIncrement(isolate, dur.days, increment, rounding_mode);

      // c. Set remainder to fractionalDays - days.
      *remainder = fractional_days - dur.days;
    } break;
    // 13. Else if unit is "hour", then
    case Unit::kHour: {
      // a. Let fractionalHours be (fractionalSeconds / 60 + minutes) / 60 +
      // hours.
      double fractional_hours =
          (fractional_seconds / 60.0 + dur.minutes) / 60.0 + dur.hours;

      // b. Set hours to ! RoundNumberToIncrement(fractionalHours, increment,
      // roundingMode).
      dur.hours = RoundNumberToIncrement(isolate, fractional_hours, increment,
                                         rounding_mode);

      // c. Set remainder to fractionalHours - hours.
      *remainder = fractional_hours - dur.hours;

      // d. Set minutes, seconds, milliseconds, microseconds, and nanoseconds to
      // 0.
      dur.minutes = dur.seconds = dur.milliseconds = dur.microseconds =
          dur.nanoseconds = 0;
    } break;
    // 14. Else if unit is "minute", then
    case Unit::kMinute: {
      // a. Let fractionalMinutes be fractionalSeconds / 60 + minutes.
      double fractional_minutes = fractional_seconds / 60.0 + dur.minutes;

      // b. Set minutes to ! RoundNumberToIncrement(fractionalMinutes,
      // increment, roundingMode).
      dur.minutes = RoundNumberToIncrement(isolate, fractional_minutes,
                                           increment, rounding_mode);

      // c. Set remainder to fractionalMinutes - minutes.
      *remainder = fractional_minutes - dur.minutes;

      // d. Set seconds, milliseconds, microseconds, and nanoseconds to 0.
      dur.seconds = dur.milliseconds = dur.microseconds = dur.nanoseconds = 0;
    } break;
    // 15. Else if unit is "second", then
    case Unit::kSecond: {
      // a. Set seconds to ! RoundNumberToIncrement(fractionalSeconds,
      // increment, roundingMode).
      dur.seconds = RoundNumberToIncrement(isolate, fractional_seconds,
                                           increment, rounding_mode);

      // b. Set remainder to fractionalSeconds - seconds.
      *remainder = fractional_seconds - dur.seconds;

      // c. Set milliseconds, microseconds, and nanoseconds to 0.
      dur.milliseconds = dur.microseconds = dur.nanoseconds = 0;
    } break;
    // 16. Else if unit is "millisecond", then
    case Unit::kMillisecond: {
      // a. Let fractionalMilliseconds be nanoseconds × 10−6 + microseconds ×
      // 10−3 + milliseconds.
      double fractional_milliseconds = dur.nanoseconds / 1000000.0 +
                                       dur.microseconds / 1000.0 +
                                       dur.milliseconds;

      // b. Set milliseconds to ! RoundNumberToIncrement(fractionalMilliseconds,
      // increment, roundingMode).
      dur.milliseconds = RoundNumberToIncrement(
          isolate, fractional_milliseconds, increment, rounding_mode);

      // c. Set remainder to fractionalMilliseconds - milliseconds.
      *remainder = fractional_milliseconds - dur.milliseconds;

      // d. Set microseconds and nanoseconds to 0.
      dur.microseconds = dur.nanoseconds = 0;
    } break;
    // 17. Else if unit is "microsecond", then
    case Unit::kMicrosecond: {
      // a. Let fractionalMicroseconds be nanoseconds × 10−3 + microseconds.
      double fractional_microseconds =
          dur.nanoseconds / 1000.0 + dur.microseconds;

      // b. Set microseconds to ! RoundNumberToIncrement(fractionalMicroseconds,
      // increment, roundingMode).
      dur.microseconds = RoundNumberToIncrement(
          isolate, fractional_microseconds, increment, rounding_mode);

      // c. Set remainder to fractionalMicroseconds - microseconds.
      *remainder = fractional_microseconds - dur.microseconds;

      // d. Set nanoseconds to 0.
      dur.nanoseconds = 0;
    } break;
    // 18. Else,
    default: {
      // a. Assert: unit is "nanosecond".
      CHECK_EQ(unit, Unit::kNanosecond);
      // b. Set remainder to nanoseconds.
      *remainder = dur.nanoseconds;

      // c. Set nanoseconds to ! RoundNumberToIncrement(nanoseconds, increment,
      // roundingMode).
      dur.nanoseconds = RoundNumberToIncrement(isolate, dur.nanoseconds,
                                               increment, rounding_mode);

      // d. Set remainder to remainder − nanoseconds.
      *remainder -= dur.nanoseconds;
    } break;
  }
  return Just(dur);
}

double RoundHalfAwayFromZero(double x) { return std::round(x); }
double RoundNumberToIncrement(Isolate* isolate, double x, double increment,
                              RoundingMode rounding_mode) {
  TEMPORAL_ENTER_FUNC

  // 3. Let quotient be x / increment.
  double quotient = x / increment;
  double rounded;
  switch (rounding_mode) {
    // 4. If roundingMode is "ceil", then
    case RoundingMode::kCeil:
      // a. Let rounded be −floor(−quotient).
      rounded = -std::floor(-quotient);
      break;
    // 5. Else if roundingMode is "floor", then
    case RoundingMode::kFloor:
      // a. Let rounded be floor(quotient).
      rounded = std::floor(quotient);
      break;
    // 6. Else if roundingMode is "trunc", then
    case RoundingMode::kTrunc:
      // a. Let rounded be the integral part of quotient, removing any
      // fractional digits.
      rounded = (quotient > 0) ? std::floor(quotient) : -std::floor(-quotient);
      break;
      // 7. Else,
    default:
      // a. Let rounded be ! RoundHalfAwayFromZero(quotient).
      rounded = RoundHalfAwayFromZero(quotient);
      break;
  }
  // 8. Return rounded × increment.
  return rounded * increment;
}

MaybeHandle<BigInt> RoundNumberToIncrement(Isolate* isolate, Handle<BigInt> x,
                                           double increment,
                                           RoundingMode rounding_mode) {
  TEMPORAL_ENTER_FUNC

  double res =
      RoundNumberToIncrement(isolate, x->AsInt64(), increment, rounding_mode);
  return BigInt::FromNumber(isolate, isolate->factory()->NewNumber(res));
}

// #sec-temporal-interpretisodatetimeoffset
MaybeHandle<BigInt> InterpretISODateTimeOffset(
    Isolate* isolate, double year, double month, double day, double hour,
    double minute, double second, double millisecond, double microsecond,
    double nanosecond, OffsetBehaviour offset_behaviour,
    int64_t offset_nanoseconds, Handle<JSReceiver> time_zone,
    Disambiguation disambiguation, Offset offset_option, const char* method) {
  TEMPORAL_ENTER_FUNC

  // 1. Assert: offsetNanoseconds is an integer or undefined.
  // 2. Let calendar be ! GetISO8601Calendar().
  Handle<JSReceiver> calendar;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, calendar,
                             temporal::GetISO8601Calendar(isolate), BigInt);

  // 3. Let dateTime be ? CreateTemporalDateTime(year, month, day, hour, minute,
  // second, millisecond, microsecond, nanosecond, calendar).
  Handle<JSTemporalPlainDateTime> date_time;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, date_time,
      CreateTemporalDateTime(isolate, year, month, day, hour, minute, second,
                             millisecond, microsecond, nanosecond, calendar),
      BigInt);

  // 4. If offsetBehaviour is wall, or offsetOption is "ignore", then
  if (offset_behaviour == OffsetBehaviour::kWall ||
      offset_option == Offset::kIgnore) {
    // a. Let instant be ? BuiltinTimeZoneGetInstantFor(timeZone, dateTime,
    // disambiguation).
    Handle<JSTemporalInstant> instant;
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, instant,
        BuiltinTimeZoneGetInstantFor(isolate, time_zone, date_time,
                                     disambiguation),
        BigInt);
    // b. Return instant.[[Nanoseconds]].
    return Handle<BigInt>(instant->nanoseconds(), isolate);
  }
  // 5. If offsetBehaviour is exact, or offsetOption is "use", then
  if (offset_behaviour == OffsetBehaviour::kExact ||
      offset_option == Offset::kUse) {
    // a. Let epochNanoseconds be ? GetEpochFromISOParts(year, month, day, hour,
    // minute, second, millisecond, microsecond, nanosecond).
    Handle<BigInt> epoch_nanoseconds;
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, epoch_nanoseconds,
        GetEpochFromISOParts(isolate, year, month, day, hour, minute, second,
                             millisecond, microsecond, nanosecond),
        BigInt);

    // b. Return epochNanoseconds − offsetNanoseconds.
    return BigInt::Subtract(isolate, epoch_nanoseconds,
                            BigInt::FromUint64(isolate, offset_nanoseconds));
  }
  // 6. Assert: offsetBehaviour is option.
  CHECK_EQ(offset_behaviour, OffsetBehaviour::kOption);
  // 7. Assert: offsetOption is "prefer" or "reject".
  CHECK(offset_option == Offset::kPrefer || offset_option == Offset::kReject);
  // 8. Let possibleInstants be ? GetPossibleInstantsFor(timeZone, dateTime).
  Handle<FixedArray> possible_instants;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, possible_instants,
      GetPossibleInstantsFor(isolate, time_zone, date_time), BigInt);

  // 9. For each element candidate of possibleInstants, do
  for (int i = 0; i < possible_instants->length(); i++) {
    Handle<Object> candidate_obj =
        Handle<Object>(possible_instants->get(i), isolate);
    CHECK(candidate_obj->IsJSTemporalInstant());

    Handle<JSTemporalInstant> candidate =
        Handle<JSTemporalInstant>::cast(candidate_obj);
    // a. If ? GetOffsetNanosecondsFor(timeZone, candidate) = offsetNanoseconds,
    // then
    Maybe<int64_t> maybe_candidate_nanoseconds =
        GetOffsetNanosecondsFor(isolate, time_zone, candidate);
    MAYBE_RETURN(maybe_candidate_nanoseconds, Handle<BigInt>());
    if (maybe_candidate_nanoseconds.FromJust() == offset_nanoseconds) {
      // i. Return candidate.[[Nanoseconds]].
      return Handle<BigInt>(candidate->nanoseconds(), isolate);
    }
  }
  // 10. If offsetOption is "reject", throw a RangeError exception.
  if (offset_option == Offset::kReject) {
    THROW_NEW_ERROR(isolate, NEW_TEMPORAL_INVALD_ARG_RANGE_ERROR(), BigInt);
  }
  // 11. Let instant be ? DisambiguatePossibleInstants(possibleInstants,
  // timeZone, dateTime, disambiguation).
  Handle<JSTemporalInstant> instant;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, instant,
      DisambiguatePossibleInstants(isolate, possible_instants, time_zone,
                                   date_time, disambiguation),
      BigInt);
  // 12. Return instant.[[Nanoseconds]].
  return Handle<BigInt>(instant->nanoseconds(), isolate);
}

MaybeHandle<BigInt> GetEpochFromISOParts(Isolate* isolate, int32_t year,
                                         int32_t month, int32_t day,
                                         int32_t hour, int32_t minute,
                                         int32_t second, int32_t millisecond,
                                         int32_t microsecond,
                                         int32_t nanosecond) {
  TEMPORAL_ENTER_FUNC

  // 1. Assert: year, month, day, hour, minute, second, millisecond,
  // microsecond, and nanosecond are integers.
  // 2. Assert: ! IsValidISODate(year, month, day) is true.
  CHECK(IsValidISODate(isolate, year, month, day));
  // 3. Assert: ! IsValidTime(hour, minute, second, millisecond, microsecond,
  // nanosecond) is true.
  CHECK(IsValidTime(isolate, hour, minute, second, millisecond, microsecond,
                    nanosecond));
  // 4. Let date be ! MakeDay(𝔽(year), 𝔽(month − 1), 𝔽(day)).
  double date = MakeDay(year, month - 1, day);
  // 5. Let time be ! MakeTime(𝔽(hour), 𝔽(minute), 𝔽(second), 𝔽(millisecond)).
  double time = MakeTime(hour, minute, second, millisecond);
  // 6. Let ms be ! MakeDate(date, time).
  double ms = MakeDate(date, time);
  // 7. Assert: ms is finite.
  // 8. Return ℝ(ms) × 106 + microsecond × 103 + nanosecond.
  Handle<BigInt> result;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, result,
      BigInt::FromNumber(isolate, isolate->factory()->NewNumber(ms)), BigInt);

  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, result,
      BigInt::Multiply(isolate, result, BigInt::FromInt64(isolate, 1000000)),
      BigInt);

  Handle<BigInt> temp;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, temp,
      BigInt::Multiply(isolate, BigInt::FromInt64(isolate, microsecond),
                       BigInt::FromInt64(isolate, 1000)),
      BigInt);

  ASSIGN_RETURN_ON_EXCEPTION(isolate, result,
                             BigInt::Add(isolate, result, temp), BigInt);
  return BigInt::Add(isolate, result, BigInt::FromInt64(isolate, nanosecond));
}

// #sec-temporal-durationsign
int32_t DurationSign(Isolate* isolaet, const DurationRecord& dur) {
  TEMPORAL_ENTER_FUNC

  // 1. For each value v of « years, months, weeks, days, hours, minutes,
  // seconds, milliseconds, microseconds, nanoseconds », do a. If v < 0, return
  // −1. b. If v > 0, return 1.
  // 2. Return 0.
  if (dur.years < 0) return -1;
  if (dur.years > 0) return 1;
  if (dur.months < 0) return -1;
  if (dur.months > 0) return 1;
  if (dur.weeks < 0) return -1;
  if (dur.weeks > 0) return 1;
  if (dur.days < 0) return -1;
  if (dur.days > 0) return 1;
  if (dur.hours < 0) return -1;
  if (dur.hours > 0) return 1;
  if (dur.minutes < 0) return -1;
  if (dur.minutes > 0) return 1;
  if (dur.seconds < 0) return -1;
  if (dur.seconds > 0) return 1;
  if (dur.milliseconds < 0) return -1;
  if (dur.milliseconds > 0) return 1;
  if (dur.microseconds < 0) return -1;
  if (dur.microseconds > 0) return 1;
  if (dur.nanoseconds < 0) return -1;
  if (dur.nanoseconds > 0) return 1;
  return 0;
}

// #sec-temporal-isvalidduration
bool IsValidDuration(Isolate* isolate, const DurationRecord& dur) {
  TEMPORAL_ENTER_FUNC

  // 1. Let sign be ! DurationSign(years, months, weeks, days, hours, minutes,
  // seconds, milliseconds, microseconds, nanoseconds).
  int32_t sign = DurationSign(isolate, dur);
  // 2. For each value v of « years, months, weeks, days, hours, minutes,
  // seconds, milliseconds, microseconds, nanoseconds », do a. If v is not
  // finite, return false. b. If v < 0 and sign > 0, return false. c. If v > 0
  // and sign < 0, return false.
  // 3. Return true.
  return !((sign > 0 && (dur.years < 0 || dur.months < 0 || dur.weeks < 0 ||
                         dur.days < 0 || dur.hours < 0 || dur.minutes < 0 ||
                         dur.seconds < 0 || dur.milliseconds < 0 ||
                         dur.microseconds < 0 | dur.nanoseconds < 0)) ||
           (sign < 0 && (dur.years > 0 || dur.months > 0 || dur.weeks > 0 ||
                         dur.days > 0 || dur.hours > 0 || dur.minutes > 0 ||
                         dur.seconds > 0 || dur.milliseconds > 0 ||
                         dur.microseconds > 0 | dur.nanoseconds > 0)));
}

// #sec-temporal-isisoleapyear
bool IsISOLeapYear(Isolate* isolate, int32_t year) {
  TEMPORAL_ENTER_FUNC

  // 1. Assert: year is an integer.
  // 2. If year modulo 4 ≠ 0, return false.
  // 3. If year modulo 400 = 0, return true.
  // 4. If year modulo 100 = 0, return false.
  // 5. Return true.
  return isolate->date_cache()->IsLeap(year);
}

// #sec-temporal-isodaysinmonth
int32_t ISODaysInMonth(Isolate* isolate, int32_t year, int32_t month) {
  TEMPORAL_ENTER_FUNC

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
int32_t ISODaysInYear(Isolate* isolate, int32_t year) {
  TEMPORAL_ENTER_FUNC

  // 1. Assert: year is an integer.
  // 2. If ! IsISOLeapYear(year) is true, then
  // a. Return 366.
  // 3. Return 365.
  return IsISOLeapYear(isolate, year) ? 366 : 365;
}

// #sec-temporal-toisodayofweek
int32_t ToISODayOfWeek(Isolate* isolate, int32_t year, int32_t month,
                       int32_t day) {
  TEMPORAL_ENTER_FUNC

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
int32_t ToISODayOfYear(Isolate* isolate, int32_t year, int32_t month,
                       int32_t day) {
  TEMPORAL_ENTER_FUNC

  // 1. Assert: year is an integer.
  // 2. Assert: month is an integer.
  // 3. Assert: day is an integer.
  // 4. Let date be the date given by year, month, and day.
  // 5. Return date's ordinal date in the year according to ISO-8601.
  return day + isolate->date_cache()->DaysFromYearMonth(year, month - 1) -
         isolate->date_cache()->DaysFromYearMonth(year, 0);
}

// #sec-temporal-toisoweekofyear
int32_t ToISOWeekOfYear(Isolate* isolate, int32_t year, int32_t month,
                        int32_t day) {
  TEMPORAL_ENTER_FUNC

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

bool IsValidTime(Isolate* isolate, int32_t hour, int32_t minute, int32_t second,
                 int32_t millisecond, int32_t microsecond, int32_t nanosecond) {
  TEMPORAL_ENTER_FUNC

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
bool IsValidISODate(Isolate* isolate, int32_t year, int32_t month,
                    int32_t day) {
  TEMPORAL_ENTER_FUNC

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

bool IsValidISOMonth(Isolate* isolate, int32_t month) {
  TEMPORAL_ENTER_FUNC

  // 1. Assert: month is an integer.
  // 2. If month < 1 or month > 12, then
  // a. Return false.
  // 3. Return true.
  return 1 <= month && month <= 12;
}

// #sec-temporal-compareisodate
int32_t CompareISODate(Isolate* isolate, int32_t y1, int32_t m1, int32_t d1,
                       int32_t y2, int32_t m2, int32_t d2) {
  TEMPORAL_ENTER_FUNC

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
int32_t CompareTemporalTime(Isolate* isolate, int32_t h1, int32_t min1,
                            int32_t s1, int32_t ms1, int32_t mus1, int32_t ns1,
                            int32_t h2, int32_t min2, int32_t s2, int32_t ms2,
                            int32_t mus2, int32_t ns2) {
  TEMPORAL_ENTER_FUNC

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
int32_t CompareISODateTime(Isolate* isolate, int32_t y1, int32_t mon1,
                           int32_t d1, int32_t h1, int32_t min1, int32_t s1,
                           int32_t ms1, int32_t mus1, int32_t ns1, int32_t y2,
                           int32_t mon2, int32_t d2, int32_t h2, int32_t min2,
                           int32_t s2, int32_t ms2, int32_t mus2, int32_t ns2) {
  TEMPORAL_ENTER_FUNC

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
void BalanceISOYearMonth(Isolate* isolate, int32_t* year, int32_t* month) {
  TEMPORAL_ENTER_FUNC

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
DateTimeRecordCommon BalanceTime(Isolate* isolate, int64_t hour, int64_t minute,
                                 int64_t second, int64_t millisecond,
                                 int64_t microsecond, int64_t nanosecond) {
  TEMPORAL_ENTER_FUNC

  // 1. Assert: hour, minute, second, millisecond, microsecond, and nanosecond
  // are integers.
  // 2. Set microsecond to microsecond + floor(nanosecond / 1000).
#define FLOOR_DIV(a, b) \
  (((a) / (b)) + ((((a) < 0) && (((a) % (b)) != 0)) ? -1 : 0))
#define MODULO(a, b) ((((a) % (b)) + (b)) % (b))
  microsecond += FLOOR_DIV(nanosecond, 1000L);
  // 3. Set nanosecond to nanosecond modulo 1000.
  nanosecond = MODULO(nanosecond, 1000L);
  // 4. Set millisecond to millisecond + floor(microsecond / 1000).
  millisecond += FLOOR_DIV(microsecond, 1000L);
  // 5. Set microsecond to microsecond modulo 1000.
  microsecond = MODULO(microsecond, 1000L);
  // 6. Set second to second + floor(millisecond / 1000).
  second += FLOOR_DIV(millisecond, 1000L);
  // 7. Set millisecond to millisecond modulo 1000.
  millisecond = MODULO(millisecond, 1000L);
  // 8. Set minute to minute + floor(second / 60).
  minute += FLOOR_DIV(second, 60L);
  // 9. Set second to second modulo 60.
  second = MODULO(second, 60L);
  // 10. Set hour to hour + floor(minute / 60).
  hour += FLOOR_DIV(minute, 60L);
  // 11. Set minute to minute modulo 60.
  minute = MODULO(minute, 60L);
  // 12. Let days be floor(hour / 24).
  int64_t days = FLOOR_DIV(hour, 24L);
  // 13. Set hour to hour modulo 24.
  hour = MODULO(hour, 24L);
#undef FLOOR_DIV
#undef MODULO
  // 14. Return the new Record { [[Days]]: days, [[Hour]]: hour, [[Minute]]:
  // minute, [[Second]]: second, [[Millisecond]]: millisecond, [[Microsecond]]:
  // microsecond, [[Nanosecond]]: nanosecond }.
  return {0,
          0,
          static_cast<int32_t>(days),
          static_cast<int32_t>(hour),
          static_cast<int32_t>(minute),
          static_cast<int32_t>(second),
          static_cast<int32_t>(millisecond),
          static_cast<int32_t>(microsecond),
          static_cast<int32_t>(nanosecond)};
}

// #sec-temporal-differencetime
DurationRecord DifferenceTime(Isolate* isolate, int32_t h1, int32_t min1,
                              int32_t s1, int32_t ms1, int32_t mus1,
                              int32_t ns1, int32_t h2, int32_t min2, int32_t s2,
                              int32_t ms2, int32_t mus2, int32_t ns2) {
  TEMPORAL_ENTER_FUNC

  // 1. Assert: h1, min1, s1, ms1, mus1, ns1, h2, min2, s2, ms2, mus2, and ns2
  // are integers.
  DurationRecord dur;
  // 2. Let hours be h2 − h1.
  dur.hours = h2 - h1;
  // 3. Let minutes be min2 − min1.
  dur.minutes = min2 - min1;
  // 4. Let seconds be s2 − s1.
  dur.seconds = s2 - s1;
  // 5. Let milliseconds be ms2 − ms1.
  dur.milliseconds = ms2 - ms1;
  // 6. Let microseconds be mus2 − mus1.
  dur.microseconds = mus2 - mus1;
  // 7. Let nanoseconds be ns2 − ns1.
  dur.nanoseconds = ns2 - ns1;
  // 8. Let sign be ! DurationSign(0, 0, 0, 0, hours, minutes, seconds,
  // milliseconds, microseconds, nanoseconds).
  double sign = DurationSign(isolate, dur);
  // 9. Let bt be ! BalanceTime(hours, minutes, seconds, milliseconds,
  // microseconds, nanoseconds).
  DateTimeRecordCommon bt =
      BalanceTime(isolate, dur.hours, dur.minutes, dur.seconds,
                  dur.milliseconds, dur.microseconds, dur.nanoseconds);
  // 10. Return the new Record { [[Days]]: bt.[[Days]] × sign, [[Hours]]:
  // bt.[[Hour]] × sign, [[Minutes]]: bt.[[Minute]] × sign, [[Seconds]]:
  // bt.[[Second]] × sign, [[Milliseconds]]: bt.[[Millisecond]] × sign,
  // [[Microseconds]]: bt.[[Microsecond]] × sign, [[Nanoseconds]]:
  // bt.[[Nanosecond]] × sign }.
  return {0,
          0,
          0,
          bt.day * sign,
          bt.hour * sign,
          bt.minute * sign,
          bt.second * sign,
          bt.millisecond * sign,
          bt.microsecond * sign,
          bt.nanosecond * sign};
}

// #sec-temporal-addtime
DateTimeRecordCommon AddTime(Isolate* isolate, int32_t hour, int32_t minute,
                             int32_t second, int32_t millisecond,
                             int32_t microsecond, int32_t nanosecond,
                             int32_t hours, int32_t minutes, int32_t seconds,
                             int32_t milliseconds, int32_t microseconds,
                             int32_t nanoseconds) {
  TEMPORAL_ENTER_FUNC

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
double TotalDurationNanoseconds(Isolate* isolate, double days, double hours,
                                double minutes, double seconds,
                                double milliseconds, double microseconds,
                                double nanoseconds, int64_t offset_shift) {
  TEMPORAL_ENTER_FUNC

  // 1. Assert: offsetShift is an integer.
  // 2. Set nanoseconds to ℝ(nanoseconds).
  nanoseconds = R(nanoseconds);
  // 3. If days ≠ 0, then
  if (days != 0) {
    // a. Set nanoseconds to nanoseconds − offsetShift.
    nanoseconds -= offset_shift;
  }

  // 4. Set hours to ℝ(hours) + ℝ(days) × 24.
  hours = R(hours) + R(days) * 24;

  // 5. Set minutes to ℝ(minutes) + hours × 60.
  minutes = R(minutes) + hours * 60;

  // 6. Set seconds to ℝ(seconds) + minutes × 60.
  seconds = R(seconds) + minutes * 60;

  // 7. Set milliseconds to ℝ(milliseconds) + seconds × 1000.
  milliseconds = R(milliseconds) + seconds * 1000;

  // 8. Set microseconds to ℝ(microseconds) + milliseconds × 1000.
  microseconds = R(microseconds) + milliseconds * 1000;

  // 9. Return nanoseconds + microseconds × 1000.
  nanoseconds = nanoseconds + microseconds * 1000;
  return nanoseconds;
}

}  // namespace temporal
}  // namespace internal
}  // namespace v8
