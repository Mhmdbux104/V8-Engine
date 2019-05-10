// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_INTL_SUPPORT
#error Internationalization is expected to be enabled.
#endif  // V8_INTL_SUPPORT

#include "src/objects/js-display-names.h"

#include <map>
#include <memory>
#include <string>

#include "src/heap/factory.h"
#include "src/isolate.h"
#include "src/objects-inl.h"
#include "src/objects/intl-objects.h"
#include "src/objects/js-display-names-inl.h"
#include "unicode/dtfmtsym.h"
#include "unicode/dtptngen.h"
#include "unicode/locdspnm.h"
#include "unicode/timezone.h"
#include "unicode/tznames.h"
#include "unicode/uloc.h"
#include "unicode/unistr.h"
#include "unicode/uscript.h"

namespace v8 {
namespace internal {

enum class Style {
  kLong,
  kShort,
  kNarrow,
};

enum class Type {
  kLanguage,
  kRegion,
  kScript,
  kCurrency,
  kDateField,
  kDateSymbol,
};

UDisplayContext ToUDisplayContext(Style style) {
  switch (style) {
    case Style::kLong:
      return UDISPCTX_LENGTH_FULL;
    case Style::kShort:
    case Style::kNarrow:
      return UDISPCTX_LENGTH_SHORT;
  }
}

class DisplayNamesInternal {
 public:
  DisplayNamesInternal() {}
  virtual ~DisplayNamesInternal() {}
  virtual const char* type() const = 0;
  virtual const char* style() const = 0;
  virtual icu::Locale locale() const = 0;
  virtual Maybe<icu::UnicodeString> of(Isolate* isolate,
                                       const char* code) const = 0;
};

class LocaleDisplayNamesCommon : public DisplayNamesInternal {
 public:
  LocaleDisplayNamesCommon(const icu::Locale& locale, Style style) {
    UDisplayContext display_context[] = {ToUDisplayContext(style),
                                         UDISPCTX_DIALECT_NAMES,
                                         UDISPCTX_CAPITALIZATION_NONE};
    this->ldn =
        icu::LocaleDisplayNames::createInstance(locale, display_context, 3);
  }

  virtual ~LocaleDisplayNamesCommon() { delete ldn; }

  virtual const char* style() const {
    switch (ldn->getContext(UDISPCTX_TYPE_DISPLAY_LENGTH)) {
      case UDISPCTX_LENGTH_SHORT:
        return "short";
      case UDISPCTX_LENGTH_FULL:
        return "long";
      default:
        UNREACHABLE();
    }
  }

  virtual icu::Locale locale() const { return ldn->getLocale(); }

 protected:
  icu::LocaleDisplayNames* ldn;
};

bool IsCaseInsenstiveEquals(const char* s1, const char* s2) {
  std::string str1(s1);
  std::string str2(s2);
  std::transform(
      str1.begin(), str1.end(), str1.begin(),
      [](unsigned char c) -> unsigned char { return std::tolower(c); });
  std::transform(
      str2.begin(), str2.end(), str2.begin(),
      [](unsigned char c) -> unsigned char { return std::tolower(c); });
  return str1 == str2;
}

class LanguageDisplayNames : public LocaleDisplayNamesCommon {
 public:
  LanguageDisplayNames(const icu::Locale& locale, Style style)
      : LocaleDisplayNamesCommon(locale, style) {}
  virtual ~LanguageDisplayNames() {}
  virtual const char* type() const { return "language"; }
  virtual Maybe<icu::UnicodeString> of(Isolate* isolate,
                                       const char* code) const {
    UErrorCode status = U_ZERO_ERROR;
    icu::Locale l =
        icu::Locale(icu::Locale::forLanguageTag(code, status).getBaseName());
    std::string checked = l.toLanguageTag<std::string>(status);

    if (U_FAILURE(status) || !IsCaseInsenstiveEquals(code, checked.c_str())) {
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate, NewRangeError(MessageTemplate::kInvalidArgument),
          Nothing<icu::UnicodeString>());
    }

    icu::UnicodeString result;
    ldn->localeDisplayName(checked.c_str(), result);

    if (result.length() == 0) {
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate, NewRangeError(MessageTemplate::kInvalidArgument),
          Nothing<icu::UnicodeString>());
    }
    return Just(result);
  }
};

