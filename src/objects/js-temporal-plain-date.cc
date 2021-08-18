// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-temporal-plain-date.h"

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-objects-inl.h"
#include "src/objects/js-temporal-calendar-inl.h"
#include "src/objects/js-temporal-calendar-op.h"
#include "src/objects/js-temporal-create-object.h"
#include "src/objects/js-temporal-duration-inl.h"
#include "src/objects/js-temporal-fields.h"
#include "src/objects/js-temporal-instant-inl.h"
#include "src/objects/js-temporal-math-inl.h"
#include "src/objects/js-temporal-math.h"
#include "src/objects/js-temporal-options.h"
#include "src/objects/js-temporal-plain-date-inl.h"
#include "src/objects/js-temporal-plain-date-time-inl.h"
#include "src/objects/js-temporal-plain-time-inl.h"
#include "src/objects/js-temporal-to-object.h"
#include "src/objects/js-temporal-to-string.h"
#include "src/objects/objects-inl.h"

namespace v8 {
namespace internal {

using temporal::DurationRecord;
using temporal::RejectTemporalCalendarType;
using temporal::calendar_op::CalendarDateAdd;
using temporal::calendar_op::CalendarEquals;
using temporal::calendar_op::CalendarFields;
using temporal::calendar_op::CalendarMergeFields;
using temporal::calendar_op::DateFromFields;
using temporal::calendar_op::MonthDayFromFields;
using temporal::calendar_op::YearMonthFromFields;
using temporal::converter::SystemDateTime;
using temporal::converter::ToTemporalCalendar;
using temporal::converter::ToTemporalCalendarWithISODefault;
using temporal::converter::ToTemporalDate;
using temporal::converter::ToTemporalTime;
using temporal::converter::ToTemporalTimeZone;
using temporal::creator::BuiltinTimeZoneGetInstantFor;
using temporal::creator::CreateTemporalDate;
using temporal::creator::CreateTemporalDateTime;
using temporal::creator::CreateTemporalDuration;
using temporal::creator::CreateTemporalZonedDateTime;
using temporal::fields::PreparePartialTemporalFields;
using temporal::fields::PrepareTemporalFields;
using temporal::fields::ToLimitedTemporalDuration;
using temporal::math::BalanceDuration;
using temporal::math::CompareISODate;
using temporal::options::Disambiguation;
using temporal::options::GetOptionsObject;
using temporal::options::ShowCalendar;
using temporal::options::ShowOverflow;
using temporal::options::ToShowCalendarOption;
using temporal::options::ToTemporalOverflow;
using temporal::options::Unit;
using temporal::writer::TemporalDateToString;

MaybeHandle<JSTemporalPlainDate> JSTemporalPlainDate::Constructor(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    Handle<Object> iso_year_obj, Handle<Object> iso_month_obj,
    Handle<Object> iso_day_obj, Handle<Object> calendar_like) {
  const char* method = "Temporal.PlainDate";
  // 1. If NewTarget is undefined, throw a TypeError exception.
  if (new_target->IsUndefined()) {
    THROW_NEW_ERROR(
        isolate,
        NewTypeError(MessageTemplate::kMethodInvokedOnWrongType,
                     isolate->factory()->NewStringFromAsciiChecked(method)),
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
  Handle<JSReceiver> calendar;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, calendar,
      ToTemporalCalendarWithISODefault(isolate, calendar_like, method),
      JSTemporalPlainDate);

  // 9. Return ? CreateTemporalDate(y, m, d, calendar, NewTarget).
  return CreateTemporalDate(isolate, target, new_target, iso_year, iso_month,
                            iso_day, calendar);
}

// #sec-temporal.now.plaindate
MaybeHandle<JSTemporalPlainDate> JSTemporalPlainDate::Now(
    Isolate* isolate, Handle<Object> calendar,
    Handle<Object> temporal_time_zone_like) {
  const char* method = "Temporal.Now.plainDate";
  // 1. Let dateTime be ? SystemDateTime(temporalTimeZoneLike, calendar).
  Handle<JSTemporalPlainDateTime> date_time;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, date_time,
      SystemDateTime(isolate, temporal_time_zone_like, calendar, method),
      JSTemporalPlainDate);
  // 2. Return ! CreateTemporalDate(dateTime.[[ISOYear]], dateTime.[[ISOMonth]],
  // dateTime.[[ISODay]], dateTime.[[Calendar]]).
  return CreateTemporalDate(isolate, date_time->iso_year(),
                            date_time->iso_month(), date_time->iso_day(),
                            Handle<JSReceiver>(date_time->calendar(), isolate));
}

// #sec-temporal.now.plaindateiso
MaybeHandle<JSTemporalPlainDate> JSTemporalPlainDate::NowISO(
    Isolate* isolate, Handle<Object> temporal_time_zone_like) {
  const char* method = "Temporal.Now.plainDateISO";
  // 1. Let calendar be ! GetISO8601Calendar().
  Handle<JSReceiver> calendar;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, calendar,
                             JSTemporalCalendar::GetISO8601Calendar(isolate),
                             JSTemporalPlainDate);
  // 2. Let dateTime be ? SystemDateTime(temporalTimeZoneLike, calendar).
  Handle<JSTemporalPlainDateTime> date_time;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, date_time,
      SystemDateTime(isolate, temporal_time_zone_like, calendar, method),
      JSTemporalPlainDate);
  // 3. Return ! CreateTemporalDate(dateTime.[[ISOYear]], dateTime.[[ISOMonth]],
  // dateTime.[[ISODay]], dateTime.[[Calendar]]).
  return CreateTemporalDate(isolate, date_time->iso_year(),
                            date_time->iso_month(), date_time->iso_day(),
                            Handle<JSReceiver>(date_time->calendar(), isolate));
}

