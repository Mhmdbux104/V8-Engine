// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-temporal-plain-date.h"

#include <iomanip>
#include <sstream>

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-objects-inl.h"
#include "src/objects/js-temporal-calendar-inl.h"
#include "src/objects/js-temporal-plain-date-inl.h"
#include "src/objects/js-temporal-plain-date-time-inl.h"
#include "src/objects/objects-inl.h"

namespace v8 {
namespace internal {

namespace {

// TODO(ftang) consider move to inline .h function
// #sec-temporal-isisoleapyear
bool IsISOLeapYear(int32_t year) {
  // 1. Assert: year is an integer.
  // 2. If year modulo 4 ≠ 0, return false.
  if (year % 4 != 0) return false;
  // 3. If year modulo 400 = 0, return true.
  if (year % 400 == 0) return true;
  // 4. If year modulo 100 = 0, return false.
  // 5. Return true.
  return (year % 100 != 0);
}
// #sec-temporal-isodaysinmonth
int32_t ISODaysInMonth(int32_t year, int32_t month) {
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
  return IsISOLeapYear(year) ? 29 : 28;
  // 6. Return 28.
}

}  // namespace

// TODO(ftang) move to some other file
// #sec-temporal-isvalidisodate
bool JSTemporal::IsValidISODate(int32_t year, int32_t month, int32_t day) {
  // 1. Assert: year, month, and day are integers.
  // 2. If month < 1 or month > 12, then
  if (month < 1 || month > 12) return false;
  // a. Return false.
  // 3. Let daysInMonth be ! ISODaysInMonth(year, month).
  // 4. If day < 1 or day > daysInMonth, then
  if (day < 1 || day > ISODaysInMonth(year, month)) return false;
  // 5. Return true.
  return true;
}

MaybeHandle<JSTemporalPlainDate> JSTemporalPlainDate::Constructor(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    Handle<Object> iso_year_obj, Handle<Object> iso_month_obj,
    Handle<Object> iso_day_obj, Handle<Object> calendar_like) {
  // 1. If NewTarget is undefined, throw a TypeError exception.
  if (new_target->IsUndefined()) {
    THROW_NEW_ERROR(isolate,
                    NewTypeError(MessageTemplate::kMethodInvokedOnWrongType,
                                 isolate->factory()->NewStringFromStaticChars(
                                     "Temporal.PlainDate")),
                    JSTemporalPlainDate);
  }
#define CHECK_FIELD(name)                                              \
  Handle<Object> number_##name;                                        \
  /* x. Let hour be ? ToIntegerOrInfinity(hour). */                    \
  ASSIGN_RETURN_ON_EXCEPTION(isolate, number_##name,                   \
                             Object::ToInteger(isolate, name##_obj),   \
                             JSTemporalPlainDate);                     \
  int32_t name = NumberToInt32(*number_##name);                        \
  /* x+1. If hour is +∞ or -∞, throw a RangeError exception. */    \
  if (!std::isfinite(number_##name->Number())) {                       \
    THROW_NEW_ERROR(isolate,                                           \
                    NewRangeError(MessageTemplate::kInvalidTimeValue), \
                    JSTemporalPlainDate);                              \
  }

  CHECK_FIELD(iso_year);
  CHECK_FIELD(iso_month);
  CHECK_FIELD(iso_day);
#undef CHECK_FIELD

  // 8. Let calendar be ? ToTemporalCalendarWithISODefault(calendarLike).
  Handle<JSTemporalCalendar> calendar;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, calendar,
      JSTemporal::ToTemporalCalendarWithISODefault(isolate, calendar_like),
      JSTemporalPlainDate);

  // 9. Return ? CreateTemporalDate(y, m, d, calendar, NewTarget).
  return JSTemporal::CreateTemporalDate(isolate, target, new_target, iso_year,
                                        iso_month, iso_day, calendar);
}

// #sec-temporal.now.plaindate
MaybeHandle<JSTemporalPlainDate> JSTemporalPlainDate::Now(
    Isolate* isolate, Handle<Object> calendar,
    Handle<Object> temporal_time_zone_like){
    TEMPORAL_UNIMPLEMENTED(JSTemporalPlainDate)}

// #sec-temporal.now.plaindateiso
MaybeHandle<JSTemporalPlainDate> JSTemporalPlainDate::NowISO(
    Isolate* isolate, Handle<Object> temporal_time_zone_like){
    TEMPORAL_UNIMPLEMENTED(JSTemporalPlainDate)}

// #sec-temporal.plaindate.from
MaybeHandle<JSTemporalPlainDate> JSTemporalPlainDate::From(
    Isolate* isolate, Handle<Object> item, Handle<Object> input_options) {
  // 1. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  const char* service = "Temporal.PlainDate.from";
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, options,
      JSTemporal::GetOptionsObject(isolate, input_options, service),
      JSTemporalPlainDate);
  // 2. If Type(item) is Object and item has an [[InitializedTemporalDate]]
  // internal slot, then
  if (item->IsJSTemporalPlainDate()) {
    // a. Perform ? ToTemporalOverflow(options).
    // b. Return ? CreateTemporalDate(item.[[ISOYear]], item.[[ISOMonth]],
    // item.[[ISODay]], item.[[Calendar]]).
    Handle<JSTemporalPlainDate> date = Handle<JSTemporalPlainDate>::cast(item);
    Handle<JSTemporalCalendar> calendar = Handle<JSTemporalCalendar>::cast(
        Handle<JSObject>(date->calendar(), isolate));
    return JSTemporal::CreateTemporalDate(isolate, date->iso_year(),
                                          date->iso_month(), date->iso_day(),
                                          calendar);
  }
  // 3. Return ? ToTemporalDate(item, options).
  return JSTemporal::ToTemporalDate(isolate, item, options);
}

// #sec-temporal.plaindate.compare
MaybeHandle<Smi> JSTemporalPlainDate::Compare(Isolate* isolate,
                                              Handle<Object> one,
                                              Handle<Object> two){
    TEMPORAL_UNIMPLEMENTED(Smi)}

// #sec-temporal.plaindate.prototype.toplainyearmonth
MaybeHandle<JSTemporalPlainYearMonth> JSTemporalPlainDate::ToPlainYearMonth(
    Isolate* isolate, Handle<JSTemporalPlainDate> handle){
    TEMPORAL_UNIMPLEMENTED(JSTemporalPlainYearMonth)}

// #sec-temporal.plaindate.prototype.toplainmonthday
MaybeHandle<JSTemporalPlainMonthDay> JSTemporalPlainDate::ToPlainMonthDay(
    Isolate* isolate, Handle<JSTemporalPlainDate> handle){
    TEMPORAL_UNIMPLEMENTED(JSTemporalPlainMonthDay)}

// #sec-temporal.plaindate.prototype.toplaindatetime
MaybeHandle<JSTemporalPlainDateTime> JSTemporalPlainDate::ToPlainDateTime(
    Isolate* isolate, Handle<JSTemporalPlainDate> handle,
    Handle<Object> temporal_time){
    TEMPORAL_UNIMPLEMENTED(JSTemporalPlainDateTime)}

// #sec-temporal.plaindate.prototype.getisofields
MaybeHandle<JSObject> JSTemporalPlainDate::GetISOFields(
    Isolate* isolate, Handle<JSTemporalPlainDate> handle) {
  Factory* factory = isolate->factory();
  // 1. Let temporalDate be the this value.
  // 2. Perform ? RequireInternalSlot(temporalDate,
  // [[InitializedTemporalDate]]).
  // 3. Let fields be ! OrdinaryObjectCreate(%Object.prototype%).
  Handle<JSObject> fields =
      isolate->factory()->NewJSObject(isolate->object_function());
  // 4. Perform ! CreateDataPropertyOrThrow(fields, "calendar",
  // temporalDate.[[Calendar]]).
  JSObject::AddProperty(isolate, fields, factory->calendar_string(),
                        Handle<JSObject>(handle->calendar(), isolate), NONE);
  // 5. Perform ! CreateDataPropertyOrThrow(fields, "isoDay",
  // 𝔽(temporalDate.[[ISODay]])).
  JSObject::AddProperty(isolate, fields, factory->isoDay_string(),
                        Handle<Smi>(Smi::FromInt(handle->iso_day()), isolate),
                        NONE);
  // 6. Perform ! CreateDataPropertyOrThrow(fields, "isoMonth",
  // 𝔽(temporalDate.[[ISOMonth]])).
  JSObject::AddProperty(isolate, fields, factory->isoMonth_string(),
                        Handle<Smi>(Smi::FromInt(handle->iso_month()), isolate),
                        NONE);
  // 7. Perform ! CreateDataPropertyOrThrow(fields, "isoYear",
  // 𝔽(temporalDate.[[ISOYear]])).
  JSObject::AddProperty(isolate, fields, factory->isoYear_string(),
                        Handle<Smi>(Smi::FromInt(handle->iso_year()), isolate),
                        NONE);
  // 8. Return fields.
  return fields;
}

// #sec-temporal.plaindate.prototype.add
MaybeHandle<JSTemporalPlainDate> JSTemporalPlainDate::Add(
    Isolate* isolate, Handle<JSTemporalPlainDate> handle,
    Handle<Object> temporal_duration_like,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalPlainDate)}

// #sec-temporal.plaindate.prototype.subtract
MaybeHandle<JSTemporalPlainDate> JSTemporalPlainDate::Subtract(
    Isolate* isolate, Handle<JSTemporalPlainDate> handle,
    Handle<Object> temporal_duration_like,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalPlainDate)}

// #sec-temporal.plaindate.prototype.with
MaybeHandle<JSTemporalPlainDate> JSTemporalPlainDate::With(
    Isolate* isolate, Handle<JSTemporalPlainDate> handle,
    Handle<Object> temporal_duration_like,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalPlainDate)}

