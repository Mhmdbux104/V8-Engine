// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_JS_TEMPORAL_CALENDAR_H_
#define V8_OBJECTS_JS_TEMPORAL_CALENDAR_H_

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/managed.h"
#include "src/objects/objects.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

#include "torque-generated/src/objects/js-temporal-calendar-tq.inc"

class JSTemporalPlainDate;
class JSTemporalPlainMonthDay;
class JSTemporalPlainYearMonth;

class JSTemporalCalendar
    : public TorqueGeneratedJSTemporalCalendar<JSTemporalCalendar, JSObject> {
 public:
  // #sec-temporal.calendar
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalCalendar> Constructor(
      Isolate* isolate, Handle<JSFunction> target,
      Handle<HeapObject> new_target, Handle<Object> identifier);

  // #sec-temporal.calendar.from
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSReceiver> From(
      Isolate* isolate, Handle<Object> item);

  // #sec-temporal.calendar.prototype.datefromfields
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalPlainDate> DateFromFields(
      Isolate* isolate, Handle<JSTemporalCalendar> calendar,
      Handle<Object> fields, Handle<Object> options);

  // #sec-temporal.calendar.prototype.yearmonthfromfields
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalPlainYearMonth>
  YearMonthFromFields(Isolate* isolate, Handle<JSTemporalCalendar> calendar,
                      Handle<Object> fields, Handle<Object> options);

  // #sec-temporal.calendar.prototype.monthdayfromfields
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalPlainMonthDay>
  MonthDayFromFields(Isolate* isolate, Handle<JSTemporalCalendar> calendar,
                     Handle<Object> fields, Handle<Object> options);

  // #sec-temporal.calendar.prototype.dateadd
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalPlainDate> DateAdd(
      Isolate* isolate, Handle<JSTemporalCalendar> calendar,
      Handle<Object> date, Handle<Object> durations, Handle<Object> options);

  // #sec-temporal.calendar.prototype.dateuntil
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalDuration> DateUntil(
      Isolate* isolate, Handle<JSTemporalCalendar> calendar, Handle<Object> one,
      Handle<Object> two, Handle<Object> options);

  // #sec-temporal.calendar.prototype.year
  V8_WARN_UNUSED_RESULT static MaybeHandle<Smi> Year(
      Isolate* isolate, Handle<JSTemporalCalendar> calendar,
      Handle<Object> temporal_date_like);

  // #sec-temporal.calendar.prototype.month
  V8_WARN_UNUSED_RESULT static MaybeHandle<Smi> Month(
      Isolate* isolate, Handle<JSTemporalCalendar> calendar,
      Handle<Object> temporal_date_like);

  // #sec-temporal.calendar.prototype.monthcode
  V8_WARN_UNUSED_RESULT static MaybeHandle<String> MonthCode(
      Isolate* isolate, Handle<JSTemporalCalendar> calendar,
      Handle<Object> temporal_date_like);

  // #sec-temporal.calendar.prototype.day
  V8_WARN_UNUSED_RESULT static MaybeHandle<Smi> Day(
      Isolate* isolate, Handle<JSTemporalCalendar> calendar,
      Handle<Object> temporal_date_like);

  // #sec-temporal.calendar.prototype.dayofweek
  V8_WARN_UNUSED_RESULT static MaybeHandle<Smi> DayOfWeek(
      Isolate* isolate, Handle<JSTemporalCalendar> calendar,
      Handle<Object> temporal_date_like);

  // #sec-temporal.calendar.prototype.dayofyear
  V8_WARN_UNUSED_RESULT static MaybeHandle<Smi> DayOfYear(
      Isolate* isolate, Handle<JSTemporalCalendar> calendar,
      Handle<Object> temporal_date_like);

  // #sec-temporal.calendar.prototype.weekofyear
  V8_WARN_UNUSED_RESULT static MaybeHandle<Smi> WeekOfYear(
      Isolate* isolate, Handle<JSTemporalCalendar> calendar,
      Handle<Object> temporal_date_like);

  // #sec-temporal.calendar.prototype.daysinweek
  V8_WARN_UNUSED_RESULT static MaybeHandle<Smi> DaysInWeek(
      Isolate* isolate, Handle<JSTemporalCalendar> calendar,
      Handle<Object> temporal_date_like);

  // #sec-temporal.calendar.prototype.daysinmonth
  V8_WARN_UNUSED_RESULT static MaybeHandle<Smi> DaysInMonth(
      Isolate* isolate, Handle<JSTemporalCalendar> calendar,
      Handle<Object> temporal_date_like);

  // #sec-temporal.calendar.prototype.daysinyear
  V8_WARN_UNUSED_RESULT static MaybeHandle<Smi> DaysInYear(
      Isolate* isolate, Handle<JSTemporalCalendar> calendar,
      Handle<Object> temporal_date_like);

  // #sec-temporal.calendar.prototype.monthsinyear
  V8_WARN_UNUSED_RESULT static MaybeHandle<Smi> MonthsInYear(
      Isolate* isolate, Handle<JSTemporalCalendar> calendar,
      Handle<Object> temporal_date_like);

  // #sec-temporal.calendar.prototype.inleapyear
  V8_WARN_UNUSED_RESULT static MaybeHandle<Oddball> InLeapYear(
      Isolate* isolate, Handle<JSTemporalCalendar> calendar,
      Handle<Object> temporal_date_like);

  // #sec-temporal.calendar.prototype.fields
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSArray> Fields(
      Isolate* isolate, Handle<JSTemporalCalendar> calendar,
      Handle<Object> fields);

  // #sec-temporal.calendar.prototype.mergefields
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSReceiver> MergeFields(
      Isolate* isolate, Handle<JSTemporalCalendar> calendar,
      Handle<Object> fields, Handle<Object> additional_fields);

  // #sec-temporal.calendar.prototype.tostring
  static Handle<String> ToString(Isolate* isolate,
                                 Handle<JSTemporalCalendar> calendar,
                                 const char* method);

  // Abstract Operations
  static bool IsBuiltinCalendar(Isolate* isolate, Handle<String> id);
  // #sec-temporal-getiso8601calendar
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalCalendar>
  GetISO8601Calendar(Isolate* isolate);

  // #sec-temporal-calendaryear
#define DECLARE_CALENDAR_ABSTRACT_OPERATION(Name)                  \
  V8_WARN_UNUSED_RESULT static MaybeHandle<Object> Calendar##Name( \
      Isolate* isolate, Handle<JSReceiver> calendar,               \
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
  V8_WARN_UNUSED_RESULT static MaybeHandle<Object> Era(
      Isolate* isolate, Handle<JSTemporalCalendar> calendar,
      Handle<Object> temporal_date_like);
  V8_WARN_UNUSED_RESULT static MaybeHandle<Object> EraYear(
      Isolate* isolate, Handle<JSTemporalCalendar> calendar,
      Handle<Object> temporal_date_like);

  DECLARE_CALENDAR_ABSTRACT_OPERATION(Era)
  DECLARE_CALENDAR_ABSTRACT_OPERATION(EraYear)
#endif  //  V8_INTL_SUPPORT

#undef DECLARE_CALENDAR_ABSTRACT_OPERATION

  V8_WARN_UNUSED_RESULT static MaybeHandle<FixedArray> CalendarFields(
      Isolate* isolate, Handle<JSReceiver> calendar, Handle<FixedArray> fields);

  V8_WARN_UNUSED_RESULT static MaybeHandle<JSReceiver> CalendarMergeFields(
      Isolate* isolate, Handle<JSReceiver> calendar, Handle<JSReceiver> fields,
      Handle<JSReceiver> additional_fields);

  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalPlainDate> CalendarDateAdd(
      Isolate* isolate, Handle<JSReceiver> calendar, Handle<Object> date,
      Handle<Object> durations, Handle<Object> options,
      Handle<Object> date_add);

  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalDuration>
  CalendarDateUntil(Isolate* isolate, Handle<JSReceiver> calendar,
                    Handle<Object> one, Handle<Object> two,
                    Handle<Object> options, Handle<Object> date_until);

#define DECLARE_FROM_FIELDS_ABSTRACT_OPERATION(Name)              \
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalPlain##Name> \
      Calendar##Name##FromFields(                                 \
          Isolate* isolate, Handle<JSReceiver> calendar,          \
          Handle<JSReceiver> fields, Handle<Object> options);
  DECLARE_FROM_FIELDS_ABSTRACT_OPERATION(Date)
  DECLARE_FROM_FIELDS_ABSTRACT_OPERATION(YearMonth)
  DECLARE_FROM_FIELDS_ABSTRACT_OPERATION(MonthDay)
#undef DECLARE_FROM_FIELDS_ABSTRACT_OPERATION

  // #sec-temporal-calendarequals
  V8_WARN_UNUSED_RESULT static MaybeHandle<Oddball> CalendarEquals(
      Isolate* isolate, Handle<JSReceiver> one, Handle<JSReceiver> two);

  // #sec-temporal-consolidatecalendars
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSReceiver> ConsolidateCalendars(
      Isolate* isolate, Handle<JSReceiver> one, Handle<JSReceiver> two);

  DECL_PRINTER(JSTemporalCalendar)

  DEFINE_TORQUE_GENERATED_JS_TEMPORAL_CALENDAR_FLAGS()

  DECL_INT_ACCESSORS(calendar_index)

  TQ_OBJECT_CONSTRUCTORS(JSTemporalCalendar)
};

}  // namespace internal
}  // namespace v8
#include "src/objects/object-macros-undef.h"
#endif  // V8_OBJECTS_JS_TEMPORAL_CALENDAR_H_
