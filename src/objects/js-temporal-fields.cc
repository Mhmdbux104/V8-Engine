// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <iomanip>
#include <sstream>

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-objects-inl.h"
#include "src/objects/js-objects.h"
#include "src/objects/js-temporal-calendar-inl.h"
#include "src/objects/js-temporal-duration-inl.h"
#include "src/objects/js-temporal-operations.h"
#include "src/objects/js-temporal-plain-date-inl.h"

namespace v8 {
namespace internal {
namespace temporal {

namespace {
// The common part of PrepareTemporalFields and PreparePartialTemporalFields
// #sec-temporal-preparetemporalfields
// #sec-temporal-preparepartialtemporalfields
V8_WARN_UNUSED_RESULT MaybeHandle<JSObject> PrepareTemporalFieldsOrPartial(
    Isolate* isolate, Handle<JSReceiver> fields, Handle<FixedArray> field_names,
    bool require_day, bool require_time_zone, bool partial) {
  Factory* factory = isolate->factory();
  // 1. Assert: Type(fields) is Object.
  // 2. Let result be ! OrdinaryObjectCreate(%Object.prototype%).
  Handle<JSObject> result = isolate->factory()->NewJSObjectWithNullProto();
  // 3. For each value property of fieldNames, do
  int length = field_names->length();
  bool any = false;
  for (int i = 0; i < length; i++) {
    Handle<Object> property_obj = Handle<Object>(field_names->get(i), isolate);
    CHECK(property_obj->IsString());
    Handle<String> property;
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, property, Object::ToString(isolate, property_obj), JSObject);

    // a. Let value be ? Get(fields, property).
    Handle<Object> value;
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, value, Object::GetPropertyOrElement(isolate, fields, property),
        JSObject);

    // b. If value is undefined, then
    if (value->IsUndefined()) {
      // If it is not partial, then we try to check required fields.
      if (partial) continue;
      // i. If requiredFields contains property, then
      if ((require_day && property->Equals(*(factory->day_string()))) ||
          (require_time_zone &&
           property->Equals(*(factory->timeZone_string())))) {
        // 1. Throw a TypeError exception.
        THROW_NEW_ERROR(
            isolate, NewTypeError(MessageTemplate::kInvalidArgument), JSObject);
      }
      // ii. Else,
      // 1. If property is in the Property column of Table 13, then
      // a. Set value to the corresponding Default value of the same row.
      if (property->Equals(*(factory->hour_string())) ||
          property->Equals(*(factory->minute_string())) ||
          property->Equals(*(factory->second_string())) ||
          property->Equals(*(factory->millisecond_string())) ||
          property->Equals(*(factory->microsecond_string())) ||
          property->Equals(*(factory->nanosecond_string()))) {
        value = Handle<Object>(Smi::zero(), isolate);
      }
    } else {
      any = partial;
      // c. Else,
      // i. If property is in the Property column of Table 13 and there is a
      // Conversion value in the same row, then
      // 1. Let Conversion represent the abstract operation named by the
      // Conversion value of the same row.
      // 2. Set value to ? Conversion(value).
      if (property->Equals(*(factory->month_string())) ||
          property->Equals(*(factory->day_string()))) {
        ASSIGN_RETURN_ON_EXCEPTION(isolate, value,
                                   ToPositiveInteger(isolate, value), JSObject);
      } else if (property->Equals(*(factory->year_string())) ||
                 property->Equals(*(factory->hour_string())) ||
                 property->Equals(*(factory->minute_string())) ||
                 property->Equals(*(factory->second_string())) ||
                 property->Equals(*(factory->millisecond_string())) ||
                 property->Equals(*(factory->microsecond_string())) ||
                 property->Equals(*(factory->nanosecond_string())) ||
                 property->Equals(*(factory->eraYear_string()))) {
        ASSIGN_RETURN_ON_EXCEPTION(
            isolate, value, ToIntegerThrowOnInfinity(isolate, value), JSObject);
      } else if (property->Equals(*(factory->monthCode_string())) ||
                 property->Equals(*(factory->offset_string())) ||
                 property->Equals(*(factory->era_string()))) {
        ASSIGN_RETURN_ON_EXCEPTION(isolate, value,
                                   Object::ToString(isolate, value), JSObject);
      }
    }
    // d. Perform ! CreateDataPropertyOrThrow(result, property, value).
    JSObject::AddProperty(isolate, result, property, value, NONE);
  }
  // 5. If any is false, then
  if (partial && !any) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR(isolate, NewTypeError(MessageTemplate::kInvalidArgument),
                    JSObject);
  }
  // 4. Return result.
  return result;
}

}  // namespace

