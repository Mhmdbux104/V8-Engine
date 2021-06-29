// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-temporal-calendar.h"

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-temporal-calendar-inl.h"
#include "src/objects/js-temporal.h"
#include "src/objects/objects-inl.h"

namespace v8 {
namespace internal {

namespace {

// #sec-temporal-createtemporalcalendar
MaybeHandle<JSTemporalCalendar> CreateTemporalCalendar(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    Handle<String> identifier) {
  // 1. Assert: ! IsBuiltinCalendar(identifier) is true.
  // 2. If newTarget is not provided, set newTarget to %Temporal.Calendar%.
  // 3. Let object be ? OrdinaryCreateFromConstructor(newTarget,
  // "%Temporal.Calendar.prototype%", « [[InitializedTemporalCalendar]],
  // [[Identifier]] »).
  Handle<JSReceiver> new_target_receiver = Handle<JSReceiver>::cast(new_target);
  Handle<Map> map;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, map,
      JSFunction::GetDerivedMap(isolate, target, new_target_receiver),
      JSTemporalCalendar);

  // Now all properties are ready, so we can allocate the result object.
  Handle<JSTemporalCalendar> calendar = Handle<JSTemporalCalendar>::cast(
      isolate->factory()->NewFastOrSlowJSObjectFromMap(map));
  DisallowGarbageCollection no_gc;
  // 4. Set object.[[Identifier]] to identifier.
  // 5. Return object.
  return calendar;
}

}  // namespace

// #sec-temporal.calendar
MaybeHandle<JSTemporalCalendar> JSTemporalCalendar::Constructor(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    Handle<Object> identifier_obj) {
  // 1. If NewTarget is undefined, then
  if (new_target->IsUndefined(isolate)) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR(isolate,
                    NewTypeError(MessageTemplate::kConstructorNotFunction,
                                 isolate->factory()->NewStringFromAsciiChecked(
                                     "Temporal.Calendar")),
                    JSTemporalCalendar);
  }
  // 2. Set identifier to ? ToString(identifier).
  Handle<String> identifier;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, identifier,
                             Object::ToString(isolate, identifier_obj),
                             JSTemporalCalendar);
  return CreateTemporalCalendar(isolate, target, new_target, identifier);
}

// #sec-temporal.calendar.from
MaybeHandle<JSTemporalCalendar> JSTemporalCalendar::From(Isolate* isolate,
                                                         Handle<Object> item){
    TEMPORAL_UNIMPLEMENTED(JSTemporalCalendar)}

// #sec-temporal.calendar.prototype.datefromfields
MaybeHandle<JSTemporalPlainDate> JSTemporalCalendar::DateFromFields(
    Isolate* isolate, Handle<JSTemporalCalendar> calendar,
    Handle<Object> fields,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalPlainDate)}

// #sec-temporal.calendar.prototype.yearmonthfromfields
MaybeHandle<JSTemporalPlainYearMonth> JSTemporalCalendar::YearMonthFromFields(
    Isolate* isolate, Handle<JSTemporalCalendar> calendar,
    Handle<Object> fields,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalPlainYearMonth)}

// #sec-temporal.calendar.prototype.monthdayfromfields
MaybeHandle<JSTemporalPlainMonthDay> JSTemporalCalendar::MonthDayFromFields(
    Isolate* isolate, Handle<JSTemporalCalendar> calendar,
    Handle<Object> fields,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalPlainMonthDay)}

// #sec-temporal.calendar.prototype.dateadd
MaybeHandle<JSTemporalPlainDate> JSTemporalCalendar::DateAdd(
    Isolate* isolate, Handle<JSTemporalCalendar> calendar, Handle<Object> date,
    Handle<Object> durations,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalPlainDate)}

// #sec-temporal.calendar.prototype.dateuntil
MaybeHandle<JSTemporalDuration> JSTemporalCalendar::DateUntil(
    Isolate* isolate, Handle<JSTemporalCalendar> calendar, Handle<Object> one,
    Handle<Object> two,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalDuration)}

// #sec-temporal.calendar.prototype.year
MaybeHandle<Smi> JSTemporalCalendar::Year(Isolate* isolate,
                                          Handle<JSTemporalCalendar> calendar,
                                          Handle<Object> temporal_date_like){
    TEMPORAL_UNIMPLEMENTED(Smi)}

// #sec-temporal.calendar.prototype.month
MaybeHandle<Smi> JSTemporalCalendar::Month(Isolate* isolate,
                                           Handle<JSTemporalCalendar> calendar,
                                           Handle<Object> temporal_date_like){
    TEMPORAL_UNIMPLEMENTED(Smi)}

