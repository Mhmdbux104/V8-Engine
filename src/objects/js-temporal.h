// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_JS_TEMPORAL_H_
#define V8_OBJECTS_JS_TEMPORAL_H_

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

// Abstraction Operations defined in
// #sec-temporal-abstract-ops
class JSTemporal {
 public:
  enum class Unit {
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

  enum class Precision {
    k0,
    k1,
    k2,
    k3,
    k4,
    k5,
    k6,
    k7,
    k8,
    k9,
    kAuto,
    kMinute
  };

  // #sec-temporal-toshowcalendaroption
  enum class ShowCalendar { kAuto, kAlways, kNever };

  enum class Increment { k1, k10, k100 };

  // TODO(ftang) Merged with Intl::GetOptionsObject
  // #sec-getoptionsobject
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSReceiver> GetOptionsObject(
      Isolate* isolate, Handle<Object> options, const char* service);

  static bool IsValidISODate(int32_t year, int32_t month, int32_t day);

  inline static bool IsValidTime(int32_t hour, int32_t minute, int32_t second,
                                 int32_t millisecond, int32_t microsecond,
                                 int32_t nanosecond) {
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

  // --------------------------------------------------------------------
  // Creator

  // #sec-temporal-createtemporaldate
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalPlainDate>
  CreateTemporalDate(Isolate* isolate, Handle<JSFunction> target,
                     Handle<HeapObject> new_target, int32_t iso_year,
                     int32_t iso_month, int32_t iso_day,
                     Handle<JSObject> calendar);

  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalPlainDate>
  CreateTemporalDate(Isolate* isolate, int32_t iso_year, int32_t iso_month,
                     int32_t iso_day, Handle<JSObject> calendar);

  // #sec-temporal-createtemporaldatetime
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalPlainDateTime>
  CreateTemporalDateTime(Isolate* isolate, Handle<JSFunction> target,
                         Handle<HeapObject> new_target, int32_t iso_year,
                         int32_t iso_month, int32_t iso_day, int32_t hour,
                         int32_t minute, int32_t second, int32_t millisecond,
                         int32_t microsecond, int32_t nanosecond,
                         Handle<JSObject> calendar);

  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalPlainDateTime>
  CreateTemporalDateTime(Isolate* isolate, int32_t iso_year, int32_t iso_month,
                         int32_t iso_day, int32_t hour, int32_t minute,
                         int32_t second, int32_t millisecond,
                         int32_t microsecond, int32_t nanosecond,
                         Handle<JSObject> calendar);

  // #sec-temporal-createtemporalmonthday
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalPlainMonthDay>
  CreateTemporalMonthDay(Isolate* isolate, Handle<JSFunction> target,
                         Handle<HeapObject> new_target, int32_t iso_month,
                         int32_t iso_day, Handle<JSObject> calendar,
                         int32_t reference_iso_year);

  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalPlainMonthDay>
  CreateTemporalMonthDay(Isolate* isolate, int32_t iso_month, int32_t iso_day,
                         Handle<JSObject> calendar, int32_t reference_iso_year);

  // #sec-temporal-createtemporalplaintime
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalPlainTime>
  CreateTemporalTime(Isolate* isolate, Handle<JSFunction> target,
                     Handle<HeapObject> new_target, int32_t hour,
                     int32_t minute, int32_t second, int32_t millisecond,
                     int32_t microsecond, int32_t nanosecond);

  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalPlainTime>
  CreateTemporalTime(Isolate* isolate, int32_t hour, int32_t minute,
                     int32_t second, int32_t millisecond, int32_t microsecond,
                     int32_t nanosecond);

  // #sec-temporal-createtemporalyearmonth
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalPlainYearMonth>
  CreateTemporalYearMonth(Isolate* isolate, Handle<JSFunction> target,
                          Handle<HeapObject> new_target, int32_t iso_year,
                          int32_t iso_month, Handle<JSObject> calendar,
                          int32_t reference_iso_day);

  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalPlainYearMonth>
  CreateTemporalYearMonth(Isolate* isolate, int32_t iso_year, int32_t iso_month,
                          Handle<JSObject> calendar, int32_t reference_iso_day);

  // #sec-temporal-createtemporalzoneddatetime
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalZonedDateTime>
  CreateTemporalZonedDateTime(Isolate* isolate, Handle<JSFunction> target,
                              Handle<HeapObject> new_target,
                              Handle<BigInt> epoch_nanoseconds,
                              Handle<JSObject> time_zone,
                              Handle<JSObject> calendar);

  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalZonedDateTime>
  CreateTemporalZonedDateTime(Isolate* isolate,
                              Handle<BigInt> epoch_nanoseconds,
                              Handle<JSObject> time_zone,
                              Handle<JSObject> calendar);

  // #sec-temporal-createtemporalcalendar
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalCalendar>
  CreateTemporalCalendar(Isolate* isolate, Handle<JSFunction> target,
                         Handle<HeapObject> new_target,
                         Handle<String> identifier);

  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalCalendar>
  CreateTemporalCalendar(Isolate* isolate, Handle<String> identifier);

  // #sec-temporal-createtemporalinstant
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalInstant>
  CreateTemporalInstant(Isolate* isolate, Handle<JSFunction> target,
                        Handle<HeapObject> new_target,
                        Handle<BigInt> epoch_nanoseconds);

  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalInstant>
  CreateTemporalInstant(Isolate* isolate, Handle<BigInt> epoch_nanoseconds);

  // #sec-temporal-createtemporalduration
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalDuration>
  CreateTemporalDuration(Isolate* isolate, Handle<JSFunction> target,
                         Handle<HeapObject> new_target, int32_t years,
                         int32_t months, int32_t weeks, int32_t days,
                         int32_t hours, int32_t minutes, int32_t seconds,
                         int32_t milliseconds, int32_t microseconds,
                         int32_t nanoseconds);

  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalDuration>
  CreateTemporalDuration(Isolate* isolate, int32_t years, int32_t months,
                         int32_t weeks, int32_t days, int32_t hours,
                         int32_t minutes, int32_t seconds, int32_t milliseconds,
                         int32_t microseconds, int32_t nanoseconds);

  // #sec-temporal-createtemporalzoneddatetime
  // #sec-temporal-createtemporaltimezone
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalTimeZone>
  CreateTemporalTimeZone(Isolate* isolate, Handle<JSFunction> target,
                         Handle<HeapObject> new_target,
                         Handle<String> identifier);

  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalTimeZone>
  CreateTemporalTimeZone(Isolate* isolate, Handle<String> identifier);

  // --------------------------------------------------------------------
  // StringWriter
  // Implemented in js-temporal-to-string.cc
  static const std::string FormatSecondsStringPart(int32_t second,
                                                   int32_t millisecond,
                                                   int32_t microsecond,
                                                   int32_t nanosecond,
                                                   Precision precision);
  static const std::string FormatCalendarAnnotation(
      const std::string& calendar_id, ShowCalendar show_calendar);
  static const std::string PadISOYear(int32_t iso_year);

  // --------------------------------------------------------------------
  // Parser
  // Implemented in js-temporal-parser.cc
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
  // ISO8601 Parsing
  // #sec-temporal-parsetemporalinstantstring
  struct InstantRecord : public DateTimeRecordCommon {
    std::string offset_string;
  };
  static Maybe<InstantRecord> ParseTemporalInstantString(
      Isolate* isolate, Handle<String> iso_string);

  // #sec-temporal-parsetemporalzoneddatetimestring
  struct ZonedDateTimeRecord : public InstantRecord {
    std::string time_zone_name;
  };
  static Maybe<ZonedDateTimeRecord> ParseTemporalZonedDateTimeString(
      Isolate* isolate, Handle<String> iso_string);

  // #sec-temporal-parsetemporalcalendarstring
  static Maybe<std::string> ParseTemporalCalendarString(
      Isolate* isolate, Handle<String> iso_string);

  // #sec-temporal-parsetemporaldatestring
  struct DateRecord {
    int32_t year;
    int32_t month;
    int32_t day;
    std::string calendar;
  };
  static Maybe<DateRecord> ParseTemporalDateString(Isolate* isolate,
                                                   Handle<String> iso_string);

  // #sec-temporal-parseisodatetime
  struct DateTimeRecord : public DateTimeRecordCommon {
    std::string calendar;
  };
  static Maybe<DateTimeRecord> ParseISODateTime(Isolate* isolate,
                                                Handle<String> iso_string);
  // #sec-temporal-parsetemporaldatetimestring
  static Maybe<DateTimeRecord> ParseTemporalDateTimeString(
      Isolate* isolate, Handle<String> iso_string);
  // #sec-temporal-parsetemporaldurationstring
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
  static Maybe<DurationRecord> ParseTemporalDurationString(
      Isolate* isolate, Handle<String> iso_string);

  // #sec-temporal-parsetemporalmonthdaystring
  static Maybe<DateRecord> ParseTemporalMonthDayString(
      Isolate* isolate, Handle<String> iso_string);

  // #sec-temporal-parsetemporaltimestring
  struct TimeRecord {
    int32_t hour;
    int32_t minute;
    int32_t second;
    int32_t millisecond;
    int32_t microsecond;
    int32_t nanosecond;
    std::string calendar;
  };
  static Maybe<TimeRecord> ParseTemporalTimeString(Isolate* isolate,
                                                   Handle<String> iso_string);

  // #sec-temporal-parsetemporaltimezonestring
  struct TimeZoneRecord {
    bool z;
    std::string offset_string;
    std::string name;
  };
  static Maybe<TimeZoneRecord> ParseTemporalTimeZoneString(
      Isolate* isolate, Handle<String> iso_string);

  // #sec-temporal-parsetemporalyearmonthstring
  static Maybe<DateRecord> ParseTemporalYearMonthString(
      Isolate* isolate, Handle<String> iso_string);

  // --------------------------------------------------------------------
  // Converter
  // Implemented in js-temporal-to-object.cc
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalPlainDate> ToTemporalDate(
      Isolate* isolate, Handle<Object> item, Handle<JSReceiver> options);
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalPlainDateTime>
  ToTemporalDateTime(Isolate* isolate, Handle<Object> item,
                     Handle<JSReceiver> options);
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalPlainTime> ToTemporalTime(
      Isolate* isolate, Handle<Object> item, Handle<JSReceiver> options);
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalPlainMonthDay>
  ToTemporalMonthDay(Isolate* isolate, Handle<Object> item,
                     Handle<JSReceiver> options);
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalPlainYearMonth>
  ToTemporalYearMonth(Isolate* isolate, Handle<Object> item,
                      Handle<JSReceiver> options);
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalZonedDateTime>
  ToTemporalZonedDateTime(Isolate* isolate, Handle<Object> item,
                          Handle<JSReceiver> options);

  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalCalendar>
  ToTemporalCalendar(Isolate* isolate, Handle<Object> item);
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalCalendar>
  ToTemporalCalendarWithISODefault(Isolate* isolate, Handle<Object> item);
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalCalendar>
  ToTemporalCalendarWithISODefault(Isolate* isolate, const std::string& id);
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalInstant> ToTemporalInstant(
      Isolate* isolate, Handle<Object> item);
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalDuration>
  ToTemporalDuration(Isolate* isolate, Handle<Object> item);
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalTimeZone>
  ToTemporalTimeZone(Isolate* isolate, Handle<Object> item);
};

}  // namespace internal
}  // namespace v8
#include "src/objects/object-macros-undef.h"
#endif  // V8_OBJECTS_JS_TEMPORAL_H_