// #sec-temporal.plaindate.from
MaybeHandle<JSTemporalPlainDate> JSTemporalPlainDate::From(
    Isolate* isolate, Handle<Object> item, Handle<Object> input_options) {
  const char* method = "Temporal.PlainDate.from";
  // 1. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, input_options, method),
                             JSTemporalPlainDate);
  // 2. If Type(item) is Object and item has an [[InitializedTemporalDate]]
  // internal slot, then
  if (item->IsJSTemporalPlainDate()) {
    // a. Perform ? ToTemporalOverflow(options).
    Maybe<ShowOverflow> maybe_overflow =
        ToTemporalOverflow(isolate, options, method);
    MAYBE_RETURN(maybe_overflow, Handle<JSTemporalPlainDate>());
    // b. Return ? CreateTemporalDate(item.[[ISOYear]], item.[[ISOMonth]],
    // item.[[ISODay]], item.[[Calendar]]).
    Handle<JSTemporalPlainDate> date = Handle<JSTemporalPlainDate>::cast(item);
    return CreateTemporalDate(isolate, date->iso_year(), date->iso_month(),
                              date->iso_day(),
                              Handle<JSReceiver>(date->calendar(), isolate));
  }
  // 3. Return ? ToTemporalDate(item, options).
  return ToTemporalDate(isolate, item, options, method);
}

// #sec-temporal.plaindate.compare
MaybeHandle<Smi> JSTemporalPlainDate::Compare(Isolate* isolate,
                                              Handle<Object> one_obj,
                                              Handle<Object> two_obj) {
  const char* method = "Temporal.PlainDate.compare";
  // 1. Set one to ? ToTemporalDate(one).
  Handle<JSTemporalPlainDate> one;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, one,
                             ToTemporalDate(isolate, one_obj, method), Smi);
  // 2. Set two to ? ToTemporalDate(two).
  Handle<JSTemporalPlainDate> two;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, two,
                             ToTemporalDate(isolate, two_obj, method), Smi);
  // 3. Return 𝔽(! CompareISODate(one.[[ISOYear]], one.[[ISOMonth]],
  // one.[[ISODay]], two.[[ISOYear]], two.[[ISOMonth]], two.[[ISODay]])).
  return Handle<Smi>(
      Smi::FromInt(CompareISODate(isolate, one->iso_year(), one->iso_month(),
                                  one->iso_day(), two->iso_year(),
                                  two->iso_month(), two->iso_day())),
      isolate);
}

