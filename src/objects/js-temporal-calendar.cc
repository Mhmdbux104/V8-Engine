// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-temporal-calendar.h"

#include <iomanip>
#include <sstream>

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-objects.h"
#include "src/objects/js-temporal-calendar-inl.h"
#include "src/objects/js-temporal-duration-inl.h"
#include "src/objects/js-temporal-plain-date-inl.h"
#include "src/objects/js-temporal-plain-date-time-inl.h"
#include "src/objects/js-temporal-plain-month-day-inl.h"
#include "src/objects/js-temporal-plain-time-inl.h"
#include "src/objects/js-temporal-plain-year-month-inl.h"
#include "src/objects/js-temporal-zoned-date-time-inl.h"
#include "src/objects/js-temporal.h"
#include "src/objects/objects-inl.h"
#include "src/objects/property-descriptor.h"

namespace v8 {
namespace internal {
using temporal::AddISODate;
using temporal::DifferenceISODate;
using temporal::IsISOLeapYear;
using temporal::ISODaysInMonth;
using temporal::ISODaysInYear;
using temporal::IsValidISODate;
using temporal::IsValidISOMonth;
using temporal::RegulateISODate;
using temporal::ToIntegerThrowOnInfinity;
using temporal::ToISODayOfWeek;
using temporal::ToISODayOfYear;
using temporal::ToISOWeekOfYear;
using temporal::ToPositiveInteger;
using temporal::converter::ToTemporalCalendar;
using temporal::converter::ToTemporalDate;
using temporal::converter::ToTemporalDuration;
using temporal::creator::CreateTemporalCalendar;
using temporal::creator::CreateTemporalDate;
using temporal::creator::CreateTemporalDuration;
using temporal::creator::CreateTemporalMonthDay;
using temporal::creator::CreateTemporalYearMonth;
using temporal::fields::PrepareTemporalFields;
using temporal::options::GetOptionsObject;
using temporal::options::ShowOverflow;
using temporal::options::ToLargestTemporalUnit;
using temporal::options::ToTemporalOverflow;
using temporal::options::Unit;

namespace {

// #sec-temporal-defaultmergefields
MaybeHandle<JSReceiver> DefaultMergeFields(
    Isolate* isolate, Handle<JSReceiver> fields,
    Handle<JSReceiver> additional_fields) {
  Factory* factory = isolate->factory();
  // 1. Let merged be ! OrdinaryObjectCreate(%Object.prototype%).
  Handle<JSObject> merged = isolate->factory()->NewJSObjectWithNullProto();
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

// #sec-temporal-regulateisoyearmonth
Maybe<bool> RegulateISOYearMonth(Isolate* isolate, int32_t* year,
                                 int32_t* month, ShowOverflow overflow) {
  // 1. Assert: year and month are integers.
  // 2. Assert: overflow is either "constrain" or "reject".
  switch (overflow) {
    // 3. If overflow is "constrain", then
    case ShowOverflow::kConstrain:
      // a. Return ! ConstrainISOYearMonth(year, month).
      *month = std::max(std::min(*month, 12), 1);
      return Just(true);
    // 4. If overflow is "reject", then
    case ShowOverflow::kReject:
      // a. If ! IsValidISOMonth(month) is false, throw a RangeError exception.
      if (!IsValidISOMonth(isolate, *month)) {
        THROW_NEW_ERROR_RETURN_VALUE(
            isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
            Nothing<bool>());
      }
      // b. Return the new Record { [[Year]]: year, [[Month]]: month }.
      return Just(true);
    default:
      UNREACHABLE();
  }
}

// #sec-temporal-resolveisomonth
Maybe<int32_t> ResolveISOMonth(Isolate* isolate, Handle<JSReceiver> fields) {
  Factory* factory = isolate->factory();
  // 1. Let month be ? Get(fields, "month").
  Handle<Object> month_obj;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, month_obj,
      Object::GetPropertyOrElement(isolate, fields, factory->month_string()),
      Nothing<int32_t>());
  // 2. Let monthCode be ? Get(fields, "monthCode").
  Handle<Object> month_code_obj;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, month_code_obj,
      Object::GetPropertyOrElement(isolate, fields,
                                   factory->monthCode_string()),
      Nothing<int32_t>());
  // 3. If monthCode is undefined, then
  if (month_code_obj->IsUndefined(isolate)) {
    // a. If month is undefined, throw a TypeError exception.
    if (month_obj->IsUndefined(isolate)) {
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate, NewTypeError(MessageTemplate::kInvalidArgument),
          Nothing<int32_t>());
    }
    // b. Return month.
    return Just(FastD2I(floor(month_obj->Number())));
  }
  // 4. Assert: Type(monthCode) is String.
  CHECK(month_code_obj->IsString());
  Handle<String> month_code;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(isolate, month_code,
                                   Object::ToString(isolate, month_code_obj),
                                   Nothing<int32_t>());
  std::unique_ptr<char[]> month_code_cstr = month_code->ToCString();
  // 5. Let monthLength be the length of monthCode.
  // 6. If monthLength is not 3, throw a RangeError exception.
  if (std::strlen(month_code_cstr.get()) != 3) {
    THROW_NEW_ERROR_RETURN_VALUE(
        isolate,
        NewRangeError(MessageTemplate::kPropertyValueOutOfRange,
                      factory->monthCode_string()),
        Nothing<int32_t>());
  }
  // 7. Let numberPart be the substring of monthCode from 1.
  // 8. Set numberPart to ! ToIntegerOrInfinity(numberPart).
  int32_t number_part;
  if (!month_obj->IsUndefined()) {
    number_part = FastD2I(floor(month_obj->Number()));
    std::ostringstream month_stream;
    month_stream << "M" << std::setfill('0') << std::setw(2) << number_part;
    // 10. If month is not undefined, and month ≠ numberPart, then
    if (month_stream.str() != month_code_cstr.get() || number_part <= 0 ||
        number_part >= 12) {
      // a. Throw a RangeError exception.
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate,
          NewRangeError(MessageTemplate::kPropertyValueOutOfRange,
                        factory->monthCode_string()),
          Nothing<int32_t>());
    }
  } else {
    // 11. If ! SameValueNonNumeric(monthCode, ! BuildISOMonthCode(numberPart))
    // is false, then
    if ((month_code_cstr[0] == 'M') &&
        // 9. If numberPart < 1 or numberPart > 12, throw a RangeError
        // exception.
        ((month_code_cstr[1] == '0' && '1' <= month_code_cstr[2] &&
          month_code_cstr[2] <= '9') ||
         (month_code_cstr[1] == '1' && '0' <= month_code_cstr[2] &&
          month_code_cstr[2] <= '2'))) {
      number_part = 10 * static_cast<int32_t>(month_code_cstr[1] - '0') +
                    static_cast<int32_t>(month_code_cstr[2] - '0');
      CHECK_GE(number_part, 1);
      CHECK_LE(number_part, 12);
    } else {
      // a. Throw a RangeError exception.
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate,
          NewRangeError(MessageTemplate::kPropertyValueOutOfRange,
                        factory->monthCode_string()),
          Nothing<int32_t>());
    }
  }
  // 12. Return numberPart.
  return Just(number_part);
}