class RegionDisplayNames : public LocaleDisplayNamesCommon {
 public:
  explicit RegionDisplayNames(const icu::Locale& locale)
      : LocaleDisplayNamesCommon(locale, Style::kLong) {}
  virtual ~RegionDisplayNames() {}
  virtual const char* type() const { return "region"; }
  virtual Maybe<icu::UnicodeString> of(Isolate* isolate,
                                       const char* code) const {
    // regionDisplayName require correct case of the code.
    std::string code_str(code);
    std::transform(
        code_str.begin(), code_str.end(), code_str.begin(),
        [](unsigned char c) -> unsigned char { return std::toupper(c); });

    if (code_str.length() != 2 || code_str[0] < 'A' || 'Z' < code_str[0] ||
        code_str[1] < 'A' || 'Z' < code_str[1]) {
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate, NewRangeError(MessageTemplate::kInvalidArgument),
          Nothing<icu::UnicodeString>());
    }

    icu::UnicodeString result;
    ldn->regionDisplayName(code_str.c_str(), result);
    // regionDisplayName return the input as is in case of lacking the
    // localized data.
    if (result == icu::UnicodeString(code_str.c_str())) {
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate, NewRangeError(MessageTemplate::kInvalidArgument),
          Nothing<icu::UnicodeString>());
    }
    return Just(result);
  }
};

class ScriptDisplayNames : public LocaleDisplayNamesCommon {
 public:
  explicit ScriptDisplayNames(const icu::Locale& locale)
      : LocaleDisplayNamesCommon(locale, Style::kLong) {}
  virtual ~ScriptDisplayNames() {}
  virtual const char* type() const { return "script"; }
  virtual Maybe<icu::UnicodeString> of(Isolate* isolate,
                                       const char* code) const {
    // scriptDisplayName require correct case of the code.
    std::string code_str(code);
    code_str[0] = std::toupper(code_str[0]);
    std::transform(
        code_str.begin() + 1, code_str.end(), code_str.begin() + 1,
        [](unsigned char c) -> unsigned char { return std::tolower(c); });

    if (code_str.length() != 4 || code_str[0] < 'A' || 'Z' < code_str[0] ||
        code_str[1] < 'a' || 'z' < code_str[1] || code_str[2] < 'a' ||
        'z' < code_str[2] || code_str[3] < 'a' || 'z' < code_str[3]) {
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate, NewRangeError(MessageTemplate::kInvalidArgument),
          Nothing<icu::UnicodeString>());
    }

    icu::UnicodeString result;
    ldn->scriptDisplayName(code_str.c_str(), result);
    // regionDisplayName return the input as is in case of lacking the
    // localized data.
    if (result == icu::UnicodeString(code_str.c_str())) {
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate, NewRangeError(MessageTemplate::kInvalidArgument),
          Nothing<icu::UnicodeString>());
    }
    return Just(result);
  }
};

class CurrencyDisplayNames : public LocaleDisplayNamesCommon {
 public:
  CurrencyDisplayNames(const icu::Locale& locale, Style style)
      : LocaleDisplayNamesCommon(locale, style) {}
  virtual ~CurrencyDisplayNames() {}
  virtual const char* type() const { return "currency"; }
  virtual Maybe<icu::UnicodeString> of(Isolate* isolate,
                                       const char* code) const {
    std::string code_str(code);
    std::transform(
        code_str.begin(), code_str.end(), code_str.begin(),
        [](unsigned char c) -> unsigned char { return std::toupper(c); });

    if (code_str.length() != 3 || code_str[0] < 'A' || 'Z' < code_str[0] ||
        code_str[1] < 'A' || 'Z' < code_str[1] || code_str[2] < 'A' ||
        'Z' < code_str[2]) {
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate, NewRangeError(MessageTemplate::kInvalidArgument),
          Nothing<icu::UnicodeString>());
    }

    icu::UnicodeString result;
    ldn->keyValueDisplayName("currency", code_str.c_str(), result);

    if (result == icu::UnicodeString(code_str.c_str())) {
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate, NewRangeError(MessageTemplate::kInvalidArgument),
          Nothing<icu::UnicodeString>());
    }
    return Just(result);
  }
};