#define IMPL_TO_PLAIN(Name, r1, r2)                                            \
  MaybeHandle<JSTemporalPlain##Name> JSTemporalPlainDate::ToPlain##Name(       \
      Isolate* isolate, Handle<JSTemporalPlainDate> handle) {                  \
    Factory* factory = isolate->factory();                                     \
    /* 1. Let temporalDate be the this value.         */                       \
    /* 2. Perform ? RequireInternalSlot(temporalDate, */                       \
    /* [[InitializedTemporalDate]]).                  */                       \
    /* 3. Let calendar be temporalDate.[[Calendar]].  */                       \
    Handle<JSReceiver> calendar =                                              \
        Handle<JSReceiver>(handle->calendar(), isolate);                       \
    /* 4. Let fieldNames be ? CalendarFields(calendar, « #r1 , #r2 »). */    \
    Handle<FixedArray> field_names = factory->NewFixedArray(2);                \
    field_names->set(0, *(factory->r1##_string()));                            \
    field_names->set(1, *(factory->r2##_string()));                            \
    ASSIGN_RETURN_ON_EXCEPTION(isolate, field_names,                           \
                               CalendarFields(isolate, calendar, field_names), \
                               JSTemporalPlain##Name);                         \
    /* 5. Let fields be ? PrepareTemporalFields(temporalDate, fieldNames,      \
     * «»).*/                                                                \
    Handle<JSReceiver> fields;                                                 \
    ASSIGN_RETURN_ON_EXCEPTION(                                                \
        isolate, fields,                                                       \
        PrepareTemporalFields(isolate, handle, field_names, false, false),     \
        JSTemporalPlain##Name);                                                \
    /* 6. Return ? Name## FromFields(calendar, fields). */                     \
    return Name##FromFields(isolate, calendar, fields,                         \
                            isolate->factory()->undefined_value());            \
  }

// #sec-temporal.plaindate.prototype.toplainyearmonth
IMPL_TO_PLAIN(YearMonth, monthCode, year)
// #sec-temporal.plaindate.prototype.toplainmonthday
IMPL_TO_PLAIN(MonthDay, day, monthCode)
#undef IMPL_TO_PLAIN

// #sec-temporal.plaindate.prototype.toplaindatetime
MaybeHandle<JSTemporalPlainDateTime> JSTemporalPlainDate::ToPlainDateTime(
    Isolate* isolate, Handle<JSTemporalPlainDate> handle,
    Handle<Object> temporal_time_obj) {
  const char* method = "Temporal.PlainDate.prototype.toPlainDateTime";
  // 1. Let temporalDate be the this value.
  // 2. Perform ? RequireInternalSlot(temporalDate,
  // [[InitializedTemporalDate]]).
  // 3. If temporalTime is undefined, then
  if (temporal_time_obj->IsUndefined()) {
    // a. Return ? CreateTemporalDateTime(temporalDate.[[ISOYear]],
    // temporalDate.[[ISOMonth]], temporalDate.[[ISODay]], 0, 0, 0, 0, 0, 0,
    // temporalDate.[[Calendar]]).
    return CreateTemporalDateTime(
        isolate, handle->iso_year(), handle->iso_month(), handle->iso_day(), 0,
        0, 0, 0, 0, 0, Handle<JSReceiver>(handle->calendar(), isolate));
  }
  // 4. Set temporalTime to ? ToTemporalTime(temporalTime).
  Handle<JSTemporalPlainTime> temporal_time;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, temporal_time,
                             ToTemporalTime(isolate, temporal_time_obj,
                                            ShowOverflow::kConstrain, method),
                             JSTemporalPlainDateTime);
  // 5. Return ? CreateTemporalDateTime(temporalDate.[[ISOYear]],
  // temporalDate.[[ISOMonth]], temporalDate.[[ISODay]],
  // temporalTime.[[ISOHour]], temporalTime.[[ISOMinute]],
  // temporalTime.[[ISOSecond]], temporalTime.[[ISOMillisecond]],
  // temporalTime.[[ISOMicrosecond]], temporalTime.[[ISONanosecond]],
  // temporalDate.[[Calendar]]).
  return CreateTemporalDateTime(
      isolate, handle->iso_year(), handle->iso_month(), handle->iso_day(),
      temporal_time->iso_hour(), temporal_time->iso_minute(),
      temporal_time->iso_second(), temporal_time->iso_millisecond(),
      temporal_time->iso_microsecond(), temporal_time->iso_nanosecond(),
      Handle<JSReceiver>(handle->calendar(), isolate));
}

#define ADD_INT_FIELD(obj, str, field)                                       \
  JSObject::AddProperty(isolate, obj, factory->str##_string(),               \
                        Handle<Smi>(Smi::FromInt(handle->field()), isolate), \
                        NONE);

// #sec-temporal.plaindate.prototype.getisofields
MaybeHandle<JSReceiver> JSTemporalPlainDate::GetISOFields(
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
                        Handle<JSReceiver>(handle->calendar(), isolate), NONE);
  // 5. Perform ! CreateDataPropertyOrThrow(fields, "isoDay",
  // 𝔽(temporalDate.[[ISODay]])).
  // 6. Perform ! CreateDataPropertyOrThrow(fields, "isoMonth",
  // 𝔽(temporalDate.[[ISOMonth]])).
  // 7. Perform ! CreateDataPropertyOrThrow(fields, "isoYear",
  // 𝔽(temporalDate.[[ISOYear]])).
  ADD_INT_FIELD(fields, isoDay, iso_day)
  ADD_INT_FIELD(fields, isoMonth, iso_month)
  ADD_INT_FIELD(fields, isoYear, iso_year)
  // 8. Return fields.
  return fields;
}

namespace {
MaybeHandle<JSTemporalPlainDate> AddOrSubtract(
    Isolate* isolate, Handle<JSTemporalPlainDate> handle,
    Handle<Object> temporal_duration_like, Handle<Object> options_obj,
    int factor, const char* method) {
  // 1. Let temporalDate be the this value.
  // 2. Perform ? RequireInternalSlot(temporalDate,
  // [[InitializedTemporalDate]]).
  // 3. Let duration be ? ToLimitedTemporalDuration(temporalDurationLike, « »).
  Maybe<DurationRecord> maybe_duration = ToLimitedTemporalDuration(
      isolate, temporal_duration_like, std::set<Unit>({}), method);
  MAYBE_RETURN(maybe_duration, Handle<JSTemporalPlainDate>());
  DurationRecord duration = maybe_duration.FromJust();

  // 4. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, options_obj, method),
                             JSTemporalPlainDate);

  // 5. Let balanceResult be ? BalanceDuration(duration.[[Days]],
  // duration.[[Hours]], duration.[[Minutes]], duration.[[Seconds]],
  // duration.[[Milliseconds]], duration.[[Microseconds]],
  // duration.[[Nanoseconds]], "day").
  Maybe<bool> maybe_balance_result = BalanceDuration(
      isolate, &duration.days, &duration.hours, &duration.minutes,
      &duration.seconds, &duration.milliseconds, &duration.microseconds,
      &duration.nanoseconds, Unit::kDay);
  MAYBE_RETURN(maybe_balance_result, Handle<JSTemporalPlainDate>());

  // 6. Let balancedDuration be ? CreateTemporalDuration(duration.[[Years]],
  // duration.[[Months]], duration.[[Weeks]], balanceResult.[[Days]], 0, 0, 0,
  // 0, 0, 0).
  Handle<JSTemporalDuration> balanced_duration;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, balanced_duration,
      CreateTemporalDuration(isolate, factor * duration.years,
                             factor * duration.months, factor * duration.weeks,
                             factor * duration.days, 0, 0, 0, 0, 0, 0),
      JSTemporalPlainDate);
  // 7. Return ? CalendarDateAdd(temporalDate.[[Calendar]], temporalDate,
  // balancedDuration, options).
  return CalendarDateAdd(
      isolate, Handle<JSReceiver>(handle->calendar(), isolate), handle,
      balanced_duration, options, isolate->factory()->undefined_value());
}
}  // namespace
// #sec-temporal.plaindate.prototype.add
MaybeHandle<JSTemporalPlainDate> JSTemporalPlainDate::Add(
    Isolate* isolate, Handle<JSTemporalPlainDate> handle,
    Handle<Object> temporal_duration_like, Handle<Object> options) {
  return AddOrSubtract(isolate, handle, temporal_duration_like, options, 1,
                       "Temporal.PlainDate.prototype.add");
}

// #sec-temporal.plaindate.prototype.subtract
MaybeHandle<JSTemporalPlainDate> JSTemporalPlainDate::Subtract(
    Isolate* isolate, Handle<JSTemporalPlainDate> handle,
    Handle<Object> temporal_duration_like, Handle<Object> options) {
  return AddOrSubtract(isolate, handle, temporal_duration_like, options, -1,
                       "Temporal.PlainDate.prototype.subtract");
}

// #sec-temporal.plaindate.prototype.with
MaybeHandle<JSTemporalPlainDate> JSTemporalPlainDate::With(
    Isolate* isolate, Handle<JSTemporalPlainDate> handle,
    Handle<Object> temporal_date_like_obj, Handle<Object> options_obj) {
  const char* method = "Temporal.PlainDate.prototype.with";
  Factory* factory = isolate->factory();
  // 1. Let temporalDate be the this value.
  // 2. Perform ? RequireInternalSlot(temporalDate,
  // [[InitializedTemporalDate]]).
  // 3. If Type(temporalDateLike) is not Object, then
  if (!temporal_date_like_obj->IsJSReceiver()) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR(isolate, NewTypeError(MessageTemplate::kInvalidArgument),
                    JSTemporalPlainDate);
  }
  Handle<JSReceiver> temporal_date_like =
      Handle<JSReceiver>::cast(temporal_date_like_obj);
  // 4. Perform ? RejectTemporalCalendarType(temporalDateLike).
  Maybe<bool> maybe_reject =
      RejectTemporalCalendarType(isolate, temporal_date_like);

  MAYBE_RETURN(maybe_reject, Handle<JSTemporalPlainDate>());

#define THROW_IF_NOT_UNDEFINED(obj, name)                                \
  {                                                                      \
    Handle<Object> prop;                                                 \
    ASSIGN_RETURN_ON_EXCEPTION(                                          \
        isolate, prop,                                                   \
        JSReceiver::GetProperty(isolate, obj, factory->name##_string()), \
        JSTemporalPlainDate);                                            \
    if (!prop->IsUndefined()) {                                          \
      THROW_NEW_ERROR(isolate,                                           \
                      NewTypeError(MessageTemplate::kInvalidArgument),   \
                      JSTemporalPlainDate);                              \
    }                                                                    \
  }
  // 5. Let calendarProperty be ? Get(temporalDateLike, "calendar").
  // 6. If calendarProperty is not undefined, then
  // a. Throw a TypeError exception.
  THROW_IF_NOT_UNDEFINED(temporal_date_like, calendar)
  // 7. Let timeZoneProperty be ? Get(temporalDateLike, "timeZone").
  // 8. If timeZoneProperty is not undefined, then
  // a. Throw a TypeError exception.
  THROW_IF_NOT_UNDEFINED(temporal_date_like, timeZone)
#undef THROW_IF_NOT_UNDEFINED

  // 9. Let calendar be temporalDate.[[Calendar]].
  Handle<JSReceiver> calendar = Handle<JSReceiver>(handle->calendar(), isolate);

  // 10. Let fieldNames be ? CalendarFields(calendar, « "day", "month",
  // "monthCode", "year" »).
  Handle<FixedArray> field_names = factory->NewFixedArray(4);
  field_names->set(0, *(factory->day_string()));
  field_names->set(1, *(factory->month_string()));
  field_names->set(2, *(factory->monthCode_string()));
  field_names->set(3, *(factory->year_string()));

  ASSIGN_RETURN_ON_EXCEPTION(isolate, field_names,
                             CalendarFields(isolate, calendar, field_names),
                             JSTemporalPlainDate);
  // 11. Let partialDate be ? PreparePartialTemporalFields(temporalDateLike,
  // fieldNames).
  Handle<JSReceiver> partial_date;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, partial_date,
      PreparePartialTemporalFields(isolate, temporal_date_like, field_names),
      JSTemporalPlainDate);
  // 12. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, options_obj, method),
                             JSTemporalPlainDate);

  // 13. Let fields be ? PrepareTemporalFields(temporalDate, fieldNames, «»).
  Handle<JSReceiver> fields;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, fields,
      PrepareTemporalFields(isolate, handle, field_names, false, false),
      JSTemporalPlainDate);
  // 14. Set fields to ? CalendarMergeFields(calendar, fields, partialDate).
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, fields,
      CalendarMergeFields(isolate, calendar, fields, partial_date),
      JSTemporalPlainDate);
  // 15. Set fields to ? PrepareTemporalFields(fields, fieldNames, «»).
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, fields,
      PrepareTemporalFields(isolate, fields, field_names, false, false),
      JSTemporalPlainDate);
  // 16. Return ? DateFromFields(calendar, fields, options).
  return DateFromFields(isolate, calendar, fields, options);
}

