// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-objects.h"
#include "src/objects/js-temporal-objects-inl.h"
#include "src/objects/js-temporal-objects.h"
#include "src/objects/js-temporal-operations.h"
#include "src/objects/objects-inl.h"
#include "src/objects/option-utils.h"

namespace v8 {
namespace internal {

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
#define CHECK_FIELD(name)                                      \
  Handle<Object> number_##name;                                \
  /* x. Let hour be ? ToIntegerThrowOnInfinity(hour). */       \
  ASSIGN_RETURN_ON_EXCEPTION(                                  \
      isolate, number_##name,                                  \
      temporal::ToIntegerThrowOnInfinity(isolate, name##_obj), \
      JSTemporalPlainYearMonth);                               \
  int32_t name = NumberToInt32(*number_##name);

  // 3. Let y be ? ToIntegerThrowOnInfinity(isoYear).
  CHECK_FIELD(iso_year);
  // 5. Let m be ? ToIntegerThrowOnInfinity(isoMonth).
  CHECK_FIELD(iso_month);
  // 7. Let calendar be ? ToTemporalCalendarWithISODefault(calendarLike).
  Handle<JSReceiver> calendar;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, calendar,
                             temporal::ToTemporalCalendarWithISODefault(
                                 isolate, calendar_like, method),
                             JSTemporalPlainYearMonth);

  // 2. If referenceISODay is undefined, then
  // a. Set referenceISODay to 1𝔽.
  // ...
  // 8. Let ref be ? ToIntegerThrowOnInfinity(referenceISODay).
  int32_t ref = 1;
  if (!reference_iso_day_obj->IsUndefined()) {
    CHECK_FIELD(reference_iso_day);
    ref = reference_iso_day;
  }
#undef CHECK_FIELD

  // 10. Return ? CreateTemporalYearMonth(y, m, calendar, ref, NewTarget).
  return temporal::CreateTemporalYearMonth(isolate, target, new_target,
                                           iso_year, iso_month, calendar, ref);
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
    Maybe<temporal::ShowOverflow> maybe_overflow =
        temporal::ToTemporalOverflow(isolate, options, method);
    MAYBE_RETURN(maybe_overflow, Handle<JSTemporalPlainYearMonth>());
    // b. Return ? CreateTemporalYearMonth(item.[[ISOYear]], item.[[ISOMonth]],
    // item.[[Calendar]], item.[[ISODay]]).
    Handle<JSTemporalPlainYearMonth> year_month =
        Handle<JSTemporalPlainYearMonth>::cast(item);
    return temporal::CreateTemporalYearMonth(
        isolate, year_month->iso_year(), year_month->iso_month(),
        Handle<JSReceiver>(year_month->calendar(), isolate),
        year_month->iso_day());
  }
  // 3. Return ? ToTemporalYearMonth(item, options).
  return temporal::ToTemporalYearMonth(isolate, item, options, method);
}

// #sec-temporal.plainyearmonth.compare
MaybeHandle<Smi> JSTemporalPlainYearMonth::Compare(Isolate* isolate,
                                                   Handle<Object> one_obj,
                                                   Handle<Object> two_obj) {
  const char* method = "Temporal.PlainYearMonth.compare";
  // 1. Set one to ? ToTemporalYearMonth(one).
  Handle<JSTemporalPlainYearMonth> one;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, one, temporal::ToTemporalYearMonth(isolate, one_obj, method),
      Smi);
  // 2. Set two to ? ToTemporalYearMonth(two).
  Handle<JSTemporalPlainYearMonth> two;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, two, temporal::ToTemporalYearMonth(isolate, two_obj, method),
      Smi);
  // 3. Return 𝔽(! CompareISODate(one.[[ISOYear]], one.[[ISOMonth]],
  // one.[[ISODay]], two.[[ISOYear]], two.[[ISOMonth]], two.[[ISODay]])).
  return Handle<Smi>(
      Smi::FromInt(temporal::CompareISODate(
          isolate, one->iso_year(), one->iso_month(), one->iso_day(),
          two->iso_year(), two->iso_month(), two->iso_day())),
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
    THROW_NEW_ERROR(isolate, NEW_TEMPORAL_INVALD_ARG_TYPE_ERROR(),
                    JSTemporalPlainYearMonth);
  }
  Handle<JSReceiver> temporal_year_month_like =
      Handle<JSReceiver>::cast(temporal_year_month_like_obj);
  // 4. Perform ? RejectTemporalCalendarType(temporalYearMonthLike).
  Maybe<bool> maybe_reject =
      temporal::RejectTemporalCalendarType(isolate, temporal_year_month_like);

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
    THROW_NEW_ERROR(isolate, NEW_TEMPORAL_INVALD_ARG_TYPE_ERROR(),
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
    THROW_NEW_ERROR(isolate, NEW_TEMPORAL_INVALD_ARG_TYPE_ERROR(),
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
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, field_names,
      temporal::CalendarFields(isolate, calendar, field_names),
      JSTemporalPlainYearMonth);
  // 11. Let partialYearMonth be ?
  // PreparePartialTemporalFields(temporalYearMonthLike, fieldNames).
  Handle<JSReceiver> partial_year_month;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, partial_year_month,
      temporal::PreparePartialTemporalFields(isolate, temporal_year_month_like,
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
      temporal::PrepareTemporalFields(isolate, year_month, field_names, false,
                                      false),
      JSTemporalPlainYearMonth);
  // 14. Set fields to ? CalendarMergeFields(calendar, fields,
  // partialYearMonth).
  ASSIGN_RETURN_ON_EXCEPTION(isolate, fields,
                             temporal::CalendarMergeFields(
                                 isolate, calendar, fields, partial_year_month),
                             JSTemporalPlainYearMonth);
  // 15. Set fields to ? PrepareTemporalFields(fields, fieldNames, «»).
  ASSIGN_RETURN_ON_EXCEPTION(isolate, fields,
                             temporal::PrepareTemporalFields(
                                 isolate, fields, field_names, false, false),
                             JSTemporalPlainYearMonth);
  // 16. Return ? YearMonthFromFields(calendar, fields, options).
  return temporal::YearMonthFromFields(isolate, calendar, fields, options);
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
  Maybe<temporal::DurationRecord> maybe_duration = ToLimitedTemporalDuration(
      isolate, temporal_duration_like, std::set<temporal::Unit>({}), method);
  MAYBE_RETURN(maybe_duration, Handle<JSTemporalPlainYearMonth>());
  temporal::DurationRecord duration = maybe_duration.FromJust();

  // 4. Let balanceResult be ? BalanceDuration(duration.[[Days]],
  // duration.[[Hours]], duration.[[Minutes]], duration.[[Seconds]],
  // duration.[[Milliseconds]], duration.[[Microseconds]],
  // duration.[[Nanoseconds]], "day").
  Maybe<bool> maybe_balance_result = BalanceDuration(
      isolate, &duration.days, &duration.hours, &duration.minutes,
      &duration.seconds, &duration.milliseconds, &duration.microseconds,
      &duration.nanoseconds, temporal::Unit::kDay);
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
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, field_names,
      temporal::CalendarFields(isolate, calendar, field_names),
      JSTemporalPlainYearMonth);

  // 8. Let sign be ! DurationSign(duration.[[Years]], duration.[[Months]],
  // duration.[[Weeks]], balanceResult.[[Days]], 0, 0, 0, 0, 0, 0).
  duration.hours = duration.minutes = duration.seconds = duration.milliseconds =
      duration.microseconds = duration.nanoseconds = 0;
  int32_t sign = DurationSign(isolate, duration);
  int32_t day;
  // 9. If sign < 0, then
  if (sign * factor < 0) {
    // a. Let dayFromCalendar be ? CalendarDaysInMonth(calendar, yearMonth).
    Handle<Object> day_from_calendar;
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, day_from_calendar,
        temporal::CalendarDaysInMonth(isolate, calendar, year_month),
        JSTemporalPlainYearMonth);

    // b. Let day be ? ToPositiveInteger(dayFromCalendar).
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, day_from_calendar,
        temporal::ToPositiveInteger(isolate, day_from_calendar),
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
      temporal::CreateTemporalDate(isolate, year_month->iso_year(),
                                   year_month->iso_month(), day, calendar),
      JSTemporalPlainYearMonth);

  // 12. Let durationToAdd be ? CreateTemporalDuration(−duration.[[Years]],
  // −duration.[[Months]], −duration.[[Weeks]], −balanceResult.[[Days]], 0, 0,
  // 0, 0, 0, 0).
  Handle<JSTemporalDuration> duration_to_add;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, duration_to_add,
      temporal::CreateTemporalDuration(
          isolate, factor * duration.years, factor * duration.months,
          factor * duration.weeks, factor * duration.days, 0, 0, 0, 0, 0, 0),
      JSTemporalPlainYearMonth);

  // 13. Let optionsCopy be ! OrdinaryObjectCreate(%Object.prototype%).
  Handle<JSObject> options_copy =
      isolate->factory()->NewJSObject(isolate->object_function());

  // 14. Let entries be ? EnumerableOwnPropertyNames(options, key+value).
  // 15. For each element nextEntry of entries, do
  // a. Perform ! CreateDataPropertyOrThrow(optionsCopy, nextEntry[0],
  // nextEntry[1]).
  JSReceiver::SetOrCopyDataProperties(
      isolate, options_copy, options,
      PropertiesEnumerationMode::kEnumerationOrder)
      .Check();

  // 16. Let addedDate be ? CalendarDateAdd(calendar, date, durationToAdd,
  // options).
  Handle<JSTemporalPlainDate> added_date;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, added_date,
      temporal::CalendarDateAdd(isolate, calendar, date, duration_to_add,
                                options, isolate->factory()->undefined_value()),
      JSTemporalPlainYearMonth);
  // 17. Let addedDateFields be ? PrepareTemporalFields(addedDate, fieldNames,
  // «»).
  Handle<JSObject> added_date_fields;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, added_date_fields,
      temporal::PrepareTemporalFields(isolate, added_date, field_names, false,
                                      false),
      JSTemporalPlainYearMonth);

  // 18. Return ? YearMonthFromFields(calendar, addedDateFields, optionsCopy).
  return temporal::YearMonthFromFields(isolate, calendar, added_date_fields,
                                       options_copy);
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
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, other, temporal::ToTemporalYearMonth(isolate, other_obj, method),
      JSTemporalDuration);
  // 4. Let calendar be yearMonth.[[Calendar]].
  Handle<JSReceiver> calendar =
      Handle<JSReceiver>(year_month->calendar(), isolate);
  // 5. If ? CalendarEquals(calendar, other.[[Calendar]]) is false, throw a
  // RangeError exception.
  Handle<Oddball> eq;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, eq,
      temporal::CalendarEquals(isolate, calendar,
                               Handle<JSReceiver>(other->calendar(), isolate)),
      JSTemporalDuration);
  if (eq->IsFalse()) {
    THROW_NEW_ERROR(isolate, NEW_TEMPORAL_INVALD_ARG_RANGE_ERROR(),
                    JSTemporalDuration);
  }

  // 6. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, options_obj, method),
                             JSTemporalDuration);

  // 7. Let disallowedUnits be « "week", "day", "hour", "minute", "second",
  // "millisecond", "microsecond", "nanosecond" ».
  std::set<temporal::Unit> disallowed_units(
      {temporal::Unit::kWeek, temporal::Unit::kDay, temporal::Unit::kHour,
       temporal::Unit::kMinute, temporal::Unit::kSecond,
       temporal::Unit::kMillisecond, temporal::Unit::kMicrosecond,
       temporal::Unit::kNanosecond});
  // 8. Let smallestUnit be ? ToSmallestTemporalUnit(options, disallowedUnits,
  // "month").
  Maybe<temporal::Unit> maybe_smallest_unit = ToSmallestTemporalUnit(
      isolate, options, disallowed_units, temporal::Unit::kMonth, method);
  MAYBE_RETURN(maybe_smallest_unit, Handle<JSTemporalDuration>());
  temporal::Unit smallest_unit = maybe_smallest_unit.FromJust();

  // 9. Let largestUnit be ? ToLargestTemporalUnit(options, disallowedUnits,
  // "auto", "year").
  Maybe<temporal::Unit> maybe_largest_unit = ToLargestTemporalUnit(
      isolate, options, disallowed_units, temporal::Unit::kAuto,
      temporal::Unit::kYear, method);
  MAYBE_RETURN(maybe_largest_unit, Handle<JSTemporalDuration>());
  temporal::Unit largest_unit = maybe_largest_unit.FromJust();

  // 10. Perform ? ValidateTemporalUnitRange(largestUnit, smallestUnit).
  Maybe<bool> maybe_valid =
      ValidateTemporalUnitRange(isolate, largest_unit, smallest_unit, method);
  MAYBE_RETURN(maybe_valid, Handle<JSTemporalDuration>());
  CHECK(maybe_valid.FromJust());

  // 11. Let roundingMode be ? ToTemporalRoundingMode(options, "trunc").
  Maybe<temporal::RoundingMode> maybe_rounding_mode =
      temporal::ToTemporalRoundingMode(isolate, options,
                                       temporal::RoundingMode::kTrunc, method);
  MAYBE_RETURN(maybe_rounding_mode, Handle<JSTemporalDuration>());
  temporal::RoundingMode rounding_mode = maybe_rounding_mode.FromJust();

  // 12. Set roundingMode to ! NegateTemporalRoundingMode(roundingMode).
  if (sign == -1) {
    rounding_mode = NegateTemporalRoundingMode(isolate, rounding_mode);
  }

  // 13. Let roundingIncrement be ? ToTemporalRoundingIncrement(options,
  // undefined, false).
  Maybe<int> maybe_rounding_increment = temporal::ToTemporalRoundingIncrement(
      isolate, options, 0, false, false, method);
  MAYBE_RETURN(maybe_rounding_increment, Handle<JSTemporalDuration>());
  int rounding_increment = maybe_rounding_increment.FromJust();

  // 14. Let fieldNames be ? CalendarFields(calendar, « "monthCode", "year" »).
  Handle<FixedArray> field_names = factory->NewFixedArray(2);
  int i = 0;
  field_names->set(i++, *(factory->monthCode_string()));
  field_names->set(i++, *(factory->year_string()));
  CHECK_EQ(i, 2);
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, field_names,
      temporal::CalendarFields(isolate, calendar, field_names),
      JSTemporalDuration);

  // 15. Let otherFields be ? PrepareTemporalFields(other, fieldNames, «»).
  Handle<JSObject> other_fields;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, other_fields,
                             temporal::PrepareTemporalFields(
                                 isolate, other, field_names, false, false),
                             JSTemporalDuration);

  // 16. Perform ! CreateDataPropertyOrThrow(otherFields, "day", 1𝔽).
  CHECK(JSReceiver::CreateDataProperty(
            isolate, other_fields, factory->day_string(), factory->NewNumber(1),
            Just(kThrowOnError))
            .FromJust());

  // 17. Let otherDate be ? DateFromFields(calendar, otherFields).
  Handle<JSTemporalPlainDate> other_date;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, other_date,
      temporal::DateFromFields(isolate, calendar, other_fields,
                               factory->undefined_value()),
      JSTemporalDuration);

  // 18. Let thisFields be ? PrepareTemporalFields(yearMonth, fieldNames, «»).
  Handle<JSObject> this_fields;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, this_fields,
      temporal::PrepareTemporalFields(isolate, year_month, field_names, false,
                                      false),
      JSTemporalDuration);

  // 19. Perform ! CreateDataPropertyOrThrow(thisFields, "day", 1𝔽).
  CHECK(JSReceiver::CreateDataProperty(
            isolate, this_fields, factory->day_string(), factory->NewNumber(1),
            Just(kThrowOnError))
            .FromJust());

  // 20. Let thisDate be ? DateFromFields(calendar, thisFields).
  Handle<JSTemporalPlainDate> this_date;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, this_date,
      temporal::DateFromFields(isolate, calendar, this_fields,
                               factory->undefined_value()),
      JSTemporalDuration);

  // 21. Let untilOptions be ? MergeLargestUnitOption(options, largestUnit).
  Handle<JSObject> until_options;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, until_options,
      temporal::MergeLargestUnitOption(isolate, options, largest_unit),
      JSTemporalDuration);

  // 22. Let result be ? CalendarDateUntil(calendar, thisDate, otherDate,
  // untilOptions).
  Handle<JSTemporalDuration> result;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, result,
      temporal::CalendarDateUntil(isolate, calendar, this_date, other_date,
                                  until_options),
      JSTemporalDuration);

  // 23. If smallestUnit is "month" and roundingIncrement = 1, then
  if (smallest_unit == temporal::Unit::kMonth && rounding_increment == 1) {
    // Temporal.PlainYearMonth.prototype.since

    // a. Return ? CreateTemporalDuration(−result.[[Years]], −result.[[Months]],
    // 0, 0, 0, 0, 0, 0, 0, 0).

    // Temporal.PlainYearMonth.prototype.until

    // a. Return ? CreateTemporalDuration(result.[[Years]], result.[[Months]],
    // 0, 0, 0, 0, 0, 0, 0, 0).
    return temporal::CreateTemporalDuration(
        isolate, sign * result->years().Number(),
        sign * result->months().Number(), 0, 0, 0, 0, 0, 0, 0, 0);
  }
  // 24. Let relativeTo be ? CreateTemporalDateTime(thisDate.[[ISOYear]],
  // thisDate.[[ISOMonth]], thisDate.[[ISODay]], 0, 0, 0, 0, 0, 0, calendar).
  Handle<JSTemporalPlainDateTime> relative_to;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, relative_to,
      temporal::CreateTemporalDateTime(
          isolate, this_date->iso_year(), this_date->iso_month(),
          this_date->iso_day(), 0, 0, 0, 0, 0, 0, calendar),
      JSTemporalDuration);
  // XX 25. Set roundingMode to ! NegateTemporalRoundingMode(roundingMode).
  // EXTRA See https://github.com/tc39/proposal-temporal/pull/1777

  // 26. Let result be ? RoundDuration(result.[[Years]], result.[[Months]], 0,
  // 0, 0, 0, 0, 0, 0, 0, roundingIncrement, smallestUnit, roundingMode,
  // relativeTo).
  //
  double remainder;
  Maybe<temporal::DurationRecord> maybe_round_result =
      RoundDuration(isolate,
                    {result->years().Number(), result->months().Number(), 0, 0,
                     0, 0, 0, 0, 0, 0},
                    rounding_increment, smallest_unit, rounding_mode,
                    relative_to, &remainder, method);
  MAYBE_RETURN(maybe_round_result, Handle<JSTemporalDuration>());
  temporal::DurationRecord round_result = maybe_round_result.FromJust();

  // 27. Return ? CreateTemporalDuration(−result.[[Years]], −result.[[Months]],
  // 0, 0, 0, 0, 0, 0, 0, 0).
  return temporal::CreateTemporalDuration(isolate, sign * round_result.years,
                                          sign * round_result.months, 0, 0, 0,
                                          0, 0, 0, 0, 0);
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
      isolate, other, temporal::ToTemporalYearMonth(isolate, other_obj, method),
      Oddball);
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
  return temporal::CalendarEquals(
      isolate, Handle<JSReceiver>(year_month->calendar(), isolate),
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
  Maybe<temporal::ShowCalendar> maybe_show_calendar =
      temporal::ToShowCalendarOption(isolate, options, method);
  MAYBE_RETURN(maybe_show_calendar, Handle<String>());
  temporal::ShowCalendar show_calendar = maybe_show_calendar.FromJust();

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
      Handle<JSReceiver>(year_month->calendar(), isolate),
      temporal::ShowCalendar::kAuto);
}

