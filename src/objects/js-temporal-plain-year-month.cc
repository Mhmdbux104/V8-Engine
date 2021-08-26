// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-temporal-plain-year-month.h"

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-objects.h"
#include "src/objects/js-temporal-calendar-inl.h"
#include "src/objects/js-temporal-calendar-op.h"
#include "src/objects/js-temporal-create-object.h"
#include "src/objects/js-temporal-duration-inl.h"
#include "src/objects/js-temporal-fields.h"
#include "src/objects/js-temporal-math-inl.h"
#include "src/objects/js-temporal-math.h"
#include "src/objects/js-temporal-options.h"
#include "src/objects/js-temporal-plain-date-inl.h"
#include "src/objects/js-temporal-plain-date-time-inl.h"
#include "src/objects/js-temporal-plain-year-month-inl.h"
#include "src/objects/js-temporal-to-object.h"
#include "src/objects/js-temporal-to-string.h"
#include "src/objects/js-temporal.h"
#include "src/objects/objects-inl.h"

namespace v8 {
namespace internal {
using temporal::DurationRecord;
using temporal::RejectTemporalCalendarType;
using temporal::ToPositiveInteger;
using temporal::calendar_op::CalendarDateAdd;
using temporal::calendar_op::CalendarDateUntil;
using temporal::calendar_op::CalendarDaysInMonth;
using temporal::calendar_op::CalendarEquals;
using temporal::calendar_op::CalendarFields;
using temporal::calendar_op::CalendarMergeFields;
using temporal::calendar_op::DateFromFields;
using temporal::calendar_op::YearMonthFromFields;
using temporal::converter::ToTemporalCalendarWithISODefault;
using temporal::converter::ToTemporalYearMonth;
using temporal::creator::CreateTemporalDate;
using temporal::creator::CreateTemporalDateTime;
using temporal::creator::CreateTemporalDuration;
using temporal::creator::CreateTemporalYearMonth;
using temporal::fields::MergeLargestUnitOption;
using temporal::fields::PreparePartialTemporalFields;
using temporal::fields::PrepareTemporalFields;
using temporal::fields::ToLimitedTemporalDuration;
using temporal::math::BalanceDuration;
using temporal::math::CompareISODate;
using temporal::math::DurationSign;
using temporal::math::RoundDuration;
using temporal::options::GetOptionsObject;
using temporal::options::RoundingMode;
using temporal::options::ShowCalendar;
using temporal::options::ShowOverflow;
using temporal::options::ToShowCalendarOption;
using temporal::options::ToTemporalOverflow;
using temporal::options::ToTemporalRoundingIncrement;
using temporal::options::Unit;
using temporal::writer::TemporalYearMonthToString;

MaybeHandle<JSTemporalPlainYearMonth> JSTemporalPlainYearMonth::Constructor(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    Handle<Object> iso_year_obj, Handle<Object> iso_month_obj,
    Handle<Object> calendar_like, Handle<Object> reference_iso_day_obj) {
  const char* method = "Temporal.PlainYearMonth";
  // 1. If NewTarget is undefined, throw a TypeError exception.
  if (new_target->IsUndefined()) {
    THROW_NEW_ERROR(
        isolate,
        NewTypeError(MessageTemplate::kMethodInvokedOnWrongType,
                     isolate->factory()->NewStringFromAsciiChecked(method)),
        JSTemporalPlainYearMonth);
  }
  // 7. Let calendar be ? ToTemporalCalendarWithISODefault(calendarLike).
  // 10. Return ? CreateTemporalYearMonth(y, m, calendar, ref, NewTarget).
#define CHECK_FIELD(name)                                              \
  Handle<Object> number_##name;                                        \
  /* x. Let hour be ? ToIntegerOrInfinity(hour). */                    \
  ASSIGN_RETURN_ON_EXCEPTION(isolate, number_##name,                   \
                             Object::ToInteger(isolate, name##_obj),   \
                             JSTemporalPlainYearMonth);                \
  int32_t name = NumberToInt32(*number_##name);                        \
  /* x+1. If hour is +∞ or -∞, throw a RangeError exception. */    \
  if (!std::isfinite(number_##name->Number())) {                       \
    THROW_NEW_ERROR(isolate,                                           \
                    NewRangeError(MessageTemplate::kInvalidTimeValue), \
                    JSTemporalPlainYearMonth);                         \
  }

  // 3. Let y be ? ToIntegerOrInfinity(isoYear).
  // 4. If y is +∞ or -∞, throw a RangeError exception.
  CHECK_FIELD(iso_year);
  // 5. Let m be ? ToIntegerOrInfinity(isoMonth).
  // 6. If m is +∞ or -∞, throw a RangeError exception.
  CHECK_FIELD(iso_month);
  // 7. Let calendar be ? ToTemporalCalendarWithISODefault(calendarLike).
  Handle<JSReceiver> calendar;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, calendar,
      ToTemporalCalendarWithISODefault(isolate, calendar_like, method),
      JSTemporalPlainYearMonth);

  // 2. If referenceISODay is undefined, then
  // a. Set referenceISODay to 1𝔽.
  // ...
  // 8. Let ref be ? ToIntegerOrInfinity(referenceISODay).
  // 9. If ref is +∞ or -∞, throw a RangeError exception.
  int32_t ref = 1;
  if (!reference_iso_day_obj->IsUndefined()) {
    CHECK_FIELD(reference_iso_day);
    ref = reference_iso_day;
  }
#undef CHECK_FIELD

  // 10. Return ? CreateTemporalYearMonth(y, m, calendar, ref, NewTarget).
  return CreateTemporalYearMonth(isolate, target, new_target, iso_year,
                                 iso_month, calendar, ref);
}

// #sec-temporal.plainyearmonth.from
MaybeHandle<JSTemporalPlainYearMonth> JSTemporalPlainYearMonth::From(
    Isolate* isolate, Handle<Object> item, Handle<Object> options_obj) {
  const char* method = "Temporal.PlainYearMonth.from";
  // 1. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, options_obj, method),
                             JSTemporalPlainYearMonth);
  // 2. If Type(item) is Object and item has an [[InitializedTemporalYearMonth]]
  // internal slot, then
  if (item->IsJSTemporalPlainYearMonth()) {
    // a. Perform ? ToTemporalOverflow(options).
    Maybe<ShowOverflow> maybe_overflow =
        ToTemporalOverflow(isolate, options, method);
    MAYBE_RETURN(maybe_overflow, Handle<JSTemporalPlainYearMonth>());
    // b. Return ? CreateTemporalYearMonth(item.[[ISOYear]], item.[[ISOMonth]],
    // item.[[Calendar]], item.[[ISODay]]).
    Handle<JSTemporalPlainYearMonth> year_month =
        Handle<JSTemporalPlainYearMonth>::cast(item);
    return CreateTemporalYearMonth(
        isolate, year_month->iso_year(), year_month->iso_month(),
        Handle<JSReceiver>(year_month->calendar(), isolate),
        year_month->iso_day());
  }
  // 3. Return ? ToTemporalYearMonth(item, options).
  return ToTemporalYearMonth(isolate, item, options, method);
}

// #sec-temporal.plainyearmonth.compare
MaybeHandle<Smi> JSTemporalPlainYearMonth::Compare(Isolate* isolate,
                                                   Handle<Object> one_obj,
                                                   Handle<Object> two_obj) {
  const char* method = "Temporal.PlainYearMonth.compare";
  // 1. Set one to ? ToTemporalYearMonth(one).
  Handle<JSTemporalPlainYearMonth> one;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, one, ToTemporalYearMonth(isolate, one_obj, method), Smi);
  // 2. Set two to ? ToTemporalYearMonth(two).
  Handle<JSTemporalPlainYearMonth> two;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, two, ToTemporalYearMonth(isolate, two_obj, method), Smi);
  // 3. Return 𝔽(! CompareISODate(one.[[ISOYear]], one.[[ISOMonth]],
  // one.[[ISODay]], two.[[ISOYear]], two.[[ISOMonth]], two.[[ISODay]])).
  return Handle<Smi>(
      Smi::FromInt(CompareISODate(isolate, one->iso_year(), one->iso_month(),
                                  one->iso_day(), two->iso_year(),
                                  two->iso_month(), two->iso_day())),
      isolate);
}

// #sec-temporal.plainyearmonth.prototype.with
MaybeHandle<JSTemporalPlainYearMonth> JSTemporalPlainYearMonth::With(
    Isolate* isolate, Handle<JSTemporalPlainYearMonth> year_month,
    Handle<Object> temporal_year_month_like_obj, Handle<Object> options_obj) {
  Factory* factory = isolate->factory();
  const char* method = "Temporal.PlainYearMonth.prototype.with";
  // 1. Let yearMonth be the this value.
  // 2. Perform ? RequireInternalSlot(yearMonth,
  // [[InitializedTemporalYearMonth]]).
  // 3. If Type(temporalYearMonthLike) is not Object, then
  if (!temporal_year_month_like_obj->IsJSReceiver()) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR(isolate, NewTypeError(MessageTemplate::kInvalidArgument),
                    JSTemporalPlainYearMonth);
  }
  Handle<JSReceiver> temporal_year_month_like =
      Handle<JSReceiver>::cast(temporal_year_month_like_obj);
  // 4. Perform ? RejectTemporalCalendarType(temporalYearMonthLike).
  Maybe<bool> maybe_reject =
      RejectTemporalCalendarType(isolate, temporal_year_month_like);