// #sec-temporal.plaindate.prototype.withcalendar
MaybeHandle<JSTemporalPlainDate> JSTemporalPlainDate::WithCalendar(
    Isolate* isolate, Handle<JSTemporalPlainDate> handle,
    Handle<Object> calendar_obj) {
  const char* method = "Temporal.PlainDate.prototype.withCalendar";
  // 1. Let temporalDate be the this value.
  // 2. Perform ? RequireInternalSlot(temporalDate,
  // [[InitializedTemporalDate]]).
  // 3. Let calendar be ? ToTemporalCalendar(calendar).
  Handle<JSReceiver> calendar;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, calendar,
                             ToTemporalCalendar(isolate, calendar_obj, method),
                             JSTemporalPlainDate);
  // 4. Return ? CreateTemporalDate(temporalDate.[[ISOYear]],
  // temporalDate.[[ISOMonth]], temporalDate.[[ISODay]], calendar).
  return CreateTemporalDate(isolate, handle->iso_year(), handle->iso_month(),
                            handle->iso_day(), calendar);
}

// #sec-temporal.plaindate.prototype.until
MaybeHandle<JSTemporalDuration> JSTemporalPlainDate::Until(
    Isolate* isolate, Handle<JSTemporalPlainDate> handle, Handle<Object> other,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalDuration)}

