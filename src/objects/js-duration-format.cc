// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_INTL_SUPPORT
#error Internationalization is expected to be enabled.
#endif  // V8_INTL_SUPPORT

#include "src/objects/js-duration-format.h"

#include <map>
#include <memory>
#include <string>
#include <string_view>

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/intl-objects.h"
#include "src/objects/js-duration-format-inl.h"
#include "src/objects/managed.h"
#include "src/objects/objects-inl.h"
#include "unicode/decimfmt.h"
#include "unicode/fieldpos.h"
#include "unicode/measfmt.h"
#include "unicode/measunit.h"
#include "unicode/measure.h"
#include "unicode/numfmt.h"

namespace v8 {
namespace internal {

namespace {

UMeasureFormatWidth toWidth(JSDurationFormat::Style style) {
  switch (style) {
    case JSDurationFormat::Style::kLong:
      return UMEASFMT_WIDTH_WIDE;
    case JSDurationFormat::Style::kShort:
      return UMEASFMT_WIDTH_SHORT;
    case JSDurationFormat::Style::kNarrow:
      return UMEASFMT_WIDTH_NARROW;
    case JSDurationFormat::Style::kDotted:
      return UMEASFMT_WIDTH_NUMERIC;
  }
  UNREACHABLE();
}

enum class Field {
  kYears,
  kMonths,
  kWeeks,
  kDays,
  kHours,
  kMinutes,
  kSeconds,
  kMilliseconds,
  kMicroseconds,
  kNanoseconds,

  kCount
};

}  // anonymous namespace

MaybeHandle<JSDurationFormat> JSDurationFormat::New(
    Isolate* isolate, Handle<Map> map, Handle<Object> locales,
    Handle<Object> input_options) {
  const char* service = "Intl.DurationFormat";
  Factory* factory = isolate->factory();

  Handle<JSReceiver> options;
  Maybe<std::vector<std::string>> maybe_requested_locales =
      Intl::CanonicalizeLocaleList(isolate, locales);
  MAYBE_RETURN(maybe_requested_locales, Handle<JSDurationFormat>());
  std::vector<std::string> requested_locales =
      maybe_requested_locales.FromJust();

  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, options, Intl::GetOptionsObject(isolate, input_options, service),
      JSDurationFormat);

  // Let matcher be ? GetOption(options, "localeMatcher", "string", «
  // "lookup", "best fit" », "best fit").
  Maybe<Intl::MatcherOption> maybe_locale_matcher =
      Intl::GetLocaleMatcher(isolate, options, service);
  MAYBE_RETURN(maybe_locale_matcher, MaybeHandle<JSDurationFormat>());
  // Set opt.[[localeMatcher]] to matcher.
  Intl::MatcherOption matcher = maybe_locale_matcher.FromJust();

  // Let numberingSystem be ? GetOption(options, "numberingSystem",
  //    "string", undefined, undefined).
  std::unique_ptr<char[]> numbering_system_str = nullptr;
  Maybe<bool> maybe_numberingSystem = Intl::GetNumberingSystem(
      isolate, options, service, &numbering_system_str);
  MAYBE_RETURN(maybe_numberingSystem, MaybeHandle<JSDurationFormat>());

  std::set<std::string> relevant_extension_keys = {"nu"};
  // Let r be ResolveLocale(%DurationFormat%.[[AvailableLocales]],
  //     requestedLocales, opt, %DurationFormat%.[[RelevantExtensionKeys]]).
  Maybe<Intl::ResolvedLocale> maybe_resolve_locale =
      Intl::ResolveLocale(isolate, JSDurationFormat::GetAvailableLocales(),
                          requested_locales, matcher, relevant_extension_keys);
  if (maybe_resolve_locale.IsNothing()) {
    THROW_NEW_ERROR(isolate, NewRangeError(MessageTemplate::kIcuError),
                    JSDurationFormat);
  }
  Intl::ResolvedLocale r = maybe_resolve_locale.FromJust();

  icu::Locale icu_locale = r.icu_locale;

  UErrorCode status = U_ZERO_ERROR;
  if (numbering_system_str != nullptr) {
    auto nu_extension_it = r.extensions.find("nu");
    if (nu_extension_it != r.extensions.end() &&
        nu_extension_it->second != numbering_system_str.get()) {
      icu_locale.setUnicodeKeywordValue("nu", nullptr, status);
      DCHECK(U_SUCCESS(status));
    }
  }
  // Let locale be r.[[Locale]].
  Maybe<std::string> maybe_locale_str = Intl::ToLanguageTag(icu_locale);
  MAYBE_RETURN(maybe_locale_str, MaybeHandle<JSDurationFormat>());