  MAYBE_RETURN(maybe_reject, Handle<JSTemporalPlainYearMonth>());

  // 5. Let calendarProperty be ? Get(temporalYearMonthLike, "calendar").
  Handle<Object> calendar_property;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, calendar_property,
      Object::GetPropertyOrElement(isolate, temporal_year_month_like,
                                   factory->calendar_string()),
      JSTemporalPlainYearMonth);
  // 6. If calendarProperty is not undefined, then
  if (!calendar_property->IsUndefined()) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR(isolate, NewTypeError(MessageTemplate::kInvalidArgument),
                    JSTemporalPlainYearMonth);
  }
  // 7. Let timeZoneProperty be ? Get(temporalYearMonthLike, "timeZone").
  Handle<Object> time_zone_property;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, time_zone_property,
      Object::GetPropertyOrElement(isolate, temporal_year_month_like,
                                   factory->timeZone_string()),
      JSTemporalPlainYearMonth);
  // 8. If timeZoneProperty is not undefined, then
  if (!time_zone_property->IsUndefined()) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR(isolate, NewTypeError(MessageTemplate::kInvalidArgument),
                    JSTemporalPlainYearMonth);
  }
  // 9. Let calendar be yearMonth.[[Calendar]].
  Handle<JSReceiver> calendar =
      Handle<JSReceiver>(year_month->calendar(), isolate);
  // 10. Let fieldNames be ? CalendarFields(calendar, « "month", "monthCode",
  // "year" »).
  Handle<FixedArray> field_names = factory->NewFixedArray(3);
  int i = 0;
  field_names->set(i++, *(factory->month_string()));
  field_names->set(i++, *(factory->monthCode_string()));
  field_names->set(i++, *(factory->year_string()));
  CHECK_EQ(i, 3);
  ASSIGN_RETURN_ON_EXCEPTION(isolate, field_names,
                             CalendarFields(isolate, calendar, field_names),
                             JSTemporalPlainYearMonth);
  // 11. Let partialYearMonth be ?
  // PreparePartialTemporalFields(temporalYearMonthLike, fieldNames).
  Handle<JSReceiver> partial_year_month;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, partial_year_month,
      PreparePartialTemporalFields(isolate, temporal_year_month_like,
                                   field_names),
      JSTemporalPlainYearMonth);

  // 12. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, options_obj, method),
                             JSTemporalPlainYearMonth);
  // 13. Let fields be ? PrepareTemporalFields(yearMonth, fieldNames, «»).
  Handle<JSReceiver> fields;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, fields,
      PrepareTemporalFields(isolate, year_month, field_names, false, false),
      JSTemporalPlainYearMonth);
  // 14. Set fields to ? CalendarMergeFields(calendar, fields,
  // partialYearMonth).
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, fields,
      CalendarMergeFields(isolate, calendar, fields, partial_year_month),
      JSTemporalPlainYearMonth);
  // 15. Set fields to ? PrepareTemporalFields(fields, fieldNames, «»).
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, fields,
      PrepareTemporalFields(isolate, fields, field_names, false, false),
      JSTemporalPlainYearMonth);
  // 16. Return ? YearMonthFromFields(calendar, fields, options).
  return YearMonthFromFields(isolate, calendar, fields, options);
}

