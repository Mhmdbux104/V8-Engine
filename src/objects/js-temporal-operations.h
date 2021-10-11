// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_JS_TEMPORAL_OPERATIONS_H_
#define V8_OBJECTS_JS_TEMPORAL_OPERATIONS_H_

#include "src/execution/isolate.h"

namespace v8 {
namespace internal {
namespace temporal {

/**
 * This header declare the Abstract Operations defined in the
 * Temporal spec with the enum and struct for them.
 */

// Struct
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
  std::string calendar;
  bool time_zone_z;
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
  double years;
  double months;
  double weeks;
  double days;
  double hours;
  double minutes;
  double seconds;
  double milliseconds;
  double microseconds;
  double nanoseconds;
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

// Options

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

V8_WARN_UNUSED_RESULT Handle<String> UnitToString(Isolate* isolate, Unit unit);
// #sec-temporal-defaulttemporallargestunit
V8_WARN_UNUSED_RESULT Unit
DefaultTemporalLargestUnit(Isolate* isolate, const DurationRecord& duration);

// #sec-temporal-largeroftwotemporalunits
V8_WARN_UNUSED_RESULT Unit LargerOfTwoTemporalUnits(Isolate* isolate, Unit u1,
                                                    Unit u2);

// #sec-temporal-tolargesttemporalunit
V8_WARN_UNUSED_RESULT Maybe<Unit> ToLargestTemporalUnit(
    Isolate* isolate, Handle<JSReceiver> normalized_options,
    std::set<Unit> disallowed_units, Unit fallback, Unit auto_value,
    const char* method);
// #sec-temporal-tolargesttemporalunit
V8_WARN_UNUSED_RESULT Maybe<Unit> ToSmallestTemporalUnit(
    Isolate* isolate, Handle<JSReceiver> normalized_options,
    std::set<Unit> disallowed_units, Unit fallback, const char* method);
// #sec-temporal-tolargesttemporalunit
V8_WARN_UNUSED_RESULT Maybe<Unit> ToTemporalDurationTotalUnit(
    Isolate* isolate, Handle<JSReceiver> normalized_options,
    const char* method);
// #sec-temporal-validatetemporalunitrange
V8_WARN_UNUSED_RESULT Maybe<bool> ValidateTemporalUnitRange(Isolate* isolate,
                                                            Unit largest_unit,
                                                            Unit smallest_unit,
                                                            const char* method);

// #sec-temporal-maximumtemporaldurationroundingincrement
V8_WARN_UNUSED_RESULT Maybe<bool> MaximumTemporalDurationRoundingIncrement(
    Isolate* isolate, Unit unit, double* maximum);

enum class Precision { k0, k1, k2, k3, k4, k5, k6, k7, k8, k9, kAuto, kMinute };

// #sec-temporal-toshowcalendaroption
enum class ShowCalendar { kAuto, kAlways, kNever };

V8_WARN_UNUSED_RESULT Maybe<ShowCalendar> ToShowCalendarOption(
    Isolate* isolate, Handle<JSReceiver> options, const char* method);

// #sec-temporal-toshowtimezonenameoption
enum class ShowTimeZone { kAuto, kNever };
V8_WARN_UNUSED_RESULT Maybe<ShowTimeZone> ToShowTimeZoneNameOption(
    Isolate* isolate, Handle<JSReceiver> options, const char* method);

// #sec-temporal-totemporaloverflow
enum class ShowOverflow { kConstrain, kReject };
V8_WARN_UNUSED_RESULT Maybe<ShowOverflow> ToTemporalOverflow(
    Isolate* isolate, Handle<JSReceiver> options, const char* method);

V8_WARN_UNUSED_RESULT Handle<String> ShowOverflowToString(
    Isolate* isolate, ShowOverflow overflow);

// #sec-temporal-totemporaldisambiguation
enum class Disambiguation { kCompatible, kEarlier, kLater, kReject };
V8_WARN_UNUSED_RESULT Maybe<Disambiguation> ToTemporalDisambiguation(
    Isolate* isolate, Handle<JSReceiver> options, const char* method);

// sec-temporal-totemporalroundingmode
enum class RoundingMode { kCeil, kFloor, kTrunc, kHalfExpand };
V8_WARN_UNUSED_RESULT Maybe<RoundingMode> ToTemporalRoundingMode(
    Isolate* isolate, Handle<JSReceiver> options, RoundingMode fallback,
    const char* method);

// #sec-temporal-negatetemporalroundingmode
V8_WARN_UNUSED_RESULT RoundingMode
NegateTemporalRoundingMode(Isolate* isolate, RoundingMode rounding_mode);

// #sec-temporal-toshowoffsetoption
enum class ShowOffset { kAuto, kNever };
V8_WARN_UNUSED_RESULT Maybe<ShowOffset> ToShowOffsetOption(
    Isolate* isolate, Handle<JSReceiver> options, const char* method);

// #sec-temporal-totemporaloffset
enum class Offset { kPrefer, kUse, kIgnore, kReject };
V8_WARN_UNUSED_RESULT Maybe<Offset> ToTemporalOffset(Isolate* isolate,
                                                     Handle<JSReceiver> options,
                                                     Offset fallback,
                                                     const char* method);

V8_WARN_UNUSED_RESULT Maybe<bool> ToSecondsStringPrecision(
    Isolate* isolate, Handle<JSReceiver> options, Precision* precision,
    double* increment, Unit* unit, const char* method);

V8_WARN_UNUSED_RESULT Maybe<int> ToTemporalRoundingIncrement(
    Isolate* isolate, Handle<JSReceiver> normalized_options, int dividen,
    bool dividen_is_defined, bool inclusive, const char* method);

V8_WARN_UNUSED_RESULT Maybe<int> ToTemporalDateTimeRoundingIncrement(
    Isolate* isolate, Handle<JSReceiver> normalized_options, Unit smallest_unit,
    const char* method);

V8_WARN_UNUSED_RESULT MaybeHandle<Object> ToIntegerThrowOnInfinity(
    Isolate* isoalte, Handle<Object> num);

V8_WARN_UNUSED_RESULT MaybeHandle<Object> ToPositiveInteger(Isolate* isoalte,
                                                            Handle<Object> num);

V8_WARN_UNUSED_RESULT Maybe<bool> RejectTemporalCalendarType(
    Isolate* isolate, Handle<Object> object);

// Field Operations

// #sec-temporal-mergelargestunitoption
V8_WARN_UNUSED_RESULT MaybeHandle<JSObject> MergeLargestUnitOption(
    Isolate* isolate, Handle<JSReceiver> options, Unit largest_unit);

// #sec-temporal-preparetemporalfields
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
    Handle<JSReceiver> options, const char* method);

V8_WARN_UNUSED_RESULT Maybe<TimeRecord> ToTemporalTimeRecord(
    Isolate* isolate, Handle<JSReceiver> fields, const char* method);

// #sec-temporal-totemporaldurationrecord
V8_WARN_UNUSED_RESULT Maybe<DurationRecord> ToTemporalDurationRecord(
    Isolate* isolate, Handle<JSReceiver> temporal_duration_like,
    const char* method);

// #sec-temporal-tolimitedtemporalduration
V8_WARN_UNUSED_RESULT Maybe<DurationRecord> ToLimitedTemporalDuration(
    Isolate* isolate, Handle<Object> temporal_duration_like,
    std::set<Unit> disallowed_fields, const char* method);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainDateTime> MoveRelativeDate(
    Isolate* isolate, Handle<JSReceiver> calendar,
    Handle<JSTemporalPlainDateTime> relative_to,
    Handle<JSTemporalDuration> duration, double* result_days,
    const char* method);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalZonedDateTime>
MoveRelativeZonedDateTime(Isolate* isolate,
                          Handle<JSTemporalZonedDateTime> zoned_date_time,
                          double years, double months, double weeks,
                          double days, const char* method);

// CreateTemporal*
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
    double years, double months, double weeks, double days, double hours,
    double minutes, double seconds, double milliseconds, double microseconds,
    double nanoseconds);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalDuration> CreateTemporalDuration(
    Isolate* isolate, double years, double months, double weeks, double days,
    double hours, double minutes, double seconds, double milliseconds,
    double microseconds, double nanoseconds);

// #sec-temporal-createnegatedtemporalduration
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalDuration>
CreateNegatedTemporalDuration(Isolate* isolate,
                              Handle<JSTemporalDuration> duration);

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

// #sec-temporal-builtintimezonegetinstantfor
V8_WARN_UNUSED_RESULT
MaybeHandle<JSTemporalInstant> BuiltinTimeZoneGetInstantFor(
    Isolate* isolate, Handle<JSReceiver> time_zone,
    Handle<JSTemporalPlainDateTime> date_time, Disambiguation disambiguation);

// ToTemporal*
//
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainDate> ToTemporalDate(
    Isolate* isolate, Handle<Object> item, Handle<JSReceiver> options,
    const char* method);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainDate> ToTemporalDate(
    Isolate* isolate, Handle<Object> item, const char* method);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainDateTime> ToTemporalDateTime(
    Isolate* isolate, Handle<Object> item, Handle<JSReceiver> options,
    const char* method);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainDateTime> ToTemporalDateTime(
    Isolate* isolate, Handle<Object> item, const char* method);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainTime> ToTemporalTime(
    Isolate* isolate, Handle<Object> item, ShowOverflow overflow,
    const char* method);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainTime> ToTemporalTime(
    Isolate* isolate, Handle<Object> item, const char* method);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainMonthDay> ToTemporalMonthDay(
    Isolate* isolate, Handle<Object> item, Handle<JSReceiver> options,
    const char* method);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainMonthDay> ToTemporalMonthDay(
    Isolate* isolate, Handle<Object> item, const char* method);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainYearMonth> ToTemporalYearMonth(
    Isolate* isolate, Handle<Object> item, Handle<JSReceiver> options,
    const char* method);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainYearMonth> ToTemporalYearMonth(
    Isolate* isolate, Handle<Object> item, const char* method);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalZonedDateTime>
ToTemporalZonedDateTime(Isolate* isolate, Handle<Object> item,
                        Handle<JSReceiver> options, const char* method);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalZonedDateTime>
ToTemporalZonedDateTime(Isolate* isolate, Handle<Object> item,
                        const char* method);

V8_WARN_UNUSED_RESULT MaybeHandle<JSReceiver> ToTemporalCalendar(
    Isolate* isolate, Handle<Object> item, const char* method);

V8_WARN_UNUSED_RESULT MaybeHandle<JSReceiver> ToTemporalCalendarWithISODefault(
    Isolate* isolate, Handle<Object> item, const char* method);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalInstant> ToTemporalInstant(
    Isolate* isolate, Handle<Object> item, const char* method);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalDuration> ToTemporalDuration(
    Isolate* isolate, Handle<Object> item, const char* method);

V8_WARN_UNUSED_RESULT MaybeHandle<JSReceiver> ToTemporalTimeZone(
    Isolate* isolate, Handle<Object> item, const char* method);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainDateTime> SystemDateTime(
    Isolate* isolate, Handle<Object> temporal_time_zone_like,
    Handle<Object> calendar_like, const char* method);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalZonedDateTime> SystemZonedDateTime(
    Isolate* isolate, Handle<Object> temporal_time_zone_like,
    Handle<Object> calendar_like, const char* method);

// #sec-temporal-compareepochnanoseconds
V8_WARN_UNUSED_RESULT MaybeHandle<Smi> CompareEpochNanoseconds(
    Isolate* isolate, Handle<BigInt> one, Handle<BigInt> two);

V8_WARN_UNUSED_RESULT MaybeHandle<Object> ToRelativeTemporalObject(
    Isolate* isolate, Handle<JSReceiver> options, const char* method);

// String formatting

V8_WARN_UNUSED_RESULT MaybeHandle<String> TemporalDurationToString(
    Isolate* isolate, const DurationRecord& dur, Precision precision);

V8_WARN_UNUSED_RESULT MaybeHandle<String> TemporalDateToString(
    Isolate* isolate, int32_t iso_year, int32_t iso_month, int32_t iso_day,
    Handle<JSReceiver> calendar, ShowCalendar show_calendar);

V8_WARN_UNUSED_RESULT MaybeHandle<String> TemporalTimeToString(
    Isolate* isolate, int32_t hour, int32_t minute, int32_t second,
    int32_t millisecond, int32_t microsecond, int32_t nanosecond,
    Precision precision);

V8_WARN_UNUSED_RESULT MaybeHandle<String> TemporalDateTimeToString(
    Isolate* isolate, int32_t iso_year, int32_t iso_month, int32_t iso_day,
    int32_t hour, int32_t minute, int32_t second, int32_t millisecond,
    int32_t microsecond, int32_t nanosecond, Handle<JSReceiver> calendar,
    Precision precision, ShowCalendar show_calendar);

V8_WARN_UNUSED_RESULT MaybeHandle<String> TemporalYearMonthToString(
    Isolate* isolate, int32_t iso_year, int32_t iso_month, int32_t iso_day,
    Handle<JSReceiver> calendar, ShowCalendar show_calendar);

V8_WARN_UNUSED_RESULT MaybeHandle<String> TemporalMonthDayToString(
    Isolate* isolate, int32_t iso_year, int32_t iso_month, int32_t iso_day,
    Handle<JSReceiver> calendar, ShowCalendar show_calendar);

// #sec-temporal-temporalzoneddatetimetostring
V8_WARN_UNUSED_RESULT MaybeHandle<String> TemporalZonedDateTimeToString(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time,
    Precision precision, ShowCalendar show_calendar,
    ShowTimeZone show_time_zone, ShowOffset show_offset, double increment,
    Unit unit, RoundingMode rounding_mode);

// #sec-temporal-temporalzoneddatetimetostring
V8_WARN_UNUSED_RESULT MaybeHandle<String> TemporalZonedDateTimeToString(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time,
    Precision precision, ShowCalendar show_calendar,
    ShowTimeZone show_time_zone, ShowOffset show_offset);

V8_WARN_UNUSED_RESULT MaybeHandle<String> TemporalInstantToString(
    Isolate* isolate, Handle<JSTemporalInstant> handle,
    Handle<Object> time_zone, Precision precision);

V8_WARN_UNUSED_RESULT std::string FormatTimeZoneOffsetString(
    int64_t offset_nanoseconds);

// #sec-temporal-builtintimezonegetoffsetstringfor
V8_WARN_UNUSED_RESULT MaybeHandle<String> BuiltinTimeZoneGetOffsetStringFor(
    Isolate* isolate, Handle<JSReceiver> time_zone,
    Handle<JSTemporalInstant> instant);

V8_WARN_UNUSED_RESULT Maybe<std::string> BuiltinTimeZoneGetOffsetStdStringFor(
    Isolate* isolate, Handle<JSReceiver> time_zone,
    Handle<JSTemporalInstant> instant);

// ISO8601 String Parsing

// #sec-temporal-parsetemporalzoneddatetimestring
V8_WARN_UNUSED_RESULT Maybe<ZonedDateTimeRecord>
ParseTemporalZonedDateTimeString(Isolate* isolate, Handle<String> iso_string);

// #sec-temporal-parsetemporalcalendarstring
V8_WARN_UNUSED_RESULT Maybe<std::string> ParseTemporalCalendarString(
    Isolate* isolate, Handle<String> iso_string);

// #sec-temporal-parsetemporaldatestring
V8_WARN_UNUSED_RESULT Maybe<DateRecord> ParseTemporalDateString(
    Isolate* isolate, Handle<String> iso_string);

// #sec-temporal-parsetemporaldatetimestring
V8_WARN_UNUSED_RESULT Maybe<DateTimeRecord> ParseTemporalDateTimeString(
    Isolate* isolate, Handle<String> iso_string);
// #sec-temporal-parsetemporaldurationstring
V8_WARN_UNUSED_RESULT Maybe<DurationRecord> ParseTemporalDurationString(
    Isolate* isolate, Handle<String> iso_string);

// #sec-temporal-parsetemporalmonthdaystring
V8_WARN_UNUSED_RESULT Maybe<DateRecord> ParseTemporalMonthDayString(
    Isolate* isolate, Handle<String> iso_string);

// #sec-temporal-parsetemporaltimestring
V8_WARN_UNUSED_RESULT Maybe<TimeRecord> ParseTemporalTimeString(
    Isolate* isolate, Handle<String> iso_string);

// #sec-temporal-parsetemporaltimezonestring
V8_WARN_UNUSED_RESULT Maybe<TimeZoneRecord> ParseTemporalTimeZoneString(
    Isolate* isolate, Handle<String> iso_string);

// #sec-temporal-parsetemporaltimezone
V8_WARN_UNUSED_RESULT Maybe<std::string> ParseTemporalTimeZone(
    Isolate* isolate, Handle<String> string);

// #sec-temporal-parsetemporalrelativetostring
V8_WARN_UNUSED_RESULT Maybe<ZonedDateTimeRecord> ParseTemporalRelativeToString(
    Isolate* isolate, Handle<String> string);

// #sec-temporal-parsetemporalyearmonthstring
V8_WARN_UNUSED_RESULT Maybe<DateRecord> ParseTemporalYearMonthString(
    Isolate* isolate, Handle<String> iso_string);
V8_WARN_UNUSED_RESULT Maybe<int64_t> ParseTimeZoneOffsetString(
    Isolate* isolate, Handle<String> offset_string,
    bool throwIfNotSatisfy = true);
V8_WARN_UNUSED_RESULT MaybeHandle<BigInt> ParseTemporalInstant(
    Isolate* isolate, Handle<String> iso_string);

bool IsValidTimeZoneNumericUTCOffsetString(Isolate* isolate,
                                           Handle<String> identifier);

// Math and Misc
V8_WARN_UNUSED_RESULT Maybe<bool> DifferenceISODate(
    Isolate* isolate, int32_t y1, int32_t m1, int32_t d1, int32_t y2,
    int32_t m2, int32_t d2, Unit largest_unit, double* years, double* months,
    double* weeks, double* days, const char* method);

// #sec-temporal-regulateisodate
V8_WARN_UNUSED_RESULT Maybe<bool> RegulateISODate(Isolate* isolate,
                                                  int32_t* year, int32_t* month,
                                                  int32_t* day,
                                                  ShowOverflow overflow);
V8_WARN_UNUSED_RESULT Maybe<bool> RegulateTime(Isolate* isolate, int32_t* hour,
                                               int32_t* minute, int32_t* second,
                                               int32_t* millisecond,
                                               int32_t* microsecond,
                                               int32_t* nanosecond,
                                               ShowOverflow overflow);

V8_WARN_UNUSED_RESULT MaybeHandle<BigInt> AddInstant(
    Isolate* isolate, Handle<BigInt> epoch_nanoseconds, int32_t hours,
    int32_t minutes, int32_t seconds, int32_t milliseconds,
    int32_t microseconds, int32_t nanoseconds);

// #sec-temporal-addisodate
Maybe<bool> AddISODate(Isolate* isolate, int32_t year, int32_t month,
                       int32_t day, double years, double months, double weeks,
                       double days, ShowOverflow overflow, int32_t* out_year,
                       int32_t* out_month, int32_t* out_day);

// #sec-temporal-daysuntil
V8_WARN_UNUSED_RESULT Maybe<double> DaysUntil(Isolate* isolate,
                                              Handle<Object> earlier,
                                              Handle<Object> later,
                                              const char* method);

void BalanceISODate(Isolate* isolate, int32_t* year, int32_t* month,
                    int32_t* day);

// #sec-temporal-balanceduration
V8_WARN_UNUSED_RESULT Maybe<bool> BalanceDuration(
    Isolate* isolate, double* days, double* hours, double* minutes,
    double* seconds, double* milliseconds, double* microseconds,
    double* nanoseconds, Unit largest_unit);

// #sec-temporal-balancedurationrelative
V8_WARN_UNUSED_RESULT Maybe<bool> BalanceDurationRelative(
    Isolate* isolate, double* years, double* months, double* weeks,
    double* days, Unit largest_unit, Handle<Object> relative_to,
    const char* method);

// #sec-temporal-unbalancedurationrelative
V8_WARN_UNUSED_RESULT Maybe<bool> UnbalanceDurationRelative(
    Isolate* isolate, double* years, double* months, double* weeks,
    double* days, Unit largest_unit, Handle<Object> relative_to,
    const char* method);

// #sec-temporal-balanceduration
V8_WARN_UNUSED_RESULT Maybe<bool> BalanceDuration(
    Isolate* isolate, double* days, double* hours, double* minutes,
    double* seconds, double* milliseconds, double* microseconds,
    double* nanoseconds, Unit largest_unit, Handle<Object> relative_to);

// #sec-temporal-adjustroundeddurationdays
V8_WARN_UNUSED_RESULT Maybe<DurationRecord> AdjustRoundedDurationDays(
    Isolate* isolate, const DurationRecord& duration, double increment,
    Unit unit, RoundingMode rounding_mode, Handle<Object> relative_to);

V8_WARN_UNUSED_RESULT Maybe<DurationRecord> DifferenceISODateTime(
    Isolate* isolate, double y1, double mon1, double d1, double h1, double min1,
    double s1, double ms1, double mus1, double ns1, double y2, double mon2,
    double d2, double h2, double min2, double s2, double ms2, double mus2,
    double ns2, Handle<JSReceiver> calendar, Unit largest_unit,
    Handle<Object> relative_to);

// #sec-temporal-adddatetime
V8_WARN_UNUSED_RESULT Maybe<DateTimeRecordCommon> AddDateTime(
    Isolate* isolate, int32_t year, int32_t month, int32_t day, int32_t hour,
    int32_t minute, int32_t second, int32_t millisecond, int32_t microsecond,
    int32_t nanosecond, Handle<JSReceiver> calendar, const DurationRecord& dur,
    Handle<Object> options);

V8_WARN_UNUSED_RESULT Maybe<DurationRecord> AddDuration(
    Isolate* isolate, const DurationRecord& dur1, const DurationRecord& dur2,
    Handle<Object> relative_to);

// #sec-temporal-addzoneddatetime
V8_WARN_UNUSED_RESULT MaybeHandle<BigInt> AddZonedDateTime(
    Isolate* isolate, Handle<BigInt> eopch_nanoseconds,
    Handle<JSReceiver> time_zone, Handle<JSReceiver> calendar,
    const DurationRecord& duration);

V8_WARN_UNUSED_RESULT MaybeHandle<BigInt> AddZonedDateTime(
    Isolate* isolate, Handle<BigInt> eopch_nanoseconds,
    Handle<JSReceiver> time_zone, Handle<JSReceiver> calendar,
    const DurationRecord& duration, Handle<JSReceiver> options);

// #sec-temporal-differenceinstant
V8_WARN_UNUSED_RESULT MaybeHandle<BigInt> DifferenceInstant(
    Isolate* isolate, Handle<BigInt> ns1, Handle<BigInt> ns2, double increment,
    Unit unit, RoundingMode rounding_mode);

// #sec-temporal-differencezoneddatetime
V8_WARN_UNUSED_RESULT Maybe<DurationRecord> DifferenceZonedDateTime(
    Isolate* isolate, Handle<BigInt> ns1, Handle<BigInt> ns2,
    Handle<JSReceiver> time_zone, Handle<JSReceiver> calendar,
    Unit largest_unit, Handle<Object> options);

// #sec-temporal-isvalidepochnanoseconds
bool IsValidEpochNanoseconds(Isolate* isolate,
                             Handle<BigInt> epoch_nanoseconds);

// #sec-temporal-nanosecondstodays
V8_WARN_UNUSED_RESULT Maybe<bool> NanosecondsToDays(
    Isolate* isolate, Handle<BigInt> nanoseconds,
    Handle<Object> relative_to_obj, double* result_days,
    double* resultj_nanoseconds, double* result_day_length);

V8_WARN_UNUSED_RESULT Maybe<bool> NanosecondsToDays(
    Isolate* isolate, double nanoseconds, Handle<Object> relative_to_obj,
    double* result_days, double* resultj_nanoseconds,
    double* result_day_length);

// #sec-temporal-roundtemporalinstant
V8_WARN_UNUSED_RESULT MaybeHandle<BigInt> RoundTemporalInstant(
    Isolate* isolate, Handle<BigInt> ns, double increment, Unit unit,
    RoundingMode rounding_mode);

// #sec-temporal-calculateoffsetshift
V8_WARN_UNUSED_RESULT Maybe<int64_t> CalculateOffsetShift(
    Isolate* isolate, Handle<Object> relative_to, const DurationRecord& dur);

// #sec-temporal-roundduration
V8_WARN_UNUSED_RESULT Maybe<DurationRecord> RoundDuration(
    Isolate* isolate, const DurationRecord& dur, double increment, Unit unit,
    RoundingMode rounding_mode, double* remainder, const char* method);

V8_WARN_UNUSED_RESULT Maybe<DurationRecord> RoundDuration(
    Isolate* isolate, const DurationRecord& dur, double increment, Unit unit,
    RoundingMode rounding_mode, Handle<Object> relative_to, double* remainder,
    const char* method);

// #sec-temporal-roundnumbertoincrement
double RoundNumberToIncrement(Isolate* isolate, double x, double increment,
                              RoundingMode rounding_mode);

V8_WARN_UNUSED_RESULT MaybeHandle<BigInt> RoundNumberToIncrement(
    Isolate* isolate, Handle<BigInt> x, double increment,
    RoundingMode rounding_mode);

// #sec-temporal-roundtime
V8_WARN_UNUSED_RESULT DateTimeRecordCommon
RoundTime(Isolate* isolate, int32_t hour, int32_t minute, int32_t second,
          int32_t millisecond, int32_t microsecond, int32_t nanosecond,
          double increment, Unit unit, RoundingMode rounding_mode,
          double day_length_ns);
V8_WARN_UNUSED_RESULT DateTimeRecordCommon
RoundTime(Isolate* isolate, int32_t hour, int32_t minute, int32_t second,
          int32_t millisecond, int32_t microsecond, int32_t nanosecond,
          double increment, Unit unit, RoundingMode rounding_mode);
// #sec-temporal-roundisodatetime
V8_WARN_UNUSED_RESULT DateTimeRecordCommon RoundISODateTime(
    Isolate* isolate, int32_t year, int32_t month, int32_t day, int32_t hour,
    int32_t minute, int32_t second, int32_t millisecond, int32_t microsecond,
    int32_t nanosecond, double increment, Unit unit, RoundingMode rounding_mode,
    double day_length_ns);
V8_WARN_UNUSED_RESULT DateTimeRecordCommon
RoundISODateTime(Isolate* isolate, int32_t year, int32_t month, int32_t day,
                 int32_t hour, int32_t minute, int32_t second,
                 int32_t millisecond, int32_t microsecond, int32_t nanosecond,
                 double increment, Unit unit, RoundingMode rounding_mode);

// #sec-temporal-interpretisodatetimeoffset
enum class OffsetBehaviour { kOption, kExact, kWall };
V8_WARN_UNUSED_RESULT
MaybeHandle<BigInt> InterpretISODateTimeOffset(
    Isolate* isolate, double year, double month, double day, double hour,
    double minute, double second, double millisecond, double microsecond,
    double nanosecond, OffsetBehaviour offset_behaviour, int64_t offset_ns,
    Handle<JSReceiver> time_zone, Disambiguation disambiguation, Offset offset,
    const char* method);

V8_WARN_UNUSED_RESULT
MaybeHandle<BigInt> GetEpochFromISOParts(Isolate* isolate, int32_t year,
                                         int32_t month, int32_t day,
                                         int32_t hour, int32_t minute,
                                         int32_t second, int32_t millisecond,
                                         int32_t microsecond,
                                         int32_t nanosecond);

int32_t DurationSign(Isolate* isolaet, const DurationRecord& dur);

// #sec-temporal-isvalidduration
bool IsValidDuration(Isolate* isolate, const DurationRecord& dur);

// #sec-temporal-isisoleapyear
bool IsISOLeapYear(Isolate* isolate, int32_t year);

// #sec-temporal-isodaysinmonth
int32_t ISODaysInMonth(Isolate* isolate, int32_t year, int32_t month);

// #sec-temporal-isodaysinyear
int32_t ISODaysInYear(Isolate* isolate, int32_t year);

// #sec-temporal-toisodayofweek
int32_t ToISODayOfWeek(Isolate* isolate, int32_t year, int32_t month,
                       int32_t day);

// #sec-temporal-toisodayofyear
int32_t ToISODayOfYear(Isolate* isolate, int32_t year, int32_t month,
                       int32_t day);

// #sec-temporal-toisoweekofyear
int32_t ToISOWeekOfYear(Isolate* isolate, int32_t year, int32_t month,
                        int32_t day);

bool IsValidTime(Isolate* isolate, int32_t hour, int32_t minute, int32_t second,
                 int32_t millisecond, int32_t microsecond, int32_t nanosecond);

// #sec-temporal-isvalidisodate
bool IsValidISODate(Isolate* isolate, int32_t year, int32_t month, int32_t day);

bool IsValidISOMonth(Isolate* isolate, int32_t month);

// #sec-temporal-compareisodate
int32_t CompareISODate(Isolate* isolate, int32_t y1, int32_t m1, int32_t d1,
                       int32_t y2, int32_t m2, int32_t d2);

// #sec-temporal-comparetemporaltime
int32_t CompareTemporalTime(Isolate* isolate, int32_t h1, int32_t min1,
                            int32_t s1, int32_t ms1, int32_t mus1, int32_t ns1,
                            int32_t h2, int32_t min2, int32_t s2, int32_t ms2,
                            int32_t mus2, int32_t ns2);

// #sec-temporal-compareisodatetime
int32_t CompareISODateTime(Isolate* isolate, int32_t y1, int32_t mon1,
                           int32_t d1, int32_t h1, int32_t min1, int32_t s1,
                           int32_t ms1, int32_t mus1, int32_t ns1, int32_t y2,
                           int32_t mon2, int32_t d2, int32_t h2, int32_t min2,
                           int32_t s2, int32_t ms2, int32_t mus2, int32_t ns2);

// #sec-temporal-balanceisoyearmonth
void BalanceISOYearMonth(Isolate* isolate, int32_t* year, int32_t* month);

// #sec-temporal-balancetime
V8_WARN_UNUSED_RESULT DateTimeRecordCommon
BalanceTime(Isolate* isolate, int64_t hour, int64_t minute, int64_t second,
            int64_t millisecond, int64_t microsecond, int64_t nanosecond);

// #sec-temporal-differencetime
V8_WARN_UNUSED_RESULT DurationRecord
DifferenceTime(Isolate* isolate, int32_t h1, int32_t min1, int32_t s1,
               int32_t ms1, int32_t mus1, int32_t ns1, int32_t h2, int32_t min2,
               int32_t s2, int32_t ms2, int32_t mus2, int32_t ns2);

// #sec-temporal-addtime
V8_WARN_UNUSED_RESULT DateTimeRecordCommon
AddTime(Isolate* isolate, int32_t hour, int32_t minute, int32_t second,
        int32_t millisecond, int32_t microsecond, int32_t nanosecond,
        int32_t hours, int32_t minutes, int32_t seconds, int32_t milliseconds,
        int32_t microseconds, int32_t nanoseconds);

// #sec-temporal-totaldurationnanoseconds
double TotalDurationNanoseconds(Isolate* isolate, double days, double hours,
                                double minutes, double seconds,
                                double milliseconds, double microseconds,
                                double nanoseconds, int64_t offset_shift);

// Calendar Operations

MaybeHandle<JSReceiver> DefaultMergeFields(
    Isolate* isolate, Handle<JSReceiver> fields,
    Handle<JSReceiver> additional_fields);

// #sec-temporal-calendaryear
#define DECLARE_CALENDAR_ABSTRACT_OPERATION(Name)           \
  V8_WARN_UNUSED_RESULT MaybeHandle<Object> Calendar##Name( \
      Isolate* isolate, Handle<JSReceiver> calendar,        \
      Handle<JSReceiver> date_like);

