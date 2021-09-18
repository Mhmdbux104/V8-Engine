// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <iomanip>
#include <sstream>

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#ifdef V8_INTL_SUPPORT
#include "src/objects/intl-objects.h"
#endif  // V8_INTL_SUPPORT
#include "src/objects/js-objects.h"
#include "src/objects/js-temporal-objects-inl.h"
#include "src/objects/js-temporal-operations.h"
#include "src/objects/objects-inl.h"
#include "src/objects/property-descriptor.h"

namespace v8 {
namespace internal {
namespace temporal {
// #sec-temporal-defaultmergefields
MaybeHandle<JSReceiver> DefaultMergeFields(
    Isolate* isolate, Handle<JSReceiver> fields,
    Handle<JSReceiver> additional_fields) {
  Factory* factory = isolate->factory();
  // 1. Let merged be ! OrdinaryObjectCreate(%Object.prototype%).
  Handle<JSObject> merged =
      isolate->factory()->NewJSObject(isolate->object_function());

  // 2. Let originalKeys be ? EnumerableOwnPropertyNames(fields, key).
  Handle<FixedArray> original_keys;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, original_keys,
                             JSReceiver::OwnPropertyKeys(fields), JSReceiver);
  // 3. For each element nextKey of originalKeys, do
  for (int i = 0; i < original_keys->length(); i++) {
    // a. If nextKey is not "month" or "monthCode", then
    if (original_keys->get(i).IsString()) {
      Handle<String> next_key =
          Handle<String>::cast(Handle<Object>(original_keys->get(i), isolate));
      if (!(factory->month_string()->Equals(*(next_key)) ||
            factory->monthCode_string()->Equals(*next_key))) {
        PropertyDescriptor desc;
        Maybe<bool> maybe_desc = JSReceiver::GetOwnPropertyDescriptor(
            isolate, fields, next_key, &desc);
        MAYBE_RETURN(maybe_desc, Handle<JSReceiver>());
        if (maybe_desc.FromJust() && desc.enumerable()) {
          // i. Let propValue be ? Get(fields, nextKey).
          Handle<Object> prop_value;
          ASSIGN_RETURN_ON_EXCEPTION(
              isolate, prop_value,
              JSReceiver::GetProperty(isolate, fields, next_key), JSReceiver);
          // ii. If propValue is not undefined, then
          if (!prop_value->IsUndefined()) {
            // 1. Perform ! CreateDataPropertyOrThrow(merged, nextKey,
            // propValue).
            CHECK(JSReceiver::CreateDataProperty(isolate, merged, next_key,
                                                 prop_value, Just(kDontThrow))
                      .FromJust());
          }
        }
      }
    }
  }
  // 4. Let newKeys be ? EnumerableOwnPropertyNames(additionalFields, key).
  Handle<FixedArray> new_keys;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, new_keys,
                             JSReceiver::OwnPropertyKeys(additional_fields),
                             JSReceiver);
  bool new_keys_has_month = false;
  bool new_keys_has_month_code = false;
  // 5. For each element nextKey of newKeys, do
  for (int i = 0; i < new_keys->length(); i++) {
    if (new_keys->get(i).IsString()) {
      Handle<String> next_key =
          Handle<String>::cast(Handle<Object>(new_keys->get(i), isolate));
      PropertyDescriptor desc;
      Maybe<bool> maybe_desc = JSReceiver::GetOwnPropertyDescriptor(
          isolate, additional_fields, next_key, &desc);
      MAYBE_RETURN(maybe_desc, Handle<JSReceiver>());
      if (maybe_desc.FromJust() && desc.enumerable()) {
        // a. Let propValue be ? Get(additionalFields, nextKey).
        Handle<Object> prop_value;
        ASSIGN_RETURN_ON_EXCEPTION(
            isolate, prop_value,
            JSReceiver::GetProperty(isolate, additional_fields, next_key),
            JSReceiver);
        // b. If propValue is not undefined, then
        if (!prop_value->IsUndefined()) {
          // 1. Perform ! CreateDataPropertyOrThrow(merged, nextKey, propValue).
          CHECK(JSReceiver::CreateDataProperty(isolate, merged, next_key,
                                               prop_value, Just(kDontThrow))
                    .FromJust());
        }
      }
      new_keys_has_month |= factory->month_string()->Equals(*next_key);
      new_keys_has_month_code |= factory->monthCode_string()->Equals(*next_key);
    }
  }
  // 6. If newKeys does not contain either "month" or "monthCode", then
  if (!(new_keys_has_month || new_keys_has_month_code)) {
    // a. Let month be ? Get(fields, "month").
    Handle<Object> month;
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, month,
        JSReceiver::GetProperty(isolate, fields, factory->month_string()),
        JSReceiver);
    // b. If month is not undefined, then
    if (!month->IsUndefined()) {
      // i. Perform ! CreateDataPropertyOrThrow(merged, "month", month).
      CHECK(JSReceiver::CreateDataProperty(isolate, merged,
                                           factory->month_string(), month,
                                           Just(kDontThrow))
                .FromJust());
    }
    // c. Let monthCode be ? Get(fields, "monthCode").
    Handle<Object> month_code;
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, month_code,
        JSReceiver::GetProperty(isolate, fields, factory->monthCode_string()),
        JSReceiver);
    // d. If monthCode is not undefined, then
    if (!month_code->IsUndefined()) {
      // i. Perform ! CreateDataPropertyOrThrow(merged, "monthCode", monthCode).
      CHECK(JSReceiver::CreateDataProperty(isolate, merged,
                                           factory->monthCode_string(),
                                           month_code, Just(kDontThrow))
                .FromJust());
    }
  }
  // 7. Return merged.
  return merged;
}