namespace {
// #sec-temporal.plainyearmonth.prototype.add
// #sec-temporal.plainyearmonth.prototype.subrract
MaybeHandle<JSTemporalPlainYearMonth> AddOrSubtract(
    Isolate* isolate, Handle<JSTemporalPlainYearMonth> year_month,
    Handle<Object> temporal_duration_like, Handle<Object> options_obj,
    int factor, const char* method) {
  Factory* factory = isolate->factory();
  // 1. Let yearMonth be the this value.
  // 2. Perform ? RequireInternalSlot(yearMonth,
  // [[InitializedTemporalYearMonth]]).
  // 3. Let duration be ? ToLimitedTemporalDuration(temporalDurationLike, « »).
  Maybe<DurationRecord> maybe_duration = ToLimitedTemporalDuration(
      isolate, temporal_duration_like, std::set<Unit>({}), method);
  MAYBE_RETURN(maybe_duration, Handle<JSTemporalPlainYearMonth>());
  DurationRecord duration = maybe_duration.FromJust();

  // 4. Let balanceResult be ? BalanceDuration(duration.[[Days]],
  // duration.[[Hours]], duration.[[Minutes]], duration.[[Seconds]],
  // duration.[[Milliseconds]], duration.[[Microseconds]],
  // duration.[[Nanoseconds]], "day").
  Maybe<bool> maybe_balance_result = BalanceDuration(
      isolate, &duration.days, &duration.hours, &duration.minutes,
      &duration.seconds, &duration.milliseconds, &duration.microseconds,
      &duration.nanoseconds, Unit::kDay);
  MAYBE_RETURN(maybe_balance_result, Handle<JSTemporalPlainYearMonth>());
  // 5. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, options_obj, method),
                             JSTemporalPlainYearMonth);

  // 6. Let calendar be yearMonth.[[Calendar]].
  Handle<JSReceiver> calendar =
      Handle<JSReceiver>(year_month->calendar(), isolate);