DECLARE_CALENDAR_ABSTRACT_OPERATION(Year)
DECLARE_CALENDAR_ABSTRACT_OPERATION(Month)
DECLARE_CALENDAR_ABSTRACT_OPERATION(MonthCode)
DECLARE_CALENDAR_ABSTRACT_OPERATION(Day)
DECLARE_CALENDAR_ABSTRACT_OPERATION(DayOfWeek)
DECLARE_CALENDAR_ABSTRACT_OPERATION(DayOfYear)
DECLARE_CALENDAR_ABSTRACT_OPERATION(WeekOfYear)
DECLARE_CALENDAR_ABSTRACT_OPERATION(DaysInWeek)
DECLARE_CALENDAR_ABSTRACT_OPERATION(DaysInMonth)
DECLARE_CALENDAR_ABSTRACT_OPERATION(DaysInYear)
DECLARE_CALENDAR_ABSTRACT_OPERATION(MonthsInYear)
DECLARE_CALENDAR_ABSTRACT_OPERATION(InLeapYear)

#ifdef V8_INTL_SUPPORT
DECLARE_CALENDAR_ABSTRACT_OPERATION(Era)
DECLARE_CALENDAR_ABSTRACT_OPERATION(EraYear)
#endif  //  V8_INTL_SUPPORT