// #sec-temporal.plaindate.prototype.since
MaybeHandle<JSTemporalDuration> JSTemporalPlainDate::Since(
    Isolate* isolate, Handle<JSTemporalPlainDate> handle, Handle<Object> other,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalDuration)}

// #sec-temporal.plaindate.prototype.equals
MaybeHandle<Oddball> JSTemporalPlainDate::Equals(
    Isolate* isolate, Handle<JSTemporalPlainDate> handle,
    Handle<Object> other_obj) {
  const char* method = "Temporal.PlainDate.prototype.equals";
  Factory* factory = isolate->factory();
  // 1. Let temporalDate be the this value.
  // 2. Perform ? RequireInternalSlot(temporalDate,
  // [[InitializedTemporalDate]]).
  // 3. Set other to ? ToTemporalDate(other).
  Handle<JSTemporalPlainDate> other;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, other, ToTemporalDate(isolate, other_obj, method), Oddball);
  // 4. If temporalDate.[[ISOYear]] ≠ other.[[ISOYear]], return false.
  if (handle->iso_year() != other->iso_year()) return factory->false_value();
  // 5. If temporalDate.[[ISOMonth]] ≠ other.[[ISOMonth]], return false.
  if (handle->iso_month() != other->iso_month()) return factory->false_value();
  // 6. If temporalDate.[[ISODay]] ≠ other.[[ISODay]], return false.
  if (handle->iso_day() != other->iso_day()) return factory->false_value();
  // 7. Return ? CalendarEquals(temporalDate.[[Calendar]], other.[[Calendar]]).
  return CalendarEquals(isolate,
                        Handle<JSReceiver>(handle->calendar(), isolate),
                        Handle<JSReceiver>(other->calendar(), isolate));
}