#define INVOKE_CALENDAR(ret, name, R)                                  \
  /* 1. Assert: Type(calendar) is Object. */                           \
  CHECK(calendar->IsObject());                                         \
  /* 2. Let result be ? Invoke(calendar, #name, « dateLike »). */    \
  Handle<Object> function;                                             \
  ASSIGN_RETURN_ON_EXCEPTION(                                          \
      isolate, function,                                               \
      Object::GetProperty(isolate, calendar,                           \
                          isolate->factory()->name##_string()),        \
      R);                                                              \
  if (!function->IsCallable()) {                                       \
    THROW_NEW_ERROR(isolate,                                           \
                    NewTypeError(MessageTemplate::kCalledNonCallable,  \
                                 isolate->factory()->name##_string()), \
                    R);                                                \
  }                                                                    \
  Handle<Object> argv[] = {date_like};                                 \
  Handle<Object> ret;                                                  \
  ASSIGN_RETURN_ON_EXCEPTION(                                          \
      isolate, ret, Execution::Call(isolate, function, calendar, 1, argv), R);

#define INVOKE_CALENDAR_AND_THROW_UNDEFINED(ret, name, R)                  \
  INVOKE_CALENDAR(ret, name, R)                                            \
  /* 3. If result is undefined, throw a RangeError exception. */           \
  if (ret->IsUndefined()) {                                                \
    THROW_NEW_ERROR(isolate,                                               \
                    NewRangeError(MessageTemplate::kInvalidTimeValue), R); \
  }

#define CALENDAR_ABSTRACT_OPERATION_INT_ACTION(Name, property, Action)       \
  MaybeHandle<Object> Calendar##Name(Isolate* isolate,                       \
                                     Handle<JSReceiver> calendar,            \
                                     Handle<JSReceiver> date_like) {         \
    /* 1. Assert: Type(calendar) is Object.   */                             \
    /* 2. Let result be ? Invoke(calendar, property, « dateLike »). */     \
    /* 3. If result is undefined, throw a RangeError exception. */           \
    INVOKE_CALENDAR_AND_THROW_UNDEFINED(result, property, Object)            \
    /* 4. Return ? ToIntegerOrInfinity(result). */                           \
    ASSIGN_RETURN_ON_EXCEPTION(                                              \
        isolate, result, ToIntegerThrowOnInfinity(isolate, result), Object); \
    return Handle<Smi>(Smi::FromInt(result->Number()), isolate);             \
  }

// #sec-temporal-calendaryear
CALENDAR_ABSTRACT_OPERATION_INT_ACTION(Year, year, ToIntegerThrowOnInfinity)
// #sec-temporal-calendarmonth
CALENDAR_ABSTRACT_OPERATION_INT_ACTION(Month, month, ToPositiveInteger)
// #sec-temporal-calendarday
CALENDAR_ABSTRACT_OPERATION_INT_ACTION(Day, day, ToPositiveInteger)
// #sec-temporal-calendarmonthcode
MaybeHandle<Object> CalendarMonthCode(Isolate* isolate,
                                      Handle<JSReceiver> calendar,
                                      Handle<JSReceiver> date_like) {
  // 1. Assert: Type(calendar) is Object.
  // 2. Let result be ? Invoke(calendar, monthCode , « dateLike »).
  // 3. If result is undefined, throw a RangeError exception.
  INVOKE_CALENDAR_AND_THROW_UNDEFINED(result, monthCode, Object)
  // 4. Return ? ToString(result).
  return Object::ToString(isolate, result);
}

#ifdef V8_INTL_SUPPORT
// #sec-temporal-calendarerayear
MaybeHandle<Object> CalendarEraYear(Isolate* isolate,
                                    Handle<JSReceiver> calendar,
                                    Handle<JSReceiver> date_like) {
  // 1. Assert: Type(calendar) is Object.
  // 2. Let result be ? Invoke(calendar, eraYear , « dateLike »).
  INVOKE_CALENDAR(result, eraYear, Object)
  // 3. If result is not undefined, set result to ? ToIntegerOrInfinity(result).
  if (!result->IsUndefined()) {
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, result, ToIntegerThrowOnInfinity(isolate, result), Object);
  }
  // 4. Return result.
  return result;
}