// #sec-temporal.plaindate.prototype.withcalendar
MaybeHandle<JSTemporalPlainDate> JSTemporalPlainDate::WithCalendar(
    Isolate* isolate, Handle<JSTemporalPlainDate> handle,
    Handle<Object> calendar){TEMPORAL_UNIMPLEMENTED(JSTemporalPlainDate)}

// #sec-temporal.plaindate.prototype.until
MaybeHandle<JSTemporalDuration> JSTemporalPlainDate::Until(
    Isolate* isolate, Handle<JSTemporalPlainDate> handle, Handle<Object> other,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalDuration)}

// #sec-temporal.plaindate.prototype.since
MaybeHandle<JSTemporalDuration> JSTemporalPlainDate::Since(
    Isolate* isolate, Handle<JSTemporalPlainDate> handle, Handle<Object> other,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalDuration)}

// #sec-temporal.plaindate.prototype.equals
MaybeHandle<Smi> JSTemporalPlainDate::Equals(Isolate* isolate,
                                             Handle<JSTemporalPlainDate> handle,
                                             Handle<Object> other){
    TEMPORAL_UNIMPLEMENTED(Smi)}

// #sec-temporal.plaindate.prototype.tozoneddatetime
MaybeHandle<JSTemporalZonedDateTime> JSTemporalPlainDate::ToZonedDateTime(
    Isolate* isolate, Handle<JSTemporalPlainDate> handle, Handle<Object> item) {
  TEMPORAL_UNIMPLEMENTED(JSTemporalZonedDateTime)
}