#undef DECLARE_CALENDAR_ABSTRACT_OPERATION

V8_WARN_UNUSED_RESULT MaybeHandle<FixedArray> CalendarFields(
    Isolate* isolate, Handle<JSReceiver> calendar, Handle<FixedArray> fields);

V8_WARN_UNUSED_RESULT MaybeHandle<JSReceiver> CalendarMergeFields(
    Isolate* isolate, Handle<JSReceiver> calendar, Handle<JSReceiver> fields,
    Handle<JSReceiver> additional_fields);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainDate> CalendarDateAdd(
    Isolate* isolate, Handle<JSReceiver> calendar, Handle<Object> date,
    Handle<Object> durations, Handle<Object> options, Handle<Object> date_add);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainDate> CalendarDateAdd(
    Isolate* isolate, Handle<JSReceiver> calendar, Handle<Object> date,
    Handle<Object> durations, Handle<Object> options);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalDuration> CalendarDateUntil(
    Isolate* isolate, Handle<JSReceiver> calendar, Handle<Object> one,
    Handle<Object> two, Handle<Object> options, Handle<Object> date_until);

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalDuration> CalendarDateUntil(
    Isolate* isolate, Handle<JSReceiver> calendar, Handle<Object> one,
    Handle<Object> two, Handle<Object> options);