// #sec-temporal-preparetemporalfields
MaybeHandle<JSObject> PrepareTemporalFields(Isolate* isolate,
                                            Handle<JSReceiver> fields,
                                            Handle<Object> field_names,
                                            bool require_day,
                                            bool require_time_zone) {
  Handle<FixedArray> names;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, names,
      Object::CreateListFromArrayLike(isolate, field_names,
                                      ElementTypes::kStringAndSymbol),
      JSObject);
  return PrepareTemporalFieldsOrPartial(isolate, fields, names, require_day,
                                        require_time_zone, false);
}

V8_WARN_UNUSED_RESULT MaybeHandle<JSObject> PrepareTemporalFields(
    Isolate* isolate, Handle<JSReceiver> fields, Handle<FixedArray> field_names,
    bool require_day, bool require_time_zone) {
  return PrepareTemporalFieldsOrPartial(isolate, fields, field_names,
                                        require_day, require_time_zone, false);
}

// #sec-temporal-preparepartialtemporalfields
MaybeHandle<JSObject> PreparePartialTemporalFields(
    Isolate* isolate, Handle<JSReceiver> fields,
    Handle<FixedArray> field_names) {
  return PrepareTemporalFieldsOrPartial(isolate, fields, field_names, false,
                                        false, true);
}

// #sec-temporal-totemporaldurationrecord
Maybe<DurationRecord> ToTemporalDurationRecord(
    Isolate* isolate, Handle<JSReceiver> temporal_duration_like,
    const char* method) {
  // 1. Assert: Type(temporalDurationLike) is Object.
  // 2. If temporalDurationLike has an [[InitializedTemporalDuration]] internal
  // slot, then
  DurationRecord record;
  if (temporal_duration_like->IsJSTemporalDuration()) {
    // a. Return the Record { [[Years]]: temporalDurationLike.[[Years]],
    // [[Months]]: temporalDurationLike.[[Months]], [[Weeks]]:
    // temporalDurationLike.[[Weeks]], [[Days]]: temporalDurationLike.[[Days]],
    // [[Hours]]: temporalDurationLike.[[Hours]], [[Minutes]]:
    // temporalDurationLike.[[Minutes]], [[Seconds]]:
    // temporalDurationLike.[[Seconds]], [[Milliseconds]]:
    // temporalDurationLike.[[Milliseconds]], [[Microseconds]]:
    // temporalDurationLike.[[Microseconds]], [[Nanoseconds]]:
    // temporalDurationLike.[[Nanoseconds]] }.
    Handle<JSTemporalDuration> duration =
        Handle<JSTemporalDuration>::cast(temporal_duration_like);
    record.years = duration->years().Number();
    record.months = duration->months().Number();
    record.weeks = duration->weeks().Number();
    record.days = duration->days().Number();
    record.hours = duration->hours().Number();
    record.minutes = duration->minutes().Number();
    record.seconds = duration->seconds().Number();
    record.milliseconds = duration->milliseconds().Number();
    record.microseconds = duration->microseconds().Number();
    record.nanoseconds = duration->nanoseconds().Number();
    return Just(record);
  }
  // 3. Let result be a new Record with all the internal slots given in the
  // Internal Slot column in Table 7.
  // 4. Let any be false.
  bool any = false;
  // 5. For each row of Table 7, except the header row, in table order, do
#define READ_ROW(result, temporal_duration_like, prop)                     \
  {                                                                        \
    Handle<Object> val;                                                    \
    /* a. Let prop be the Property value of the current row. */            \
    /* b. Let val be ? Get(temporalDurationLike, prop). */                 \
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(                                      \
        isolate, val,                                                      \
        Object::GetPropertyOrElement(isolate, temporal_duration_like,      \
                                     isolate->factory()->prop##_string()), \
        Nothing<DurationRecord>());                                        \
    /* c. If val is undefined, then */                                     \
    if (val->IsUndefined()) {                                              \
      /* i. Set result's internal slot whose name is the Internal Slot     \
       * value of the current row to 0. */                                 \
      result.prop = 0;                                                     \
      /* d. Else, */                                                       \
    } else {                                                               \
      /* i. Set any to true. */                                            \
      any = true;                                                          \
      /* ii. Let val be ? ToNumber(val). */                                \
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(isolate, val,                       \
                                       Object::ToNumber(isolate, val),     \
                                       Nothing<DurationRecord>());         \
      double val_number = val->Number();                                   \
      /* iii. If val is NaN, +∞ or -∞, then */                         \
      if (std::isnan(val_number) || !std::isfinite(val_number)) {          \
        /* 1. Throw a RangeError exception. */                             \
        THROW_NEW_ERROR_RETURN_VALUE(                                      \
            isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),    \
            Nothing<DurationRecord>());                                    \
      }                                                                    \
      /* iv. If floor(val) ≠ val, then */                                \
      if (val_number != std::floor(val_number)) {                          \
        /* 1. Throw a RangeError exception. */                             \
        THROW_NEW_ERROR_RETURN_VALUE(                                      \
            isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),    \
            Nothing<DurationRecord>());                                    \
      }                                                                    \
      /* v. Set result's internal slot whose name is the Internal Slot     \
         value of the current row to val. */                               \
      result.prop = val_number;                                            \
    }                                                                      \
  }
  READ_ROW(record, temporal_duration_like, days);
  READ_ROW(record, temporal_duration_like, hours);
  READ_ROW(record, temporal_duration_like, microseconds);
  READ_ROW(record, temporal_duration_like, milliseconds);
  READ_ROW(record, temporal_duration_like, minutes);
  READ_ROW(record, temporal_duration_like, months);
  READ_ROW(record, temporal_duration_like, nanoseconds);
  READ_ROW(record, temporal_duration_like, seconds);
  READ_ROW(record, temporal_duration_like, weeks);
  READ_ROW(record, temporal_duration_like, years);