  // 7. Let fieldNames be ? CalendarFields(calendar, « "monthCode", "year" »).
  Handle<FixedArray> field_names = factory->NewFixedArray(2);
  int i = 0;
  field_names->set(i++, *(factory->monthCode_string()));
  field_names->set(i++, *(factory->year_string()));
  CHECK_EQ(i, 2);
  ASSIGN_RETURN_ON_EXCEPTION(isolate, field_names,
                             CalendarFields(isolate, calendar, field_names),
                             JSTemporalPlainYearMonth);

  // 8. Let sign be ! DurationSign(duration.[[Years]], duration.[[Months]],
  // duration.[[Weeks]], balanceResult.[[Days]], 0, 0, 0, 0, 0, 0).
  duration.hours = duration.minutes = duration.seconds = duration.milliseconds =
      duration.microseconds = duration.nanoseconds = 0;
  int32_t sign = DurationSign(isolate, duration);
  int32_t day;
  // 9. If sign < 0, then
  if (sign < 0) {
    // a. Let dayFromCalendar be ? CalendarDaysInMonth(calendar, yearMonth).
    Handle<Object> day_from_calendar;
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, day_from_calendar,
        CalendarDaysInMonth(isolate, calendar, year_month),
        JSTemporalPlainYearMonth);

    // b. Let day be ? ToPositiveInteger(dayFromCalendar).
    ASSIGN_RETURN_ON_EXCEPTION(isolate, day_from_calendar,
                               ToPositiveInteger(isolate, day_from_calendar),
                               JSTemporalPlainYearMonth);
    day = NumberToInt32(*day_from_calendar);
  } else {
    // 10. Else,
    // a. Let day be 1.
    day = 1;
  }
  // 11. Let date be ? CreateTemporalDate(yearMonth.[[ISOYear]],
  // yearMonth.[[ISOMonth]], day, calendar).
  Handle<JSTemporalPlainDate> date;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, date,
      CreateTemporalDate(isolate, year_month->iso_year(),
                         year_month->iso_month(), day, calendar),
      JSTemporalPlainYearMonth);

  // 12. Let durationToAdd be ? CreateTemporalDuration(−duration.[[Years]],
  // −duration.[[Months]], −duration.[[Weeks]], −balanceResult.[[Days]], 0, 0,
  // 0, 0, 0, 0).
  Handle<JSTemporalDuration> duration_to_add;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, duration_to_add,
      CreateTemporalDuration(isolate, factor * duration.years,
                             factor * duration.months, factor * duration.weeks,
                             factor * duration.days, 0, 0, 0, 0, 0, 0),
      JSTemporalPlainYearMonth);

  // 13. Let addedDate be ? CalendarDateAdd(calendar, date, durationToAdd,
  // options).
  Handle<JSTemporalPlainDate> added_date;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, added_date,
      CalendarDateAdd(isolate, calendar, date, duration_to_add, options,
                      isolate->factory()->undefined_value()),
      JSTemporalPlainYearMonth);
  // 14. Let addedDateFields be ? PrepareTemporalFields(addedDate, fieldNames,
  // «»).
  Handle<JSObject> added_date_fields;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, added_date_fields,
      PrepareTemporalFields(isolate, added_date, field_names, false, false),
      JSTemporalPlainYearMonth);

  // 15. Return ? YearMonthFromFields(calendar, addedDateFields, options).
  return YearMonthFromFields(isolate, calendar, added_date_fields, options);
}

}  // namespace

// #sec-temporal.plainyearmonth.prototype.add
MaybeHandle<JSTemporalPlainYearMonth> JSTemporalPlainYearMonth::Add(
    Isolate* isolate, Handle<JSTemporalPlainYearMonth> year_month,
    Handle<Object> temporal_duration_like, Handle<Object> options) {
  return AddOrSubtract(isolate, year_month, temporal_duration_like, options, 1,
                       "Temporal.PlainYearMonth.prototype.add");
}

// #sec-temporal.plainyearmonth.prototype.subtract
MaybeHandle<JSTemporalPlainYearMonth> JSTemporalPlainYearMonth::Subtract(
    Isolate* isolate, Handle<JSTemporalPlainYearMonth> year_month,
    Handle<Object> temporal_duration_like, Handle<Object> options) {
  return AddOrSubtract(isolate, year_month, temporal_duration_like, options, -1,
                       "Temporal.PlainYearMonth.prototype.subtract");
}