  // Set durationFormat.[[Locale]] to locale.
  Handle<String> locale_str = isolate->factory()->NewStringFromAsciiChecked(
      maybe_locale_str.FromJust().c_str());

  // Set durationFormat.[[NumberingSystem]] to r.[[nu]].
  if (numbering_system_str != nullptr &&
      Intl::IsValidNumberingSystem(numbering_system_str.get())) {
    icu_locale.setUnicodeKeywordValue("nu", numbering_system_str.get(), status);
    DCHECK(U_SUCCESS(status));
  }
  // Let dataLocale be r.[[DataLocale]].

  // Let s be ? GetOption(options, "style", "string",
  //                          «"long", "short", "narrow", "dotted"», "long").
  Maybe<Style> maybe_style = Intl::GetStringOption<Style>(
      isolate, options, "style", service, {"long", "short", "narrow", "dotted"},
      {Style::kLong, Style::kShort, Style::kNarrow, Style::kDotted},
      Style::kLong);
  MAYBE_RETURN(maybe_style, MaybeHandle<JSDurationFormat>());
  Style style_enum = maybe_style.FromJust();

  bool fields_bool[static_cast<int>(Field::kCount)];

  // Let fields be ? Get(options, "fields").
  Handle<Object> fields;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, fields,
      Object::GetPropertyOrElement(isolate, options, factory->fields_string()),
      JSDurationFormat);

  // If fields is undefined, then
  if (fields->IsUndefined(isolate)) {
    for (int i = 0; i < static_cast<int>(Field::kCount); i++) {
      fields_bool[i] = true;
    }
  } else {
    // Else if IsArray(fields) is true, then
    Maybe<bool> is_array = Object::IsArray(fields);
    MAYBE_RETURN(is_array, MaybeHandle<JSDurationFormat>());
    if (is_array.FromJust()) {
      // Set fields to ? CreateListFromArrayLike(fields).
      Handle<FixedArray> fields_list;
      ASSIGN_RETURN_ON_EXCEPTION(
          isolate, fields_list,
          Object::CreateListFromArrayLike(isolate, fields, ElementTypes::kAll),
          JSDurationFormat);
      for (int i = 0; i < static_cast<int>(Field::kCount); i++) {
        fields_bool[i] = false;
      }
      std::map<std::string, Field> kProperties = {
          {"years", Field::kYears},
          {"months", Field::kMonths},
          {"weeks", Field::kWeeks},
          {"days", Field::kDays},
          {"hours", Field::kHours},
          {"minutes", Field::kMinutes},
          {"seconds", Field::kSeconds},
          {"milliseconds", Field::kMilliseconds},
          {"microseconds", Field::kMicroseconds},
          {"nanoseconds", Field::kNanoseconds}};
      // For each field in fields, do
      for (int i = 0; i < fields_list->length(); i++) {
        Handle<Object> field_obj = FixedArray::get(*fields_list, i, isolate);
        if (field_obj->IsString()) {
          std::string field_str(
              Handle<String>::cast(field_obj)->ToCString().get());
          if (kProperties.find(field_str) != kProperties.end()) {
            fields_bool[static_cast<int>(kProperties.find(field_str)->second)] =
                true;
            continue;
          }
        }
        THROW_NEW_ERROR(
            isolate,
            NewRangeError(MessageTemplate::kMethodInvokedOnWrongType,
                          factory->string_string()),
            JSDurationFormat);
      }
    } else {  // Else
      // Throw a TypeError exception.
      THROW_NEW_ERROR(isolate,
                      NewTypeError(MessageTemplate::kMethodInvokedOnWrongType,
                                   factory->Array_string()),
                      JSDurationFormat);
    }
  }

  icu::NumberFormat* number_format =
      icu::NumberFormat::createInstance(icu_locale, UNUM_DECIMAL, status);
  if (U_FAILURE(status)) {
    // Data build filter files excluded data in "rbnf_tree" since ECMA402 does
    // not support "algorithmic" numbering systems. Therefore we may get the
    // U_MISSING_RESOURCE_ERROR here. Fallback to locale without the numbering
    // system and create the object again.
    if (status == U_MISSING_RESOURCE_ERROR) {
      delete number_format;
      status = U_ZERO_ERROR;
      icu_locale.setUnicodeKeywordValue("nu", nullptr, status);
      DCHECK(U_SUCCESS(status));
      number_format =
          icu::NumberFormat::createInstance(icu_locale, UNUM_DECIMAL, status);
    }
    if (U_FAILURE(status) || number_format == nullptr) {
      delete number_format;
      THROW_NEW_ERROR(isolate, NewRangeError(MessageTemplate::kIcuError),
                      JSDurationFormat);
    }
  }