// #sec-temporal.plaindate.prototype.tozoneddatetime
MaybeHandle<JSTemporalZonedDateTime> JSTemporalPlainDate::ToZonedDateTime(
    Isolate* isolate, Handle<JSTemporalPlainDate> handle,
    Handle<Object> item_obj) {
  const char* method = "Temporal.PlainDate.prototype.toZonedDateTime";
  Factory* factory = isolate->factory();
  // 1. Let temporalDate be the this value.
  // 2. Perform ? RequireInternalSlot(temporalDate,
  // [[InitializedTemporalDate]]).
  // 3. If Type(item) is Object, then
  Handle<JSReceiver> time_zone;
  Handle<Object> temporal_time_obj;
  if (item_obj->IsJSReceiver()) {
    Handle<JSReceiver> item = Handle<JSReceiver>::cast(item_obj);
    // a. Let timeZoneLike be ? Get(item, "timeZone").
    Handle<Object> time_zone_like;
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, time_zone_like,
        JSReceiver::GetProperty(isolate, item, factory->timeZone_string()),
        JSTemporalZonedDateTime);
    // b. If timeZoneLike is undefined, then
    if (time_zone_like->IsUndefined()) {
      // i. Let timeZone be ? ToTemporalTimeZone(item).
      ASSIGN_RETURN_ON_EXCEPTION(isolate, time_zone,
                                 ToTemporalTimeZone(isolate, item, method),
                                 JSTemporalZonedDateTime);
      // ii. Let temporalTime be undefined.
      temporal_time_obj = factory->undefined_value();
      // c. Else,
    } else {
      // i. Let timeZone be ? ToTemporalTimeZone(timeZoneLike).
      ASSIGN_RETURN_ON_EXCEPTION(
          isolate, time_zone,
          ToTemporalTimeZone(isolate, time_zone_like, method),
          JSTemporalZonedDateTime);
      // ii. Let temporalTime be ? Get(item, "plainTime").
      ASSIGN_RETURN_ON_EXCEPTION(
          isolate, temporal_time_obj,
          JSReceiver::GetProperty(isolate, item, factory->plainTime_string()),
          JSTemporalZonedDateTime);
    }
    // 4. Else,
  } else {
    // a. Let timeZone be ? ToTemporalTimeZone(item).
    ASSIGN_RETURN_ON_EXCEPTION(isolate, time_zone,
                               ToTemporalTimeZone(isolate, item_obj, method),
                               JSTemporalZonedDateTime);
    // b. Let temporalTime be undefined.
    temporal_time_obj = factory->undefined_value();
  }
  // 5. If temporalTime is undefined, then
  Handle<JSTemporalPlainDateTime> temporal_date_time;
  Handle<JSReceiver> calendar = Handle<JSReceiver>(handle->calendar(), isolate);
  if (temporal_time_obj->IsUndefined()) {
    // a. Let temporalDateTime be ?
    // CreateTemporalDateTime(temporalDate.[[ISOYear]],
    // temporalDate.[[ISOMonth]], temporalDate.[[ISODay]], 0, 0, 0, 0, 0, 0,
    // temporalDate.[[Calendar]]).
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, temporal_date_time,
        CreateTemporalDateTime(isolate, handle->iso_year(), handle->iso_month(),
                               handle->iso_day(), 0, 0, 0, 0, 0, 0, calendar),
        JSTemporalZonedDateTime);
    // 6. Else,
  } else {
    Handle<JSTemporalPlainTime> temporal_time;
    // a. Set temporalTime to ? ToTemporalTime(temporalTime).
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, temporal_time,
        ToTemporalTime(isolate, temporal_time_obj, method),
        JSTemporalZonedDateTime);
    // b. Let temporalDateTime be ?
    // CreateTemporalDateTime(temporalDate.[[ISOYear]],
    // temporalDate.[[ISOMonth]], temporalDate.[[ISODay]],
    // temporalTime.[[ISOHour]], temporalTime.[[ISOMinute]],
    // temporalTime.[[ISOSecond]], temporalTime.[[ISOMillisecond]],
    // temporalTime.[[ISOMicrosecond]], temporalTime.[[ISONanosecond]],
    // temporalDate.[[Calendar]]).
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, temporal_date_time,
        CreateTemporalDateTime(
            isolate, handle->iso_year(), handle->iso_month(), handle->iso_day(),
            temporal_time->iso_hour(), temporal_time->iso_minute(),
            temporal_time->iso_second(), temporal_time->iso_millisecond(),
            temporal_time->iso_microsecond(), temporal_time->iso_nanosecond(),
            calendar),
        JSTemporalZonedDateTime);
  }
  // 7. Let instant be ? BuiltinTimeZoneGetInstantFor(timeZone,
  // temporalDateTime, "compatible").
  Handle<JSTemporalInstant> instant;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, instant,
      BuiltinTimeZoneGetInstantFor(isolate, time_zone, temporal_date_time,
                                   Disambiguation::kCompatible),
      JSTemporalZonedDateTime);
  // 8. Return ? CreateTemporalZonedDateTime(instant.[[Nanoseconds]], timeZone,
  // temporalDate.[[Calendar]]).
  return CreateTemporalZonedDateTime(
      isolate, Handle<BigInt>(instant->nanoseconds(), isolate), time_zone,
      calendar);
}

