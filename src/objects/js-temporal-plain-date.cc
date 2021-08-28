// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-temporal-plain-date.h"

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-objects-inl.h"
#include "src/objects/js-temporal-calendar-inl.h"
#include "src/objects/js-temporal-duration-inl.h"
#include "src/objects/js-temporal-instant-inl.h"
#include "src/objects/js-temporal-operations.h"
#include "src/objects/js-temporal-plain-date-inl.h"
#include "src/objects/js-temporal-plain-date-time-inl.h"
#include "src/objects/js-temporal-plain-time-inl.h"
#include "src/objects/objects-inl.h"
#include "src/objects/option-util.h"

namespace v8 {
namespace internal {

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
  ASSIGN_RETURN_ON_EXCEPTION(isolate, calendar,
                             temporal::ToTemporalCalendarWithISODefault(
                                 isolate, calendar_like, method),
                             JSTemporalPlainDate);

  // 9. Return ? CreateTemporalDate(y, m, d, calendar, NewTarget).
  return temporal::CreateTemporalDate(isolate, target, new_target, iso_year,
                                      iso_month, iso_day, calendar);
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
      temporal::SystemDateTime(isolate, temporal_time_zone_like, calendar,
                               method),
      JSTemporalPlainDate);
  // 2. Return ! CreateTemporalDate(dateTime.[[ISOYear]], dateTime.[[ISOMonth]],
  // dateTime.[[ISODay]], dateTime.[[Calendar]]).
  return temporal::CreateTemporalDate(
      isolate, date_time->iso_year(), date_time->iso_month(),
      date_time->iso_day(), Handle<JSReceiver>(date_time->calendar(), isolate));
}

// #sec-temporal.now.plaindateiso
MaybeHandle<JSTemporalPlainDate> JSTemporalPlainDate::NowISO(
    Isolate* isolate, Handle<Object> temporal_time_zone_like) {
  const char* method = "Temporal.Now.plainDateISO";
  // 1. Let calendar be ! GetISO8601Calendar().
  Handle<JSReceiver> calendar;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, calendar,
                             temporal::GetISO8601Calendar(isolate),
                             JSTemporalPlainDate);
  // 2. Let dateTime be ? SystemDateTime(temporalTimeZoneLike, calendar).
  Handle<JSTemporalPlainDateTime> date_time;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, date_time,
      temporal::SystemDateTime(isolate, temporal_time_zone_like, calendar,
                               method),
      JSTemporalPlainDate);
  // 3. Return ! CreateTemporalDate(dateTime.[[ISOYear]], dateTime.[[ISOMonth]],
  // dateTime.[[ISODay]], dateTime.[[Calendar]]).
  return temporal::CreateTemporalDate(
      isolate, date_time->iso_year(), date_time->iso_month(),
      date_time->iso_day(), Handle<JSReceiver>(date_time->calendar(), isolate));
}

// #sec-temporal.plaindate.from
MaybeHandle<JSTemporalPlainDate> JSTemporalPlainDate::From(
    Isolate* isolate, Handle<Object> item, Handle<Object> options_obj) {
  const char* method = "Temporal.PlainDate.from";
  // 1. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, options_obj, method),
                             JSTemporalPlainDate);
  // 2. If Type(item) is Object and item has an [[InitializedTemporalDate]]
  // internal slot, then
  if (item->IsJSTemporalPlainDate()) {
    // a. Perform ? ToTemporalOverflow(options).
    Maybe<temporal::ShowOverflow> maybe_overflow =
        temporal::ToTemporalOverflow(isolate, options, method);
    MAYBE_RETURN(maybe_overflow, Handle<JSTemporalPlainDate>());
    // b. Return ? CreateTemporalDate(item.[[ISOYear]], item.[[ISOMonth]],
    // item.[[ISODay]], item.[[Calendar]]).
    Handle<JSTemporalPlainDate> date = Handle<JSTemporalPlainDate>::cast(item);
    return temporal::CreateTemporalDate(
        isolate, date->iso_year(), date->iso_month(), date->iso_day(),
        Handle<JSReceiver>(date->calendar(), isolate));
  }
  // 3. Return ? ToTemporalDate(item, options).
  return temporal::ToTemporalDate(isolate, item, options, method);
}