Maybe<bool> ISODateFromFields(Isolate* isolate, Handle<JSReceiver> fields,
                              Handle<JSReceiver> options, int32_t* year,
                              int32_t* month, int32_t* day) {
  Factory* factory = isolate->factory();

  // 1. Assert: Type(fields) is Object.
  // 2. Let overflow be ? ToTemporalOverflow(options).
  Maybe<ShowOverflow> maybe_overflow = ToTemporalOverflow(
      isolate, options, "Temporal.Calendar.prototype.dateFromFields");
  MAYBE_RETURN(maybe_overflow, Nothing<bool>());
  // 3. Set fields to ? PrepareTemporalFields(fields, « "day", "month",
  // "monthCode", "year" », «»).
  Handle<FixedArray> field_names = factory->NewFixedArray(4);
  field_names->set(0, *(factory->day_string()));
  field_names->set(1, *(factory->month_string()));
  field_names->set(2, *(factory->monthCode_string()));
  field_names->set(3, *(factory->year_string()));
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, fields,
      PrepareTemporalFields(isolate, fields, field_names, false, false),
      Nothing<bool>());

  // 4. Let year be ? Get(fields, "year").
  Handle<Object> year_obj;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, year_obj,
      Object::GetPropertyOrElement(isolate, fields, factory->year_string()),
      Nothing<bool>());
  // 5. If year is undefined, throw a TypeError exception.
  if (year_obj->IsUndefined(isolate)) {
    THROW_NEW_ERROR_RETURN_VALUE(
        isolate, NewTypeError(MessageTemplate::kInvalidArgument),
        Nothing<bool>());
  }
  *year = FastD2I(floor(year_obj->Number()));

  // 6. Let month be ? ResolveISOMonth(fields).
  Maybe<int32_t> maybe_month = ResolveISOMonth(isolate, fields);
  MAYBE_RETURN(maybe_month, Nothing<bool>());
  *month = maybe_month.FromJust();

  // 7. Let day be ? Get(fields, "day").
  Handle<Object> day_obj;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, day_obj,
      Object::GetPropertyOrElement(isolate, fields, factory->day_string()),
      Nothing<bool>());
  // 8. If day is undefined, throw a TypeError exception.
  if (day_obj->IsUndefined(isolate)) {
    THROW_NEW_ERROR_RETURN_VALUE(
        isolate, NewTypeError(MessageTemplate::kInvalidArgument),
        Nothing<bool>());
  }
  *day = FastD2I(floor(day_obj->Number()));
  // 9. Return ? RegulateISODate(year, month, day, overflow).
  return RegulateISODate(isolate, year, month, day, maybe_overflow.FromJust());
}

Maybe<bool> ISOYearMonthFromFields(Isolate* isolate, Handle<JSReceiver> fields,
                                   Handle<JSReceiver> options, int32_t* year,
                                   int32_t* month, int32_t* reference_iso_day) {
  Factory* factory = isolate->factory();
  // 1. Assert: Type(fields) is Object.
  // 2. Let overflow be ? ToTemporalOverflow(options).
  Maybe<ShowOverflow> maybe_overflow = ToTemporalOverflow(
      isolate, options, "Temporal.Calendar.prototype.yearMonthFromFields");
  MAYBE_RETURN(maybe_overflow, Nothing<bool>());
  // 3. Set fields to ? PrepareTemporalFields(fields, « "month", "monthCode",
  // "year" », «»).
  Handle<FixedArray> field_names = factory->NewFixedArray(3);
  field_names->set(0, *(factory->month_string()));
  field_names->set(1, *(factory->monthCode_string()));
  field_names->set(2, *(factory->year_string()));
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, fields,
      PrepareTemporalFields(isolate, fields, field_names, false, false),
      Nothing<bool>());

  // 4. Let year be ? Get(fields, "year").
  Handle<Object> year_obj;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, year_obj,
      Object::GetPropertyOrElement(isolate, fields, factory->year_string()),
      Nothing<bool>());
  // 5. If year is undefined, throw a TypeError exception.
  if (year_obj->IsUndefined(isolate)) {
    THROW_NEW_ERROR_RETURN_VALUE(
        isolate, NewTypeError(MessageTemplate::kInvalidArgument),
        Nothing<bool>());
  }
  *year = FastD2I(floor(year_obj->Number()));
  // 6. Let month be ? ResolveISOMonth(fields).
  Maybe<int32_t> maybe_month = ResolveISOMonth(isolate, fields);
  MAYBE_RETURN(maybe_month, Nothing<bool>());
  *month = maybe_month.FromJust();
  // 7. Let result be ? RegulateISOYearMonth(year, month, overflow).
  // 8. Return the new Record { [[Year]]: result.[[Year]], [[Month]]:
  // result.[[Month]], [[ReferenceISODay]]: 1 }.
  *reference_iso_day = 1;
  return RegulateISOYearMonth(isolate, year, month, maybe_overflow.FromJust());
}