// #sec-temporal.plaindate.prototype.tostring
MaybeHandle<String> JSTemporalPlainDate::ToString(
    Isolate* isolate, Handle<JSTemporalPlainDate> handle,
    Handle<Object> options_obj) {
  const char* method = "Temporal.PlainDate.prototype.toString";
  // 1. Let temporalDate be the this value.
  // 2. Perform ? RequireInternalSlot(temporalDate,
  // [[InitializedTemporalDate]]).
  // 3. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, options, GetOptionsObject(isolate, options_obj, method), String);
  // 4. Let showCalendar be ? ToShowCalendarOption(options).
  Maybe<ShowCalendar> maybe_show_calendar =
      ToShowCalendarOption(isolate, options, method);
  MAYBE_RETURN(maybe_show_calendar, Handle<String>());
  ShowCalendar show_calendar = maybe_show_calendar.FromJust();

  // 5. Return ? TemporalDateToString(temporalDate, showCalendar).
  return TemporalDateToString(
      isolate, handle->iso_year(), handle->iso_month(), handle->iso_day(),
      Handle<JSReceiver>(handle->calendar(), isolate), show_calendar);
}

// #sec-temporal.plaindate.prototype.tolocalestring
MaybeHandle<String> JSTemporalPlainDate::ToLocaleString(
    Isolate* isolate, Handle<JSTemporalPlainDate> handle,
    Handle<Object> locales, Handle<Object> options) {
  return TemporalDateToString(
      isolate, handle->iso_year(), handle->iso_month(), handle->iso_day(),
      Handle<JSReceiver>(handle->calendar(), isolate), ShowCalendar::kAuto);
}

// #sec-temporal.plaindate.prototype.tojson
MaybeHandle<String> JSTemporalPlainDate::ToJSON(
    Isolate* isolate, Handle<JSTemporalPlainDate> handle) {
  return TemporalDateToString(
      isolate, handle->iso_year(), handle->iso_month(), handle->iso_day(),
      Handle<JSReceiver>(handle->calendar(), isolate), ShowCalendar::kAuto);
}

}  // namespace internal
}  // namespace v8