// #sec-temporal.plainyearmonth.prototype.tojson
MaybeHandle<String> JSTemporalPlainYearMonth::ToJSON(
    Isolate* isolate, Handle<JSTemporalPlainYearMonth> year_month) {
  return TemporalYearMonthToString(
      isolate, year_month->iso_year(), year_month->iso_month(),
      year_month->iso_day(),
      Handle<JSReceiver>(year_month->calendar(), isolate),
      temporal::ShowCalendar::kAuto);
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
    THROW_NEW_ERROR(isolate, NEW_TEMPORAL_INVALD_ARG_TYPE_ERROR(),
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
      temporal::CalendarFields(isolate, calendar, receiver_field_names),
      JSTemporalPlainDate);

  // 6. Let fields be ? PrepareTemporalFields(yearMonth, receiverFieldNames,
  // «»).
  Handle<JSReceiver> fields;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, fields,
      temporal::PrepareTemporalFields(isolate, year_month, receiver_field_names,
                                      false, false),
      JSTemporalPlainDate);

  // 7. Let inputFieldNames be ? CalendarFields(calendar, « "day" »).
  Handle<FixedArray> input_field_names = factory->NewFixedArray(1);
  input_field_names->set(0, *(factory->day_string()));
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, input_field_names,
      temporal::CalendarFields(isolate, calendar, input_field_names),
      JSTemporalPlainDate);

  // 8. Let inputFields be ? PrepareTemporalFields(item, inputFieldNames, «»).
  Handle<JSReceiver> input_fields;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, input_fields,
      temporal::PrepareTemporalFields(isolate, item, input_field_names, false,
                                      false),
      JSTemporalPlainDate);
  // 9. Let mergedFields be ? CalendarMergeFields(calendar, fields,
  // inputFields).
  Handle<JSReceiver> merged_fields;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, merged_fields,
      temporal::CalendarMergeFields(isolate, calendar, fields, input_fields),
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
      temporal::PrepareTemporalFields(isolate, merged_fields,
                                      merged_field_names, false, false),
      JSTemporalPlainDate);
  // 12. Let options be ! OrdinaryObjectCreate(null).
  Handle<JSObject> options = factory->NewJSObjectWithNullProto();
  // 13. Perform ! CreateDataPropertyOrThrow(options, "overflow", "reject").
  CHECK(JSReceiver::CreateDataProperty(
            isolate, options, factory->overflow_string(),
            factory->reject_string(), Just(kThrowOnError))
            .FromJust());
  // 14. Return ? DateFromFields(calendar, mergedFields, options).
  return temporal::DateFromFields(isolate, calendar, merged_fields, options);
}

#define ADD_INT_FIELD(obj, str, field)                               \
  CHECK(JSReceiver::CreateDataProperty(                              \
            isolate, obj, factory->str##_string(),                   \
            Handle<Smi>(Smi::FromInt(year_month->field()), isolate), \
            Just(kThrowOnError))                                     \
            .FromJust());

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
  CHECK(JSReceiver::CreateDataProperty(
            isolate, fields, factory->calendar_string(),
            Handle<JSReceiver>(year_month->calendar(), isolate),
            Just(kThrowOnError))
            .FromJust());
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