Maybe<bool> ISOMonthDayFromFields(Isolate* isolate, Handle<JSReceiver> fields,
                                  Handle<JSReceiver> options, int32_t* month,
                                  int32_t* day, int32_t* reference_iso_year) {
  Factory* factory = isolate->factory();
  // 1. Assert: Type(fields) is Object.
  // 2. Let overflow be ? ToTemporalOverflow(options).
  Maybe<ShowOverflow> maybe_overflow = ToTemporalOverflow(
      isolate, options, "Temporal.Calendar.prototype.monthDayFromFields");
  MAYBE_RETURN(maybe_overflow, Nothing<bool>());
  // 3. Set fields to ? PrepareTemporalFields(fields, « "day", "month",
  // "monthCode", "year" », «»).
  Handle<FixedArray> field_names = factory->NewFixedArray(4);
  field_names->set(0, *(factory->day_string()));
  field_names->set(1, *(factory->month_string()));
  field_names->set(2, *(factory->monthCode_string()));
  field_names->set(3, *(factory->year_string()));
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, fields,
      PrepareTemporalFields(isolate, fields, field_names, false, false),
      Nothing<bool>());
  // 4. Let month be ? Get(fields, "month").
  Handle<Object> month_obj;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, month_obj,
      Object::GetPropertyOrElement(isolate, fields, factory->month_string()),
      Nothing<bool>());
  // 5. Let monthCode be ? Get(fields, "monthCode").
  Handle<Object> month_code_obj;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, month_code_obj,
      Object::GetPropertyOrElement(isolate, fields,
                                   factory->monthCode_string()),
      Nothing<bool>());
  // 6. Let year be ? Get(fields, "year").
  Handle<Object> year_obj;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, year_obj,
      Object::GetPropertyOrElement(isolate, fields, factory->year_string()),
      Nothing<bool>());
  // 7. If month is not undefined, and monthCode and year are both undefined,
  // then
  if ((!month_obj->IsUndefined(isolate)) &&
      (month_code_obj->IsUndefined(isolate) &&
       year_obj->IsUndefined(isolate))) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR_RETURN_VALUE(
        isolate, NewTypeError(MessageTemplate::kInvalidArgument),
        Nothing<bool>());
  }
  // 8. Set month to ? ResolveISOMonth(fields).
  Maybe<int32_t> maybe_month = ResolveISOMonth(isolate, fields);
  MAYBE_RETURN(maybe_month, Nothing<bool>());
  *month = maybe_month.FromJust();
  // 9. Let day be ? Get(fields, "day").
  Handle<Object> day_obj;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, day_obj,
      Object::GetPropertyOrElement(isolate, fields, factory->day_string()),
      Nothing<bool>());
  // 10. If day is undefined, throw a TypeError exception.
  if (day_obj->IsUndefined(isolate)) {
    THROW_NEW_ERROR_RETURN_VALUE(
        isolate, NewTypeError(MessageTemplate::kInvalidArgument),
        Nothing<bool>());
  }
  *day = FastD2I(floor(day_obj->Number()));
  // 11. Let referenceISOYear be 1972 (the first leap year after the Unix
  // epoch).
  *reference_iso_year = 1972;
  // 12. If monthCode is undefined, then
  if (month_code_obj->IsUndefined(isolate)) {
    int32_t year = FastD2I(floor(year_obj->Number()));
    // a. Let result be ? RegulateISODate(year, month, day, overflow).
    return RegulateISODate(isolate, &year, month, day,
                           maybe_overflow.FromJust());
  } else {
    // 13. Else,
    // a. Let result be ? RegulateISODate(referenceISOYear, month, day,
    // overflow).
    return RegulateISODate(isolate, reference_iso_year, month, day,
                           maybe_overflow.FromJust());
  }
  // 14. Return the new Record { [[Month]]: result.[[Month]], [[Day]]:
  // result.[[Day]], [[ReferenceISOYear]]: referenceISOYear }.
}

}  // namespace

// #sec-temporal-isbuiltincalendar
bool JSTemporalCalendar::IsBuiltinCalendar(Isolate* isolate,
                                           Handle<String> id) {
  // 1. If id is not "iso8601", return false.
  // 2. Return true
  return isolate->factory()->iso8601_string()->Equals(*id);
}

// #sec-temporal.calendar
MaybeHandle<JSTemporalCalendar> JSTemporalCalendar::Constructor(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    Handle<Object> identifier_obj) {
  // 1. If NewTarget is undefined, then
  if (new_target->IsUndefined(isolate)) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR(isolate,
                    NewTypeError(MessageTemplate::kConstructorNotFunction,
                                 isolate->factory()->NewStringFromStaticChars(
                                     "Temporal.Calendar")),
                    JSTemporalCalendar);
  }
  // 2. Set identifier to ? ToString(identifier).
  Handle<String> identifier;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, identifier,
                             Object::ToString(isolate, identifier_obj),
                             JSTemporalCalendar);
  // 3. If ! IsBuiltinCalendar(id) is false, then
  if (!IsBuiltinCalendar(isolate, identifier)) {
    THROW_NEW_ERROR(
        isolate, NewRangeError(MessageTemplate::kInvalidCalendar, identifier),
        JSTemporalCalendar);
  }
  // a. Throw a RangeError exception.
  return CreateTemporalCalendar(isolate, target, new_target, identifier);
}

// #sec-temporal.calendar.from
MaybeHandle<JSReceiver> JSTemporalCalendar::From(Isolate* isolate,
                                                 Handle<Object> item) {
  // 1. Return ? ToTemporalCalendar(item).
  return ToTemporalCalendar(isolate, item);
}

// #sec-temporal.calendar.prototype.datefromfields
MaybeHandle<JSTemporalPlainDate> JSTemporalCalendar::DateFromFields(
    Isolate* isolate, Handle<JSTemporalCalendar> calendar,
    Handle<Object> fields_obj, Handle<Object> options_obj) {
  // 1. Let calendar be the this value.
  // 2. Perform ? RequireInternalSlot(calendar,
  // [[InitializedTemporalCalendar]]).
  // 3. Assert: calendar.[[Identifier]] is "iso8601".
  // 4. If Type(fields) is not Object, throw a TypeError exception.
  const char* service = "Temporal.Calendar.prototype.dateFromFields";
  if (!fields_obj->IsJSReceiver()) {
    THROW_NEW_ERROR(
        isolate,
        NewTypeError(MessageTemplate::kCalledOnNonObject,
                     isolate->factory()->NewStringFromAsciiChecked(service)),
        JSTemporalPlainDate);
  }
  Handle<JSReceiver> fields = Handle<JSReceiver>::cast(fields_obj);

  // 5. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, options_obj, service),
                             JSTemporalPlainDate);
  // 6. Let result be ? ISODateFromFields(fields, options).
  int32_t year;
  int32_t month;
  int32_t day;
  Maybe<bool> maybe_result =
      ISODateFromFields(isolate, fields, options, &year, &month, &day);
  MAYBE_RETURN(maybe_result, Handle<JSTemporalPlainDate>());
  // 7. Return ? CreateTemporalDate(result.[[Year]], result.[[Month]],
  // result.[[Day]], calendar).
  return CreateTemporalDate(isolate, year, month, day, calendar);
}

