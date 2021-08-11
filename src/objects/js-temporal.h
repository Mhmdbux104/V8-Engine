// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_JS_TEMPORAL_H_
#define V8_OBJECTS_JS_TEMPORAL_H_

#include "src/date/date.h"
#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-objects.h"
#include "src/objects/objects.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

#define DEFINE_TEMPORAL_INLINE_GETTER_SETTER(field) \
  inline void set_##field(int32_t field);           \
  inline int32_t field() const;

#define DEFINE_TEMPORAL_TIME_INLINE_GETTER_SETTER()     \
  DEFINE_TEMPORAL_INLINE_GETTER_SETTER(iso_hour)        \
  DEFINE_TEMPORAL_INLINE_GETTER_SETTER(iso_minute)      \
  DEFINE_TEMPORAL_INLINE_GETTER_SETTER(iso_second)      \
  DEFINE_TEMPORAL_INLINE_GETTER_SETTER(iso_millisecond) \
  DEFINE_TEMPORAL_INLINE_GETTER_SETTER(iso_microsecond) \
  DEFINE_TEMPORAL_INLINE_GETTER_SETTER(iso_nanosecond)

#define DEFINE_TEMPORAL_DATE_INLINE_GETTER_SETTER() \
  DEFINE_TEMPORAL_INLINE_GETTER_SETTER(iso_year)    \
  DEFINE_TEMPORAL_INLINE_GETTER_SETTER(iso_month)   \
  DEFINE_TEMPORAL_INLINE_GETTER_SETTER(iso_day)

#define TEMPORAL_UNIMPLEMENTED(T)            \
  {                                          \
    printf("TBW %s\n", __PRETTY_FUNCTION__); \
    UNIMPLEMENTED();                         \
    Handle<T> res;                           \
    return res;                              \
  }