namespace {
// #sec-temporal.plainyearmonth.prototype.until
// #sec-temporal.plainyearmonth.prototype.since
MaybeHandle<JSTemporalDuration> UntilOrSince(
    Isolate* isolate, Handle<JSTemporalPlainYearMonth> year_month,
    Handle<Object> other_obj, Handle<Object> options_obj, int32_t sign,
    const char* method) {
  Factory* factory = isolate->factory();
  // 1. Let yearMonth be the this value.
  // 2. Perform ? RequireInternalSlot(yearMonth,
  // [[InitializedTemporalYearMonth]]).
  // 3. Set other to ? ToTemporalYearMonth(other).
  Handle<JSTemporalPlainYearMonth> other;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, other,
                             ToTemporalYearMonth(isolate, other_obj, method),
                             JSTemporalDuration);
  // 4. Let calendar be yearMonth.[[Calendar]].
  Handle<JSReceiver> calendar =
      Handle<JSReceiver>(year_month->calendar(), isolate);
  // 5. If ? CalendarEquals(calendar, other.[[Calendar]]) is false, throw a
  // RangeError exception.
  Handle<Oddball> eq;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, eq,
      CalendarEquals(isolate, calendar,
                     Handle<JSReceiver>(other->calendar(), isolate)),
      JSTemporalDuration);
  if (eq->IsFalse()) {
    THROW_NEW_ERROR(isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
                    JSTemporalDuration);
  }

  // 6. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, options_obj, method),
                             JSTemporalDuration);

  // 7. Let disallowedUnits be « "week", "day", "hour", "minute", "second",
  // "millisecond", "microsecond", "nanosecond" ».
  std::set<Unit> disallowed_units(
      {Unit::kWeek, Unit::kDay, Unit::kHour, Unit::kMinute, Unit::kSecond,
       Unit::kMillisecond, Unit::kMicrosecond, Unit::kNanosecond});
  // 8. Let smallestUnit be ? ToSmallestTemporalUnit(options, disallowedUnits,
  // "month").
  Maybe<Unit> maybe_smallest_unit = ToSmallestTemporalUnit(
      isolate, options, disallowed_units, Unit::kMonth, method);
  MAYBE_RETURN(maybe_smallest_unit, Handle<JSTemporalDuration>());
  Unit smallest_unit = maybe_smallest_unit.FromJust();

  // 9. Let largestUnit be ? ToLargestTemporalUnit(options, disallowedUnits,
  // "auto", "year").
  Maybe<Unit> maybe_largest_unit = ToLargestTemporalUnit(
      isolate, options, disallowed_units, Unit::kAuto, Unit::kYear, method);
  MAYBE_RETURN(maybe_largest_unit, Handle<JSTemporalDuration>());
  Unit largest_unit = maybe_largest_unit.FromJust();

  // 10. Perform ? ValidateTemporalUnitRange(largestUnit, smallestUnit).
  Maybe<bool> maybe_valid =
      ValidateTemporalUnitRange(isolate, largest_unit, smallest_unit, method);
  MAYBE_RETURN(maybe_valid, Handle<JSTemporalDuration>());
  CHECK(maybe_valid.FromJust());

  // 11. Let roundingMode be ? ToTemporalRoundingMode(options, "trunc").
  Maybe<RoundingMode> maybe_rounding_mode =
      ToTemporalRoundingMode(isolate, options, RoundingMode::kTrunc, method);
  MAYBE_RETURN(maybe_rounding_mode, Handle<JSTemporalDuration>());
  RoundingMode rounding_mode = maybe_rounding_mode.FromJust();

  // 12. Set roundingMode to ! NegateTemporalRoundingMode(roundingMode).
  if (sign == -1) {
    rounding_mode = NegateTemporalRoundingMode(isolate, rounding_mode);
  }

  // 13. Let roundingIncrement be ? ToTemporalRoundingIncrement(options,
  // undefined, false).
  Maybe<double> maybe_rounding_increment =
      ToTemporalRoundingIncrement(isolate, options, 0, false, false, method);
  MAYBE_RETURN(maybe_rounding_increment, Handle<JSTemporalDuration>());
  double rounding_increment = maybe_rounding_increment.FromJust();

  // 14. Let fieldNames be ? CalendarFields(calendar, « "monthCode", "year" »).
  Handle<FixedArray> field_names = factory->NewFixedArray(2);
  int i = 0;
  field_names->set(i++, *(factory->monthCode_string()));
  field_names->set(i++, *(factory->year_string()));
  CHECK_EQ(i, 2);
  ASSIGN_RETURN_ON_EXCEPTION(isolate, field_names,
                             CalendarFields(isolate, calendar, field_names),
                             JSTemporalDuration);

  // 15. Let otherFields be ? PrepareTemporalFields(other, fieldNames, «»).
  Handle<JSObject> other_fields;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, other_fields,
      PrepareTemporalFields(isolate, other, field_names, false, false),
      JSTemporalDuration);

  // 16. Perform ! CreateDataPropertyOrThrow(otherFields, "day", 1𝔽).
  JSObject::AddProperty(isolate, other_fields, factory->day_string(),
                        factory->NewNumber(1), NONE);

  // 17. Let otherDate be ? DateFromFields(calendar, otherFields).
  Handle<JSTemporalPlainDate> other_date;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, other_date,
                             DateFromFields(isolate, calendar, other_fields,
                                            factory->undefined_value()),
                             JSTemporalDuration);

  // 18. Let thisFields be ? PrepareTemporalFields(yearMonth, fieldNames, «»).
  Handle<JSObject> this_fields;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, this_fields,
      PrepareTemporalFields(isolate, year_month, field_names, false, false),
      JSTemporalDuration);

  // 19. Perform ! CreateDataPropertyOrThrow(thisFields, "day", 1𝔽).
  JSObject::AddProperty(isolate, this_fields, factory->day_string(),
                        factory->NewNumber(1), NONE);

  // 20. Let thisDate be ? DateFromFields(calendar, thisFields).
  Handle<JSTemporalPlainDate> this_date;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, this_date,
                             DateFromFields(isolate, calendar, this_fields,
                                            factory->undefined_value()),
                             JSTemporalDuration);

  // 21. Let untilOptions be ? MergeLargestUnitOption(options, largestUnit).
  Handle<JSObject> until_options;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, until_options,
      MergeLargestUnitOption(isolate, options, largest_unit),
      JSTemporalDuration);

  // 22. Let result be ? CalendarDateUntil(calendar, thisDate, otherDate,
  // untilOptions).
  Handle<JSTemporalDuration> result;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, result,
                             CalendarDateUntil(isolate, calendar, this_date,
                                               other_date, until_options),
                             JSTemporalDuration);

  // 23. If smallestUnit is "month" and roundingIncrement = 1, then
  if (smallest_unit == Unit::kMonth && rounding_increment == 1) {
    // Temporal.PlainYearMonth.prototype.since

    // a. Return ? CreateTemporalDuration(−result.[[Years]], −result.[[Months]],
    // 0, 0, 0, 0, 0, 0, 0, 0).

    // Temporal.PlainYearMonth.prototype.until

    // a. Return ? CreateTemporalDuration(result.[[Years]], result.[[Months]],
    // 0, 0, 0, 0, 0, 0, 0, 0).
    return CreateTemporalDuration(isolate, sign * result->years().Number(),
                                  sign * result->months().Number(), 0, 0, 0, 0,
                                  0, 0, 0, 0);
  }
  // 24. Let relativeTo be ? CreateTemporalDateTime(thisDate.[[ISOYear]],
  // thisDate.[[ISOMonth]], thisDate.[[ISODay]], 0, 0, 0, 0, 0, 0, calendar).
  Handle<JSTemporalPlainDateTime> relative_to;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, relative_to,
      CreateTemporalDateTime(isolate, this_date->iso_year(),
                             this_date->iso_month(), this_date->iso_day(), 0, 0,
                             0, 0, 0, 0, calendar),
      JSTemporalDuration);
  // XX 25. Set roundingMode to ! NegateTemporalRoundingMode(roundingMode).
  // EXTRA See https://github.com/tc39/proposal-temporal/pull/1777

  // 26. Let result be ? RoundDuration(result.[[Years]], result.[[Months]], 0,
  // 0, 0, 0, 0, 0, 0, 0, roundingIncrement, smallestUnit, roundingMode,
  // relativeTo).
  //
  int64_t remainder;
  Maybe<DurationRecord> maybe_round_result =
      RoundDuration(isolate,
                    {result->years().Number(), result->months().Number(), 0, 0,
                     0, 0, 0, 0, 0, 0},
                    rounding_increment, smallest_unit, rounding_mode,
                    relative_to, &remainder, method);
  MAYBE_RETURN(maybe_round_result, Handle<JSTemporalDuration>());
  DurationRecord round_result = maybe_round_result.FromJust();

  // 27. Return ? CreateTemporalDuration(−result.[[Years]], −result.[[Months]],
  // 0, 0, 0, 0, 0, 0, 0, 0).
  return CreateTemporalDuration(isolate, sign * round_result.years,
                                sign * round_result.months, 0, 0, 0, 0, 0, 0, 0,
                                0);
}

}  // namespace