// #sec-temporal-calendarera
MaybeHandle<Object> CalendarEra(Isolate* isolate, Handle<JSReceiver> calendar,
                                Handle<JSReceiver> date_like) {
  // 1. Assert: Type(calendar) is Object.
  // 2. Let result be ? Invoke(calendar, era , « dateLike »).
  INVOKE_CALENDAR(result, era, Object)
  // 3. If result is not undefined, set result to ? ToString(result).
  if (!result->IsUndefined()) {
    ASSIGN_RETURN_ON_EXCEPTION(isolate, result,
                               Object::ToString(isolate, result), Object);
  }
  // 4. Return result.
  return result;
}

#endif  //  V8_INTL_SUPPORT

#define CALENDAR_ABSTRACT_OPERATION(R, Name, property)                         \
  MaybeHandle<R> Calendar##Name(Isolate* isolate, Handle<JSReceiver> calendar, \
                                Handle<JSReceiver> date_like) {                \
    INVOKE_CALENDAR(result, property, Object)                                  \
    return result;                                                             \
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

MaybeHandle<FixedArray> CalendarFields(Isolate* isolate,
                                       Handle<JSReceiver> calendar,
                                       Handle<FixedArray> field_names) {
  // 1. Let fields be ? GetMethod(calendar, "fields").
  Handle<Object> fields;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, fields,
      Object::GetMethod(calendar, isolate->factory()->fields_string()),
      FixedArray);
  // 2. Let fieldsArray be ! CreateArrayFromList(fieldNames).
  Handle<Object> fields_array =
      isolate->factory()->NewJSArrayWithElements(field_names);
  // 3. If fields is not undefined, then
  if (!fields->IsUndefined()) {
    // a. Set fieldsArray to ? Call(fields, calendar, « fieldsArray »).
    Handle<Object> argv[] = {fields_array};
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, fields_array,
        Execution::Call(isolate, fields, calendar, 1, argv), FixedArray);
  }
  // 4. Return ? IterableToListOfType(fieldsArray, « String »).
  Handle<Object> argv[] = {fields_array};
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, fields_array,
      Execution::CallBuiltin(isolate,
                             isolate->string_fixed_array_from_iterable(),
                             fields_array, 1, argv),
      FixedArray);
  CHECK(fields_array->IsFixedArray());
  return Handle<FixedArray>::cast(fields_array);
}