const char* UDateTimePGDisplayWidthToString(UDateTimePGDisplayWidth width) {
  switch (width) {
    case UDATPG_WIDE:
      return "long";
    case UDATPG_ABBREVIATED:
      return "short";
    case UDATPG_NARROW:
      return "narrow";
      UNREACHABLE();
  }
}

UDateTimePGDisplayWidth StyleToUDateTimePGDisplayWidth(Style style) {
  switch (style) {
    case Style::kLong:
      return UDATPG_WIDE;
    case Style::kShort:
      return UDATPG_ABBREVIATED;
    case Style::kNarrow:
      return UDATPG_NARROW;
  }
}

Maybe<UDateTimePatternField> StringToUDateTimePatternField(const char* code) {
  if (strcmp(code, "era") == 0) return Just(UDATPG_ERA_FIELD);
  if (strcmp(code, "year") == 0) return Just(UDATPG_YEAR_FIELD);
  if (strcmp(code, "quarter") == 0) return Just(UDATPG_QUARTER_FIELD);
  if (strcmp(code, "month") == 0) return Just(UDATPG_MONTH_FIELD);
  if (strcmp(code, "weekOfYear") == 0) return Just(UDATPG_WEEK_OF_YEAR_FIELD);
  if (strcmp(code, "weekday") == 0) return Just(UDATPG_WEEKDAY_FIELD);
  if (strcmp(code, "day") == 0) return Just(UDATPG_DAY_FIELD);
  if (strcmp(code, "dayperiod") == 0) return Just(UDATPG_DAYPERIOD_FIELD);
  if (strcmp(code, "hour") == 0) return Just(UDATPG_HOUR_FIELD);
  if (strcmp(code, "minute") == 0) return Just(UDATPG_MINUTE_FIELD);
  if (strcmp(code, "second") == 0) return Just(UDATPG_SECOND_FIELD);
  if (strcmp(code, "zone") == 0) return Just(UDATPG_ZONE_FIELD);
  return Nothing<UDateTimePatternField>();
}

class DateFieldDisplayNames : public DisplayNamesInternal {
 public:
  DateFieldDisplayNames(const icu::Locale& locale, Style style)
      : icu_locale(locale), width(StyleToUDateTimePGDisplayWidth(style)) {
    UErrorCode status = U_ZERO_ERROR;
    this->generator =
        icu::DateTimePatternGenerator::createInstance(locale, status);
    CHECK(U_SUCCESS(status));
  }
  virtual ~DateFieldDisplayNames() { delete generator; }
  virtual const char* type() const { return "dateField"; }
  virtual const char* style() const {
    return UDateTimePGDisplayWidthToString(width);
  }
  virtual icu::Locale locale() const { return icu_locale; }
  virtual Maybe<icu::UnicodeString> of(Isolate* isolate,
                                       const char* code) const {
    Maybe<UDateTimePatternField> maybe_field =
        StringToUDateTimePatternField(code);
    if (maybe_field.IsNothing()) {
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate, NewRangeError(MessageTemplate::kInvalidArgument),
          Nothing<icu::UnicodeString>());
    }
    return Just(
        generator->getFieldDisplayName(maybe_field.FromJust(), this->width));
  }

 private:
  icu::Locale icu_locale;
  UDateTimePGDisplayWidth width;
  icu::DateTimePatternGenerator* generator;
};

icu::DateFormatSymbols::DtWidthType StyleToDtWidthType(Style style) {
  switch (style) {
    case Style::kLong:
      return icu::DateFormatSymbols::WIDE;
    case Style::kShort:
      return icu::DateFormatSymbols::SHORT;
    case Style::kNarrow:
      return icu::DateFormatSymbols::NARROW;
  }
}

const char* DtWidthTypeAsString(icu::DateFormatSymbols::DtWidthType width) {
  switch (width) {
    case icu::DateFormatSymbols::WIDE:
      return "long";
    case icu::DateFormatSymbols::SHORT:
      return "short";
    case icu::DateFormatSymbols::ABBREVIATED:
    case icu::DateFormatSymbols::NARROW:
      return "narrow";
    case icu::DateFormatSymbols::DT_WIDTH_COUNT:
      UNREACHABLE();
  }
}