#undef READ_ROW
  // 6. If any is false, then
  if (!any) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR_RETURN_VALUE(
        isolate, NewTypeError(MessageTemplate::kInvalidArgument),
        Nothing<DurationRecord>());
  }
  // 7. Return result.
  return Just(record);
}

// #sec-temporal-tolimitedtemporalduration
Maybe<DurationRecord> ToLimitedTemporalDuration(
    Isolate* isolate, Handle<Object> temporal_duration_like,
    std::set<Unit> disallowed_fields, const char* method) {
  DurationRecord duration;
  // 1. If Type(temporalDurationLike) is not Object, then
  if (!temporal_duration_like->IsJSReceiver()) {
    // a. Let str be ? ToString(temporalDurationLike).
    Handle<String> str;
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(
        isolate, str, Object::ToString(isolate, temporal_duration_like),
        Nothing<DurationRecord>());
    // b. Let duration be ? ParseTemporalDurationString(str).
    Maybe<DurationRecord> maybe_duration =
        ParseTemporalDurationString(isolate, str);
    MAYBE_RETURN(maybe_duration, Nothing<DurationRecord>());
    duration = maybe_duration.FromJust();
  } else {
    // 2. Else,
    // a. Let duration be ? ToTemporalDurationRecord(temporalDurationLike).
    Maybe<DurationRecord> maybe_duration = ToTemporalDurationRecord(
        isolate, Handle<JSReceiver>::cast(temporal_duration_like), method);
    MAYBE_RETURN(maybe_duration, Nothing<DurationRecord>());
    duration = maybe_duration.FromJust();
  }
  // 3. If ! IsValidDuration(duration.[[Years]], duration.[[Months]],
  // duration.[[Weeks]], duration.[[Days]], duration.[[Hours]],
  // duration.[[Minutes]], duration.[[Seconds]], duration.[[Milliseconds]],
  // duration.[[Microseconds]], duration.[[Nanoseconds]]) is false, throw a
  // RangeError exception.
  if (!IsValidDuration(isolate, duration)) {
    THROW_NEW_ERROR_RETURN_VALUE(
        isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
        Nothing<DurationRecord>());
  }

  // 4. For each row of Table 7, except the header row, in table order, do
#define THROW_IF_DISALLOW(d, name, disallowed)                         \
  if ((d.name != 0) && (disallowed_fields.find(Unit::k##disallowed) != \
                        disallowed_fields.end())) {                    \
    THROW_NEW_ERROR_RETURN_VALUE(                                      \
        isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),    \
        Nothing<DurationRecord>());                                    \
  }
  // a. Let prop be the Property value of the current row.
  // b. Let value be duration's internal slot whose name is the Internal Slot
  // value of the current row. c. If value is not 0 and disallowedFields
  // contains prop, then i. Throw a RangeError exception.

  THROW_IF_DISALLOW(duration, days, Day);
  THROW_IF_DISALLOW(duration, hours, Hour);
  THROW_IF_DISALLOW(duration, microseconds, Microsecond);
  THROW_IF_DISALLOW(duration, milliseconds, Millisecond);
  THROW_IF_DISALLOW(duration, minutes, Minute);
  THROW_IF_DISALLOW(duration, months, Month);
  THROW_IF_DISALLOW(duration, nanoseconds, Nanosecond);
  THROW_IF_DISALLOW(duration, seconds, Second);
  THROW_IF_DISALLOW(duration, weeks, Week);
  THROW_IF_DISALLOW(duration, years, Year);
#undef THROW_IF_DISALLOW

  // 5. Return duration.
  return Just(duration);
}