// #sec-temporal.calendar.prototype.yearmonthfromfields
MaybeHandle<JSTemporalPlainYearMonth> JSTemporalCalendar::YearMonthFromFields(
    Isolate* isolate, Handle<JSTemporalCalendar> calendar,
    Handle<Object> fields_obj, Handle<Object> options_obj) {
  // 1. Let calendar be the this value.
  // 2. Perform ? RequireInternalSlot(calendar,
  // [[InitializedTemporalCalendar]]).
  // 3. Assert: calendar.[[Identifier]] is "iso8601".
  const char* service = "Temporal.Calendar.prototype.yearMonthFromFields";
  // 4. If Type(fields) is not Object, throw a TypeError exception.
  if (!fields_obj->IsJSReceiver()) {
    THROW_NEW_ERROR(
        isolate,
        NewTypeError(MessageTemplate::kCalledOnNonObject,
                     isolate->factory()->NewStringFromAsciiChecked(service)),
        JSTemporalPlainYearMonth);
  }
  Handle<JSReceiver> fields = Handle<JSReceiver>::cast(fields_obj);
  // 5. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, options_obj, service),
                             JSTemporalPlainYearMonth);
  // 6. Let result be ? ISOYearMonthFromFields(fields, options).
  int32_t year;
  int32_t month;
  int32_t reference_iso_day;
  Maybe<bool> maybe_result = ISOYearMonthFromFields(
      isolate, fields, options, &year, &month, &reference_iso_day);
  MAYBE_RETURN(maybe_result, Handle<JSTemporalPlainYearMonth>());
  // 7. Return ? CreateTemporalYearMonth(result.[[Year]], result.[[Month]],
  // calendar, result.[[ReferenceISODay]]).
  return CreateTemporalYearMonth(isolate, year, month, calendar,
                                 reference_iso_day);
}

// #sec-temporal.calendar.prototype.monthdayfromfields
MaybeHandle<JSTemporalPlainMonthDay> JSTemporalCalendar::MonthDayFromFields(
    Isolate* isolate, Handle<JSTemporalCalendar> calendar,
    Handle<Object> fields_obj, Handle<Object> options_obj) {
  // 1. Let calendar be the this value.
  // 2. Perform ? RequireInternalSlot(calendar,
  // [[InitializedTemporalCalendar]]).
  // 3. Assert: calendar.[[Identifier]] is "iso8601".
  const char* service = "Temporal.Calendar.prototype.monthDayFromFields";
  // 4. If Type(fields) is not Object, throw a TypeError exception.
  if (!fields_obj->IsJSReceiver()) {
    THROW_NEW_ERROR(
        isolate,
        NewTypeError(MessageTemplate::kCalledOnNonObject,
                     isolate->factory()->NewStringFromAsciiChecked(service)),
        JSTemporalPlainMonthDay);
  }
  Handle<JSReceiver> fields = Handle<JSReceiver>::cast(fields_obj);
  // 5. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, options_obj, service),
                             JSTemporalPlainMonthDay);
  // 6. Let result be ? ISOMonthDayFromFields(fields, options).
  int32_t reference_iso_year;
  int32_t month;
  int32_t day;
  Maybe<bool> maybe_result = ISOMonthDayFromFields(
      isolate, fields, options, &month, &day, &reference_iso_year);
  MAYBE_RETURN(maybe_result, Handle<JSTemporalPlainMonthDay>());
  // 7. Return ? CreateTemporalMonthDay(result.[[Month]], result.[[Day]],
  // calendar, result.[[ReferenceISOYear]]).
  return CreateTemporalMonthDay(isolate, month, day, calendar,
                                reference_iso_year);
}

// #sec-temporal.calendar.prototype.dateadd
MaybeHandle<JSTemporalPlainDate> JSTemporalCalendar::DateAdd(
    Isolate* isolate, Handle<JSTemporalCalendar> calendar,
    Handle<Object> date_obj, Handle<Object> duration_obj,
    Handle<Object> options_obj) {
  const char* service = "Temporal.Calendar.prototype.dateAdd";
  // 1. Let calendar be the this value.
  // 2. Perform ? RequireInternalSlot(calendar,
  // [[InitializedTemporalCalendar]]).
  // 3. Assert: calendar.[[Identifier]] is "iso8601".
  // 4. Set date to ? ToTemporalDate(date).
  Handle<JSTemporalPlainDate> date;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, date, ToTemporalDate(isolate, date_obj),
                             JSTemporalPlainDate);
  // 5. Set duration to ? ToTemporalDuration(duration).
  Handle<JSTemporalDuration> duration;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, duration,
                             ToTemporalDuration(isolate, duration_obj),
                             JSTemporalPlainDate);
  // 6. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, options_obj, service),
                             JSTemporalPlainDate);
  // 7. Let overflow be ? ToTemporalOverflow(options).
  Maybe<ShowOverflow> maybe_overflow =
      ToTemporalOverflow(isolate, options, service);
  MAYBE_RETURN(maybe_overflow, Handle<JSTemporalPlainDate>());
  // 8. Let result be ? AddISODate(date.[[ISOYear]], date.[[ISOMonth]],
  // date.[[ISODay]], duration.[[Years]], duration.[[Months]],
  // duration.[[Weeks]], duration.[[Days]], overflow).
  int32_t year, month, day;
  Maybe<bool> maybe_result = AddISODate(
      isolate, date->iso_year(), date->iso_month(), date->iso_day(),
      duration->years(), duration->months(), duration->weeks(),
      duration->days(), maybe_overflow.FromJust(), &year, &month, &day);
  MAYBE_RETURN(maybe_result, Handle<JSTemporalPlainDate>());

  // 9. Return ? CreateTemporalDate(result.[[Year]], result.[[Month]],
  // result.[[Day]], calendar).
  return CreateTemporalDate(isolate, year, month, day, calendar);
}