  if (number_format->getDynamicClassID() ==
      icu::DecimalFormat::getStaticClassID()) {
    icu::DecimalFormat* decimal_format =
        static_cast<icu::DecimalFormat*>(number_format);
    decimal_format->setMinimumGroupingDigits(-2);
  }

  icu::MeasureFormat* icu_format = new icu::MeasureFormat(
      icu_locale, toWidth(style_enum), number_format, status);
  if (U_FAILURE(status) || icu_format == nullptr) {
    delete number_format;
    delete icu_format;
    THROW_NEW_ERROR(isolate, NewRangeError(MessageTemplate::kIcuError),
                    JSDurationFormat);
  }

  Handle<String> numbering_system_string =
      isolate->factory()->NewStringFromAsciiChecked(
          Intl::GetNumberingSystem(icu_locale).c_str());

  Handle<Managed<icu::MeasureFormat>> managed_format =
      Managed<icu::MeasureFormat>::FromRawPtr(isolate, 0, icu_format);

  Handle<JSDurationFormat> duration_format = Handle<JSDurationFormat>::cast(
      factory->NewFastOrSlowJSObjectFromMap(map));

  DisallowGarbageCollection no_gc;
  duration_format->set_flags(0);
  duration_format->set_locale(*locale_str);
  duration_format->set_numberingSystem(*numbering_system_string);
  duration_format->set_icu_format(*managed_format);
  duration_format->set_style(style_enum);

  duration_format->set_years(fields_bool[static_cast<int>(Field::kYears)]);
  duration_format->set_months(fields_bool[static_cast<int>(Field::kMonths)]);
  duration_format->set_weeks(fields_bool[static_cast<int>(Field::kWeeks)]);
  duration_format->set_days(fields_bool[static_cast<int>(Field::kDays)]);
  duration_format->set_hours(fields_bool[static_cast<int>(Field::kHours)]);
  duration_format->set_minutes(fields_bool[static_cast<int>(Field::kMinutes)]);
  duration_format->set_seconds(fields_bool[static_cast<int>(Field::kSeconds)]);
  duration_format->set_milliseconds(
      fields_bool[static_cast<int>(Field::kMilliseconds)]);
  duration_format->set_microseconds(
      fields_bool[static_cast<int>(Field::kMicroseconds)]);
  duration_format->set_nanoseconds(
      fields_bool[static_cast<int>(Field::kNanoseconds)]);

  return duration_format;
}

namespace {

Handle<JSArray> GetFields(Isolate* isolate, Handle<JSDurationFormat> format) {
  Factory* factory = isolate->factory();
  Handle<JSArray> array = factory->NewJSArray(0);
  int len = 0;
  if (format->years()) {
    JSObject::AddDataElement(array, len++, factory->years_string(), NONE);
  }
  if (format->months()) {
    JSObject::AddDataElement(array, len++, factory->months_string(), NONE);
  }
  if (format->weeks()) {
    JSObject::AddDataElement(array, len++, factory->weeks_string(), NONE);
  }
  if (format->days()) {
    JSObject::AddDataElement(array, len++, factory->days_string(), NONE);
  }
  if (format->hours()) {
    JSObject::AddDataElement(array, len++, factory->hours_string(), NONE);
  }
  if (format->minutes()) {
    JSObject::AddDataElement(array, len++, factory->minutes_string(), NONE);
  }
  if (format->seconds()) {
    JSObject::AddDataElement(array, len++, factory->seconds_string(), NONE);
  }
  if (format->milliseconds()) {
    JSObject::AddDataElement(array, len++, factory->milliseconds_string(),
                             NONE);
  }
  if (format->microseconds()) {
    JSObject::AddDataElement(array, len++, factory->microseconds_string(),
                             NONE);
  }
  if (format->nanoseconds()) {
    JSObject::AddDataElement(array, len++, factory->nanoseconds_string(), NONE);
  }
  JSObject::ValidateElements(*array);
  return array;
}

}  // namespace

Handle<JSObject> JSDurationFormat::ResolvedOptions(
    Isolate* isolate, Handle<JSDurationFormat> format) {
  Factory* factory = isolate->factory();
  Handle<JSObject> result = factory->NewJSObject(isolate->object_function());
  Handle<String> locale(format->locale(), isolate);
  Handle<String> numberingSystem(format->numberingSystem(), isolate);
  Handle<JSArray> fields = GetFields(isolate, format);
  JSObject::AddProperty(isolate, result, factory->locale_string(), locale,
                        NONE);
  JSObject::AddProperty(isolate, result, factory->numberingSystem_string(),
                        numberingSystem, NONE);
  JSObject::AddProperty(isolate, result, factory->style_string(),
                        format->StyleAsString(), NONE);
  JSObject::AddProperty(isolate, result, factory->fields_string(), fields,
                        NONE);

  return result;
}