MaybeHandle<JSReceiver> CalendarMergeFields(
    Isolate* isolate, Handle<JSReceiver> calendar, Handle<JSReceiver> fields,
    Handle<JSReceiver> additional_fields) {
  // 1. Let mergeFields be ? GetMethod(calendar, "mergeFields").
  Handle<Object> merge_fields;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, merge_fields,
      Object::GetMethod(calendar, isolate->factory()->mergeFields_string()),
      JSReceiver);
  // 2. If mergeFields is undefined, then
  if (merge_fields->IsUndefined()) {
    // a. Return ? DefaultMergeFields(fields, additionalFields).
    return DefaultMergeFields(isolate, fields, additional_fields);
  }
  // 3. Return ? Call(mergeFields, calendar, « fields, additionalFields »).
  Handle<Object> argv[] = {fields, additional_fields};
  Handle<Object> result;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, result,
      Execution::Call(isolate, merge_fields, calendar, 2, argv), JSReceiver);
  // See https://github.com/tc39/proposal-temporal/pull/1669
  return Object::ToObject(isolate, result);
}

MaybeHandle<JSTemporalPlainDate> CalendarDateAdd(Isolate* isolate,
                                                 Handle<JSReceiver> calendar,
                                                 Handle<Object> date,
                                                 Handle<Object> duration,
                                                 Handle<Object> options) {
  return CalendarDateAdd(isolate, calendar, date, duration, options,
                         isolate->factory()->undefined_value());
}

MaybeHandle<JSTemporalPlainDate> CalendarDateAdd(
    Isolate* isolate, Handle<JSReceiver> calendar, Handle<Object> date,
    Handle<Object> duration, Handle<Object> options, Handle<Object> date_add) {
  // 1. Assert: Type(calendar) is Object.
  // 2. If dateAdd is not present, set dateAdd to ? GetMethod(calendar,
  // "dateAdd").
  if (date_add->IsUndefined()) {
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, date_add,
        Object::GetMethod(calendar, isolate->factory()->dateAdd_string()),
        JSTemporalPlainDate);
  }
  // 3. Let addedDate be ? Call(dateAdd, calendar, « date, duration, options »).
  Handle<Object> argv[] = {date, duration, options};
  Handle<Object> added_date;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, added_date,
      Execution::Call(isolate, date_add, calendar, 3, argv),
      JSTemporalPlainDate);
  // 4. Perform ? RequireInternalSlot(addedDate, [[InitializedTemporalDate]]).
  if (!added_date->IsJSTemporalPlainDate()) {
    THROW_NEW_ERROR(isolate, NewTypeError(MessageTemplate::kInvalidArgument),
                    JSTemporalPlainDate);
  }
  // 5. Return addedDate.
  return Handle<JSTemporalPlainDate>::cast(added_date);
}

MaybeHandle<JSTemporalDuration> CalendarDateUntil(Isolate* isolate,
                                                  Handle<JSReceiver> calendar,
                                                  Handle<Object> one,
                                                  Handle<Object> two,
                                                  Handle<Object> options) {
  return CalendarDateUntil(isolate, calendar, one, two, options,
                           isolate->factory()->undefined_value());
}

MaybeHandle<JSTemporalDuration> CalendarDateUntil(
    Isolate* isolate, Handle<JSReceiver> calendar, Handle<Object> one,
    Handle<Object> two, Handle<Object> options, Handle<Object> date_until) {
  // 1. Assert: Type(calendar) is Object.
  // 2. If dateUntil is not present, set dateUntil to ? GetMethod(calendar,
  // "dateUntil").
  if (date_until->IsUndefined()) {
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, date_until,
        Object::GetMethod(calendar, isolate->factory()->dateUntil_string()),
        JSTemporalDuration);
  }
  // 3. Let duration be ? Call(dateUntil, calendar, « one, two, options »).
  Handle<Object> argv[] = {one, two, options};
  Handle<Object> duration;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, duration,
      Execution::Call(isolate, date_until, calendar, 3, argv),
      JSTemporalDuration);
  // 4. Perform ? RequireInternalSlot(duration,
  // [[InitializedTemporalDuration]]).
  if (!duration->IsJSTemporalDuration()) {
    THROW_NEW_ERROR(isolate, NewTypeError(MessageTemplate::kInvalidArgument),
                    JSTemporalDuration);
  }
  // 5. Return duration.
  return Handle<JSTemporalDuration>::cast(duration);
}