class DateSymbolDisplayNames : public DisplayNamesInternal {
 public:
  DateSymbolDisplayNames(const icu::Locale& locale, Style style)
      : icu_locale(locale), width_type(StyleToDtWidthType(style)) {
    UErrorCode status = U_ZERO_ERROR;
    this->symbols = icu::DateFormatSymbols::createForLocale(locale, status);
    CHECK(U_SUCCESS(status));
  }
  virtual ~DateSymbolDisplayNames() { delete symbols; }
  virtual const char* type() const { return "dateSymbol"; }
  virtual const char* style() const {
    return DtWidthTypeAsString(this->width_type);
  }
  virtual icu::Locale locale() const { return icu_locale; }
  virtual Maybe<icu::UnicodeString> of(Isolate* isolate,
                                       const char* code) const {
    int32_t count;
    const char* months[] = {"january",   "february", "march",    "april",
                            "may",       "june",     "july",     "august",
                            "september", "october",  "november", "december"};

    for (int i = 0; i < 12; i++) {
      if (strcmp(code, months[i]) == 0) {
        return Just(this->symbols->getMonths(
            count, icu::DateFormatSymbols::STANDALONE, this->width_type)[i]);
      }
    }

    const char* weeks[] = {
        "",          "sunday",   "monday", "tuesday",
        "wednesday", "thursday", "friday", "saturday",
    };

    for (int i = 1; i <= 7; i++) {
      if (strcmp(code, weeks[i]) == 0) {
        return Just(this->symbols->getWeekdays(
            count, icu::DateFormatSymbols::STANDALONE, this->width_type)[i]);
      }
    }

    const char* quarters[] = {"q1", "q2", "q3", "q4"};

    for (int i = 0; i < 4; i++) {
      if (strcmp(code, quarters[i]) == 0) {
        icu::DateFormatSymbols::DtWidthType width_type = this->width_type;
        if (width_type == icu::DateFormatSymbols::NARROW) {
          width_type = icu::DateFormatSymbols::ABBREVIATED;
        }
        return Just(this->symbols->getQuarters(
            count, icu::DateFormatSymbols::STANDALONE, width_type)[i]);
      }
    }

    const char* am_pm[] = {"am", "pm"};
    for (int i = 0; i < 2; i++) {
      if (strcmp(code, am_pm[i]) == 0) {
        return Just(this->symbols->getAmPmStrings(count)[i]);
      }
    }

    // TODO(ftang)
    return Nothing<icu::UnicodeString>();
  }

 private:
  icu::Locale icu_locale;
  icu::DateFormatSymbols::DtWidthType width_type;
  icu::DateFormatSymbols* symbols;
};

DisplayNamesInternal* CreateInternal(const icu::Locale& locale, Style style,
                                     Type type) {
  switch (type) {
    case Type::kLanguage:
      return new LanguageDisplayNames(locale, style);
    case Type::kRegion:
      return new RegionDisplayNames(locale);
    case Type::kScript:
      return new ScriptDisplayNames(locale);
    case Type::kCurrency:
      return new CurrencyDisplayNames(locale, style);
    case Type::kDateField:
      return new DateFieldDisplayNames(locale, style);
    case Type::kDateSymbol:
      return new DateSymbolDisplayNames(locale, style);
    default:
      UNREACHABLE();
  }
}

