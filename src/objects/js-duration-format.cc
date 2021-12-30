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
#include "src/objects/js-list-format.h"
#include "src/objects/js-number-format.h"
#include "src/objects/managed-inl.h"
#include "src/objects/objects-inl.h"
#include "src/objects/option-utils.h"
#include "unicode/decimfmt.h"
#include "unicode/listformatter.h"
#include "unicode/measunit.h"
#include "unicode/numberformatter.h"
#include "unicode/udata.h"
#include "unicode/unumberformatter.h"

namespace v8 {
namespace internal {

namespace {

enum Display {
  kAuto,
  kAlways,
};

enum Field {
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
  kCount,
};

class StyleAndDisplay {
 public:
  JSDurationFormat::Style style;
  Display display;
};

UListFormatterWidth toListWidth(JSDurationFormat::Style style) {
  switch (style) {
    case JSDurationFormat::Style::kLong:
      return ULISTFMT_WIDTH_WIDE;
    case JSDurationFormat::Style::kShort:
      return ULISTFMT_WIDTH_SHORT;
    case JSDurationFormat::Style::kNarrow:
      return ULISTFMT_WIDTH_NARROW;
    default:
      break;
  }
  UNREACHABLE();
}

UNumberUnitWidth toWidth(JSDurationFormat::Style style) {
  switch (style) {
    case JSDurationFormat::Style::kLong:
      return UNUM_UNIT_WIDTH_FULL_NAME;
    case JSDurationFormat::Style::kShort:
      return UNUM_UNIT_WIDTH_SHORT;
    case JSDurationFormat::Style::kNarrow:
      return UNUM_UNIT_WIDTH_NARROW;
    default:
      break;
  }
  UNREACHABLE();
}

Handle<String> StyleAsString(Isolate* isolate, JSDurationFormat::Style style) {
  switch (style) {
    case JSDurationFormat::Style::kUndefined:
      return ReadOnlyRoots(isolate).undefined_string_handle();
    case JSDurationFormat::Style::kLong:
      return ReadOnlyRoots(isolate).long_string_handle();
    case JSDurationFormat::Style::kShort:
      return ReadOnlyRoots(isolate).short_string_handle();
    case JSDurationFormat::Style::kNarrow:
      return ReadOnlyRoots(isolate).narrow_string_handle();
    case JSDurationFormat::Style::kDigital:
      return ReadOnlyRoots(isolate).digital_string_handle();
    case JSDurationFormat::Style::kNumeric:
      return ReadOnlyRoots(isolate).numeric_string_handle();
    case JSDurationFormat::Style::k2Digit:
      return ReadOnlyRoots(isolate).two_digit_string_handle();
  }
  UNREACHABLE();
}

// #sec-getunitoptions
Maybe<StyleAndDisplay> GetUnitOptions(
    Isolate* isolate, const char* unit, const char* display,
    Handle<JSReceiver> options, JSDurationFormat::Style base_style,
    const std::vector<const char*>& str_values,
    const std::vector<JSDurationFormat::Style>& enum_value,
    JSDurationFormat::Style digital_base, JSDurationFormat::Style prev_style,
    const char* method) {
  // 1. Let style be ? GetOption(options, unit, "string", stylesList,
  // undefined).
  Maybe<JSDurationFormat::Style> maybe_style =
      GetStringOption<JSDurationFormat::Style>(
          isolate, options, unit, method, str_values, enum_value,
          JSDurationFormat::Style::kUndefined);
  MAYBE_RETURN(maybe_style, Nothing<StyleAndDisplay>());
  StyleAndDisplay result;
  result.style = maybe_style.FromJust();

  // 2. Let displayDefault be "always".
  Display display_default = Display::kAlways;

  // 3. If style is undefined, then
  if (result.style == JSDurationFormat::Style::kUndefined) {
    // a. Set displayDefault to "auto".
    display_default = Display::kAuto;
    // b. If baseStyle is "digital", then
    if (base_style == JSDurationFormat::Style::kDigital) {
      // i. Set style to digitalBase.
      result.style = digital_base;
      // c. Else,
    } else {
      // i. Set style to baseStyle.
      result.style = base_style;
    }
  }
  // 4. Let displayField be the string-concatenation of unit and "Display".
  // 5. Let display be ? GetOption(options, displayField, "string", « "auto",
  // "always" », displayDefault).
  Maybe<Display> maybe_display = GetStringOption<Display>(
      isolate, options, display, method, {"auto", "always"},
      {Display::kAuto, Display::kAlways}, display_default);
  MAYBE_RETURN(maybe_display, Nothing<StyleAndDisplay>());
  result.display = maybe_display.FromJust();
  // 6. If prevStyle is "numeric or "2-digit, then
  if (prev_style == JSDurationFormat::Style::kNumeric ||
      prev_style == JSDurationFormat::Style::k2Digit) {
    // a. If style is not "numeric or "2-digit", then
    if (result.style != JSDurationFormat::Style::kNumeric &&
        result.style != JSDurationFormat::Style::k2Digit) {
      // i. Throw a RangeError exception.
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate,
          NewRangeError(MessageTemplate::kInvalid,
                        isolate->factory()->NewStringFromAsciiChecked(unit),
                        StyleAsString(isolate, result.style)),
          Nothing<StyleAndDisplay>());
      //  b. Else if unit is "minutes" or "seconds", then
    }
    if (std::strcmp(unit, "minutes") == 0 || std::strcmp(unit, "second") == 0) {
      // i. Set style to "2-digit".
      result.style = JSDurationFormat::Style::k2Digit;
    }
  }
  // 7. Return the Record { [[Style]]: style, [[Display]]: display }.
  return Just(result);
}

}  // namespace

class FormattedDuration {
 public:
  FormattedDuration(icu::FormattedList&& value) : fValue(std::move(value)) {}
  FormattedDuration(FormattedDuration&& src);
  virtual ~FormattedDuration() {}
  icu::UnicodeString toString(UErrorCode& status) const {
    return fValue.toString(status);
  }
  UBool nextPosition(icu::ConstrainedFieldPosition& cfpos,
                     UErrorCode& status) const {
    return fValue.nextPosition(cfpos, status);
  }