// #sec-temporal.calendar.prototype.dateuntil
MaybeHandle<JSTemporalDuration> JSTemporalCalendar::DateUntil(
    Isolate* isolate, Handle<JSTemporalCalendar> calendar,
    Handle<Object> one_obj, Handle<Object> two_obj,
    Handle<Object> options_obj) {
  const char* service = "Temporal.Calendar.prototype.dateUntil";
  // 1. Let calendar be the this value.
  // 2. Perform ? RequireInternalSlot(calendar,
  // [[InitializedTemporalCalendar]]).
  // 3. Assert: calendar.[[Identifier]] is "iso8601".
  // 4. Set one to ? ToTemporalDate(one).
  Handle<JSTemporalPlainDate> one;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, one, ToTemporalDate(isolate, one_obj),
                             JSTemporalDuration);
  // 5. Set two to ? ToTemporalDate(two).
  Handle<JSTemporalPlainDate> two;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, two, ToTemporalDate(isolate, two_obj),
                             JSTemporalDuration);
  // 6. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, options_obj, service),
                             JSTemporalDuration);
  // 7. Let largestUnit be ? ToLargestTemporalUnit(options, « "hour", "minute",
  // "second", "millisecond", "microsecond", "nanosecond" », "auto", "day").
  Maybe<Unit> maybe_largest_unit = ToLargestTemporalUnit(
      isolate, options,
      std::set<Unit>({Unit::kHour, Unit::kMinute, Unit::kSecond,
                      Unit::kMillisecond, Unit::kMicrosecond,
                      Unit::kNanosecond}),
      Unit::kAuto, Unit::kDay, service);
  MAYBE_RETURN(maybe_largest_unit, Handle<JSTemporalDuration>());
  // 8. Let result be ! DifferenceISODate(one.[[ISOYear]], one.[[ISOMonth]],
  // one.[[ISODay]], two.[[ISOYear]], two.[[ISOMonth]], two.[[ISODay]],
  // largestUnit).
  int32_t years, months, weeks, days;
  Maybe<bool> maybe_result = DifferenceISODate(
      isolate, one->iso_year(), one->iso_month(), one->iso_day(),
      two->iso_year(), two->iso_month(), two->iso_day(),
      maybe_largest_unit.FromJust(), &years, &months, &weeks, &days,
      "Temporal.Calendar.prototype.dateUntil");
  MAYBE_RETURN(maybe_result, Handle<JSTemporalDuration>());
  // 9. Return ? CreateTemporalDuration(result.[[Years]], result.[[Months]],
  // result.[[Weeks]], result.[[Days]], 0, 0, 0, 0, 0, 0).
  return CreateTemporalDuration(isolate, years, months, weeks, days, 0, 0, 0, 0,
                                0, 0);
}

#define GET_FROM_DATE_AND_YEAR_MONTH(name, RT)                                 \
  if (temporal_date_like->IsJSTemporalPlainDate()) {                           \
    name = Handle<JSTemporalPlainDate>::cast(temporal_date_like)->name();      \
  } else if (temporal_date_like->IsJSTemporalPlainYearMonth()) {               \
    name = Handle<JSTemporalPlainYearMonth>::cast(temporal_date_like)->name(); \
  } else {                                                                     \
    /* a. Set temporalDateLike to ? ToTemporalDate(temporalDateLike). */       \
    Handle<JSTemporalPlainDate> date;                                          \
    ASSIGN_RETURN_ON_EXCEPTION(                                                \
        isolate, date, ToTemporalDate(isolate, temporal_date_like), RT);       \
    name = date->name();                                                       \
  }

#define GET_FROM_DATE_AND_MONTH_DAY(name, RT)                                 \
  if (temporal_date_like->IsJSTemporalPlainDate()) {                          \
    name = Handle<JSTemporalPlainDate>::cast(temporal_date_like)->name();     \
  } else if (temporal_date_like->IsJSTemporalPlainMonthDay()) {               \
    name = Handle<JSTemporalPlainMonthDay>::cast(temporal_date_like)->name(); \
  } else {                                                                    \
    /* a. Set temporalDateLike to ? ToTemporalDate(temporalDateLike). */      \
    Handle<JSTemporalPlainDate> date;                                         \
    ASSIGN_RETURN_ON_EXCEPTION(                                               \
        isolate, date, ToTemporalDate(isolate, temporal_date_like), RT);      \
    name = date->name();                                                      \
  }

#define GET_FROM_DATE_AND_YEAR_MONTH_AND_MONTH_DAY(name, RT)                  \
  if (temporal_date_like->IsJSTemporalPlainMonthDay()) {                      \
    name = Handle<JSTemporalPlainMonthDay>::cast(temporal_date_like)->name(); \
  } else {                                                                    \
    GET_FROM_DATE_AND_YEAR_MONTH(name, RT)                                    \
  }

// #sec-temporal.calendar.prototype.year
MaybeHandle<Smi> JSTemporalCalendar::Year(Isolate* isolate,
                                          Handle<JSTemporalCalendar> calendar,
                                          Handle<Object> temporal_date_like) {
  // 1. Let calendar be the this value.
  // 2. Perform ? RequireInternalSlot(calendar,
  // [[InitializedTemporalCalendar]]).
  // 3. Assert: calendar.[[Identifier]] is "iso8601".
  // 4. If Type(temporalDateLike) is not Object or temporalDateLike does not
  // have an [[InitializedTemporalDate]] or [[InitializedTemporalYearMonth]]
  // internal slot, then
  int32_t iso_year;
  GET_FROM_DATE_AND_YEAR_MONTH(iso_year, Smi)
  // 5. Return ! ISOYear(temporalDateLike).
  return Handle<Smi>(Smi::FromInt(iso_year), isolate);
}

// #sec-temporal.calendar.prototype.month
MaybeHandle<Smi> JSTemporalCalendar::Month(Isolate* isolate,
                                           Handle<JSTemporalCalendar> calendar,
                                           Handle<Object> temporal_date_like) {
  // 1. Let calendar be the this value.
  // 2. Perform ? RequireInternalSlot(calendar,
  // [[InitializedTemporalCalendar]]).
  // 3. Assert: calendar.[[Identifier]] is "iso8601".
  // 4. If Type(temporalDateLike) is Object and temporalDateLike has an
  // [[InitializedTemporalMonthDay]] internal slot, then
  if (temporal_date_like->IsJSTemporalPlainMonthDay()) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR(isolate, NewTypeError(MessageTemplate::kInvalidArgument),
                    Smi);
  }
  // 5. If Type(temporalDateLike) is not Object or temporalDateLike does not
  // have an [[InitializedTemporalDate]] or [[InitializedTemporalYearMonth]]
  // internal slot, then
  int32_t iso_month;
  GET_FROM_DATE_AND_YEAR_MONTH(iso_month, Smi)
  // 6. Return ! ISOMonth(temporalDateLike).
  return Handle<Smi>(Smi::FromInt(iso_month), isolate);
}