// #sec-temporal.calendar.prototype.monthcode
MaybeHandle<String> JSTemporalCalendar::MonthCode(
    Isolate* isolate, Handle<JSTemporalCalendar> calendar,
    Handle<Object> temporal_date_like){TEMPORAL_UNIMPLEMENTED(String)}

// #sec-temporal.calendar.prototype.day
MaybeHandle<Smi> JSTemporalCalendar::Day(Isolate* isolate,
                                         Handle<JSTemporalCalendar> calendar,
                                         Handle<Object> temporal_date_like){
    TEMPORAL_UNIMPLEMENTED(Smi)}

// #sec-temporal.calendar.prototype.dayofweek
MaybeHandle<Smi> JSTemporalCalendar::DayOfWeek(
    Isolate* isolate, Handle<JSTemporalCalendar> calendar,
    Handle<Object> temporal_date_like){TEMPORAL_UNIMPLEMENTED(Smi)}

// #sec-temporal.calendar.prototype.dayofyear
MaybeHandle<Smi> JSTemporalCalendar::DayOfYear(
    Isolate* isolate, Handle<JSTemporalCalendar> calendar,
    Handle<Object> temporal_date_like){TEMPORAL_UNIMPLEMENTED(Smi)}

// #sec-temporal.calendar.prototype.weekofyear
MaybeHandle<Smi> JSTemporalCalendar::WeekOfYear(
    Isolate* isolate, Handle<JSTemporalCalendar> calendar,
    Handle<Object> temporal_date_like){TEMPORAL_UNIMPLEMENTED(Smi)}

// #sec-temporal.calendar.prototype.daysinweek
MaybeHandle<Smi> JSTemporalCalendar::DaysInWeek(
    Isolate* isolate, Handle<JSTemporalCalendar> calendar,
    Handle<Object> temporal_date_like){TEMPORAL_UNIMPLEMENTED(Smi)}

// #sec-temporal.calendar.prototype.daysinmonth
MaybeHandle<Smi> JSTemporalCalendar::DaysInMonth(
    Isolate* isolate, Handle<JSTemporalCalendar> calendar,
    Handle<Object> temporal_date_like){TEMPORAL_UNIMPLEMENTED(Smi)}

// #sec-temporal.calendar.prototype.daysinyear
MaybeHandle<Smi> JSTemporalCalendar::DaysInYear(
    Isolate* isolate, Handle<JSTemporalCalendar> calendar,
    Handle<Object> temporal_date_like){TEMPORAL_UNIMPLEMENTED(Smi)}

// #sec-temporal.calendar.prototype.monthsinyear
MaybeHandle<Smi> JSTemporalCalendar::MonthsInYear(
    Isolate* isolate, Handle<JSTemporalCalendar> calendar,
    Handle<Object> temporal_date_like){TEMPORAL_UNIMPLEMENTED(Smi)}

// #sec-temporal.calendar.prototype.inleapyear
MaybeHandle<Oddball> JSTemporalCalendar::InLeapYear(
    Isolate* isolate, Handle<JSTemporalCalendar> calendar,
    Handle<Object> temporal_date_like){TEMPORAL_UNIMPLEMENTED(Oddball)}

// #sec-temporal.calendar.prototype.fields
MaybeHandle<JSArray> JSTemporalCalendar::Fields(
    Isolate* isolate, Handle<JSTemporalCalendar> calendar,
    Handle<Object> fields){TEMPORAL_UNIMPLEMENTED(JSArray)}

// #sec-temporal.calendar.prototype.mergefields
MaybeHandle<JSObject> JSTemporalCalendar::MergeFields(
    Isolate* isolate, Handle<JSTemporalCalendar> calendar,
    Handle<Object> fields,
    Handle<Object> additional_fields){TEMPORAL_UNIMPLEMENTED(JSObject)}

// #sec-temporal.calendar.prototype.tostring
Handle<String> JSTemporalCalendar::ToString(Isolate* isolate,
                                            Handle<JSTemporalCalendar> calendar,
                                            const char* method) {
  return isolate->factory()->iso8601_string();
}

// #sec-temporal-getiso8601calendar
MaybeHandle<JSTemporalCalendar> JSTemporalCalendar::GetISO8601Calendar(
    Isolate* isolate){TEMPORAL_UNIMPLEMENTED(JSTemporalCalendar)}

// #sec-temporal-calendaryear
MaybeHandle<Smi> JSTemporalCalendar::CalendarYear(Isolate* isolate,
                                                  Handle<Object> calendar,
                                                  Handle<Object> date_like){
    TEMPORAL_UNIMPLEMENTED(Smi)}