// #sec-temporal-interprettemporaldatetimefields
Maybe<DateTimeRecord> InterpretTemporalDateTimeFields(
    Isolate* isolate, Handle<JSReceiver> calendar, Handle<JSReceiver> fields,
    Handle<JSReceiver> options, const char* method) {
  DateTimeRecord result;
  // 1. Let timeResult be ? ToTemporalTimeRecord(fields).
  Maybe<TimeRecord> maybe_time_result =
      ToTemporalTimeRecord(isolate, fields, method);
  MAYBE_RETURN(maybe_time_result, Nothing<DateTimeRecord>());
  TimeRecord time_result = maybe_time_result.FromJust();
  // 2. Let temporalDate be ? DateFromFields(calendar, fields, options).
  Handle<JSTemporalPlainDate> temporal_date;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, temporal_date,
      DateFromFields(isolate, calendar, fields, options),
      Nothing<DateTimeRecord>());
  // 3. Let overflow be ? ToTemporalOverflow(options).
  Maybe<ShowOverflow> maybe_overflow =
      ToTemporalOverflow(isolate, options, method);
  MAYBE_RETURN(maybe_overflow, Nothing<DateTimeRecord>());
  ShowOverflow overflow = maybe_overflow.FromJust();
  // 4. Let timeResult be ? RegulateTime(timeResult.[[Hour]],
  // timeResult.[[Minute]], timeResult.[[Second]], timeResult.[[Millisecond]],
  // timeResult.[[Microsecond]], timeResult.[[Nanosecond]], overflow).
  result.hour = time_result.hour;
  result.minute = time_result.minute;
  result.second = time_result.second;
  result.millisecond = time_result.millisecond;
  result.microsecond = time_result.microsecond;
  result.nanosecond = time_result.nanosecond;
  Maybe<bool> maybe_regulate_time_result = RegulateTime(
      isolate, &result.hour, &result.minute, &result.second,
      &result.millisecond, &result.microsecond, &result.nanosecond, overflow);
  MAYBE_RETURN(maybe_regulate_time_result, Nothing<DateTimeRecord>());
  // 5. Return the new Record { [[Year]]: temporalDate.[[ISOYear]], [[Month]]:
  // temporalDate.[[ISOMonth]], [[Day]]: temporalDate.[[ISODay]], [[Hour]]:
  // timeResult.[[Hour]], [[Minute]]: timeResult.[[Minute]], [[Second]]:
  // timeResult.[[Second]], [[Millisecond]]: timeResult.[[Millisecond]],
  // [[Microsecond]]: timeResult.[[Microsecond]], [[Nanosecond]]:
  // timeResult.[[Nanosecond]] }.
  result.year = temporal_date->iso_year();
  result.month = temporal_date->iso_month();
  result.day = temporal_date->iso_day();
  return Just(result);
}