// #sec-temporal.calendar.prototype.monthcode
MaybeHandle<String> JSTemporalCalendar::MonthCode(
    Isolate* isolate, Handle<JSTemporalCalendar> calendar,
    Handle<Object> temporal_date_like) {
  // 1. Let calendar be the this value.
  // 2. Perform ? RequireInternalSlot(calendar,
  // [[InitializedTemporalCalendar]]).
  // 3. Assert: calendar.[[Identifier]] is "iso8601".
  // 4. If Type(temporalDateLike) is not Object or temporalDateLike does not
  // have an [[InitializedTemporalDate]], [[InitializedTemporalMonthDay]], or
  // [[InitializedTemporalYearMonth]] internal slot, then
  int32_t iso_month;
  GET_FROM_DATE_AND_YEAR_MONTH_AND_MONTH_DAY(iso_month, String)
  // 5. Return ! ISOMonthCode(temporalDateLike).
  std::ostringstream month_code;
  month_code << "M" << std::setfill('0') << std::setw(2) << iso_month;
  return isolate->factory()->NewStringFromAsciiChecked(
      month_code.str().c_str());
}

// #sec-temporal.calendar.prototype.day
MaybeHandle<Smi> JSTemporalCalendar::Day(Isolate* isolate,
                                         Handle<JSTemporalCalendar> calendar,
                                         Handle<Object> temporal_date_like) {
  // 1. Let calendar be the this value.
  // 2. Perform ? RequireInternalSlot(calendar,
  // [[InitializedTemporalCalendar]]).
  // 3. Assert: calendar.[[Identifier]] is "iso8601".
  // 4. If Type(temporalDateLike) is not Object or temporalDateLike does not
  // have an [[InitializedTemporalDate]] or [[InitializedTemporalMonthDay]]
  // internal slot, then
  int32_t iso_day;
  GET_FROM_DATE_AND_MONTH_DAY(iso_day, Smi)
  // 6. Return ! ISOMonth(temporalDateLike).
  return Handle<Smi>(Smi::FromInt(iso_day), isolate);
}

#define TO_ISO(Name)                                                           \
  MaybeHandle<Smi> JSTemporalCalendar::Name(                                   \
      Isolate* isolate, Handle<JSTemporalCalendar> calendar,                   \
      Handle<Object> temporal_date_like) {                                     \
    /* 1. Let calendar be the this value. */                                   \
    /* 2. Perform ? RequireInternalSlot(calendar, */                           \
    /* [[InitializedTemporalCalendar]]). */                                    \
    /* 3. Assert: calendar.[[Identifier]] is "iso8601". */                     \
    /* 4. Let temporalDate be ? ToTemporalDate(temporalDateLike). */           \
    Handle<JSTemporalPlainDate> date;                                          \
    ASSIGN_RETURN_ON_EXCEPTION(                                                \
        isolate, date, ToTemporalDate(isolate, temporal_date_like), Smi);      \
    /* 5. Return 𝔽(! ToISO # Name(temporalDate.[[ISOYear]], */              \
    /* temporalDate.[[ISOMonth]], temporalDate.[[ISODay]])). */                \
    return Handle<Smi>(                                                        \
        Smi::FromInt(ToISO##Name(isolate, date->iso_year(), date->iso_month(), \
                                 date->iso_day())),                            \
        isolate);                                                              \
  }

// #sec-temporal.calendar.prototype.dayofweek
TO_ISO(DayOfWeek)
// #sec-temporal.calendar.prototype.dayofyear
TO_ISO(DayOfYear)
// #sec-temporal.calendar.prototype.weekofyear
TO_ISO(WeekOfYear)

#undef TO_ISO

// #sec-temporal.calendar.prototype.daysinweek
MaybeHandle<Smi> JSTemporalCalendar::DaysInWeek(
    Isolate* isolate, Handle<JSTemporalCalendar> calendar,
    Handle<Object> temporal_date_like) {
  // 1. Let calendar be the this value.
  // 2. Perform ? RequireInternalSlot(calendar,
  // [[InitializedTemporalCalendar]]).
  // 3. Assert: calendar.[[Identifier]] is "iso8601".
  // 4. Perform ? ToTemporalDate(temporalDateLike).
  Handle<JSTemporalPlainDate> date;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, date,
                             ToTemporalDate(isolate, temporal_date_like), Smi);
  // 5. Return 7𝔽.
  return Handle<Smi>(Smi::FromInt(7), isolate);
}

// #sec-temporal.calendar.prototype.daysinmonth
MaybeHandle<Smi> JSTemporalCalendar::DaysInMonth(
    Isolate* isolate, Handle<JSTemporalCalendar> calendar,
    Handle<Object> temporal_date_like) {
  // 1 Let calendar be the this value.
  // 2. Perform ? RequireInternalSlot(calendar,
  // [[InitializedTemporalCalendar]]).
  // 3. Assert: calendar.[[Identifier]] is "iso8601".
  int32_t iso_year;
  int32_t iso_month;
  // 4. If Type(temporalDateLike) is not Object or temporalDateLike does not
  // have an [[InitializedTemporalDate]] or [[InitializedTemporalYearMonth]]
  // internal slots, then
  if (temporal_date_like->IsJSTemporalPlainDate()) {
    iso_year =
        Handle<JSTemporalPlainDate>::cast(temporal_date_like)->iso_year();
    iso_month =
        Handle<JSTemporalPlainDate>::cast(temporal_date_like)->iso_month();
  } else if (temporal_date_like->IsJSTemporalPlainYearMonth()) {
    iso_year =
        Handle<JSTemporalPlainYearMonth>::cast(temporal_date_like)->iso_year();
    iso_month =
        Handle<JSTemporalPlainYearMonth>::cast(temporal_date_like)->iso_month();
  } else {
    // a. Set temporalDateLike to ? ToTemporalDate(temporalDateLike).
    Handle<JSTemporalPlainDate> date;
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, date, ToTemporalDate(isolate, temporal_date_like), Smi);
    iso_year = date->iso_year();
    iso_month = date->iso_month();
  }
  // 5. Return 𝔽(! ISODaysInMonth(temporalDateLike.[[ISOYear]],
  // temporalDateLike.[[ISOMonth]])).
  return Handle<Smi>(Smi::FromInt(ISODaysInMonth(isolate, iso_year, iso_month)),
                     isolate);
}

// #sec-temporal.calendar.prototype.daysinyear
MaybeHandle<Smi> JSTemporalCalendar::DaysInYear(
    Isolate* isolate, Handle<JSTemporalCalendar> calendar,
    Handle<Object> temporal_date_like) {
  // 1. Let calendar be the this value.
  // 2. Perform ? RequireInternalSlot(calendar,
  // [[InitializedTemporalCalendar]]).
  // 3. Assert: calendar.[[Identifier]] is "iso8601".
  int32_t iso_year;
  // 4. If Type(temporalDateLike) is not Object or temporalDateLike does not
  // have an [[InitializedTemporalDate]] or [[InitializedTemporalYearMonth]]
  // internal slot, then
  GET_FROM_DATE_AND_YEAR_MONTH(iso_year, Smi)
  // 5. Return 𝔽(! ISODaysInYear(temporalDateLike.[[ISOYear]])).
  return Handle<Smi>(Smi::FromInt(ISODaysInYear(isolate, iso_year)), isolate);
}