namespace {

MaybeHandle<String> TemporalDateToString(
    Isolate* isolate, int32_t iso_year, int32_t iso_month, int32_t iso_day,
    Handle<JSObject> calendar, JSTemporal::ShowCalendar show_calendar) {
  // 1. Assert: Type(temporalDate) is Object.
  // 2. Assert: temporalDate has an [[InitializedTemporalDate]] internal slot.
  // 6. Let calendarID be ? ToString(temporalDate.[[Calendar]]).
  Handle<String> calendar_id;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, calendar_id,
                             Object::ToString(isolate, calendar), String);
  std::ostringstream result;
  // 3. Let year be ! PadISOYear(temporalDate.[[ISOYear]]).
  result << JSTemporal::PadISOYear(iso_year)
         // 4. Let month be temporalDate.[[ISOMonth]] formatted as a two-digit
         // decimal number, padded to the left with a zero if necessary.
         << "-" << std::setfill('0') << std::setw(2)
         << iso_month
         // 5. Let day be temporalDate.[[ISODay]] formatted as a two-digit
         // decimal number, padded to the left with a zero if necessary.
         << "-" << std::setfill('0') << std::setw(2)
         << iso_day
         // 7. Let calendar be ! FormatCalendarAnnotation(calendarID,
         // showCalendar).
         << JSTemporal::FormatCalendarAnnotation(calendar_id->ToCString().get(),
                                                 show_calendar);
  // 8. Return the string-concatenation of year, the code unit 0x002D
  // (HYPHEN-MINUS), month, the code unit 0x002D (HYPHEN-MINUS), day, and
  // calendar.
  return isolate->factory()->NewStringFromAsciiChecked(result.str().c_str());
}

}  // namespace

// #sec-temporal.plaindate.prototype.tostring
MaybeHandle<String> JSTemporalPlainDate::ToString(
    Isolate* isolate, Handle<JSTemporalPlainDate> handle,
    Handle<Object> options) {
  // TODO(ftang) - add the right code here . For now do the same as toJSON
  return TemporalDateToString(isolate, handle->iso_year(), handle->iso_month(),
                              handle->iso_day(),
                              Handle<JSObject>(handle->calendar(), isolate),
                              JSTemporal::ShowCalendar::kAuto);
}

// #sec-temporal.plaindate.prototype.tolocalestring
MaybeHandle<String> JSTemporalPlainDate::ToLocaleString(
    Isolate* isolate, Handle<JSTemporalPlainDate> handle,
    Handle<Object> locales, Handle<Object> options) {
  return TemporalDateToString(isolate, handle->iso_year(), handle->iso_month(),
                              handle->iso_day(),
                              Handle<JSObject>(handle->calendar(), isolate),
                              JSTemporal::ShowCalendar::kAuto);
}

// #sec-temporal.plaindate.prototype.tojson
MaybeHandle<String> JSTemporalPlainDate::ToJSON(
    Isolate* isolate, Handle<JSTemporalPlainDate> handle) {
  return TemporalDateToString(isolate, handle->iso_year(), handle->iso_month(),
                              handle->iso_day(),
                              Handle<JSObject>(handle->calendar(), isolate),
                              JSTemporal::ShowCalendar::kAuto);
}

}  // namespace internal
}  // namespace v8