#define DECLARE_FROM_FIELDS_ABSTRACT_OPERATION(Name)                         \
  V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlain##Name> Name##FromFields( \
      Isolate* isolate, Handle<JSReceiver> calendar,                         \
      Handle<JSReceiver> fields, Handle<Object> options);
DECLARE_FROM_FIELDS_ABSTRACT_OPERATION(Date)
DECLARE_FROM_FIELDS_ABSTRACT_OPERATION(YearMonth)
DECLARE_FROM_FIELDS_ABSTRACT_OPERATION(MonthDay)
#undef DECLARE_FROM_FIELDS_ABSTRACT_OPERATION

// #sec-temporal-calendarequals
V8_WARN_UNUSED_RESULT MaybeHandle<Oddball> CalendarEquals(
    Isolate* isolate, Handle<JSReceiver> one, Handle<JSReceiver> two);

// #sec-temporal-consolidatecalendars
V8_WARN_UNUSED_RESULT MaybeHandle<JSReceiver> ConsolidateCalendars(
    Isolate* isolate, Handle<JSReceiver> one, Handle<JSReceiver> two);

// #sec-temporal-getoffsetnanosecondsfor
V8_WARN_UNUSED_RESULT Maybe<int64_t> GetOffsetNanosecondsFor(
    Isolate* isolate, Handle<JSReceiver> time_zone, Handle<Object> instant);

