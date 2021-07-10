// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <iomanip>
#include <sstream>

#include "src/date/dateparser-inl.h"
#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-objects-inl.h"
#include "src/objects/js-temporal.h"

namespace v8 {
namespace internal {
using temporal::IsValidISODate;
using temporal::IsValidTime;

#define PARSER_UNIMPLEMENTED UNIMPLEMENTED

namespace temporal {
namespace parser {
// #sec-temporal-parsetemporalinstantstring
Maybe<InstantRecord> ParseTemporalInstantString(Isolate* isolate,
                                                Handle<String> iso_string) {
  InstantRecord result;
  result.year = result.month = result.day = result.hour = result.minute =
      result.second = result.millisecond = result.microsecond =
          result.nanosecond = 1;
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  PARSER_UNIMPLEMENTED();
  return Just(result);
}

// #sec-temporal-parsetemporalzoneddatetimestring
Maybe<ZonedDateTimeRecord> ParseTemporalZonedDateTimeString(
    Isolate* isolate, Handle<String> iso_string) {
  ZonedDateTimeRecord result;
  result.year = result.month = result.day = result.hour = result.minute =
      result.second = result.millisecond = result.microsecond =
          result.nanosecond = 2;
  printf("TBW %s\n", __PRETTY_FUNCTION__);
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
  printf("TBW %s\n", __PRETTY_FUNCTION__);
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
  // TODO(ftang)
  // 2. If isoString does not satisfy the syntax of a TemporalDateString
  // (see 13.33), then a. Throw a RangeError exception.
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
    return Nothing<DateTimeRecord>();
  }

  printf("Y=%f M=%f D=%f h=%f m=%f s=%f ms=%f os=%f\n", out[DateParser::YEAR],
         out[DateParser::MONTH], out[DateParser::DAY], out[DateParser::HOUR],
         out[DateParser::MINUTE], out[DateParser::SECOND],
         out[DateParser::MILLISECOND], out[DateParser::UTC_OFFSET]);
  DateTimeRecord result;
  result.year = out[DateParser::YEAR];
  result.month = out[DateParser::MONTH] + 1;
  result.day = out[DateParser::DAY];
  // 16. If ! IsValidISODate(year, month, day) is false, throw a RangeError
  // exception.
  if (!IsValidISODate(result.year, result.month, result.day)) {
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
  if (!IsValidTime(result.hour, result.minute, result.second,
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

// #sec-temporal-parsetemporaldurationstring
Maybe<DurationRecord> ParseTemporalDurationString(Isolate* isolate,
                                                  Handle<String> iso_string) {
  DurationRecord result;
  result.years = result.months = result.weeks = result.days = result.hours =
      result.minutes = result.seconds = result.milliseconds =
          result.microseconds = result.nanoseconds = 6;
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  PARSER_UNIMPLEMENTED();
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

}  // namespace parser
}  // namespace temporal

}  // namespace internal
}  // namespace v8