 private:
  icu::FormattedList fValue;
};

class DurationFormatInternal {
 public:
  DurationFormatInternal() = default;
  virtual ~DurationFormatInternal() = default;

  DurationFormatInternal(
      const icu::number::LocalizedNumberFormatter& number_formatter)
      : number_formatter_(number_formatter) {}

  virtual FormattedDuration format(Maybe<int>* maybe_values,
                                   UErrorCode& status) const = 0;

  virtual JSDurationFormat::Style style(Field fields) const = 0;
  virtual Display display(Field fields) const = 0;

  const icu::UnicodeString numberingSystem() const {
    UErrorCode status = U_ZERO_ERROR;
    icu::UnicodeString skeleton = number_formatter_.toSkeleton(status);

    CHECK(U_SUCCESS(status));
    return Intl::NumberingSystemFromSkeleton(skeleton);
  }

 protected:
  icu::number::LocalizedNumberFormatter number_formatter_;
};

class ListDurationFormat : public DurationFormatInternal {
 public:
  ListDurationFormat(
      icu::ListFormatter* list_formatter,
      const icu::number::LocalizedNumberFormatter& number_formatter,
      StyleAndDisplay* style_and_display, UErrorCode& status)
      : DurationFormatInternal(number_formatter),
        list_formatter_(list_formatter),
        displays_(0) {
    const char* unit_str[Field::kCount] = {
        "year",   "month",  "week",        "day",         "hour",
        "minute", "second", "millisecond", "microsecond", "nanosecond"};
    icu::number::LocalizedNumberFormatter formatter(number_formatter);
    for (int i = Field::kYears; i < Field::kCount; i++) {
      number_formatters_[i] =
          formatter.unit(icu::MeasureUnit::forIdentifier(unit_str[i], status))
              .unitWidth(toWidth(style_and_display[i].style));
      if (U_FAILURE(status)) {
        return;
      }
      if (style_and_display[i].display == Display::kAuto) {
        displays_ |= 1 << i;
      }
    }
  }