bool IsBuiltinCalendar(Isolate* isolate, Handle<String> id);

// #sec-temporal-getiso8601calendar
V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalCalendar> GetISO8601Calendar(
    Isolate* isolate);

// #sec-isvalidtimezonename
bool IsValidTimeZoneName(Isolate* isolate, Handle<String> time_zone);
bool IsValidTimeZoneName(Isolate* isolate, const std::string& time_zone);
bool IsUTC(Isolate* isolate, Handle<String> time_zone);
bool IsUTC(Isolate* isolate, const std::string& time_zone);

// #sec-canonicalizetimezonename
V8_WARN_UNUSED_RESULT Handle<String> CanonicalizeTimeZoneName(
    Isolate* isolate, Handle<String> identifier);
V8_WARN_UNUSED_RESULT std::string CanonicalizeTimeZoneName(
    Isolate* isolate, const std::string& identifier);

V8_WARN_UNUSED_RESULT Maybe<bool> TimeZoneEquals(Isolate* isolate,
                                                 Handle<Object> one,
                                                 Handle<Object> two);

inline double R(double d) { return static_cast<int64_t>(d); }
inline double FLOOR(double d) { return static_cast<int64_t>(d); }
inline double MODULO(double a, int64_t b) {
  return static_cast<int64_t>(a) % b;
}

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalInstant>
DisambiguatePossibleInstants(Isolate* isolate,
                             Handle<FixedArray> possible_instants,
                             Handle<JSReceiver> time_zone,
                             Handle<Object> date_time,
                             Disambiguation disambiguation);