// #sec-temporal.plaindate.compare
MaybeHandle<Smi> JSTemporalPlainDate::Compare(Isolate* isolate,
                                              Handle<Object> one_obj,
                                              Handle<Object> two_obj) {
  const char* method = "Temporal.PlainDate.compare";
  // 1. Set one to ? ToTemporalDate(one).
  Handle<JSTemporalPlainDate> one;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, one, temporal::ToTemporalDate(isolate, one_obj, method), Smi);
  // 2. Set two to ? ToTemporalDate(two).
  Handle<JSTemporalPlainDate> two;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, two, temporal::ToTemporalDate(isolate, two_obj, method), Smi);
  // 3. Return 𝔽(! CompareISODate(one.[[ISOYear]], one.[[ISOMonth]],
  // one.[[ISODay]], two.[[ISOYear]], two.[[ISOMonth]], two.[[ISODay]])).
  return Handle<Smi>(
      Smi::FromInt(temporal::CompareISODate(
          isolate, one->iso_year(), one->iso_month(), one->iso_day(),
          two->iso_year(), two->iso_month(), two->iso_day())),
      isolate);
}

#define IMPL_TO_PLAIN(Name, r1, r2)                                           \
  MaybeHandle<JSTemporalPlain##Name> JSTemporalPlainDate::ToPlain##Name(      \
      Isolate* isolate, Handle<JSTemporalPlainDate> temporal_date) {          \
    Factory* factory = isolate->factory();                                    \
    /* 1. Let temporalDate be the this value.         */                      \
    /* 2. Perform ? RequireInternalSlot(temporalDate, */                      \
    /* [[InitializedTemporalDate]]).                  */                      \
    /* 3. Let calendar be temporalDate.[[Calendar]].  */                      \
    Handle<JSReceiver> calendar =                                             \
        Handle<JSReceiver>(temporal_date->calendar(), isolate);               \
    /* 4. Let fieldNames be ? CalendarFields(calendar, « #r1 , #r2 »). */   \
    Handle<FixedArray> field_names = factory->NewFixedArray(2);               \
    field_names->set(0, *(factory->r1##_string()));                           \
    field_names->set(1, *(factory->r2##_string()));                           \
    ASSIGN_RETURN_ON_EXCEPTION(                                               \
        isolate, field_names,                                                 \
        temporal::CalendarFields(isolate, calendar, field_names),             \
        JSTemporalPlain##Name);                                               \
    /* 5. Let fields be ? PrepareTemporalFields(temporalDate, fieldNames,     \
     * «»).*/                                                               \
    Handle<JSReceiver> fields;                                                \
    ASSIGN_RETURN_ON_EXCEPTION(                                               \
        isolate, fields,                                                      \
        temporal::PrepareTemporalFields(isolate, temporal_date, field_names,  \
                                        false, false),                        \
        JSTemporalPlain##Name);                                               \
    /* 6. Return ? Name## FromFields(calendar, fields). */                    \
    return temporal::Name##FromFields(isolate, calendar, fields,              \
                                      isolate->factory()->undefined_value()); \
  }

// #sec-temporal.plaindate.prototype.toplainyearmonth
IMPL_TO_PLAIN(YearMonth, monthCode, year)
// #sec-temporal.plaindate.prototype.toplainmonthday
IMPL_TO_PLAIN(MonthDay, day, monthCode)
#undef IMPL_TO_PLAIN

// #sec-temporal.plaindate.prototype.toplaindatetime
MaybeHandle<JSTemporalPlainDateTime> JSTemporalPlainDate::ToPlainDateTime(
    Isolate* isolate, Handle<JSTemporalPlainDate> temporal_date,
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
    return temporal::CreateTemporalDateTime(
        isolate, temporal_date->iso_year(), temporal_date->iso_month(),
        temporal_date->iso_day(), 0, 0, 0, 0, 0, 0,
        Handle<JSReceiver>(temporal_date->calendar(), isolate));
  }
  // 4. Set temporalTime to ? ToTemporalTime(temporalTime).
  Handle<JSTemporalPlainTime> temporal_time;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, temporal_time,
      temporal::ToTemporalTime(isolate, temporal_time_obj,
                               temporal::ShowOverflow::kConstrain, method),
      JSTemporalPlainDateTime);
  // 5. Return ? CreateTemporalDateTime(temporalDate.[[ISOYear]],
  // temporalDate.[[ISOMonth]], temporalDate.[[ISODay]],
  // temporalTime.[[ISOHour]], temporalTime.[[ISOMinute]],
  // temporalTime.[[ISOSecond]], temporalTime.[[ISOMillisecond]],
  // temporalTime.[[ISOMicrosecond]], temporalTime.[[ISONanosecond]],
  // temporalDate.[[Calendar]]).
  return temporal::CreateTemporalDateTime(
      isolate, temporal_date->iso_year(), temporal_date->iso_month(),
      temporal_date->iso_day(), temporal_time->iso_hour(),
      temporal_time->iso_minute(), temporal_time->iso_second(),
      temporal_time->iso_millisecond(), temporal_time->iso_microsecond(),
      temporal_time->iso_nanosecond(),
      Handle<JSReceiver>(temporal_date->calendar(), isolate));
}

#define ADD_INT_FIELD(obj, str, field)       \
  JSObject::AddProperty(                     \
      isolate, obj, factory->str##_string(), \
      Handle<Smi>(Smi::FromInt(temporal_date->field()), isolate), NONE);

// #sec-temporal.plaindate.prototype.getisofields
MaybeHandle<JSReceiver> JSTemporalPlainDate::GetISOFields(
    Isolate* isolate, Handle<JSTemporalPlainDate> temporal_date) {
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
                        Handle<JSReceiver>(temporal_date->calendar(), isolate),
                        NONE);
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
    Isolate* isolate, Handle<JSTemporalPlainDate> temporal_date,
    Handle<Object> temporal_duration_like, Handle<Object> options_obj,
    int factor, const char* method) {
  // 1. Let temporalDate be the this value.
  // 2. Perform ? RequireInternalSlot(temporalDate,
  // [[InitializedTemporalDate]]).
  // 3. Let duration be ? ToLimitedTemporalDuration(temporalDurationLike, « »).
  Maybe<temporal::DurationRecord> maybe_duration =
      temporal::ToLimitedTemporalDuration(isolate, temporal_duration_like,
                                          std::set<temporal::Unit>({}), method);
  MAYBE_RETURN(maybe_duration, Handle<JSTemporalPlainDate>());
  temporal::DurationRecord duration = maybe_duration.FromJust();

  // 4. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, options_obj, method),
                             JSTemporalPlainDate);

  // 5. Let balanceResult be ? BalanceDuration(duration.[[Days]],
  // duration.[[Hours]], duration.[[Minutes]], duration.[[Seconds]],
  // duration.[[Milliseconds]], duration.[[Microseconds]],
  // duration.[[Nanoseconds]], "day").
  Maybe<bool> maybe_balance_result = temporal::BalanceDuration(
      isolate, &duration.days, &duration.hours, &duration.minutes,
      &duration.seconds, &duration.milliseconds, &duration.microseconds,
      &duration.nanoseconds, temporal::Unit::kDay);
  MAYBE_RETURN(maybe_balance_result, Handle<JSTemporalPlainDate>());

  // 6. Let balancedDuration be ? CreateTemporalDuration(duration.[[Years]],
  // duration.[[Months]], duration.[[Weeks]], balanceResult.[[Days]], 0, 0, 0,
  // 0, 0, 0).
  Handle<JSTemporalDuration> balanced_duration;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, balanced_duration,
      temporal::CreateTemporalDuration(
          isolate, factor * duration.years, factor * duration.months,
          factor * duration.weeks, factor * duration.days, 0, 0, 0, 0, 0, 0),
      JSTemporalPlainDate);
  // 7. Return ? CalendarDateAdd(temporalDate.[[Calendar]], temporalDate,
  // balancedDuration, options).
  return temporal::CalendarDateAdd(
      isolate, Handle<JSReceiver>(temporal_date->calendar(), isolate),
      temporal_date, balanced_duration, options,
      isolate->factory()->undefined_value());
}
}  // namespace
// #sec-temporal.plaindate.prototype.add
MaybeHandle<JSTemporalPlainDate> JSTemporalPlainDate::Add(
    Isolate* isolate, Handle<JSTemporalPlainDate> temporal_date,
    Handle<Object> temporal_duration_like, Handle<Object> options) {
  return AddOrSubtract(isolate, temporal_date, temporal_duration_like, options,
                       1, "Temporal.PlainDate.prototype.add");
}