namespace v8 {
namespace internal {

// #sec-temporal-abstract-ops
namespace temporal {

V8_WARN_UNUSED_RESULT MaybeHandle<Object> ToIntegerThrowOnInfinity(
    Isolate* isoalte, Handle<Object> num);
V8_WARN_UNUSED_RESULT MaybeHandle<Object> ToPositiveInteger(Isolate* isoalte,
                                                            Handle<Object> num);

Maybe<bool> RejectTemporalCalendarType(Isolate* isolate, Handle<Object> object);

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
inline int32_t CompareISODate(int32_t y1, int32_t m1, int32_t d1, int32_t y2,
                              int32_t m2, int32_t d2) {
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
inline int32_t CompareTemporalTime(int32_t h1, int32_t min1, int32_t s1,
                                   int32_t ms1, int32_t mus1, int32_t ns1,
                                   int32_t h2, int32_t min2, int32_t s2,
                                   int32_t ms2, int32_t mus2, int32_t ns2) {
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
inline int32_t CompareISODateTime(int32_t y1, int32_t mon1, int32_t d1,
                                  int32_t h1, int32_t min1, int32_t s1,
                                  int32_t ms1, int32_t mus1, int32_t ns1,
                                  int32_t y2, int32_t mon2, int32_t d2,
                                  int32_t h2, int32_t min2, int32_t s2,
                                  int32_t ms2, int32_t mus2, int32_t ns2) {
  // 1. Assert: y1, mon1, d1, h1, min1, s1, ms1, mus1, ns1, y2, mon2, d2, h2,
  // min2, s2, ms2, mus2, and ns2 are integers.
  // 2. Let dateResult be ! CompareISODate(y1, mon1, d1, y2, mon2, d2).
  int32_t date_result = CompareISODate(y1, mon1, d1, y2, mon2, d2);
  // 3. If dateResult is not 0, then
  if (date_result != 0) {
    // a. Return dateResult.
    return date_result;
  }
  // 4. Return ! CompareTemporalTime(h1, min1, s1, ms1, mus1, ns1, h2, min2, s2,
  // ms2, mus2, ns2).
  return CompareTemporalTime(h1, min1, s1, ms1, mus1, ns1, h2, min2, s2, ms2,
                             mus2, ns2);
}

namespace options {

// TODO(ftang) Merged with Intl::GetOptionsObject
// #sec-getoptionsobject
V8_WARN_UNUSED_RESULT MaybeHandle<JSReceiver> GetOptionsObject(
    Isolate* isolate, Handle<Object> options, const char* service);

enum class Unit {
  kNotPresent,
  kAuto,
  kYear,
  kMonth,
  kWeek,
  kDay,
  kHour,
  kMinute,
  kSecond,
  kMillisecond,
  kMicrosecond,
  kNanosecond
};

// #sec-temporal-tolargesttemporalunit
Maybe<Unit> ToLargestTemporalUnit(Isolate* isolate,
                                  Handle<JSReceiver> normalized_options,
                                  std::set<Unit> disallowed_units,
                                  Unit fallback, Unit auto_value,
                                  const char* service);
// #sec-temporal-tolargesttemporalunit
Maybe<Unit> ToSmallestTemporalUnit(Isolate* isolate,
                                   Handle<JSReceiver> normalized_options,
                                   std::set<Unit> disallowed_units,
                                   Unit fallback, const char* service);
// #sec-temporal-tolargesttemporalunit
Maybe<Unit> ToTemporalDurationTotalUnit(Isolate* isolate,
                                        Handle<JSReceiver> normalized_options,
                                        const char* service);

enum class Precision { k0, k1, k2, k3, k4, k5, k6, k7, k8, k9, kAuto, kMinute };

// #sec-temporal-toshowcalendaroption
enum class ShowCalendar { kAuto, kAlways, kNever };
Maybe<ShowCalendar> ToShowCalendarOption(Isolate* isolate,
                                         Handle<JSReceiver> options,
                                         const char* method);

// #sec-temporal-toshowtimezonenameoption
enum class ShowTimeZone { kAuto, kNever };
Maybe<ShowTimeZone> ToShowTimeZoneNameOption(Isolate* isolate,
                                             Handle<JSReceiver> options,
                                             const char* method);

// #sec-temporal-totemporaloverflow
enum class ShowOverflow { kConstrain, kReject };
Maybe<ShowOverflow> ToTemporalOverflow(Isolate* isolate,
                                       Handle<JSReceiver> options,
                                       const char* method);

// #sec-temporal-totemporaldisambiguation
enum class Disambiguation { kCompatible, kEarlier, kLater, kReject };
Maybe<Disambiguation> ToTemporalDisambiguation(Isolate* isolate,
                                               Handle<JSReceiver> options,
                                               const char* method);

// sec-temporal-totemporalroundingmode
enum class RoundingMode { kCeil, kFloor, kTrunc, kHalfExpand };
Maybe<RoundingMode> ToTemporalRoundingMode(Isolate* isolate,
                                           Handle<JSReceiver> options,
                                           const char* method,
                                           RoundingMode fallback);

// #sec-temporal-toshowoffsetoption
enum class ShowOffset { kAuto, kNever };
Maybe<ShowOffset> ToShowOffsetOption(Isolate* isolate,
                                     Handle<JSReceiver> options,
                                     const char* method);

// #sec-temporal-totemporaloffset
enum class Offset { kPrefer, kUse, kIgnore, kReject };
Maybe<Offset> ToTemporalOffset(Isolate* isolate, Handle<JSReceiver> options,
                               const char* method, Offset fallback);

enum class Increment { k1, k10, k100 };

}  // namespace options

struct DateTimeRecordCommon {
  int32_t year;
  int32_t month;
  int32_t day;
  int32_t hour;
  int32_t minute;
  int32_t second;
  int32_t millisecond;
  int32_t microsecond;
  int32_t nanosecond;
};

struct InstantRecord : public DateTimeRecordCommon {
  std::string offset_string;
};
struct ZonedDateTimeRecord : public InstantRecord {
  std::string time_zone_name;
};

struct DateRecord {
  int32_t year;
  int32_t month;
  int32_t day;
  std::string calendar;
};

struct DateTimeRecord : public DateTimeRecordCommon {
  std::string calendar;
};

struct DurationRecord {
  int32_t years;
  int32_t months;
  int32_t weeks;
  int32_t days;
  int32_t hours;
  int32_t minutes;
  int32_t seconds;
  int32_t milliseconds;
  int32_t microseconds;
  int32_t nanoseconds;
};

struct TimeRecord {
  int32_t hour;
  int32_t minute;
  int32_t second;
  int32_t millisecond;
  int32_t microsecond;
  int32_t nanosecond;
  std::string calendar;
};

struct TimeZoneRecord {
  bool z;
  std::string offset_string;
  std::string name;
};

// --------------------------------------------------------------------
// Parser
// Implemented in js-temporal-parser.cc
namespace parser {

// ISO8601 Parsing
// #sec-temporal-parsetemporalinstantstring
Maybe<InstantRecord> ParseTemporalInstantString(Isolate* isolate,
                                                Handle<String> iso_string);

// #sec-temporal-parsetemporalzoneddatetimestring
Maybe<ZonedDateTimeRecord> ParseTemporalZonedDateTimeString(
    Isolate* isolate, Handle<String> iso_string);

// #sec-temporal-parsetemporalcalendarstring
Maybe<std::string> ParseTemporalCalendarString(Isolate* isolate,
                                               Handle<String> iso_string);

// #sec-temporal-parsetemporaldatestring
Maybe<DateRecord> ParseTemporalDateString(Isolate* isolate,
                                          Handle<String> iso_string);

// #sec-temporal-parseisodatetime
Maybe<DateTimeRecord> ParseISODateTime(Isolate* isolate,
                                       Handle<String> iso_string);
// #sec-temporal-parsetemporaldatetimestring
Maybe<DateTimeRecord> ParseTemporalDateTimeString(Isolate* isolate,
                                                  Handle<String> iso_string);
// #sec-temporal-parsetemporaldurationstring
Maybe<DurationRecord> ParseTemporalDurationString(Isolate* isolate,
                                                  Handle<String> iso_string);

// #sec-temporal-parsetemporalmonthdaystring
Maybe<DateRecord> ParseTemporalMonthDayString(Isolate* isolate,
                                              Handle<String> iso_string);

// #sec-temporal-parsetemporaltimestring
Maybe<TimeRecord> ParseTemporalTimeString(Isolate* isolate,
                                          Handle<String> iso_string);

// #sec-temporal-parsetemporaltimezonestring
Maybe<TimeZoneRecord> ParseTemporalTimeZoneString(Isolate* isolate,
                                                  Handle<String> iso_string);

// #sec-temporal-parsetemporaltimezone
Maybe<std::string> ParseTemporalTimeZone(Isolate* isolate,
                                         Handle<String> string);

// #sec-temporal-parsetemporalyearmonthstring
Maybe<DateRecord> ParseTemporalYearMonthString(Isolate* isolate,
                                               Handle<String> iso_string);
MaybeHandle<BigInt> ParseTimeZoneOffsetString(Isolate* isolate,
                                              Handle<String> offset_string);
MaybeHandle<BigInt> ParseTemporalInstant(Isolate* isolate,
                                         Handle<String> iso_string);
}  // namespace parser

// --------------------------------------------------------------------
// Parser
// Implemented in js-temporal-create-object.cc
namespace creator {
// Creator
// #sec-temporal-createtemporaldate
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainDate> CreateTemporalDate(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    int32_t iso_year, int32_t iso_month, int32_t iso_day,
    Handle<JSReceiver> calendar);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainDate> CreateTemporalDate(
    Isolate* isolate, int32_t iso_year, int32_t iso_month, int32_t iso_day,
    Handle<JSReceiver> calendar);

// #sec-temporal-createtemporaldatetime
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainDateTime>
CreateTemporalDateTime(Isolate* isolate, Handle<JSFunction> target,
                       Handle<HeapObject> new_target, int32_t iso_year,
                       int32_t iso_month, int32_t iso_day, int32_t hour,
                       int32_t minute, int32_t second, int32_t millisecond,
                       int32_t microsecond, int32_t nanosecond,
                       Handle<JSReceiver> calendar);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainDateTime>
CreateTemporalDateTime(Isolate* isolate, int32_t iso_year, int32_t iso_month,
                       int32_t iso_day, int32_t hour, int32_t minute,
                       int32_t second, int32_t millisecond, int32_t microsecond,
                       int32_t nanosecond, Handle<JSReceiver> calendar);

// #sec-temporal-createtemporalmonthday
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainMonthDay>
CreateTemporalMonthDay(Isolate* isolate, Handle<JSFunction> target,
                       Handle<HeapObject> new_target, int32_t iso_month,
                       int32_t iso_day, Handle<JSReceiver> calendar,
                       int32_t reference_iso_year);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainMonthDay>
CreateTemporalMonthDay(Isolate* isolate, int32_t iso_month, int32_t iso_day,
                       Handle<JSReceiver> calendar, int32_t reference_iso_year);

// #sec-temporal-createtemporalplaintime
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainTime> CreateTemporalTime(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    int32_t hour, int32_t minute, int32_t second, int32_t millisecond,
    int32_t microsecond, int32_t nanosecond);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainTime> CreateTemporalTime(
    Isolate* isolate, int32_t hour, int32_t minute, int32_t second,
    int32_t millisecond, int32_t microsecond, int32_t nanosecond);

// #sec-temporal-createtemporalyearmonth
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainYearMonth>
CreateTemporalYearMonth(Isolate* isolate, Handle<JSFunction> target,
                        Handle<HeapObject> new_target, int32_t iso_year,
                        int32_t iso_month, Handle<JSReceiver> calendar,
                        int32_t reference_iso_day);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainYearMonth>
CreateTemporalYearMonth(Isolate* isolate, int32_t iso_year, int32_t iso_month,
                        Handle<JSReceiver> calendar, int32_t reference_iso_day);

// #sec-temporal-createtemporalzoneddatetime
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalZonedDateTime>
CreateTemporalZonedDateTime(Isolate* isolate, Handle<JSFunction> target,
                            Handle<HeapObject> new_target,
                            Handle<BigInt> epoch_nanoseconds,
                            Handle<JSReceiver> time_zone,
                            Handle<JSReceiver> calendar);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalZonedDateTime>
CreateTemporalZonedDateTime(Isolate* isolate, Handle<BigInt> epoch_nanoseconds,
                            Handle<JSReceiver> time_zone,
                            Handle<JSReceiver> calendar);

// #sec-temporal-createtemporalcalendar
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalCalendar> CreateTemporalCalendar(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    Handle<String> identifier);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalCalendar> CreateTemporalCalendar(
    Isolate* isolate, Handle<String> identifier);

// #sec-temporal-createtemporalinstant
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalInstant> CreateTemporalInstant(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    Handle<BigInt> epoch_nanoseconds);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalInstant> CreateTemporalInstant(
    Isolate* isolate, Handle<BigInt> epoch_nanoseconds);

// #sec-temporal-createtemporalduration
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalDuration> CreateTemporalDuration(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    int32_t years, int32_t months, int32_t weeks, int32_t days, int32_t hours,
    int32_t minutes, int32_t seconds, int32_t milliseconds,
    int32_t microseconds, int32_t nanoseconds);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalDuration> CreateTemporalDuration(
    Isolate* isolate, int32_t years, int32_t months, int32_t weeks,
    int32_t days, int32_t hours, int32_t minutes, int32_t seconds,
    int32_t milliseconds, int32_t microseconds, int32_t nanoseconds);

// #sec-temporal-createtemporaltimezone
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalTimeZone> CreateTemporalTimeZone(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    Handle<String> identifier);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalTimeZone> CreateTemporalTimeZone(
    Isolate* isolate, const std::string& identifier);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalTimeZone> CreateTemporalTimeZone(
    Isolate* isolate, Handle<String> identifier);

// Special case for UTC, skip string checking
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalTimeZone> CreateTemporalTimeZoneUTC(
    Isolate* isolate);

// #sec-temporal-systeminstant
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalInstant> SystemInstant(
    Isolate* isolate);

// #sec-temporal-systemtimezone
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalTimeZone> SystemTimeZone(
    Isolate* isolate);

V8_WARN_UNUSED_RESULT MaybeHandle<BigInt> SystemUTCEpochNanoseconds(
    Isolate* isolate);

// #sec-temporal-builtintimezonegetplaindatetimefor
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainDateTime>
BuiltinTimeZoneGetPlainDateTimeFor(Isolate* isolate,
                                   Handle<JSReceiver> time_zone,
                                   Handle<JSTemporalInstant> instant,
                                   Handle<JSReceiver> calendar);

// #sec-temporal-builtintimezonegetoffsetstringfor
V8_WARN_UNUSED_RESULT MaybeHandle<String> BuiltinTimeZoneGetOffsetStringFor(
    Isolate* isolate, Handle<JSReceiver> time_zone,
    Handle<JSTemporalInstant> instant);

}  // namespace creator

// --------------------------------------------------------------------
// Converter
// Implemented in js-temporal-to-object.cc
namespace converter {
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainDate> ToTemporalDate(
    Isolate* isolate, Handle<Object> item, Handle<JSReceiver> options);
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainDate> ToTemporalDate(
    Isolate* isolate, Handle<Object> item);
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainDateTime> ToTemporalDateTime(
    Isolate* isolate, Handle<Object> item, Handle<JSReceiver> options);
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainDateTime> ToTemporalDateTime(
    Isolate* isolate, Handle<Object> item);
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainTime> ToTemporalTime(
    Isolate* isolate, Handle<Object> item, options::ShowOverflow overflow);
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainMonthDay> ToTemporalMonthDay(
    Isolate* isolate, Handle<Object> item, Handle<JSReceiver> options);
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainMonthDay> ToTemporalMonthDay(
    Isolate* isolate, Handle<Object> item);
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainYearMonth> ToTemporalYearMonth(
    Isolate* isolate, Handle<Object> item, Handle<JSReceiver> options);
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainYearMonth> ToTemporalYearMonth(
    Isolate* isolate, Handle<Object> item);
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalZonedDateTime>
ToTemporalZonedDateTime(Isolate* isolate, Handle<Object> item,
                        Handle<JSReceiver> options);
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalZonedDateTime>
ToTemporalZonedDateTime(Isolate* isolate, Handle<Object> item);

V8_WARN_UNUSED_RESULT MaybeHandle<JSReceiver> ToTemporalCalendar(
    Isolate* isolate, Handle<Object> item);
V8_WARN_UNUSED_RESULT MaybeHandle<JSReceiver> ToTemporalCalendarWithISODefault(
    Isolate* isolate, Handle<Object> item);
V8_WARN_UNUSED_RESULT MaybeHandle<JSReceiver> ToTemporalCalendarWithISODefault(
    Isolate* isolate, const std::string& id);
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalInstant> ToTemporalInstant(
    Isolate* isolate, Handle<Object> item);
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalDuration> ToTemporalDuration(
    Isolate* isolate, Handle<Object> item);
V8_WARN_UNUSED_RESULT MaybeHandle<JSReceiver> ToTemporalTimeZone(
    Isolate* isolate, Handle<Object> item);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainDateTime> SystemDateTime(
    Isolate* isolate, Handle<Object> temporal_time_zone_like,
    Handle<Object> calendar_like);
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalZonedDateTime> SystemZonedDateTime(
    Isolate* isolate, Handle<Object> temporal_time_zone_like,
    Handle<Object> calendar_like);

// #sec-temporal-compareepochnanoseconds
V8_WARN_UNUSED_RESULT MaybeHandle<Smi> CompareEpochNanoseconds(
    Isolate* isolate, Handle<BigInt> one, Handle<BigInt> two);

}  // namespace converter

// --------------------------------------------------------------------
// StringWriter
// Implemented in js-temporal-to-string.cc
namespace writer {

V8_WARN_UNUSED_RESULT MaybeHandle<String> TemporalDurationToString(
    Isolate* isolate, int32_t years, int32_t months, int32_t weeks,
    int32_t days, int32_t hours, int32_t minutes, int32_t seconds,
    int32_t milliseconds, int32_t microseconds, int32_t nanoseconds,
    options::Precision precision);

V8_WARN_UNUSED_RESULT MaybeHandle<String> TemporalDateToString(
    Isolate* isolate, int32_t iso_year, int32_t iso_month, int32_t iso_day,
    Handle<JSReceiver> calendar, options::ShowCalendar show_calendar);

V8_WARN_UNUSED_RESULT MaybeHandle<String> TemporalTimeToString(
    Isolate* isolate, int32_t hour, int32_t minute, int32_t second,
    int32_t millisecond, int32_t microsecond, int32_t nanosecond,
    options::Precision precision);

V8_WARN_UNUSED_RESULT MaybeHandle<String> TemporalDateTimeToString(
    Isolate* isolate, int32_t iso_year, int32_t iso_month, int32_t iso_day,
    int32_t hour, int32_t minute, int32_t second, int32_t millisecond,
    int32_t microsecond, int32_t nanosecond, Handle<JSReceiver> calendar,
    options::Precision precision, options::ShowCalendar show_calendar);

V8_WARN_UNUSED_RESULT Maybe<std::string> TemporalDateTimeToStdString(
    Isolate* isolate, int32_t iso_year, int32_t iso_month, int32_t iso_day,
    int32_t hour, int32_t minute, int32_t second, int32_t millisecond,
    int32_t microsecond, int32_t nanosecond, Handle<JSReceiver> calendar,
    options::Precision precision, options::ShowCalendar show_calendar);

V8_WARN_UNUSED_RESULT MaybeHandle<String> TemporalYearMonthToString(
    Isolate* isolate, int32_t iso_year, int32_t iso_month, int32_t iso_day,
    Handle<JSReceiver> calendar, options::ShowCalendar show_calendar);

V8_WARN_UNUSED_RESULT MaybeHandle<String> TemporalMonthDayToString(
    Isolate* isolate, int32_t iso_year, int32_t iso_month, int32_t iso_day,
    Handle<JSReceiver> calendar, options::ShowCalendar show_calendar);

V8_WARN_UNUSED_RESULT MaybeHandle<String> TemporalZonedDateTimeToString(
    Isolate* isolate, int32_t iso_year, int32_t iso_month, int32_t iso_day,
    int32_t hour, int32_t minute, int32_t second, int32_t millisecond,
    int32_t microsecond, int32_t nanosecond, Handle<JSReceiver> calendar,
    Handle<JSReceiver> time_zone, options::Precision precision,
    options::ShowCalendar show_calendar, options::ShowTimeZone show_time_zone,
    options::ShowOffset show_offset, options::Increment increment,
    options::Unit unit, options::RoundingMode rounding_mode);

V8_WARN_UNUSED_RESULT MaybeHandle<String> TemporalInstantToString(
    Isolate* isolate, Handle<JSTemporalInstant> handle,
    Handle<Object> time_zone, options::Precision precision);
}  // namespace writer

// --------------------------------------------------------------------
// Field Operator
// Implemented in js-temporal-fields.cc
namespace fields {

// #sec-temporal-preparetemporalfields
V8_WARN_UNUSED_RESULT MaybeHandle<JSObject> PrepareTemporalFields(
    Isolate* isolate, Handle<JSReceiver> fields, Handle<Object> field_names,
    bool require_day, bool require_time_zone);

V8_WARN_UNUSED_RESULT MaybeHandle<JSObject> PrepareTemporalFields(
    Isolate* isolate, Handle<JSReceiver> fields, Handle<FixedArray> field_names,
    bool require_day, bool require_time_zone);

// #sec-temporal-preparepartialtemporalfields
V8_WARN_UNUSED_RESULT MaybeHandle<JSObject> PreparePartialTemporalFields(
    Isolate* isolate, Handle<JSReceiver> fields,
    Handle<FixedArray> field_names);

// #sec-temporal-interprettemporaldatetimefields
V8_WARN_UNUSED_RESULT Maybe<DateTimeRecord> InterpretTemporalDateTimeFields(
    Isolate* isolate, Handle<JSReceiver> calendar, Handle<JSReceiver> fields,
    Handle<JSReceiver> options);

V8_WARN_UNUSED_RESULT Maybe<TimeRecord> ToTemporalTimeRecord(
    Isolate* isolate, Handle<JSReceiver> fields);

// #sec-temporal-totemporaldurationrecord
Maybe<DurationRecord> ToTemporalDurationRecord(
    Isolate* isolate, Handle<JSReceiver> temporal_duration_like);

// #sec-temporal-tolimitedtemporalduration
Maybe<DurationRecord> ToLimitedTemporalDuration(
    Isolate* isolate, Handle<Object> temporal_duration_like,
    std::set<options::Unit> disallowed_fields);

}  // namespace fields

Maybe<bool> DifferenceISODate(Isolate* isolate, int32_t y1, int32_t m1,
                              int32_t d1, int32_t y2, int32_t m2, int32_t d2,
                              options::Unit largest_unit, int32_t* out_years,
                              int32_t* out_months, int32_t* out_weeks,
                              int32_t* out_days, const char* service);

// #sec-temporal-regulateisodate
Maybe<bool> RegulateISODate(Isolate* isolate, int32_t* year, int32_t* month,
                            int32_t* day, options::ShowOverflow overflow);
Maybe<bool> RegulateTime(Isolate* isolate, int32_t* hour, int32_t* minute,
                         int32_t* second, int32_t* millisecond,
                         int32_t* microsecond, int32_t* nanosecond,
                         options::ShowOverflow overflow);

// #sec-temporal-addisodate
Maybe<bool> AddISODate(Isolate* isolate, int32_t year, int32_t month,
                       int32_t day, int32_t years, int32_t months,
                       int32_t weeks, int32_t days,
                       options::ShowOverflow overflow, int32_t* out_year,
                       int32_t* out_month, int32_t* out_day);

void BalanceISODate(Isolate* isolate, int32_t* year, int32_t* month,
                    int32_t* day);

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
inline DurationRecord BalanceTime(int32_t hour, int32_t minute, int32_t second,
                                  int32_t millisecond, int32_t microsecond,
                                  int32_t nanosecond) {
  DurationRecord ret;
  ret.years = ret.months = ret.weeks = 0;
  // 1. Assert: hour, minute, second, millisecond, microsecond, and nanosecond
  // are integers.
  // 2. Set microsecond to microsecond + floor(nanosecond / 1000).
  ret.microseconds =
      microsecond + nanosecond / 1000 + ((nanosecond < 0) ? -1 : 0);
  // 3. Set nanosecond to nanosecond modulo 1000.
  ret.nanoseconds = ((nanosecond % 1000) + 1000) % 1000;
  // 4. Set millisecond to millisecond + floor(microsecond / 1000).
  ret.milliseconds =
      millisecond + ret.microseconds / 1000 + ((ret.microseconds < 0) ? -1 : 0);
  // 5. Set microsecond to microsecond modulo 1000.
  ret.microseconds = ((ret.microseconds % 1000) + 1000) % 1000;
  // 6. Set second to second + floor(millisecond / 1000).
  ret.seconds =
      second + ret.milliseconds / 1000 + ((ret.milliseconds < 0) ? -1 : 0);
  // 7. Set millisecond to millisecond modulo 1000.
  ret.milliseconds = ((ret.milliseconds % 1000) + 1000) % 1000;
  // 8. Set minute to minute + floor(second / 60).
  ret.minutes = minute + ret.seconds / 60 + ((ret.seconds < 0) ? -1 : 0);
  // 9. Set second to second modulo 60.
  ret.seconds = ((ret.seconds % 60) + 60) % 60;
  // 10. Set hour to hour + floor(minute / 60).
  ret.hours = hour + ret.minutes / 60 + ((ret.minutes < 0) ? -1 : 0);
  // 11. Set minute to minute modulo 60.
  ret.minutes = ((ret.minutes % 60) + 60) % 60;
  // 12. Let days be floor(hour / 24).
  ret.days = ret.hours / 24 + ((ret.hours < 0) ? -1 : 0);
  // 13. Set hour to hour modulo 24.
  ret.hours = ((ret.hours % 24) + 24) % 24;
  // 14. Return the new Record { [[Days]]: days, [[Hour]]: hour, [[Minute]]:
  // minute, [[Second]]: second, [[Millisecond]]: millisecond, [[Microsecond]]:
  // microsecond, [[Nanosecond]]: nanosecond }.
  return ret;
}

// #sec-temporal-addtime
inline DurationRecord AddTime(int32_t hour, int32_t minute, int32_t second,
                              int32_t millisecond, int32_t microsecond,
                              int32_t nanosecond, int32_t hours,
                              int32_t minutes, int32_t seconds,
                              int32_t milliseconds, int32_t microseconds,
                              int32_t nanoseconds) {
  // 1. Assert: hour, minute, second, millisecond, microsecond, nanosecond,
  // hours, minutes, seconds, milliseconds, microseconds, and nanoseconds are
  // integers.
  // 2. Let hour be hour + hours.
  return BalanceTime(hour + hours,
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

// #sec-temporal-adddatetime
Maybe<DurationRecord> AddDateTime(
    Isolate* isolate, int32_t year, int32_t month, int32_t day, int32_t hour,
    int32_t minute, int32_t second, int32_t millisecond, int32_t microsecond,
    int32_t nanosecond, Handle<JSReceiver> calendar, int32_t years,
    int32_t months, int32_t weeks, int32_t days, int32_t hours, int32_t minutes,
    int32_t seconds, int32_t milliseconds, int32_t microseconds,
    int32_t nanoseconds, Handle<JSReceiver> options);
}  // namespace temporal

}  // namespace internal
}  // namespace v8
#include "src/objects/object-macros-undef.h"
#endif  // V8_OBJECTS_JS_TEMPORAL_H_
