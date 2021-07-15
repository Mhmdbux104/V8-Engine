// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-temporal-plain-month-day.h"

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-temporal-calendar-inl.h"
#include "src/objects/js-temporal-plain-month-day-inl.h"
#include "src/objects/objects-inl.h"

namespace v8 {
namespace internal {

using temporal::converter::ToTemporalCalendarWithISODefault;
using temporal::creator::CreateTemporalMonthDay;
using temporal::options::ShowCalendar;
using temporal::writer::TemporalMonthDayToString;
// #sec-temporal.plainmonthday
MaybeHandle<JSTemporalPlainMonthDay> JSTemporalPlainMonthDay::Constructor(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    Handle<Object> iso_month_obj, Handle<Object> iso_day_obj,
    Handle<Object> calendar_like, Handle<Object> reference_iso_year_obj) {
  // 1. If NewTarget is undefined, throw a TypeError exception.
  if (new_target->IsUndefined()) {
    THROW_NEW_ERROR(isolate,
                    NewTypeError(MessageTemplate::kMethodInvokedOnWrongType,
                                 isolate->factory()->NewStringFromStaticChars(
                                     "Temporal.PlainMonthDay")),
                    JSTemporalPlainMonthDay);
  }
#define CHECK_FIELD(name)                                              \
  Handle<Object> number_##name;                                        \
  /* x. Let hour be ? ToIntegerOrInfinity(hour). */                    \
  ASSIGN_RETURN_ON_EXCEPTION(isolate, number_##name,                   \
                             Object::ToInteger(isolate, name##_obj),   \
                             JSTemporalPlainMonthDay);                 \
  int32_t name = NumberToInt32(*number_##name);                        \
  /* x+1. If hour is +∞ or -∞, throw a RangeError exception. */    \
  if (!std::isfinite(number_##name->Number())) {                       \
    THROW_NEW_ERROR(isolate,                                           \
                    NewRangeError(MessageTemplate::kInvalidTimeValue), \
                    JSTemporalPlainMonthDay);                          \
  }

  // 3. Let m be ? ToIntegerOrInfinity(isoMonth).
  // 4. If m is +∞ or -∞, throw a RangeError exception.
  CHECK_FIELD(iso_month);
  // 5. Let d be ? ToIntegerOrInfinity(isoDay).
  // 6. If d is +∞ or -∞, throw a RangeError exception.
  CHECK_FIELD(iso_day);
  // 7. Let calendar be ? ToTemporalCalendarWithISODefault(calendarLike).
  Handle<JSTemporalCalendar> calendar;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, calendar,
      ToTemporalCalendarWithISODefault(isolate, calendar_like),
      JSTemporalPlainMonthDay);

  // 2. If referenceISOYear is undefined, then
  // a. Set referenceISOYear to 1972𝔽.
  // ...
  // 8. Let ref be ? ToIntegerOrInfinity(referenceISOYear).
  // 9. If ref is +∞ or -∞, throw a RangeError exception.
  int32_t ref = 1972;
  if (!reference_iso_year_obj->IsUndefined()) {
    CHECK_FIELD(reference_iso_year);
    ref = reference_iso_year;
  }
#undef CHECK_FIELD

  // 10. Return ? CreateTemporalMonthDay(y, m, calendar, ref, NewTarget).
  return CreateTemporalMonthDay(isolate, target, new_target, iso_month, iso_day,
                                calendar, ref);
}

// #sec-temporal.plainmonthday.from
MaybeHandle<JSTemporalPlainMonthDay> JSTemporalPlainMonthDay::From(
    Isolate* isolate, Handle<Object> item,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalPlainMonthDay)}

// #sec-temporal.plainmonthday.prototype.with
MaybeHandle<JSTemporalPlainMonthDay> JSTemporalPlainMonthDay::With(
    Isolate* isolate, Handle<JSTemporalPlainMonthDay> handle,
    Handle<Object> temporal_month_day_like,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalPlainMonthDay)}

// #sec-temporal.plainyearmonth.prototype.equals
MaybeHandle<Smi> JSTemporalPlainMonthDay::Equals(
    Isolate* isolate, Handle<JSTemporalPlainMonthDay> handle,
    Handle<Object> other){TEMPORAL_UNIMPLEMENTED(Smi)}

// #sec-temporal.plainmonthday.prototype.tostring
MaybeHandle<String> JSTemporalPlainMonthDay::ToString(
    Isolate* isolate, Handle<JSTemporalPlainMonthDay> handle,
    Handle<Object> options) {
  // TODO(ftang) - add the right code here . For now do the same as toJSON
  return TemporalMonthDayToString(
      isolate, handle->iso_year(), handle->iso_month(), handle->iso_day(),
      Handle<JSObject>(handle->calendar(), isolate), ShowCalendar::kAuto);
}

// #sec-temporal.plainmonthday.prototype.tolocalestring
MaybeHandle<String> JSTemporalPlainMonthDay::ToLocaleString(
    Isolate* isolate, Handle<JSTemporalPlainMonthDay> handle,
    Handle<Object> locales, Handle<Object> options) {
  return TemporalMonthDayToString(
      isolate, handle->iso_year(), handle->iso_month(), handle->iso_day(),
      Handle<JSObject>(handle->calendar(), isolate), ShowCalendar::kAuto);
}

// #sec-temporal.plainmonthday.prototype.tojson
MaybeHandle<String> JSTemporalPlainMonthDay::ToJSON(
    Isolate* isolate, Handle<JSTemporalPlainMonthDay> handle) {
  return TemporalMonthDayToString(
      isolate, handle->iso_year(), handle->iso_month(), handle->iso_day(),
      Handle<JSObject>(handle->calendar(), isolate), ShowCalendar::kAuto);
}

// #sec-temporal.plainmonthday.prototype.toplaindate
MaybeHandle<JSTemporalPlainDate> JSTemporalPlainMonthDay::ToPlainDate(
    Isolate* isolate, Handle<JSTemporalPlainMonthDay> handle,
    Handle<Object> item){TEMPORAL_UNIMPLEMENTED(JSTemporalPlainDate)}
// #sec-temporal.plainmonthday.prototype.getisofields
MaybeHandle<JSObject> JSTemporalPlainMonthDay::GetISOFields(
    Isolate* isolate, Handle<JSTemporalPlainMonthDay> handle) {
  Factory* factory = isolate->factory();
  // 1. Let monthDay be the this value.
  // 2. Perform ? RequireInternalSlot(monthDay,
  // [[InitializedTemporalMonthDay]]).
  // 3. Let fields be ! OrdinaryObjectCreate(%Object.prototype%).
  Handle<JSObject> fields =
      isolate->factory()->NewJSObject(isolate->object_function());
  // 4. Perform ! CreateDataPropertyOrThrow(fields, "calendar",
  // montyDay.[[Calendar]]).
  JSObject::AddProperty(isolate, fields, factory->calendar_string(),
                        Handle<JSObject>(handle->calendar(), isolate), NONE);
  // 5. Perform ! CreateDataPropertyOrThrow(fields, "isoDay",
  // 𝔽(montyDay.[[ISODay]])).
  JSObject::AddProperty(isolate, fields, factory->isoDay_string(),
                        Handle<Smi>(Smi::FromInt(handle->iso_day()), isolate),
                        NONE);
  // 6. Perform ! CreateDataPropertyOrThrow(fields, "isoMonth",
  // 𝔽(montyDay.[[ISOMonth]])).
  JSObject::AddProperty(isolate, fields, factory->isoMonth_string(),
                        Handle<Smi>(Smi::FromInt(handle->iso_month()), isolate),
                        NONE);
  // 7. Perform ! CreateDataPropertyOrThrow(fields, "isoYear",
  // 𝔽(montyDay.[[ISOYear]])).
  JSObject::AddProperty(isolate, fields, factory->isoYear_string(),
                        Handle<Smi>(Smi::FromInt(handle->iso_year()), isolate),
                        NONE);
  // 8. Return fields.
  return fields;
}

}  // namespace internal
}  // namespace v8