// #sec-temporal.plaindate.prototype.subtract
MaybeHandle<JSTemporalPlainDate> JSTemporalPlainDate::Subtract(
    Isolate* isolate, Handle<JSTemporalPlainDate> temporal_date,
    Handle<Object> temporal_duration_like, Handle<Object> options) {
  return AddOrSubtract(isolate, temporal_date, temporal_duration_like, options,
                       -1, "Temporal.PlainDate.prototype.subtract");
}

// #sec-temporal.plaindate.prototype.with
MaybeHandle<JSTemporalPlainDate> JSTemporalPlainDate::With(
    Isolate* isolate, Handle<JSTemporalPlainDate> temporal_date,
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
      temporal::RejectTemporalCalendarType(isolate, temporal_date_like);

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
  Handle<JSReceiver> calendar =
      Handle<JSReceiver>(temporal_date->calendar(), isolate);

  // 10. Let fieldNames be ? CalendarFields(calendar, « "day", "month",
  // "monthCode", "year" »).
  Handle<FixedArray> field_names = factory->NewFixedArray(4);
  field_names->set(0, *(factory->day_string()));
  field_names->set(1, *(factory->month_string()));
  field_names->set(2, *(factory->monthCode_string()));
  field_names->set(3, *(factory->year_string()));

  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, field_names,
      temporal::CalendarFields(isolate, calendar, field_names),
      JSTemporalPlainDate);
  // 11. Let partialDate be ? PreparePartialTemporalFields(temporalDateLike,
  // fieldNames).
  Handle<JSReceiver> partial_date;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, partial_date,
                             temporal::PreparePartialTemporalFields(
                                 isolate, temporal_date_like, field_names),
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
      temporal::PrepareTemporalFields(isolate, temporal_date, field_names,
                                      false, false),
      JSTemporalPlainDate);
  // 14. Set fields to ? CalendarMergeFields(calendar, fields, partialDate).
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, fields,
      temporal::CalendarMergeFields(isolate, calendar, fields, partial_date),
      JSTemporalPlainDate);
  // 15. Set fields to ? PrepareTemporalFields(fields, fieldNames, «»).
  ASSIGN_RETURN_ON_EXCEPTION(isolate, fields,
                             temporal::PrepareTemporalFields(
                                 isolate, fields, field_names, false, false),
                             JSTemporalPlainDate);
  // 16. Return ? DateFromFields(calendar, fields, options).
  return temporal::DateFromFields(isolate, calendar, fields, options);
}