  ~ListDurationFormat() override = default;

  JSDurationFormat::Style style(Field field) const override {
    UErrorCode status = U_ZERO_ERROR;
    icu::UnicodeString skeleton = number_formatters_[field].toSkeleton(status);
    CHECK(U_SUCCESS(status));
    // Ex: skeleton as
    // "unit/length-meter .### rounding-mode-half-up unit-width-full-name"
    if (skeleton.indexOf("unit-width-full-name") >= 0) {
      return JSDurationFormat::Style::kLong;
    }
    // Ex: skeleton as
    // "unit/length-meter .### rounding-mode-half-up unit-width-narrow".
    if (skeleton.indexOf("unit-width-narrow") >= 0) {
      return JSDurationFormat::Style::kNarrow;
    }
    // Ex: skeleton as
    // "unit/length-foot .### rounding-mode-half-up"
    return JSDurationFormat::Style::kShort;
  }

  Display display(Field fields) const override {
    return (displays_ & (1 << fields)) != 0 ? Display::kAuto : Display::kAlways;
  }

  FormattedDuration format(Maybe<int>* maybe_values,
                           UErrorCode& status) const override {
    std::vector<icu::UnicodeString> array;
    for (int i = Field::kYears; i < Field::kCount; i++) {
      if (maybe_values[i].IsJust()) {
        int64_t v = maybe_values[i].FromJust();
        icu::number::FormattedNumber formatted =
            number_formatters_[i].formatInt(v, status);
        array.push_back(formatted.toString(status));
        if (U_FAILURE(status)) {
          break;
        }
      }
    }
    icu::FormattedList result;
    if (U_SUCCESS(status)) {
      result = list_formatter_->formatStringsToValue(
          array.data(), static_cast<int32_t>(array.size()), status);
    }
    return FormattedDuration(std::move(result));
  }

 private:
  std::unique_ptr<icu::ListFormatter> list_formatter_;
  icu::number::LocalizedNumberFormatter number_formatters_[Field::kCount];
  int32_t displays_;
};

#define GET_UNIT_OPTION_BASE(name, strings, enums, digital_default,          \
                             prev_style, result)                             \
  do {                                                                       \
    Maybe<StyleAndDisplay> maybe_option =                                    \
        GetUnitOptions(isolate, #name, #name "Display", options, style,      \
                       strings, enums, digital_default, prev_style, method); \
    MAYBE_RETURN(maybe_option, Handle<JSDurationFormat>());                  \
    result = maybe_option.FromJust();                                        \
  } while (false)

#define GET_UNIT_OPTION_1(name, prev_style, result)                        \
  do {                                                                     \
    const std::vector<const char*> strings = {"long", "short", "narrow"};  \
    const std::vector<Style> enums = {Style::kLong, Style::kShort,         \
                                      Style::kNarrow};                     \
    GET_UNIT_OPTION_BASE(name, strings, enums, Style::kNarrow, prev_style, \
                         result);                                          \
  } while (false)

#define GET_UNIT_OPTION_2(name, prev_style, result)                         \
  do {                                                                      \
    const std::vector<const char*> strings = {"long", "short", "narrow",    \
                                              "numeric", "2-digit"};        \
    const std::vector<Style> enums = {Style::kLong, Style::kShort,          \
                                      Style::kNarrow, Style::kNumeric,      \
                                      Style::k2Digit};                      \
    GET_UNIT_OPTION_BASE(name, strings, enums, Style::kNumeric, prev_style, \
                         result);                                           \
  } while (false)

#define GET_UNIT_OPTION_3(name, prev_style, result)                         \
  do {                                                                      \
    const std::vector<const char*> strings = {"long", "short", "narrow",    \
                                              "numeric"};                   \
    const std::vector<Style> enums = {Style::kLong, Style::kShort,          \
                                      Style::kNarrow, Style::kNumeric};     \
    GET_UNIT_OPTION_BASE(name, strings, enums, Style::kNumeric, prev_style, \
                         result);                                           \
  } while (false)