namespace {

Maybe<int> GetNumber(Isolate* isolate, Handle<JSReceiver> options,
                     Handle<String> property) {
  Handle<Object> value;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, value, JSReceiver::GetProperty(isolate, options, property),
      Nothing<int>());
  if (value->IsUndefined()) {
    return Nothing<int>();
  }
  // ToIntegerOrInfinity
  // 1. Let number be ? ToNumber(argument).
  Handle<Object> value_num;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, value_num, Object::ToNumber(isolate, value), Nothing<int>());
  DCHECK(value_num->IsNumber());

  // 2. If number is NaN, +0𝔽, or -0𝔽, return 0.
  if (value_num->IsNaN()) {
    return Just(0);
  }
  // 3. If number is +∞𝔽, return +∞.
  // 4. If number is -∞𝔽, return -∞.
  // 5. Let integer be floor(abs(ℝ(number))).
  // 6. If number < +0𝔽, set integer to -integer.
  // 7. Return integer.
  return Just(FastD2I(floor(abs(value_num->Number()))));
}

}  // namespace

MaybeHandle<String> JSDurationFormat::Format(Isolate* isolate,
                                             Handle<Object> value_obj,
                                             Handle<JSDurationFormat> format) {
  icu::MeasureFormat* icu_format = format->icu_format().raw();
  DCHECK_NOT_NULL(formatter);

  Handle<JSReceiver> object;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, object,
                             Object::ToObject(isolate, value_obj), String);

  Factory* factory = isolate->factory();
  bool any = false;
  // We need to access the value_obj by the following the order specified
  // in ecma262 #table-temporal-temporaldurationlike-properties
  // Table : Properties of a TemporalDurationLike
  // Internal SlotProperty
  // [[Days]] "days"
  Maybe<int> maybe_days = GetNumber(isolate, object, factory->days_string());
  MAYBE_RETURN(maybe_days, Handle<String>());
  any = any || maybe_days.IsJust();
  // [[Hours]] "hours"
  Maybe<int> maybe_hours = GetNumber(isolate, object, factory->hours_string());
  MAYBE_RETURN(maybe_hours, Handle<String>());
  any = any || maybe_hours.IsJust();
  // [[Microseconds]] "microseconds"
  Maybe<int> maybe_microseconds =
      GetNumber(isolate, object, factory->microseconds_string());
  MAYBE_RETURN(maybe_microseconds, Handle<String>());
  any = any || maybe_microseconds.IsJust();
  // [[Milliseconds]] "milliseconds"
  Maybe<int> maybe_milliseconds =
      GetNumber(isolate, object, factory->milliseconds_string());
  MAYBE_RETURN(maybe_milliseconds, Handle<String>());
  any = any || maybe_milliseconds.IsJust();
  // [[Minutes]] "minutes"
  Maybe<int> maybe_minutes =
      GetNumber(isolate, object, factory->minutes_string());
  MAYBE_RETURN(maybe_minutes, Handle<String>());
  any = any || maybe_minutes.IsJust();
  // [[Months]] "months"
  Maybe<int> maybe_months =
      GetNumber(isolate, object, factory->months_string());
  MAYBE_RETURN(maybe_months, Handle<String>());
  any = any || maybe_months.IsJust();
  // [[Nanoseconds]] "nanoseconds"
  Maybe<int> maybe_nanoseconds =
      GetNumber(isolate, object, factory->nanoseconds_string());
  MAYBE_RETURN(maybe_nanoseconds, Handle<String>());
  any = any || maybe_nanoseconds.IsJust();
  // [[Seconds]] "seconds"
  Maybe<int> maybe_seconds =
      GetNumber(isolate, object, factory->seconds_string());
  MAYBE_RETURN(maybe_seconds, Handle<String>());
  any = any || maybe_seconds.IsJust();
  // [[Weeks]] "weeks"
  Maybe<int> maybe_weeks = GetNumber(isolate, object, factory->weeks_string());
  MAYBE_RETURN(maybe_weeks, Handle<String>());
  any = any || maybe_weeks.IsJust();
  // [[Years]] "years"
  Maybe<int> maybe_years = GetNumber(isolate, object, factory->year_string());
  MAYBE_RETURN(maybe_years, Handle<String>());
  any = any || maybe_years.IsJust();

  // 5. If any is false, then
  // a. Throw a TypeError exception.
  if (!any) {
    THROW_NEW_ERROR(
        isolate,
        NewRangeError(
            MessageTemplate::kMethodInvokedOnWrongType,
            factory->string_string()),  // TODO(ftang) change 2nd parameter
        String);
  }

  UErrorCode status = U_ZERO_ERROR;
  icu::Measure no_measure = icu::Measure(0, icu::MeasureUnit().clone(), status);
  if (U_FAILURE(status)) {
    THROW_NEW_ERROR(isolate, NewTypeError(MessageTemplate::kIcuError), String);
  }
  icu::Measure measures[] = {no_measure, no_measure, no_measure, no_measure,
                             no_measure, no_measure, no_measure, no_measure,
                             no_measure, no_measure};
  int32_t count = 0;
  if (format->years() && maybe_years.IsJust()) {
    measures[count++] = icu::Measure(
        maybe_years.FromJust(), icu::MeasureUnit::createYear(status), status);
  }
  if (format->months() && maybe_months.IsJust()) {
    measures[count++] = icu::Measure(
        maybe_months.FromJust(), icu::MeasureUnit::createMonth(status), status);
  }
  if (format->weeks() && maybe_weeks.IsJust()) {
    measures[count++] = icu::Measure(
        maybe_weeks.FromJust(), icu::MeasureUnit::createWeek(status), status);
  }
  if (format->days() && maybe_days.IsJust()) {
    measures[count++] = icu::Measure(
        maybe_days.FromJust(), icu::MeasureUnit::createDay(status), status);
  }
  if (format->hours() && maybe_hours.IsJust()) {
    measures[count++] = icu::Measure(
        maybe_hours.FromJust(), icu::MeasureUnit::createHour(status), status);
  }
  if (format->minutes() && maybe_minutes.IsJust()) {
    measures[count++] =
        icu::Measure(maybe_minutes.FromJust(),
                     icu::MeasureUnit::createMinute(status), status);
  }
  if (format->seconds() && maybe_seconds.IsJust()) {
    measures[count++] =
        icu::Measure(maybe_seconds.FromJust(),
                     icu::MeasureUnit::createSecond(status), status);
  }
  if (format->milliseconds() && maybe_milliseconds.IsJust()) {
    measures[count++] =
        icu::Measure(maybe_milliseconds.FromJust(),
                     icu::MeasureUnit::createMillisecond(status), status);
  }
  if (format->microseconds() && maybe_microseconds.IsJust()) {
    measures[count++] =
        icu::Measure(maybe_microseconds.FromJust(),
                     icu::MeasureUnit::createMicrosecond(status), status);
  }
  if (format->nanoseconds() && maybe_nanoseconds.IsJust()) {
    measures[count++] =
        icu::Measure(maybe_nanoseconds.FromJust(),
                     icu::MeasureUnit::createNanosecond(status), status);
  }
  if (U_FAILURE(status)) {
    THROW_NEW_ERROR(isolate, NewTypeError(MessageTemplate::kIcuError), String);
  }

  icu::UnicodeString result;
  icu::FieldPosition pos;

  result = icu_format->formatMeasures(measures, count, result, pos, status);
  if (U_FAILURE(status)) {
    THROW_NEW_ERROR(isolate, NewTypeError(MessageTemplate::kIcuError), String);
  }
  return Intl::ToString(isolate, result);
}

MaybeHandle<JSArray> JSDurationFormat::FormatToParts(
    Isolate* isolate, Handle<Object> value_obj,
    Handle<JSDurationFormat> format) {
  Handle<JSArray> result;
  return result;
}

namespace {

// TODO(ftang)
struct CheckCalendar {
  static const char* key() { return "calendar"; }
  static const char* path() { return nullptr; }
};

}  // namespace

const std::set<std::string>& JSDurationFormat::GetAvailableLocales() {
  static base::LazyInstance<Intl::AvailableLocales<CheckCalendar>>::type
      available_locales = LAZY_INSTANCE_INITIALIZER;
  return available_locales.Pointer()->Get();
}

Handle<String> JSDurationFormat::StyleAsString() const {
  switch (style()) {
    case Style::kLong:
      return GetReadOnlyRoots().long_string_handle();
    case Style::kShort:
      return GetReadOnlyRoots().short_string_handle();
    case Style::kNarrow:
      return GetReadOnlyRoots().narrow_string_handle();
    case Style::kDotted:
      return GetReadOnlyRoots().dotted_string_handle();
  }
  UNREACHABLE();
}

}  // namespace internal
}  // namespace v8