// #sec-temporal.plaindate.prototype.withcalendar
MaybeHandle<JSTemporalPlainDate> JSTemporalPlainDate::WithCalendar(
    Isolate* isolate, Handle<JSTemporalPlainDate> temporal_date,
    Handle<Object> calendar_obj) {
  const char* method = "Temporal.PlainDate.prototype.withCalendar";
  // 1. Let temporalDate be the this value.
  // 2. Perform ? RequireInternalSlot(temporalDate,
  // [[InitializedTemporalDate]]).
  // 3. Let calendar be ? ToTemporalCalendar(calendar).
  Handle<JSReceiver> calendar;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, calendar,
      temporal::ToTemporalCalendar(isolate, calendar_obj, method),
      JSTemporalPlainDate);
  // 4. Return ? CreateTemporalDate(temporalDate.[[ISOYear]],
  // temporalDate.[[ISOMonth]], temporalDate.[[ISODay]], calendar).
  return temporal::CreateTemporalDate(isolate, temporal_date->iso_year(),
                                      temporal_date->iso_month(),
                                      temporal_date->iso_day(), calendar);
}

namespace {
// #sec-temporal.plaindate.prototype.until
// #sec-temporal.plaindate.prototype.since
MaybeHandle<JSTemporalDuration> UntilOrSince(
    Isolate* isolate, Handle<JSTemporalPlainDate> temporal_date,
    Handle<Object> other_obj, Handle<Object> options_obj, int32_t sign,
    const char* method) {
  // 1. Let temporalDate be the this value.
  // 2. Perform ? RequireInternalSlot(temporalDate,
  // [[InitializedTemporalDate]]).
  // 3. Set other to ? ToTemporalDate(other).
  Handle<JSTemporalPlainDate> other;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, other, temporal::ToTemporalDate(isolate, other_obj, method),
      JSTemporalDuration);
  // 4. If ? CalendarEquals(temporalDate.[[Calendar]], other.[[Calendar]]) is
  // false, throw a RangeError exception.
  Handle<Oddball> eq;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, eq,
      temporal::CalendarEquals(
          isolate, Handle<JSReceiver>(temporal_date->calendar(), isolate),
          Handle<JSReceiver>(other->calendar(), isolate)),
      JSTemporalDuration);
  if (eq->IsFalse()) {
    THROW_NEW_ERROR(isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
                    JSTemporalDuration);
  }
  // 5. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, options_obj, method),
                             JSTemporalDuration);
  // 6. Let disallowedUnits be « "hour", "minute", "second", "millisecond",
  // "microsecond", "nanosecond" ».
  std::set<temporal::Unit> disallowed_units(
      {temporal::Unit::kHour, temporal::Unit::kMinute, temporal::Unit::kSecond,
       temporal::Unit::kMillisecond, temporal::Unit::kMicrosecond,
       temporal::Unit::kNanosecond});

  // 7. Let smallestUnit be ? ToSmallestTemporalUnit(options, disallowedUnits,
  // "day").
  Maybe<temporal::Unit> maybe_smallest_unit = temporal::ToSmallestTemporalUnit(
      isolate, options, disallowed_units, temporal::Unit::kDay, method);
  MAYBE_RETURN(maybe_smallest_unit, Handle<JSTemporalDuration>());
  temporal::Unit smallest_unit = maybe_smallest_unit.FromJust();

  // 8. Let largestUnit be ? ToLargestTemporalUnit(options, disallowedUnits,
  // "auto", "day").
  Maybe<temporal::Unit> maybe_largest_unit = temporal::ToLargestTemporalUnit(
      isolate, options, disallowed_units, temporal::Unit::kAuto,
      temporal::Unit::kDay, method);
  MAYBE_RETURN(maybe_largest_unit, Handle<JSTemporalDuration>());
  temporal::Unit largest_unit = maybe_largest_unit.FromJust();

  // 9. Perform ? ValidateTemporalUnitRange(largestUnit, smallestUnit).
  Maybe<bool> maybe_valid = temporal::ValidateTemporalUnitRange(
      isolate, largest_unit, smallest_unit, method);
  MAYBE_RETURN(maybe_valid, Handle<JSTemporalDuration>());
  CHECK(maybe_valid.FromJust());

  // 10. Let roundingMode be ? ToTemporalRoundingMode(options, "trunc").
  Maybe<temporal::RoundingMode> maybe_rounding_mode =
      temporal::ToTemporalRoundingMode(isolate, options,
                                       temporal::RoundingMode::kTrunc, method);
  MAYBE_RETURN(maybe_rounding_mode, Handle<JSTemporalDuration>());
  temporal::RoundingMode rounding_mode = maybe_rounding_mode.FromJust();

  // 11. Set roundingMode to ! NegateTemporalRoundingMode(roundingMode).
  if (sign == -1) {
    rounding_mode =
        temporal::NegateTemporalRoundingMode(isolate, rounding_mode);
  }

  // 12. Let roundingIncrement be ? ToTemporalRoundingIncrement(options,
  // undefined, false).
  Maybe<int> maybe_rounding_increment = temporal::ToTemporalRoundingIncrement(
      isolate, options, 0, false, false, method);
  MAYBE_RETURN(maybe_rounding_increment, Handle<JSTemporalDuration>());
  int rounding_increment = maybe_rounding_increment.FromJust();

  // 13. Let untilOptions be ? MergeLargestUnitOption(options, largestUnit).
  Handle<JSObject> until_options;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, until_options,
      temporal::MergeLargestUnitOption(isolate, options, largest_unit),
      JSTemporalDuration);

  // Temporal.PlainDate.prototype.since

  // 14. Let result be ? CalendarDateUntil(temporalDate.[[Calendar]],
  // other, temporalDate, untilOptions).

  // Temporal.PlainDate.prototype.until

  // 14. Let result be ? CalendarDateUntil(temporalDate.[[Calendar]],
  // temporalDate, other, untilOptions).
  Handle<JSTemporalPlainDate> first = (sign == -1) ? other : temporal_date;
  Handle<JSTemporalPlainDate> second = (sign == -1) ? temporal_date : other;

  Handle<JSTemporalDuration> result;
  Handle<JSReceiver> calendar =
      Handle<JSReceiver>(temporal_date->calendar(), isolate);
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, result,
      temporal::CalendarDateUntil(isolate, calendar, first, second,
                                  until_options),
      JSTemporalDuration);

  // 15. If smallestUnit is "day" and roundingIncrement == 1, then
  if (smallest_unit == temporal::Unit::kDay && rounding_increment == 1) {
    // a. Return ? CreateTemporalDuration(result.[[Years]], result.[[Months]],
    // result.[[Weeks]], result.[[Days]], 0, 0, 0, 0, 0, 0).
    return temporal::CreateTemporalDuration(
        isolate, result->years().Number(), result->months().Number(),
        result->weeks().Number(), result->days().Number(), 0, 0, 0, 0, 0, 0);
  }
  // 16. Let relativeTo be ! CreateTemporalDateTime(temporalDate.[[ISOYear]],
  // temporalDate.[[ISOMonth]], temporalDate.[[ISODay]], 0, 0, 0, 0, 0, 0,
  // temporalDate.[[Calendar]]).
  Handle<JSTemporalPlainDateTime> relative_to;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, relative_to,
      temporal::CreateTemporalDateTime(
          isolate, temporal_date->iso_year(), temporal_date->iso_month(),
          temporal_date->iso_day(), 0, 0, 0, 0, 0, 0, calendar),
      JSTemporalDuration);
  // Temporal.PlainDate.prototype.since

  // 17. Set result to ? RoundDuration(-result.[[Years]], -result.[[Months]],
  // -result.[[Weeks]], -result.[[Days]], 0, 0, 0, 0, 0, 0, roundingIncrement,
  // smallestUnit, roundingMode, relativeTo).

  // Temporal.PlainDate.prototype.until

  // 17. Set result to ? RoundDuration(result.[[Years]], result.[[Months]],
  // result.[[Weeks]], result.[[Days]], 0, 0, 0, 0, 0, 0, roundingIncrement,
  // smallestUnit, roundingMode, relativeTo).
  int64_t remainder;
  Maybe<temporal::DurationRecord> maybe_round_result = temporal::RoundDuration(
      isolate,
      {sign * result->years().Number(), sign * result->months().Number(),
       sign * result->weeks().Number(), sign * result->days().Number(), 0, 0, 0,
       0, 0, 0},
      rounding_increment, smallest_unit, rounding_mode, relative_to, &remainder,
      method);
  MAYBE_RETURN(maybe_round_result, Handle<JSTemporalDuration>());
  temporal::DurationRecord round_result = maybe_round_result.FromJust();
  // Temporal.PlainDate.prototype.since

  // 18. Return ? CreateTemporalDuration(-result.[[Years]], -result.[[Months]],
  // -result.[[Weeks]], -result.[[Days]], 0, 0, 0, 0, 0, 0).

  // Temporal.PlainDate.prototype.until

  // 18. Return ? CreateTemporalDuration(result.[[Years]], result.[[Months]],
  // result.[[Weeks]], result.[[Days]], 0, 0, 0, 0, 0, 0).
  return temporal::CreateTemporalDuration(
      isolate, sign * round_result.years, sign * round_result.months,
      sign * round_result.weeks, sign * round_result.days, 0, 0, 0, 0, 0, 0);
}

}  // namespace