// #sec-temporal-calendarmonth
MaybeHandle<Smi> JSTemporalCalendar::CalendarMonth(Isolate* isolate,
                                                   Handle<Object> calendar,
                                                   Handle<Object> date_like){
    TEMPORAL_UNIMPLEMENTED(Smi)}

// #sec-temporal-calendarmonthcode
MaybeHandle<String> JSTemporalCalendar::CalendarMonthCode(
    Isolate* isolate, Handle<Object> calendar,
    Handle<Object> date_like){TEMPORAL_UNIMPLEMENTED(String)}

// #sec-temporal-calendarday
MaybeHandle<Smi> JSTemporalCalendar::CalendarDay(Isolate* isolate,
                                                 Handle<Object> calendar,
                                                 Handle<Object> date_like) {
  TEMPORAL_UNIMPLEMENTED(Smi)
}

#define CALENDAR_ABSTRACT_OPERATION(R, Name, property)                       \
  MaybeHandle<R> JSTemporalCalendar::Calendar##Name(                         \
      Isolate* isolate, Handle<Object> calendar, Handle<Object> date_like) { \
    printf("TBW Invoke(calendar, " #property " , <dayLike> ) %s\n",          \
           __PRETTY_FUNCTION__);                                             \
    TEMPORAL_UNIMPLEMENTED(R)                                                \
  }

// #sec-temporal-calendardayofweek
CALENDAR_ABSTRACT_OPERATION(Object, DayOfWeek, dayOfWeek)
// #sec-temporal-calendardayofyear
CALENDAR_ABSTRACT_OPERATION(Object, DayOfYear, dayOfYear)
// #sec-temporal-calendarweekofyear
CALENDAR_ABSTRACT_OPERATION(Object, WeekOfYear, weekOfYear)
// #sec-temporal-calendardaysinweek
CALENDAR_ABSTRACT_OPERATION(Object, DaysInWeek, daysInWeek)
// #sec-temporal-calendardaysinmonth
CALENDAR_ABSTRACT_OPERATION(Object, DaysInMonth, daysInMonth)
// #sec-temporal-calendardaysinyear
CALENDAR_ABSTRACT_OPERATION(Object, DaysInYear, daysInYear)
// #sec-temporal-calendarmonthsinyear
CALENDAR_ABSTRACT_OPERATION(Object, MonthsInYear, monthsInYear)
// #sec-temporal-calendarinleapyear
CALENDAR_ABSTRACT_OPERATION(Object, InLeapYear, inLeapYear)

#ifdef V8_INTL_SUPPORT
// #sec-temporal.calendar.prototype.era
MaybeHandle<Object> JSTemporalCalendar::Era(Isolate* isolate,
                                            Handle<JSTemporalCalendar> calendar,
                                            Handle<Object> temporal_date_like){
    TEMPORAL_UNIMPLEMENTED(Object)}

// #sec-temporal.calendar.prototype.erayear
MaybeHandle<Object> JSTemporalCalendar::EraYear(
    Isolate* isolate, Handle<JSTemporalCalendar> calendar,
    Handle<Object> temporal_date_like){TEMPORAL_UNIMPLEMENTED(Object)}

// #sec-temporal-calendarera
MaybeHandle<Object> JSTemporalCalendar::CalendarEra(Isolate* isolate,
                                                    Handle<Object> calendar,
                                                    Handle<Object> date_like){
    TEMPORAL_UNIMPLEMENTED(Object)}

// #sec-temporal-calendarerayear
MaybeHandle<Object> JSTemporalCalendar::CalendarEraYear(
    Isolate* isolate, Handle<Object> calendar, Handle<Object> date_like) {
  TEMPORAL_UNIMPLEMENTED(Object)
}
#endif  //  V8_INTL_SUPPORT

/*
MaybeHandle<JSTemporalCalendar> CreateTemporalCalendar(
    Isolate* isolate, Handle<String> identifier) {
  Handle<JSFunction> constructor = Handle<JSFunction>(
      JSFunction::cast(
          isolate->context().native_context().temporal_calendar_function()),
      isolate);
  return CreateTemporalCalendar(isolate, constructor, constructor, identifier);
}
*/

// #sec-temporal-totemporalcalendar
MaybeHandle<JSTemporalCalendar> JSTemporalCalendar::ToTemporalCalendar(
    Isolate* isolate, Handle<Object> temporal_calendar_like) {
  TEMPORAL_UNIMPLEMENTED(JSTemporalCalendar)
}

}  // namespace internal
}  // namespace v8