// #sec-temporal.calendar.prototype.monthsinyear
MaybeHandle<Smi> JSTemporalCalendar::MonthsInYear(
    Isolate* isolate, Handle<JSTemporalCalendar> calendar,
    Handle<Object> temporal_date_like) {
  // 1. Let calendar be the this value.
  // 2. Perform ? RequireInternalSlot(calendar,
  // [[InitializedTemporalCalendar]]).
  // 3. Assert: calendar.[[Identifier]] is "iso8601".
  // 4. If Type(temporalDateLike) is not Object or temporalDateLike does not
  // have an [[InitializedTemporalDate]] or [[InitializedTemporalYearMonth]]
  // internal slot, then
  if (!(temporal_date_like->IsJSTemporalPlainDate() ||
        temporal_date_like->IsJSTemporalPlainYearMonth())) {
    // a. Perform ? ToTemporalDate(temporalDateLike).
    Handle<JSTemporalPlainDate> date;
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, date, ToTemporalDate(isolate, temporal_date_like), Smi);
  }
  // 5. Return 12𝔽.
  return Handle<Smi>(Smi::FromInt(12), isolate);
}

// #sec-temporal.calendar.prototype.inleapyear
MaybeHandle<Oddball> JSTemporalCalendar::InLeapYear(
    Isolate* isolate, Handle<JSTemporalCalendar> calendar,
    Handle<Object> temporal_date_like) {
  // 1. Let calendar be the this value.
  // 2. Perform ? RequireInternalSlot(calendar,
  // [[InitializedTemporalCalendar]]).
  // 3. Assert: calendar.[[Identifier]] is "iso8601".
  int32_t iso_year;
  // 4. If Type(temporalDateLike) is not Object or temporalDateLike does not
  // have an [[InitializedTemporalDate]] or [[InitializedTemporalYearMonth]]
  // internal slot, then
  GET_FROM_DATE_AND_YEAR_MONTH(iso_year, Oddball)
  // 5. Return 𝔽(! IsISOLeapYear(temporalDateLike.[[ISOYear]])).
  Factory* factory = isolate->factory();
  return IsISOLeapYear(isolate, iso_year) ? factory->true_value()
                                          : factory->false_value();
}

#ifdef V8_INTL_SUPPORT
// #sec-temporal.calendar.prototype.era
MaybeHandle<Object> JSTemporalCalendar::Era(Isolate* isolate,
                                            Handle<JSTemporalCalendar> calendar,
                                            Handle<Object> temporal_date_like) {
  // 1. Let calendar be the this value.
  // 2. Perform ? RequireInternalSlot(calendar,
  // [[InitializedTemporalCalendar]]).
  // 3. If Type(temporalDateLike) is not Object or temporalDateLike does not
  // have an [[InitializedTemporalDate]] or [[InitializedTemporalYearMonth]]
  // internal slot, then
  Handle<JSTemporalPlainDate> date;
  if (!(temporal_date_like->IsJSReceiver() ||
        temporal_date_like->IsJSTemporalPlainDate() ||
        temporal_date_like->IsJSTemporalPlainYearMonth())) {
    // a. Set temporalDateLike to ? ToTemporalDate(temporalDateLike).
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, date, ToTemporalDate(isolate, temporal_date_like), Smi);
  }
  // 4. If calendar.[[Identifier]] is "iso8601", then
  if (calendar->calendar_index() == 0) {
    // a. Return undefined.
    return isolate->factory()->undefined_value();
  } else {
    // 5. Let era be the result of implementation-defined processing of
    // temporalDateLike and the value of calendar.[[Identifier]].
    // 6. Return era.
    return isolate->factory()->undefined_value();
  }
}

// #sec-temporal.calendar.prototype.erayear
MaybeHandle<Object> JSTemporalCalendar::EraYear(
    Isolate* isolate, Handle<JSTemporalCalendar> calendar,
    Handle<Object> temporal_date_like) {
  // 1. Let calendar be the this value.
  // 2. Perform ? RequireInternalSlot(calendar,
  // [[InitializedTemporalCalendar]]).
  // 3. If Type(temporalDateLike) is not Object or temporalDateLike does not
  // have an [[InitializedTemporalDate]] or [[InitializedTemporalYearMonth]]
  // internal slot, then
  Handle<JSTemporalPlainDate> date;
  if (!(temporal_date_like->IsJSReceiver() ||
        temporal_date_like->IsJSTemporalPlainDate() ||
        temporal_date_like->IsJSTemporalPlainYearMonth())) {
    // a. Set temporalDateLike to ? ToTemporalDate(temporalDateLike).
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, date, ToTemporalDate(isolate, temporal_date_like), Smi);
  }
  // 4. If calendar.[[Identifier]] is "iso8601", then
  if (calendar->calendar_index() == 0) {
    // a. Return undefined.
    return isolate->factory()->undefined_value();
  } else {
    // 5. Let eraYear be the result of implementation-defined processing of
    // temporalDateLike and the value of calendar.[[Identifier]].
    // 6. Return 𝔽(eraYear).
    return isolate->factory()->undefined_value();
  }
}
#endif  //  V8_INTL_SUPPORT

// #sec-temporal.calendar.prototype.fields
MaybeHandle<JSArray> JSTemporalCalendar::Fields(
    Isolate* isolate, Handle<JSTemporalCalendar> calendar,
    Handle<Object> fields) {
  // TODO(ftang): somehow Temporal require fields to take iterable as input
  // instead of Array but I am trying to convience them to change it. See
  // https://github.com/tc39/proposal-temporal/issues/1610
  // For now, only handle Array until later.
  // 1. Let calendar be the this value.
  // 2. Perform ? RequireInternalSlot(calendar,
  // [[InitializedTemporalCalendar]]).
  // 3. Assert: calendar.[[Identifier]] is "iso8601".
  // 4. Let fieldNames be ? IterableToListOfType(fields, « String »).
  Handle<FixedArray> field_names;

  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, field_names,
      Object::CreateListFromArrayLike(isolate, fields,
                                      ElementTypes::kStringAndSymbol),
      JSArray);
  // 5. Return ! CreateArrayFromList(fieldNames).
  return isolate->factory()->NewJSArrayWithElements(field_names);
}