// #sec-temporal.plaindate.prototype.until
MaybeHandle<JSTemporalDuration> JSTemporalPlainDate::Until(
    Isolate* isolate, Handle<JSTemporalPlainDate> temporal_date,
    Handle<Object> other_obj, Handle<Object> options_obj) {
  return UntilOrSince(isolate, temporal_date, other_obj, options_obj, 1,
                      "Temporal.PlainDate.prototype.until");
}

// #sec-temporal.plaindate.prototype.since
MaybeHandle<JSTemporalDuration> JSTemporalPlainDate::Since(
    Isolate* isolate, Handle<JSTemporalPlainDate> temporal_date,
    Handle<Object> other_obj, Handle<Object> options_obj) {
  return UntilOrSince(isolate, temporal_date, other_obj, options_obj, -1,
                      "Temporal.PlainDate.prototype.until");
}

// #sec-temporal.plaindate.prototype.equals
MaybeHandle<Oddball> JSTemporalPlainDate::Equals(
    Isolate* isolate, Handle<JSTemporalPlainDate> temporal_date,
    Handle<Object> other_obj) {
  const char* method = "Temporal.PlainDate.prototype.equals";
  Factory* factory = isolate->factory();
  // 1. Let temporalDate be the this value.
  // 2. Perform ? RequireInternalSlot(temporalDate,
  // [[InitializedTemporalDate]]).
  // 3. Set other to ? ToTemporalDate(other).
  Handle<JSTemporalPlainDate> other;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, other, temporal::ToTemporalDate(isolate, other_obj, method),
      Oddball);
  // 4. If temporalDate.[[ISOYear]] ≠ other.[[ISOYear]], return false.
  if (temporal_date->iso_year() != other->iso_year())
    return factory->false_value();
  // 5. If temporalDate.[[ISOMonth]] ≠ other.[[ISOMonth]], return false.
  if (temporal_date->iso_month() != other->iso_month())
    return factory->false_value();
  // 6. If temporalDate.[[ISODay]] ≠ other.[[ISODay]], return false.
  if (temporal_date->iso_day() != other->iso_day())
    return factory->false_value();
  // 7. Return ? CalendarEquals(temporalDate.[[Calendar]], other.[[Calendar]]).
  return temporal::CalendarEquals(
      isolate, Handle<JSReceiver>(temporal_date->calendar(), isolate),
      Handle<JSReceiver>(other->calendar(), isolate));
}