// 1. Assert: Type(calendar) is Object.
// 2. Assert: Type(fields) is Object.
// a. Assert: Type(options) is Object.
// 3. Let date be ? Invoke(calendar, "dateFromFields", « fields, options »).
// 4. Perform ? RequireInternalSlot(date, [[InitializedTemporalDate]]).
// 5. Return date.
#define IMPL_FROM_FIELDS_ABSTRACT_OPERATION(Name, name)                     \
  MaybeHandle<JSTemporalPlain##Name> Name##FromFields(                      \
      Isolate* isolate, Handle<JSReceiver> calendar,                        \
      Handle<JSReceiver> fields, Handle<Object> options) {                  \
    Handle<Object> function;                                                \
    ASSIGN_RETURN_ON_EXCEPTION(                                             \
        isolate, function,                                                  \
        Object::GetProperty(isolate, calendar,                              \
                            isolate->factory()->name##FromFields_string()), \
        JSTemporalPlain##Name);                                             \
    if (!function->IsCallable()) {                                          \
      THROW_NEW_ERROR(                                                      \
          isolate,                                                          \
          NewTypeError(MessageTemplate::kCalledNonCallable,                 \
                       isolate->factory()->name##FromFields_string()),      \
          JSTemporalPlain##Name);                                           \
    }                                                                       \
    Handle<Object> argv[] = {fields, options};                              \
    Handle<Object> result;                                                  \
    ASSIGN_RETURN_ON_EXCEPTION(                                             \
        isolate, result,                                                    \
        Execution::Call(isolate, function, calendar, 2, argv),              \
        JSTemporalPlain##Name);                                             \
    if (!result->IsJSTemporalPlain##Name()) {                               \
      THROW_NEW_ERROR(isolate,                                              \
                      NewTypeError(MessageTemplate::kInvalidArgument),      \
                      JSTemporalPlain##Name);                               \
    }                                                                       \
    return Handle<JSTemporalPlain##Name>::cast(result);                     \
  }

IMPL_FROM_FIELDS_ABSTRACT_OPERATION(Date, date)
IMPL_FROM_FIELDS_ABSTRACT_OPERATION(YearMonth, yearMonth)
IMPL_FROM_FIELDS_ABSTRACT_OPERATION(MonthDay, monthDay)
#undef IMPL_FROM_FIELDS_ABSTRACT_OPERATION

MaybeHandle<Oddball> CalendarEquals(Isolate* isolate, Handle<JSReceiver> one,
                                    Handle<JSReceiver> two) {
  // 1. If one and two are the same Object value, return true.
  Maybe<bool> maybe_equals = Object::Equals(isolate, one, two);
  MAYBE_RETURN(maybe_equals, Handle<Oddball>());
  if (maybe_equals.FromJust()) {
    return isolate->factory()->true_value();
  }
  // 2. Let calendarOne be ? ToString(one).
  Handle<String> calendar_one;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, calendar_one,
                             Object::ToString(isolate, one), Oddball);
  // 3. Let calendarTwo be ? ToString(two).
  Handle<String> calendar_two;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, calendar_two,
                             Object::ToString(isolate, two), Oddball);
  // 4. If calendarOne is calendarTwo, return true.
  if (String::Equals(isolate, calendar_one, calendar_two)) {
    return isolate->factory()->true_value();
  }
  // 5. Return false.
  return isolate->factory()->false_value();
}

// #sec-temporal-consolidatecalendars
MaybeHandle<JSReceiver> ConsolidateCalendars(Isolate* isolate,
                                             Handle<JSReceiver> one,
                                             Handle<JSReceiver> two) {
  Factory* factory = isolate->factory();
  // 1. If one and two are the same Object value, return two.
  Maybe<bool> maybe_equals = Object::Equals(isolate, one, two);
  MAYBE_RETURN(maybe_equals, Handle<JSReceiver>());
  if (maybe_equals.FromJust()) {
    return two;
  }
  // 2. Let calendarOne be ? ToString(one).
  Handle<String> calendar_one;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, calendar_one,
                             Object::ToString(isolate, one), JSReceiver);
  // 3. Let calendarTwo be ? ToString(two).
  Handle<String> calendar_two;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, calendar_two,
                             Object::ToString(isolate, two), JSReceiver);
  // 4. If calendarOne is calendarTwo, return two.
  if (String::Equals(isolate, calendar_one, calendar_two)) {
    return two;
  }
  // 5. If calendarOne is "iso8601", return two.
  if (String::Equals(isolate, calendar_one, factory->iso8601_string())) {
    return two;
  }
  // 6. If calendarTwo is "iso8601", return one.
  if (String::Equals(isolate, calendar_two, factory->iso8601_string())) {
    return one;
  }
  // 7. Throw a RangeError exception.
  THROW_NEW_ERROR(isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
                  JSReceiver);
}

Maybe<int64_t> GetOffsetNanosecondsFor(Isolate* isolate,
                                       Handle<JSReceiver> time_zone,
                                       Handle<Object> instant) {
  // 1. Let getOffsetNanosecondsFor be ? GetMethod(timeZone,
  // "getOffsetNanosecondsFor").
  Handle<Object> get_offset_nanoseconds_for;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, get_offset_nanoseconds_for,
      Object::GetMethod(time_zone,
                        isolate->factory()->getOffsetNanosecondsFor_string()),
      Nothing<int64_t>());
  // 3. Let offsetNanoseconds be ? Call(getOffsetNanosecondsFor, timeZone, «
  // instant »).
  Handle<Object> argv[] = {instant};
  Handle<Object> offset_nanoseconds_obj;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, offset_nanoseconds_obj,
      Execution::Call(isolate, get_offset_nanoseconds_for, time_zone, 1, argv),
      Nothing<int64_t>());

  // 4. If Type(offsetNanoseconds) is not Number, throw a TypeError exception.
  if (!offset_nanoseconds_obj->IsNumber()) {
    THROW_NEW_ERROR_RETURN_VALUE(
        isolate, NewTypeError(MessageTemplate::kInvalidArgument),
        Nothing<int64_t>());
  }

  // 5. If ! IsIntegralNumber(offsetNanoseconds) is false, throw a RangeError
  // exception.
  double offset_nanoseconds = offset_nanoseconds_obj->Number();
  if ((offset_nanoseconds - std::floor(offset_nanoseconds) != 0)) {
    THROW_NEW_ERROR_RETURN_VALUE(
        isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
        Nothing<int64_t>());
  }

  // 6. Set offsetNanoseconds to ℝ(offsetNanoseconds).
  int64_t offset_nanoseconds_int = R(offset_nanoseconds);
  // 7. If abs(offsetNanoseconds) > 86400 × 109, throw a RangeError exception.
  if (std::abs(offset_nanoseconds_int) > 86400e9) {
    THROW_NEW_ERROR_RETURN_VALUE(
        isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
        Nothing<int64_t>());
  }
  // 8. Return offsetNanoseconds.
  return Just(offset_nanoseconds_int);
}