// #sec-temporal.plainyearmonth.prototype.until
MaybeHandle<JSTemporalDuration> JSTemporalPlainYearMonth::Until(
    Isolate* isolate, Handle<JSTemporalPlainYearMonth> year_month,
    Handle<Object> other_obj, Handle<Object> options_obj) {
  return UntilOrSince(isolate, year_month, other_obj, options_obj, 1,
                      "Temporal.PlainYearMonth.prototype.until");
}

// #sec-temporal.plainyearmonth.prototype.since
MaybeHandle<JSTemporalDuration> JSTemporalPlainYearMonth::Since(
    Isolate* isolate, Handle<JSTemporalPlainYearMonth> year_month,
    Handle<Object> other_obj, Handle<Object> options_obj) {
  return UntilOrSince(isolate, year_month, other_obj, options_obj, -1,
                      "Temporal.PlainYearMonth.prototype.since");
}

// #sec-temporal.plainyearmonth.prototype.equals
MaybeHandle<Oddball> JSTemporalPlainYearMonth::Equals(
    Isolate* isolate, Handle<JSTemporalPlainYearMonth> year_month,
    Handle<Object> other_obj) {
  const char* method = "Temporal.PlainYearMonth.prototype.equals";
  // 1. Let yearMonth be the this value.
  // 2. Perform ? RequireInternalSlot(yearMonth,
  // [[InitializedTemporalYearMonth]]).
  // 3. Set other to ? ToTemporalYearMonth(other).
  Handle<JSTemporalPlainYearMonth> other;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, other, ToTemporalYearMonth(isolate, other_obj, method), Oddball);
  // 4. If yearMonth.[[ISOYear]] ≠ other.[[ISOYear]], return false.
  if (year_month->iso_year() != other->iso_year())
    return isolate->factory()->false_value();
  // 5. If yearMonth.[[ISOMonth]] ≠ other.[[ISOMonth]], return false.
  if (year_month->iso_month() != other->iso_month())
    return isolate->factory()->false_value();
  // 6. If yearMonth.[[ISODay]] ≠ other.[[ISODay]], return false.
  if (year_month->iso_day() != other->iso_day())
    return isolate->factory()->false_value();
  // 7. Return ? CalendarEquals(yearMonth.[[Calendar]], other.[[Calendar]]).
  return CalendarEquals(isolate,
                        Handle<JSReceiver>(year_month->calendar(), isolate),
                        Handle<JSReceiver>(other->calendar(), isolate));
}