// #sec-temporal.plaindate.prototype.tozoneddatetime
MaybeHandle<JSTemporalZonedDateTime> JSTemporalPlainDate::ToZonedDateTime(
    Isolate* isolate, Handle<JSTemporalPlainDate> temporal_date,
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
      ASSIGN_RETURN_ON_EXCEPTION(
          isolate, time_zone,
          temporal::ToTemporalTimeZone(isolate, item, method),
          JSTemporalZonedDateTime);
      // ii. Let temporalTime be undefined.
      temporal_time_obj = factory->undefined_value();
      // c. Else,
    } else {
      // i. Let timeZone be ? ToTemporalTimeZone(timeZoneLike).
      ASSIGN_RETURN_ON_EXCEPTION(
          isolate, time_zone,
          temporal::ToTemporalTimeZone(isolate, time_zone_like, method),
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
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, time_zone,
        temporal::ToTemporalTimeZone(isolate, item_obj, method),
        JSTemporalZonedDateTime);
    // b. Let temporalTime be undefined.
    temporal_time_obj = factory->undefined_value();
  }
  // 5. If temporalTime is undefined, then
  Handle<JSTemporalPlainDateTime> temporal_date_time;
  Handle<JSReceiver> calendar =
      Handle<JSReceiver>(temporal_date->calendar(), isolate);
  if (temporal_time_obj->IsUndefined()) {
    // a. Let temporalDateTime be ?
    // CreateTemporalDateTime(temporalDate.[[ISOYear]],
    // temporalDate.[[ISOMonth]], temporalDate.[[ISODay]], 0, 0, 0, 0, 0, 0,
    // temporalDate.[[Calendar]]).
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, temporal_date_time,
        temporal::CreateTemporalDateTime(
            isolate, temporal_date->iso_year(), temporal_date->iso_month(),
            temporal_date->iso_day(), 0, 0, 0, 0, 0, 0, calendar),
        JSTemporalZonedDateTime);
    // 6. Else,
  } else {
    Handle<JSTemporalPlainTime> temporal_time;
    // a. Set temporalTime to ? ToTemporalTime(temporalTime).
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, temporal_time,
        temporal::ToTemporalTime(isolate, temporal_time_obj, method),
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
        temporal::CreateTemporalDateTime(
            isolate, temporal_date->iso_year(), temporal_date->iso_month(),
            temporal_date->iso_day(), temporal_time->iso_hour(),
            temporal_time->iso_minute(), temporal_time->iso_second(),
            temporal_time->iso_millisecond(), temporal_time->iso_microsecond(),
            temporal_time->iso_nanosecond(), calendar),
        JSTemporalZonedDateTime);
  }
  // 7. Let instant be ? BuiltinTimeZoneGetInstantFor(timeZone,
  // temporalDateTime, "compatible").
  Handle<JSTemporalInstant> instant;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, instant,
      BuiltinTimeZoneGetInstantFor(isolate, time_zone, temporal_date_time,
                                   temporal::Disambiguation::kCompatible),
      JSTemporalZonedDateTime);
  // 8. Return ? CreateTemporalZonedDateTime(instant.[[Nanoseconds]], timeZone,
  // temporalDate.[[Calendar]]).
  return temporal::CreateTemporalZonedDateTime(
      isolate, Handle<BigInt>(instant->nanoseconds(), isolate), time_zone,
      calendar);
}