// #sec-temporal-getiso8601calendar
MaybeHandle<JSTemporalCalendar> GetISO8601Calendar(Isolate* isolate) {
  return CreateTemporalCalendar(isolate, isolate->factory()->iso8601_string());
}

// #sec-temporal-isbuiltincalendar
bool IsBuiltinCalendar(Isolate* isolate, Handle<String> id) {
  // 1. If id is not "iso8601", return false.
  // 2. Return true
  return isolate->factory()->iso8601_string()->Equals(*id);
}

bool IsUTC(Isolate* isolate, Handle<String> time_zone) {
  // 1. Assert: Type(timeZone) is String.
  // 2. Let tzText be ! StringToCodePoints(timeZone).
  // 3. Let tzUpperText be the result of toUppercase(tzText), according to the
  // Unicode Default Case Conversion algorithm.
  // 4. Let tzUpper be ! CodePointsToString(tzUpperText).
  // 5. If tzUpper and "UTC" are the same sequence of code points, return true.
  // 6. Return false.
  if (time_zone->length() != 3) return false;
  std::unique_ptr<char[]> p = time_zone->ToCString();
  return (p[0] == u'U' || p[0] == u'u') && (p[1] == u'T' || p[1] == u't') &&
         (p[2] == u'C' || p[2] == u'c');
}