// #sec-temporal.plainyearmonth.prototype.tostring
MaybeHandle<String> JSTemporalPlainYearMonth::ToString(
    Isolate* isolate, Handle<JSTemporalPlainYearMonth> year_month,
    Handle<Object> options_obj) {
  const char* method = "Temporal.PlainYearMonth.prototype.toString";
  // 1. Let yearMonth be the this value.
  // 2. Perform ? RequireInternalSlot(yearMonth,
  // [[InitializedTemporalYearMonth]]).
  // 3. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, options, GetOptionsObject(isolate, options_obj, method), String);
  // 4. Let showCalendar be ? ToShowCalendarOption(options).
  Maybe<ShowCalendar> maybe_show_calendar =
      ToShowCalendarOption(isolate, options, method);
  MAYBE_RETURN(maybe_show_calendar, Handle<String>());
  ShowCalendar show_calendar = maybe_show_calendar.FromJust();

  // 5. Return ? TemporalYearMonthToString(yearMonth, showCalendar).
  return TemporalYearMonthToString(
      isolate, year_month->iso_year(), year_month->iso_month(),
      year_month->iso_day(),
      Handle<JSReceiver>(year_month->calendar(), isolate), show_calendar);
}

// #sec-temporal.plainyearmonth.prototype.tolocalestring
MaybeHandle<String> JSTemporalPlainYearMonth::ToLocaleString(
    Isolate* isolate, Handle<JSTemporalPlainYearMonth> year_month,
    Handle<Object> locales, Handle<Object> options) {
  return TemporalYearMonthToString(
      isolate, year_month->iso_year(), year_month->iso_month(),
      year_month->iso_day(),
      Handle<JSReceiver>(year_month->calendar(), isolate), ShowCalendar::kAuto);
}

// #sec-temporal.plainyearmonth.prototype.tojson
MaybeHandle<String> JSTemporalPlainYearMonth::ToJSON(
    Isolate* isolate, Handle<JSTemporalPlainYearMonth> year_month) {
  return TemporalYearMonthToString(
      isolate, year_month->iso_year(), year_month->iso_month(),
      year_month->iso_day(),
      Handle<JSReceiver>(year_month->calendar(), isolate), ShowCalendar::kAuto);
}