// #sec-temporal.plaindate.prototype.tostring
MaybeHandle<String> JSTemporalPlainDate::ToString(
    Isolate* isolate, Handle<JSTemporalPlainDate> temporal_date,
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
  Maybe<temporal::ShowCalendar> maybe_show_calendar =
      temporal::ToShowCalendarOption(isolate, options, method);
  MAYBE_RETURN(maybe_show_calendar, Handle<String>());
  temporal::ShowCalendar show_calendar = maybe_show_calendar.FromJust();

  // 5. Return ? TemporalDateToString(temporalDate, showCalendar).
  return temporal::TemporalDateToString(
      isolate, temporal_date->iso_year(), temporal_date->iso_month(),
      temporal_date->iso_day(),
      Handle<JSReceiver>(temporal_date->calendar(), isolate), show_calendar);
}

// #sec-temporal.plaindate.prototype.tolocalestring
MaybeHandle<String> JSTemporalPlainDate::ToLocaleString(
    Isolate* isolate, Handle<JSTemporalPlainDate> temporal_date,
    Handle<Object> locales, Handle<Object> options) {
  return temporal::TemporalDateToString(
      isolate, temporal_date->iso_year(), temporal_date->iso_month(),
      temporal_date->iso_day(),
      Handle<JSReceiver>(temporal_date->calendar(), isolate),
      temporal::ShowCalendar::kAuto);
}

// #sec-temporal.plaindate.prototype.tojson
MaybeHandle<String> JSTemporalPlainDate::ToJSON(
    Isolate* isolate, Handle<JSTemporalPlainDate> temporal_date) {
  return TemporalDateToString(
      isolate, temporal_date->iso_year(), temporal_date->iso_month(),
      temporal_date->iso_day(),
      Handle<JSReceiver>(temporal_date->calendar(), isolate),
      temporal::ShowCalendar::kAuto);
}

}  // namespace internal
}  // namespace v8