MaybeHandle<JSDurationFormat> JSDurationFormat::New(
    Isolate* isolate, Handle<Map> map, Handle<Object> locales,
    Handle<Object> input_options) {
  Factory* factory = isolate->factory();

  // 3. Let requestedLocales be ? CanonicalizeLocaleList(locales).
  Maybe<std::vector<std::string>> maybe_requested_locales =
      Intl::CanonicalizeLocaleList(isolate, locales);
  MAYBE_RETURN(maybe_requested_locales, Handle<JSDurationFormat>());
  std::vector<std::string> requested_locales =
      maybe_requested_locales.FromJust();

  // 4. Let options be GetOptionsObject(options).
  Handle<JSReceiver> options;
  const char* method = "Intl.DurationFormat";
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, input_options, method),
                             JSDurationFormat);

  // 5. Let matcher be ? GetOption(options, "localeMatcher", "string", «
  // "lookup", "best fit" », "best fit").
  Maybe<Intl::MatcherOption> maybe_locale_matcher =
      Intl::GetLocaleMatcher(isolate, options, method);
  MAYBE_RETURN(maybe_locale_matcher, MaybeHandle<JSDurationFormat>());
  Intl::MatcherOption matcher = maybe_locale_matcher.FromJust();

  // 6. Let numberingSystem be ? GetOption(options, "numberingSystem", "string",
  // undefined, undefined).
  std::unique_ptr<char[]> numbering_system_str = nullptr;
  Maybe<bool> maybe_numberingSystem =
      Intl::GetNumberingSystem(isolate, options, method, &numbering_system_str);
  MAYBE_RETURN(maybe_numberingSystem, MaybeHandle<JSDurationFormat>());

  // 7. If numberingSystem does not match the Unicode Locale Identifier type
  // nonterminal, throw a RangeError exception.

  // 8. Let opt be the Record { [[localeMatcher]]: matcher, [[nu]]:
  // numberingSystem }.

  // 9. Let r be ResolveLocale(%DurationFormat%.[[AvailableLocales]],
  // requestedLocales, opt, %DurationFormat%.[[RelevantExtensionKeys]],
  // %DurationFormat%.[[LocaleData]]).
  Maybe<Intl::ResolvedLocale> maybe_resolve_locale =
      Intl::ResolveLocale(isolate, JSDurationFormat::GetAvailableLocales(),
                          requested_locales, matcher, {"nu"});
  if (maybe_resolve_locale.IsNothing()) {
    THROW_NEW_ERROR(isolate, NewRangeError(MessageTemplate::kIcuError),
                    JSDurationFormat);
  }
  Intl::ResolvedLocale r = maybe_resolve_locale.FromJust();

  // 10. Let locale be r.[[locale]].

  UErrorCode status = U_ZERO_ERROR;

  icu::Locale icu_locale = r.icu_locale;
  if (numbering_system_str != nullptr) {
    auto nu_extension_it = r.extensions.find("nu");
    if (nu_extension_it != r.extensions.end() &&
        nu_extension_it->second != numbering_system_str.get()) {
      icu_locale.setUnicodeKeywordValue("nu", nullptr, status);
      DCHECK(U_SUCCESS(status));
    }
  }
  // 11. Set durationFormat.[[Locale]] to locale.
  Maybe<std::string> maybe_locale_str = Intl::ToLanguageTag(icu_locale);
  MAYBE_RETURN(maybe_locale_str, MaybeHandle<JSDurationFormat>());

  Handle<String> locale_str = isolate->factory()->NewStringFromAsciiChecked(
      maybe_locale_str.FromJust().c_str());

  // 12. Set durationFormat.[[NumberingSystem]] to r.[[nu]].
  if (numbering_system_str != nullptr &&
      Intl::IsValidNumberingSystem(numbering_system_str.get())) {
    icu_locale.setUnicodeKeywordValue("nu", numbering_system_str.get(), status);
    DCHECK(U_SUCCESS(status));
  }

  icu::number::LocalizedNumberFormatter number_formatter =
      icu::number::NumberFormatter::withLocale(icu_locale)
          .roundingMode(UNUM_ROUND_HALFUP);

  std::string numbering_system = Intl::GetNumberingSystem(icu_locale);
  // For 'latn' numbering system, skip the adoptSymbols which would cause
  // 10.1%-13.7% of regression of JSTests/Intl-NewIntlNumberFormat
  // See crbug/1052751 so we skip calling adoptSymbols and depending on the
  // default instead.
  if (!numbering_system.empty() && numbering_system != "latn") {
    number_formatter = number_formatter.adoptSymbols(
        icu::NumberingSystem::createInstanceByName(numbering_system.c_str(),
                                                   status));
    CHECK(U_SUCCESS(status));
  }

  // 13. Let style be ? GetOption(options, "style", "string", « "long", "short",
  // "narrow", "digital" », "long").
  Maybe<Style> maybe_style = GetStringOption<Style>(
      isolate, options, "style", method, {"long", "short", "narrow", "digital"},
      {Style::kLong, Style::kShort, Style::kNarrow, Style::kDigital},
      Style::kLong);
  MAYBE_RETURN(maybe_style, Handle<JSDurationFormat>());
  Style style = maybe_style.FromJust();

  // 14. Set durationFormat.[[Style]] to style.

  // 15. Set durationFormat.[[DataLocale]] to r.[[dataLocale]].

  // 16. Let prevStyle be undefined.
  Style prev_style = Style::kUndefined;

  // 17. For each row in Table 1, except the header row, in table order, do

  // a. Let styleSlot be the Style Slot value.

  // b. Let displaySlot be the Display Slot value.

  // c. Let unit be the Unit value.

  // d. Let valueList be the Values value.

  // e. Let digitalBase be the Digital Default value.

  // f. Let unitOptions be ? GetUnitOptions(unit, options, style, valueList,
  // digitalBase, prevStyle).
  StyleAndDisplay style_and_display[Field::kCount];
  GET_UNIT_OPTION_1(years, prev_style, style_and_display[Field::kYears]);
  GET_UNIT_OPTION_1(months, prev_style, style_and_display[Field::kMonths]);
  GET_UNIT_OPTION_1(weeks, prev_style, style_and_display[Field::kWeeks]);
  GET_UNIT_OPTION_1(days, prev_style, style_and_display[Field::kDays]);

  GET_UNIT_OPTION_2(hours, prev_style, style_and_display[Field::kHours]);
  prev_style = style_and_display[Field::kHours].style;

  GET_UNIT_OPTION_2(minutes, prev_style, style_and_display[Field::kMinutes]);
  prev_style = style_and_display[Field::kMinutes].style;

  GET_UNIT_OPTION_2(seconds, prev_style, style_and_display[Field::kSeconds]);
  prev_style = style_and_display[Field::kSeconds].style;

  GET_UNIT_OPTION_3(milliseconds, prev_style,
                    style_and_display[Field::kMilliseconds]);
  prev_style = style_and_display[Field::kMilliseconds].style;

  GET_UNIT_OPTION_3(microseconds, prev_style,
                    style_and_display[Field::kMicroseconds]);
  prev_style = style_and_display[Field::kMicroseconds].style;

  GET_UNIT_OPTION_3(nanoseconds, prev_style,
                    style_and_display[Field::kMicroseconds]);
  // g. Set durationFormat.[[<styleSlot>]] to unitOptions.[[Style]].

  // h. Set durationFormat.[[<displaySlot>]] to unitOptions.[[Display]].

  // i. If unit is one of "hours", "minutes", "seconds", "milliseconds", or
  // "microseconds", then

  // i. Set prevStyle to unitOptions.[[Style]].

  // 18. Set durationFormat.[[FractionalDigits]] to ? GetNumberOption(options,
  // "fractionalDigits", 0, 9, undefined).
  Maybe<int> maybe_fractional_digits = GetNumberOption(
      isolate, options, factory->fractionalDigits_string(), 0, 9, -1);
  MAYBE_RETURN(maybe_fractional_digits, Handle<JSDurationFormat>());
  int fractional_digits = fractional_digits =
      maybe_fractional_digits.FromJust();

  icu::ListFormatter* list_formatter = icu::ListFormatter::createInstance(
      icu_locale, ULISTFMT_TYPE_UNITS, toListWidth(style), status);
  if (U_FAILURE(status) || list_formatter == nullptr) {
    delete list_formatter;
    THROW_NEW_ERROR(isolate, NewRangeError(MessageTemplate::kIcuError),
                    JSDurationFormat);
  }
  number_formatter = number_formatter.unitWidth(toWidth(style));
  v8::internal::DurationFormatInternal* internal =
      new v8::internal::ListDurationFormat(list_formatter, number_formatter,
                                           style_and_display, status);
  if (U_FAILURE(status) || internal == nullptr) {
    delete internal;
    delete list_formatter;
  }

  Handle<Managed<DurationFormatInternal>> managed_internal =
      Managed<DurationFormatInternal>::FromRawPtr(isolate, 0, internal);
  // 19. Return durationFormat.
  Handle<JSDurationFormat> duration_format = Handle<JSDurationFormat>::cast(
      factory->NewFastOrSlowJSObjectFromMap(map));
  duration_format->set_flags(0);
  duration_format->set_style(style);
  duration_format->set_locale(*locale_str);
  duration_format->set_internal(*managed_internal);
  return duration_format;
}