bool IsUTC(Isolate* isolate, const std::string& time_zone) {
  if (time_zone.length() != 3) return false;
  return (time_zone[0] == u'U' || time_zone[0] == u'u') &&
         (time_zone[1] == u'T' || time_zone[1] == u't') &&
         (time_zone[2] == u'C' || time_zone[2] == u'c');
}

#ifdef V8_INTL_SUPPORT
bool IsValidTimeZoneName(Isolate* isolate, Handle<String> time_zone) {
  return IsValidTimeZoneName(isolate, time_zone->ToCString().get());
}

bool IsValidTimeZoneName(Isolate* isolate, const std::string& time_zone) {
  return Intl::IsValidTimeZoneName(isolate, time_zone);
}

Handle<String> CanonicalizeTimeZoneName(Isolate* isolate,
                                        Handle<String> identifier) {
  std::string canonicalized =
      CanonicalizeTimeZoneName(isolate, identifier->ToCString().get());
  return isolate->factory()->NewStringFromAsciiChecked(canonicalized.c_str());
}

std::string CanonicalizeTimeZoneName(Isolate* isolate,
                                     const std::string& identifier) {
  return Intl::CanonicalizeTimeZoneName(isolate, identifier);
}

#else   // V8_INTL_SUPPORT
// #sec-isvalidtimezonename
bool IsValidTimeZoneName(Isolate* isolate, Handle<String> time_zone) {
  return IsUTC(isolate, time_zone);
}
bool IsValidTimeZoneName(Isolate* isolate, const std::string& time_zone) {
  return IsUTC(isolate, time_zone);
}
// #sec-canonicalizetimezonename
Handle<String> CanonicalizeTimeZoneName(Isolate* isolate,
                                        Handle<String> identifier) {
  return isolate->factory()->UTC_string();
}

std::string CanonicalizeTimeZoneName(Isolate* isolate,
                                     const std::string& identifier) {
  std::string utc("UTC");
  return utc;
}
#endif  // V8_INTL_SUPPORT

// #sec-temporal-timezoneequals
Maybe<bool> TimeZoneEquals(Isolate* isolate, Handle<Object> one,
                           Handle<Object> two) {
  // 1. If one and two are the same Object value, return true.
  Maybe<bool> maybe_obj_equals = Object::Equals(isolate, one, two);
  MAYBE_RETURN(maybe_obj_equals, Nothing<bool>());
  if (maybe_obj_equals.FromJust()) {
    return Just(true);
  }
  // 2. Let timeZoneOne be ? ToString(one).
  Handle<String> time_zone_one;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, time_zone_one, Object::ToString(isolate, one), Nothing<bool>());
  // 3. Let timeZoneTwo be ? ToString(two).
  Handle<String> time_zone_two;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, time_zone_two, Object::ToString(isolate, two), Nothing<bool>());
  // 4. If timeZoneOne is timeZoneTwo, return true.
  if (String::Equals(isolate, time_zone_one, time_zone_two)) {
    return Just(true);
  }
  // 5. Return false.
  return Just(false);
}

MaybeHandle<Oddball> IsValidTemporalCalendarField(
    Isolate* isolate, Handle<String> string, Handle<FixedArray> fields_name) {
  Factory* factory = isolate->factory();
  if (!(string->Equals(*(factory->year_string())) ||
        string->Equals(*(factory->month_string())) ||
        string->Equals(*(factory->monthCode_string())) ||
        string->Equals(*(factory->day_string())) ||
        string->Equals(*(factory->hour_string())) ||
        string->Equals(*(factory->minute_string())) ||
        string->Equals(*(factory->second_string())) ||
        string->Equals(*(factory->millisecond_string())) ||
        string->Equals(*(factory->microsecond_string())) ||
        string->Equals(*(factory->nanosecond_string())))) {
    return isolate->factory()->false_value();
  }
  for (int i = 0; i < fields_name->length(); i++) {
    Object item = fields_name->get(i);
    CHECK(item.IsString());
    if (string->Equals(String::cast(item))) {
      return isolate->factory()->false_value();
    }
  }
  return isolate->factory()->true_value();
}

}  // namespace temporal
}  // namespace internal
}  // namespace v8