// #sec-temporal.plainyearmonth.prototype.toplaindate
MaybeHandle<JSTemporalPlainDate> JSTemporalPlainYearMonth::ToPlainDate(
    Isolate* isolate, Handle<JSTemporalPlainYearMonth> year_month,
    Handle<Object> item_obj) {
  Factory* factory = isolate->factory();
  // 1. Let yearMonth be the this value.
  // 2. Perform ? RequireInternalSlot(yearMonth,
  // [[InitializedTemporalYearMonth]]).
  // 3. If Type(item) is not Object, then
  if (!item_obj->IsJSReceiver()) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR(isolate, NewTypeError(MessageTemplate::kInvalidArgument),
                    JSTemporalPlainDate);
  }
  Handle<JSReceiver> item = Handle<JSReceiver>::cast(item_obj);
  // 4. Let calendar be yearMonth.[[Calendar]].
  Handle<JSReceiver> calendar =
      Handle<JSReceiver>(year_month->calendar(), isolate);

  // 5. Let receiverFieldNames be ? CalendarFields(calendar, « "monthCode",
  // "year" »).
  Handle<FixedArray> receiver_field_names = factory->NewFixedArray(2);
  int i = 0;
  receiver_field_names->set(i++, *(factory->monthCode_string()));
  receiver_field_names->set(i++, *(factory->year_string()));
  CHECK_EQ(i, 2);
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, receiver_field_names,
      CalendarFields(isolate, calendar, receiver_field_names),
      JSTemporalPlainDate);

  // 6. Let fields be ? PrepareTemporalFields(yearMonth, receiverFieldNames,
  // «»).
  Handle<JSReceiver> fields;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, fields,
      PrepareTemporalFields(isolate, year_month, receiver_field_names, false,
                            false),
      JSTemporalPlainDate);

  // 7. Let inputFieldNames be ? CalendarFields(calendar, « "day" »).
  Handle<FixedArray> input_field_names = factory->NewFixedArray(1);
  input_field_names->set(0, *(factory->day_string()));
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, input_field_names,
      CalendarFields(isolate, calendar, input_field_names),
      JSTemporalPlainDate);

  // 8. Let inputFields be ? PrepareTemporalFields(item, inputFieldNames, «»).
  Handle<JSReceiver> input_fields;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, input_fields,
      PrepareTemporalFields(isolate, item, input_field_names, false, false),
      JSTemporalPlainDate);
  // 9. Let mergedFields be ? CalendarMergeFields(calendar, fields,
  // inputFields).
  Handle<JSReceiver> merged_fields;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, merged_fields,
      CalendarMergeFields(isolate, calendar, fields, input_fields),
      JSTemporalPlainDate);
  // 10. Let mergedFieldNames be the List containing all the elements of
  // receiverFieldNames followed by all the elements of inputFieldNames, with
  // duplicate elements removed.
  Handle<FixedArray> merged_field_names = factory->NewFixedArray(
      receiver_field_names->length() + input_field_names->length());
  std::set<std::string> added;
  for (int j = 0; j < receiver_field_names->length(); j++) {
    Handle<Object> item = Handle<Object>(receiver_field_names->get(j), isolate);
    CHECK(item->IsString());
    Handle<String> string = Handle<String>::cast(item);
    if (added.find(string->ToCString().get()) == added.end()) {
      merged_field_names->set(static_cast<int>(added.size()), *item);
      added.insert(string->ToCString().get());
    }
  }
  for (int j = 0; j < input_field_names->length(); j++) {
    Handle<Object> item = Handle<Object>(input_field_names->get(j), isolate);
    CHECK(item->IsString());
    Handle<String> string = Handle<String>::cast(item);
    if (added.find(string->ToCString().get()) == added.end()) {
      merged_field_names->set(static_cast<int>(added.size()), *item);
      added.insert(string->ToCString().get());
    }
  }
  merged_field_names = FixedArray::ShrinkOrEmpty(
      isolate, merged_field_names, static_cast<int>(added.size()));

  // 11. Set mergedFields to ? PrepareTemporalFields(mergedFields,
  // mergedFieldNames, «»).
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, merged_fields,
      PrepareTemporalFields(isolate, merged_fields, merged_field_names, false,
                            false),
      JSTemporalPlainDate);
  // 12. Let options be ! OrdinaryObjectCreate(null).
  Handle<JSObject> options = factory->NewJSObjectWithNullProto();
  // 13. Perform ! CreateDataPropertyOrThrow(options, "overflow", "reject").
  JSObject::AddProperty(isolate, options, factory->overflow_string(),
                        factory->reject_string(), NONE);
  // 14. Return ? DateFromFields(calendar, mergedFields, options).
  return DateFromFields(isolate, calendar, merged_fields, options);
}

#define ADD_INT_FIELD(obj, str, field)       \
  JSObject::AddProperty(                     \
      isolate, obj, factory->str##_string(), \
      Handle<Smi>(Smi::FromInt(year_month->field()), isolate), NONE);

// #sec-temporal.plainyearmonth.prototype.getisofields
MaybeHandle<JSReceiver> JSTemporalPlainYearMonth::GetISOFields(
    Isolate* isolate, Handle<JSTemporalPlainYearMonth> year_month) {
  Factory* factory = isolate->factory();
  // 1. Let yearMonth be the this value.
  // 2. Perform ? RequireInternalSlot(yearMonth,
  // [[InitializedTemporalYearMonth]]).
  // 3. Let fields be ! OrdinaryObjectCreate(%Object.prototype%).
  Handle<JSObject> fields =
      isolate->factory()->NewJSObject(isolate->object_function());
  // 4. Perform ! CreateDataPropertyOrThrow(fields, "calendar",
  // yearMonth.[[Calendar]]).
  JSObject::AddProperty(isolate, fields, factory->calendar_string(),
                        Handle<JSReceiver>(year_month->calendar(), isolate),
                        NONE);
  // 5. Perform ! CreateDataPropertyOrThrow(fields, "isoDay",
  // 𝔽(yearMonth.[[ISODay]])).
  // 6. Perform ! CreateDataPropertyOrThrow(fields, "isoMonth",
  // 𝔽(yearMonth.[[ISOMonth]])).
  // 7. Perform ! CreateDataPropertyOrThrow(fields, "isoYear",
  // 𝔽(yearMonth.[[ISOYear]])).
  ADD_INT_FIELD(fields, isoDay, iso_day)
  ADD_INT_FIELD(fields, isoMonth, iso_month)
  ADD_INT_FIELD(fields, isoYear, iso_year)
  // 8. Return fields.
  return fields;
}

}  // namespace internal
}  // namespace v8