Handle<JSObject> JSDurationFormat::ResolvedOptions(
    Isolate* isolate, Handle<JSDurationFormat> format) {
  Factory* factory = isolate->factory();
  Handle<JSObject> result = factory->NewJSObject(isolate->object_function());

  DurationFormatInternal* internal = format->internal().raw();

  Handle<String> locale(format->locale(), isolate);
  JSObject::AddProperty(isolate, result, factory->locale_string(), locale,
                        NONE);

  JSObject::AddProperty(isolate, result, factory->style_string(),
                        StyleAsString(isolate, format->style()), NONE);

#define ADD_STYLE_AND_DISPLAY(f, F)                                      \
  JSObject::AddProperty(                                                 \
      isolate, result, factory->NewStringFromStaticChars(#f),            \
      StyleAsString(isolate, internal->style(Field::k##F)), NONE);       \
  JSObject::AddProperty(isolate, result,                                 \
                        factory->NewStringFromStaticChars(#f "Display"), \
                        internal->display(Field::k##F) == Display::kAuto \
                            ? factory->auto_string()                     \
                            : factory->always_string(),                  \
                        NONE);

  ADD_STYLE_AND_DISPLAY(years, Years)
  ADD_STYLE_AND_DISPLAY(months, Months)
  ADD_STYLE_AND_DISPLAY(weeks, Weeks)
  ADD_STYLE_AND_DISPLAY(days, Days)
  ADD_STYLE_AND_DISPLAY(hours, Hours)
  ADD_STYLE_AND_DISPLAY(minutes, Minutes)
  ADD_STYLE_AND_DISPLAY(seconds, Seconds)
  ADD_STYLE_AND_DISPLAY(milliseconds, Milliseconds)
  ADD_STYLE_AND_DISPLAY(microseconds, Microseconds)
  ADD_STYLE_AND_DISPLAY(nanoseconds, Nanoseconds)
#undef ADD_STYLE_AND_DISPLAY

  Handle<String> numberingSystem;
  CHECK(Intl::ToString(isolate, internal->numberingSystem())
            .ToHandle(&numberingSystem));

  JSObject::AddProperty(isolate, result, factory->numberingSystem_string(),
                        numberingSystem, NONE);

  return result;
}

MaybeHandle<String> JSDurationFormat::Format(Isolate* isolate,
                                             Handle<Object> value_obj,
                                             Handle<JSDurationFormat> format) {
  // TODO(ftang)
  return isolate->factory()->days_string();
}

MaybeHandle<JSArray> JSDurationFormat::FormatToParts(
    Isolate* isolate, Handle<Object> value_obj,
    Handle<JSDurationFormat> format) {
  Factory* factory = isolate->factory();
  Handle<JSArray> array = factory->NewJSArray(0);
  // TODO(ftang)
  return array;
}

const std::set<std::string>& JSDurationFormat::GetAvailableLocales() {
  return JSNumberFormat::GetAvailableLocales();
}

}  // namespace internal
}  // namespace v8
