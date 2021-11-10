// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_TEMPORAL_TEMPORAL_PARSER_H_
#define V8_TEMPORAL_TEMPORAL_PARSER_H_

#include "src/execution/isolate.h"

namespace v8 {
namespace internal {

/**
 * ParsedResult contains the parsed result of ISO 8601 grammar
 * documented in #sec-temporal-iso8601grammar
 * for TemporalInstantString, TemporalZonedDateTimeString,
 * TemporalCalendarString, TemporalDateString, TemporalDateTimeString,
 * TemporalMonthDayString, TemporalRelativeToString, TemporalTimeString,
 * TemporalTimeZoneString, and TemporalYearMonthString. For all the fields
 * represented by int32_t, a special value kMinInt31 is used to represent the
 * field is "undefined" after parsing.
 */
struct ParsedResult {
  int32_t date_year;    // DateYear production
  int32_t date_month;   // DateMonth production
  int32_t date_day;     // DateDay production
  int32_t time_hour;    // TimeHour production
  int32_t time_minute;  // TimeMinute production
  int32_t time_second;  // TimeSecond production
  int32_t
      time_nanosecond;  // TimeFractionalPart production stored in nanosecond
  int32_t tzuo_sign;    // TimeZoneUTCOffsetSign production
  int32_t tzuo_hour;    // TimeZoneUTCOffsetHour production
  int32_t tzuo_minute;  // TimeZoneUTCOffsetMinute production
  int32_t tzuo_second;  // TimeZoneUTCOffsetSecond production
  int32_t
      tzuo_nanosecond;   // TimeZoneUTCOffsetFractionalPart stored in nanosecond
  bool utc_designator;   // UTCDesignator is presented
  std::string tzi_name;  // TimeZoneIANAName production
  std::string calendar_name;  // CalendarName production

  ParsedResult() { this->clear(); }

  inline bool date_year_is_undefined() const { return date_year == kMinInt31; }
  inline bool date_month_is_undefined() const {
    return date_month == kMinInt31;
  }
  inline bool date_day_is_undefined() const { return date_day == kMinInt31; }
  inline bool time_hour_is_undefined() const { return time_hour == kMinInt31; }
  inline bool time_minute_is_undefined() const {
    return time_minute == kMinInt31;
  }
  inline bool time_second_is_undefined() const {
    return time_second == kMinInt31;
  }
  inline bool time_nanosecond_is_undefined() const {
    return time_nanosecond == kMinInt31;
  }
  inline bool tzuo_hour_is_undefined() const { return tzuo_hour == kMinInt31; }
  inline bool tzuo_minute_is_undefined() const {
    return tzuo_minute == kMinInt31;
  }
  inline bool tzuo_second_is_undefined() const {
    return tzuo_second == kMinInt31;
  }
  inline bool tzuo_sign_is_undefined() const { return tzuo_sign == kMinInt31; }
  inline bool tzuo_nanosecond_is_undefined() const {
    return tzuo_nanosecond == kMinInt31;
  }

  // Set the fields to "undefined" state
  inline void clear_date_year() { date_year = kMinInt31; }
  inline void clear_date_month() { date_month = kMinInt31; }
  inline void clear_date_day() { date_day = kMinInt31; }
  inline void clear_time_hour() { time_hour = kMinInt31; }
  inline void clear_time_minute() { time_minute = kMinInt31; }
  inline void clear_time_second() { time_second = kMinInt31; }
  inline void clear_time_nanosecond() { time_nanosecond = kMinInt31; }
  inline void clear_tzuo_hour() { tzuo_hour = kMinInt31; }
  inline void clear_tzuo_minute() { tzuo_minute = kMinInt31; }
  inline void clear_tzuo_second() { tzuo_second = kMinInt31; }
  inline void clear_tzuo_nanosecond() { tzuo_nanosecond = kMinInt31; }
  inline void clear_tzuo_sign() { tzuo_sign = kMinInt31; }

  void clear() {
    clear_date_year();
    clear_date_month();
    clear_date_day();
    clear_time_hour();
    clear_time_minute();
    clear_time_second();
    clear_time_nanosecond();
    clear_tzuo_sign();
    clear_tzuo_hour();
    clear_tzuo_minute();
    clear_tzuo_second();
    clear_tzuo_nanosecond();
    utc_designator = false;
    tzi_name.clear();
    calendar_name.clear();
  }
};

/**
 * ParsedDuration contains the parsed result of ISO 8601 grammar
 * documented in #prod-TemporalDurationString
 * for TemporalDurationString.
 */
struct ParsedDuration {
  int64_t sign;            // Sign production
  int64_t years;           // DurationYears production
  int64_t months;          // DurationMonths production
  int64_t weeks;           // DurationWeeks production
  int64_t days;            // DurationDays production
  int64_t whole_hours;     // DurationWholeHours production
  int64_t hours_fraction;  // DurationHoursFraction, in unit of 1 / 1e9 hours
  int64_t whole_minutes;   // DurationWholeMinutes production
  int64_t
      minutes_fraction;   // DurationMinuteFraction, in unit of 1 / 1e9 minutes
  int64_t whole_seconds;  // DurationWholeSeconds production
  int64_t seconds_fraction;  // DurationSecondFraction, in unit of nanosecond (1
                             // / 1e9 seconds).

  ParsedDuration() { this->clear(); }

  void clear() {
    sign = 1;
    years = months = weeks = days = whole_hours = hours_fraction =
        whole_minutes = minutes_fraction = whole_seconds = seconds_fraction = 0;
  }
};

/**
 * TemporalParser is low level parsing functions to support the implementation
 * of various ParseTemporal*String Abstract Operations listed after
 * #sec-temporal-parsetemporalinstantstring.
 * All the methods take an Isolate, a Handle<String> as input, and also a
 * pointer to a bool to answer the "satisfy the syntax of a Temporal*String"
 * question and return the parsed result.
 */
class V8_EXPORT_PRIVATE TemporalParser {
 public:
#define DEFINE_PARSE_METHOD(R, NAME)                                   \
  V8_EXPORT_PRIVATE V8_WARN_UNUSED_RESULT static Maybe<R> Parse##NAME( \
      Isolate* isolate, Handle<String> iso_string, bool* satisfy)
  DEFINE_PARSE_METHOD(ParsedResult, TemporalDateString);
  DEFINE_PARSE_METHOD(ParsedResult, TemporalDateTimeString);
  DEFINE_PARSE_METHOD(ParsedResult, TemporalTimeString);
  DEFINE_PARSE_METHOD(ParsedResult, TemporalYearMonthString);
  DEFINE_PARSE_METHOD(ParsedResult, TemporalMonthDayString);
  DEFINE_PARSE_METHOD(ParsedResult, TemporalInstantString);
  DEFINE_PARSE_METHOD(ParsedResult, TemporalZonedDateTimeString);
  DEFINE_PARSE_METHOD(ParsedResult, TemporalTimeZoneString);
  DEFINE_PARSE_METHOD(ParsedResult, TemporalRelativeToString);
  DEFINE_PARSE_METHOD(ParsedResult, TemporalCalendarString);
  DEFINE_PARSE_METHOD(ParsedDuration, TemporalDurationString);
  DEFINE_PARSE_METHOD(ParsedResult, TimeZoneNumericUTCOffset);
};
#undef DEFINE_PARSE_METHOD

}  // namespace internal
}  // namespace v8

#endif  // V8_TEMPORAL_TEMPORAL_PARSER_H_