MaybeHandle<JSDisplayNames> JSDisplayNames::Initialize(
    Isolate* isolate, Handle<JSDisplayNames> display_names,
    Handle<Object> locales, Handle<Object> input_options) {
  // 1. Let requestedLocales be ? CanonicalizeLocaleList(locales).
  Maybe<std::vector<std::string>> maybe_requested_locales =
      Intl::CanonicalizeLocaleList(isolate, locales);
  MAYBE_RETURN(maybe_requested_locales, Handle<JSDisplayNames>());
  std::vector<std::string> requested_locales =
      maybe_requested_locales.FromJust();

  // 2. If options is undefined, then
  Handle<JSReceiver> options;
  if (input_options->IsUndefined(isolate)) {
    // 2. a. Let options be ObjectCreate(null).
    options = isolate->factory()->NewJSObjectWithNullProto();
    // 3. Else
  } else {
    // 3. a. Let options be ? ToObject(options).
    ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                               Object::ToObject(isolate, input_options),
                               JSDisplayNames);
  }

  // 4. Let opt be a new Record.
  // 5. Let matcher be ? GetOption(options, "localeMatcher", "string", «
  // "lookup", "best fit" », "best fit").
  // 6. Set opt.[[localeMatcher]] to matcher.
  Maybe<Intl::MatcherOption> maybe_locale_matcher =
      Intl::GetLocaleMatcher(isolate, options, "Intl.DisplayNames");
  MAYBE_RETURN(maybe_locale_matcher, MaybeHandle<JSDisplayNames>());
  Intl::MatcherOption matcher = maybe_locale_matcher.FromJust();

  // 7. Let localeData be %DisplayNames%.[[LocaleData]].
  // 8. Let r be
  // ResolveLocale(%DisplayNames%.[[AvailableLocales]],
  //               requestedLocales, opt,
  //               %DisplayNames%.[[RelevantExtensionKeys]], localeData).
  Intl::ResolvedLocale r =
      Intl::ResolveLocale(isolate, JSDisplayNames::GetAvailableLocales(),
                          requested_locales, matcher, {});

  const char* service = "Intl.DisplayNames";

  Maybe<Style> maybe_style = Intl::GetStringOption<Style>(
      isolate, options, "style", service, {"long", "short", "narrow"},
      {Style::kLong, Style::kShort, Style::kNarrow}, Style::kLong);
  MAYBE_RETURN(maybe_style, MaybeHandle<JSDisplayNames>());
  Style style = maybe_style.FromJust();

  Maybe<Type> maybe_type = Intl::GetStringOption<Type>(
      isolate, options, "type", service,
      {"language", "region", "script", "currency", "dateField", "dateSymbol"},
      {Type::kLanguage, Type::kRegion, Type::kScript, Type::kCurrency,
       Type::kDateField, Type::kDateSymbol},
      Type::kLanguage);
  MAYBE_RETURN(maybe_type, MaybeHandle<JSDisplayNames>());
  Type type = maybe_type.FromJust();

  DisplayNamesInternal* internal = CreateInternal(r.icu_locale, style, type);

  Handle<Managed<DisplayNamesInternal>> managed_internal =
      Managed<DisplayNamesInternal>::FromRawPtr(isolate, 0, internal);

  display_names->set_display_names_internal(*managed_internal);

  return display_names;
}

Handle<JSObject> JSDisplayNames::ResolvedOptions(
    Isolate* isolate, Handle<JSDisplayNames> display_names) {
  Factory* factory = isolate->factory();
  Handle<JSObject> options = factory->NewJSObject(isolate->object_function());

  DisplayNamesInternal* internal =
      display_names->display_names_internal()->raw();

  Maybe<std::string> maybe_locale = Intl::ToLanguageTag(internal->locale());
  CHECK(maybe_locale.IsJust());
  Handle<String> locale = isolate->factory()->NewStringFromAsciiChecked(
      maybe_locale.FromJust().c_str());
  Handle<String> style = factory->NewStringFromAsciiChecked(internal->style());
  Handle<String> type = factory->NewStringFromAsciiChecked(internal->type());

  CHECK(JSReceiver::CreateDataProperty(isolate, options,
                                       factory->locale_string(), locale,
                                       Just(kDontThrow))
            .FromJust());
  CHECK(JSReceiver::CreateDataProperty(
            isolate, options, factory->style_string(), style, Just(kDontThrow))
            .FromJust());

  CHECK(JSReceiver::CreateDataProperty(isolate, options, factory->type_string(),
                                       type, Just(kDontThrow))
            .FromJust());

  return options;
}

MaybeHandle<String> JSDisplayNames::Of(Isolate* isolate,
                                       Handle<JSDisplayNames> display_names,
                                       Handle<String> code) {
  DisplayNamesInternal* internal =
      display_names->display_names_internal()->raw();
  Maybe<icu::UnicodeString> maybe_result =
      internal->of(isolate, code->ToCString().get());
  MAYBE_RETURN(maybe_result, Handle<String>());
  return Intl::ToString(isolate, maybe_result.FromJust());
}

std::set<std::string> JSDisplayNames::GetAvailableLocales() {
  int32_t num_locales = 0;
  const icu::Locale* icu_available_locales =
      icu::Locale::getAvailableLocales(num_locales);
  return Intl::BuildLocaleSet(icu_available_locales, num_locales);
}

}  // namespace internal
}  // namespace v8