V8_WARN_UNUSED_RESULT MaybeHandle<FixedArray> GetPossibleInstantsFor(
    Isolate* isolate, Handle<JSReceiver> time_zone, Handle<Object> date_time);

V8_WARN_UNUSED_RESULT MaybeHandle<Oddball> IsValidTemporalCalendarField(
    Isolate* isolate, Handle<String> string, Handle<FixedArray> field_names);

#define STRINGIFY(x) #x
#define TOSTRING(x) STRINGIFY(x)
#define AT __FILE__ ":" TOSTRING(__LINE__)

#ifdef DEBUG
#define TEMPORAL_DEBUG_INFO AT
#define TEMPORAL_ENTER_FUNC \
  { printf("Start: %s\n", __func__); }
#else
// #define TEMPORAL_DEBUG_INFO ""
#define TEMPORAL_DEBUG_INFO AT
#define TEMPORAL_ENTER_FUNC
//#define TEMPORAL_ENTER_FUNC  { printf("Start: %s\n", __func__); }
#endif  // DEBUG

#define NEW_TEMPORAL_INVALD_ARG_TYPE_ERROR()        \
  NewTypeError(                                     \
      MessageTemplate::kInvalidArgumentForTemporal, \
      isolate->factory()->NewStringFromStaticChars(TEMPORAL_DEBUG_INFO))

#define NEW_TEMPORAL_INVALD_ARG_RANGE_ERROR()        \
  NewRangeError(                                     \
      MessageTemplate::kInvalidTimeValueForTemporal, \
      isolate->factory()->NewStringFromStaticChars(TEMPORAL_DEBUG_INFO))

}  // namespace temporal
}  // namespace internal
}  // namespace v8
#endif  // V8_OBJECTS_JS_TEMPORAL_OPERATIONS_H_