// #sec-temporal.calendar.prototype.mergefields
MaybeHandle<JSReceiver> JSTemporalCalendar::MergeFields(
    Isolate* isolate, Handle<JSTemporalCalendar> calendar,
    Handle<Object> fields_obj, Handle<Object> additional_fields_obj) {
  // 1. Let calendar be the this value.
  // 2. Perform ? RequireInternalSlot(calendar,
  // [[InitializedTemporalCalendar]]).
  // 3. Assert: calendar.[[Identifier]] is "iso8601".
  // 4. Set fields to ? ToObject(fields).
  Handle<JSReceiver> fields;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, fields,
                             Object::ToObject(isolate, fields_obj), JSReceiver);

  // 5. Set additionalFields to ? ToObject(additionalFields).
  Handle<JSReceiver> additional_fields;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, additional_fields,
                             Object::ToObject(isolate, additional_fields_obj),
                             JSReceiver);
  // 6. Return ? DefaultMergeFields(fields, additionalFields).
  return DefaultMergeFields(isolate, fields, additional_fields);
}

// #sec-temporal.calendar.prototype.tostring
Handle<String> JSTemporalCalendar::ToString(Isolate* isolate,
                                            Handle<JSTemporalCalendar> calendar,
                                            const char* method) {
  return isolate->factory()->iso8601_string();
}

// #sec-temporal-getiso8601calendar
MaybeHandle<JSTemporalCalendar> JSTemporalCalendar::GetISO8601Calendar(
    Isolate* isolate) {
  return CreateTemporalCalendar(isolate, isolate->factory()->iso8601_string());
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
  MaybeHandle<Object> JSTemporalCalendar::Calendar##Name(                    \
      Isolate* isolate, Handle<JSReceiver> calendar,                         \
      Handle<JSReceiver> date_like) {                                        \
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
MaybeHandle<Object> JSTemporalCalendar::CalendarMonthCode(
    Isolate* isolate, Handle<JSReceiver> calendar,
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
MaybeHandle<Object> JSTemporalCalendar::CalendarEraYear(
    Isolate* isolate, Handle<JSReceiver> calendar,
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
MaybeHandle<Object> JSTemporalCalendar::CalendarEra(
    Isolate* isolate, Handle<JSReceiver> calendar,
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

#define CALENDAR_ABSTRACT_OPERATION(R, Name, property) \
  MaybeHandle<R> JSTemporalCalendar::Calendar##Name(   \
      Isolate* isolate, Handle<JSReceiver> calendar,   \
      Handle<JSReceiver> date_like) {                  \
    INVOKE_CALENDAR(result, property, Object)          \
    return result;                                     \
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

MaybeHandle<FixedArray> JSTemporalCalendar::CalendarFields(
    Isolate* isolate, Handle<JSReceiver> calendar,
    Handle<FixedArray> fixed_array) {
  // 1. Let fields be ? GetMethod(calendar, "fields").
  Handle<Object> fields;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, fields,
      Object::GetProperty(isolate, calendar,
                          isolate->factory()->fields_string()),
      FixedArray);
  // 2. Let fieldsArray be ! CreateArrayFromList(fieldNames).
  // 3. If fields is not undefined, then
  if (!fields->IsUndefined()) {
    Handle<JSArray> field_names =
        isolate->factory()->NewJSArrayWithElements(fixed_array);
    // a. Set fieldsArray to ? Call(fields, calendar, « fieldsArray »).
    Handle<Object> argv[] = {field_names};
    Handle<Object> result;
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, result, Execution::Call(isolate, fields, calendar, 1, argv),
        FixedArray);
    // See https://github.com/tc39/proposal-temporal/pull/1669
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, fixed_array,
        Object::CreateListFromArrayLike(isolate, result,
                                        ElementTypes::kStringAndSymbol),
        FixedArray);
  }
  // See https://github.com/tc39/proposal-temporal/pull/1669
  // 4. Return ? IterableToListOfType(fieldsArray, « String »).
  return fixed_array;
}

MaybeHandle<JSReceiver> JSTemporalCalendar::CalendarMergeFields(
    Isolate* isolate, Handle<JSReceiver> calendar, Handle<JSReceiver> fields,
    Handle<JSReceiver> additional_fields) {
  // 1. Let mergeFields be ? GetMethod(calendar, "mergeFields").
  Handle<Object> merge_fields;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, merge_fields,
      Object::GetProperty(isolate, calendar,
                          isolate->factory()->mergeFields_string()),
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

MaybeHandle<JSTemporalPlainDate> JSTemporalCalendar::CalendarDateAdd(
    Isolate* isolate, Handle<JSReceiver> calendar, Handle<Object> date,
    Handle<Object> duration, Handle<Object> options, Handle<Object> date_add) {
  // 1. Assert: Type(calendar) is Object.
  // 2. If dateAdd is not present, set dateAdd to ? GetMethod(calendar,
  // "dateAdd").
  if (date_add->IsUndefined()) {
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, date_add,
        Object::GetProperty(isolate, calendar,
                            isolate->factory()->dateAdd_string()),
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

MaybeHandle<JSTemporalDuration> JSTemporalCalendar::CalendarDateUntil(
    Isolate* isolate, Handle<JSReceiver> calendar, Handle<Object> one,
    Handle<Object> two, Handle<Object> options, Handle<Object> date_until) {
  // 1. Assert: Type(calendar) is Object.
  // 2. If dateUntil is not present, set dateUntil to ? GetMethod(calendar,
  // "dateUntil").
  if (date_until->IsUndefined()) {
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, date_until,
        Object::GetProperty(isolate, calendar,
                            isolate->factory()->dateUntil_string()),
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
  MaybeHandle<JSTemporalPlain##Name>                                        \
      JSTemporalCalendar::Calendar##Name##FromFields(                       \
          Isolate* isolate, Handle<JSReceiver> calendar,                    \
          Handle<JSReceiver> fields, Handle<Object> options) {              \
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

MaybeHandle<Oddball> JSTemporalCalendar::CalendarEquals(
    Isolate* isolate, Handle<JSReceiver> one, Handle<JSReceiver> two) {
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
MaybeHandle<JSReceiver> JSTemporalCalendar::ConsolidateCalendars(
    Isolate* isolate, Handle<JSReceiver> one, Handle<JSReceiver> two) {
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

}  // namespace internal
}  // namespace v8
