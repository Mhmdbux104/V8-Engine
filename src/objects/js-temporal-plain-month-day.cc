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
using temporal::converter::ToTemporalMonthDay;
using temporal::creator::CreateTemporalMonthDay;
using temporal::options::GetOptionsObject;
using temporal::options::ShowCalendar;
using temporal::options::ShowOverflow;
using temporal::options::ToTemporalOverflow;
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
  Handle<JSReceiver> calendar;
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
    Isolate* isolate, Handle<Object> item, Handle<Object> input_options) {
  const char* method = "Temporal.PlainMonthDay.from";
  // 1. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, input_options, method),
                             JSTemporalPlainMonthDay);
  // 2. If Type(item) is Object and item has an [[InitializedTemporalMonthDay]]
  // internal slot, then
  if (item->IsJSTemporalPlainYearMonth()) {
    // a. Perform ? ToTemporalOverflow(options).
    Maybe<ShowOverflow> maybe_overflow =
        ToTemporalOverflow(isolate, options, method);
    MAYBE_RETURN(maybe_overflow, Handle<JSTemporalPlainMonthDay>());
    // b. Return ? CreateTemporalMonthDay(item.[[ISOMonth]], item.[[ISODay]],
    // item.[[Calendar]], item.[[ISOYear]]).
    Handle<JSTemporalPlainMonthDay> month_day =
        Handle<JSTemporalPlainMonthDay>::cast(item);
    return CreateTemporalMonthDay(
        isolate, month_day->iso_month(), month_day->iso_day(),
        Handle<JSReceiver>(month_day->calendar(), isolate),
        month_day->iso_year());
  }
  // 3. Return ? ToTemporalMonthDay(item, options).
  return ToTemporalMonthDay(isolate, item, options);
}

// #sec-temporal.plainmonthday.prototype.with
MaybeHandle<JSTemporalPlainMonthDay> JSTemporalPlainMonthDay::With(
    Isolate* isolate, Handle<JSTemporalPlainMonthDay> handle,
    Handle<Object> temporal_month_day_like,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalPlainMonthDay)}

// #sec-temporal.plainyearmonth.prototype.equals
MaybeHandle<Oddball> JSTemporalPlainMonthDay::Equals(
    Isolate* isolate, Handle<JSTemporalPlainMonthDay> handle,
    Handle<Object> other_obj) {
  // 1. Let monthDay be the this value.
  // 2. Perform ? RequireInternalSlot(monthDay,
  // [[InitializedTemporalMonthDay]]).
  // 3. Set other to ? ToTemporalMonthDay(other).
  Handle<JSTemporalPlainMonthDay> other;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, other_obj,
                             ToTemporalMonthDay(isolate, other), Oddball);
  // 4. If monthDay.[[ISOMonth]] ≠ other.[[ISOMonth]], return false.
  if (handle->iso_month() != other->iso_month())
    return isolate->factory()->false_value();
  // 5. If monthDay.[[ISODay]] ≠ other.[[ISODay]], return false.
  if (handle->iso_day() != other->iso_day())
    return isolate->factory()->false_value();
  // 6. If monthDay.[[ISOYear]] ≠ other.[[ISOYear]], return false.
  if (handle->iso_year() != other->iso_year())
    return isolate->factory()->false_value();
  return JSTemporalCalendar::CalendarEquals(
      isolate, Handle<JSReceiver>(handle->calendar(), isolate),
      Handle<JSReceiver>(other->calendar(), isolate));
}

// #sec-temporal.plainmonthday.prototype.tostring
MaybeHandle<String> JSTemporalPlainMonthDay::ToString(
    Isolate* isolate, Handle<JSTemporalPlainMonthDay> handle,
    Handle<Object> options) {
  // TODO(ftang) - add the right code here . For now do the same as toJSON
  return TemporalMonthDayToString(
      isolate, handle->iso_year(), handle->iso_month(), handle->iso_day(),
      Handle<JSReceiver>(handle->calendar(), isolate), ShowCalendar::kAuto);
}

// #sec-temporal.plainmonthday.prototype.tolocalestring
MaybeHandle<String> JSTemporalPlainMonthDay::ToLocaleString(
    Isolate* isolate, Handle<JSTemporalPlainMonthDay> handle,
    Handle<Object> locales, Handle<Object> options) {
  return TemporalMonthDayToString(
      isolate, handle->iso_year(), handle->iso_month(), handle->iso_day(),
      Handle<JSReceiver>(handle->calendar(), isolate), ShowCalendar::kAuto);
}

// #sec-temporal.plainmonthday.prototype.tojson
MaybeHandle<String> JSTemporalPlainMonthDay::ToJSON(
    Isolate* isolate, Handle<JSTemporalPlainMonthDay> handle) {
  return TemporalMonthDayToString(
      isolate, handle->iso_year(), handle->iso_month(), handle->iso_day(),
      Handle<JSReceiver>(handle->calendar(), isolate), ShowCalendar::kAuto);
}

// #sec-temporal.plainmonthday.prototype.toplaindate
MaybeHandle<JSTemporalPlainDate> JSTemporalPlainMonthDay::ToPlainDate(
    Isolate* isolate, Handle<JSTemporalPlainMonthDay> handle,
    Handle<Object> item) {
  TEMPORAL_UNIMPLEMENTED(JSTemporalPlainDate)
}

#define ADD_INT_FIELD(obj, str, field)                                       \
  JSObject::AddProperty(isolate, obj, factory->str##_string(),               \
                        Handle<Smi>(Smi::FromInt(handle->field()), isolate), \
                        NONE);

// #sec-temporal.plainmonthday.prototype.getisofields
MaybeHandle<JSReceiver> JSTemporalPlainMonthDay::GetISOFields(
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
                        Handle<JSReceiver>(handle->calendar(), isolate), NONE);
  // 5. Perform ! CreateDataPropertyOrThrow(fields, "isoDay",
  // 𝔽(montyDay.[[ISODay]])).
  // 6. Perform ! CreateDataPropertyOrThrow(fields, "isoMonth",
  // 𝔽(montyDay.[[ISOMonth]])).
  // 7. Perform ! CreateDataPropertyOrThrow(fields, "isoYear",
  // 𝔽(montyDay.[[ISOYear]])).
  ADD_INT_FIELD(fields, isoDay, iso_day)
  ADD_INT_FIELD(fields, isoMonth, iso_month)
  ADD_INT_FIELD(fields, isoYear, iso_year)
  // 8. Return fields.
  return fields;
}

}  // namespace internal
}  // namespace v8