// #sec-temporal-totemporaltimerecord
Maybe<TimeRecord> ToTemporalTimeRecord(Isolate* isolate,
                                       Handle<JSReceiver> temporal_time_like,
                                       const char* method) {
  TimeRecord result;
  Factory* factory = isolate->factory();
  // 1. Assert: Type(temporalTimeLike) is Object.
  // 2. Let result be the new Record { [[Hour]]: undefined, [[Minute]]:
  // undefined, [[Second]]: undefined, [[Millisecond]]: undefined,
  // [[Microsecond]]: undefined, [[Nanosecond]]: undefined }.
  // 3. For each row of Table 3, except the header row, in table order, do
#define GET_AND_SET_FIELD(d, s, name)                                          \
  {                                                                            \
    Handle<Object> value;                                                      \
    /* a. Let property be the Property value of the current row. */            \
    /* b. Let value be ? Get(temporalTimeLike, property). */                   \
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(                                          \
        isolate, value,                                                        \
        Object::GetPropertyOrElement(isolate, s, factory->name##_string()),    \
        Nothing<TimeRecord>());                                                \
    /* c. If value is undefined, then */                                       \
    if (value->IsUndefined()) {                                                \
      /* i. Throw a TypeError exception. */                                    \
      THROW_NEW_ERROR_RETURN_VALUE(                                            \
          isolate, NewTypeError(MessageTemplate::kInvalidArgument),            \
          Nothing<TimeRecord>());                                              \
    }                                                                          \
    /* d. Set value to ? ToIntegerThrowOnOInfinity(value). */                  \
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(isolate, value,                           \
                                     ToIntegerThrowOnInfinity(isolate, value), \
                                     Nothing<TimeRecord>());                   \
    d.name = value->Number();                                                  \
  }
  // e. Set result's internal slot whose name is the Internal Slot value of the
  // current row to value.
  GET_AND_SET_FIELD(result, temporal_time_like, hour)
  GET_AND_SET_FIELD(result, temporal_time_like, microsecond)
  GET_AND_SET_FIELD(result, temporal_time_like, millisecond)
  GET_AND_SET_FIELD(result, temporal_time_like, minute)
  GET_AND_SET_FIELD(result, temporal_time_like, nanosecond)
  GET_AND_SET_FIELD(result, temporal_time_like, second)

  // 4. Return result.
  return Just(result);
}

// #sec-temporal-mergelargestunitoption
MaybeHandle<JSObject> MergeLargestUnitOption(Isolate* isolate,
                                             Handle<JSReceiver> options,
                                             Unit largest_unit) {
  // 1. Let merged be ! OrdinaryObjectCreate(%Object.prototype%).
  Handle<JSObject> merged;
  // 2. Let keys be ? EnumerableOwnPropertyNames(options, key).
  // 3. For each element nextKey of keys, do
  // a. Let propValue be ? Get(options, nextKey).
  // b. Perform ! CreateDataPropertyOrThrow(merged, nextKey, propValue).
  JSReceiver::SetOrCopyDataProperties(
      isolate, merged, options, PropertiesEnumerationMode::kEnumerationOrder)
      .Check();

  // 4. Perform ! CreateDataPropertyOrThrow(merged, "largestUnit", largestUnit).
  JSObject::AddProperty(isolate, merged,
                        isolate->factory()->largestUnit_string(),
                        UnitToString(isolate, largest_unit), NONE);
  // 5. Return merged.
  return merged;
}

V8_WARN_UNUSED_RESULT MaybeHandle<JSTemporalPlainDateTime> MoveRelativeDate(
    Isolate* isolate, Handle<JSReceiver> calendar, Handle<Object> relative_to,
    Handle<JSTemporalDuration> duration,
    double* result_days){TEMPORAL_UNIMPLEMENTED(JSTemporalPlainDateTime)}

Maybe<bool> RejectTemporalCalendarType(Isolate* isolate,
                                       Handle<Object> object) {
  // 1. Assert: Type(object) is Object.
  CHECK(object->IsJSReceiver());
  // 2. If object has an [[InitializedTemporalDate]],
  // [[InitializedTemporalDateTime]], [[InitializedTemporalMonthDay]],
  // [[InitializedTemporalTime]], [[InitializedTemporalYearMonth]], or
  // [[InitializedTemporalZonedDateTime]] internal slot, then
  if (object->IsJSTemporalPlainDate() || object->IsJSTemporalPlainDateTime() ||
      object->IsJSTemporalPlainMonthDay() || object->IsJSTemporalPlainTime() ||
      object->IsJSTemporalPlainYearMonth() ||
      object->IsJSTemporalZonedDateTime()) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR_RETURN_VALUE(
        isolate, NewTypeError(MessageTemplate::kInvalidArgument),
        Nothing<bool>());
  }
  return Just(true);
}

MaybeHandle<Object> ToIntegerThrowOnInfinity(Isolate* isolate,
                                             Handle<Object> argument) {
  // 1. Let integer be ? ToIntegerOrInfinity(argument).
  ASSIGN_RETURN_ON_EXCEPTION(isolate, argument,
                             Object::ToInteger(isolate, argument), Object);
  // 2. If integer is +∞ or -∞, throw a RangeError exception.
  if (!std::isfinite(argument->Number())) {
    // a. Throw a RangeError exception.
    THROW_NEW_ERROR(isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
                    Object);
  }
  return argument;
}

MaybeHandle<Object> ToPositiveInteger(Isolate* isolate,
                                      Handle<Object> argument) {
  // 1. Let integer be ? ToInteger(argument).
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, argument, ToIntegerThrowOnInfinity(isolate, argument), Object);
  // 2. If integer ≤ 0, then
  if (NumberToInt32(*argument) <= 0) {
    // a. Throw a RangeError exception.
    THROW_NEW_ERROR(isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
                    Object);
  }
  return argument;
}

}  // namespace temporal
}  // namespace internal
}  // namespace v8
