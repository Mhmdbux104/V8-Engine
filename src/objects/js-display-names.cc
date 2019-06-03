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

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/intl-objects.h"
#include "src/objects/js-display-names-inl.h"
#include "src/objects/objects-inl.h"
#include "unicode/dtfmtsym.h"
#include "unicode/dtptngen.h"
#include "unicode/localebuilder.h"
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

enum class Fallback {
  kCode,
  kNone,
};

bool IsUnicodeScriptSubtag(const std::string& value) {
  UErrorCode status = U_ZERO_ERROR;
  icu::LocaleBuilder builder;
  builder.setScript(value).build(status);
  return U_SUCCESS(status);
}

bool IsUnicodeRegionSubtag(const std::string& value) {
  UErrorCode status = U_ZERO_ERROR;
  icu::LocaleBuilder builder;
  builder.setRegion(value).build(status);
  return U_SUCCESS(status);
}

bool StartsWithUnicodeLanguageId(const std::string& value) {
  UErrorCode status = U_ZERO_ERROR;
  icu::LocaleBuilder builder;
  icu::Locale l = builder.setLanguageTag(value).clearExtensions().build(status);
  return value == l.toLanguageTag<std::string>(status) && U_SUCCESS(status);
}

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
  virtual bool fallback() const { return true; }
};

class LocaleDisplayNamesCommon : public DisplayNamesInternal {
 public:
  LocaleDisplayNamesCommon(const icu::Locale& locale, Style style,
                           bool fallback) {
    UDisplayContext sub =
        fallback ? UDISPCTX_SUBSTITUTE : UDISPCTX_NO_SUBSTITUTE;
    UDisplayContext display_context[] = {ToUDisplayContext(style),
                                         UDISPCTX_DIALECT_NAMES,
                                         UDISPCTX_CAPITALIZATION_NONE, sub};
    this->ldn =
        icu::LocaleDisplayNames::createInstance(locale, display_context, 4);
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

  virtual bool fallback() const {
    UDisplayContext context =
        ldn->getContext(UDISPCTX_TYPE_SUBSTITUTE_HANDLING);
    return context != UDISPCTX_NO_SUBSTITUTE;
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
  LanguageDisplayNames(const icu::Locale& locale, Style style, bool fallback)
      : LocaleDisplayNamesCommon(locale, style, fallback) {}
  virtual ~LanguageDisplayNames() {}
  virtual const char* type() const { return "language"; }
  virtual Maybe<icu::UnicodeString> of(Isolate* isolate,
                                       const char* code) const {
    UErrorCode status = U_ZERO_ERROR;
    icu::Locale l =
        icu::Locale(icu::Locale::forLanguageTag(code, status).getBaseName());
    std::string checked = l.toLanguageTag<std::string>(status);

    if (U_FAILURE(status) || !StartsWithUnicodeLanguageId(code) ||
        !IsCaseInsenstiveEquals(code, checked.c_str())) {
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate, NewRangeError(MessageTemplate::kInvalidArgument),
          Nothing<icu::UnicodeString>());
    }

    icu::UnicodeString result;
    ldn->localeDisplayName(checked.c_str(), result);

    return Just(result);
  }
};

class RegionDisplayNames : public LocaleDisplayNamesCommon {
 public:
  explicit RegionDisplayNames(const icu::Locale& locale, bool fallback)
      : LocaleDisplayNamesCommon(locale, Style::kLong, fallback) {}
  virtual ~RegionDisplayNames() {}
  virtual const char* type() const { return "region"; }
  virtual Maybe<icu::UnicodeString> of(Isolate* isolate,
                                       const char* code) const {
    // regionDisplayName require correct case of the code.
    std::string code_str(code);
    std::transform(
        code_str.begin(), code_str.end(), code_str.begin(),
        [](unsigned char c) -> unsigned char { return std::toupper(c); });

    if (!IsUnicodeRegionSubtag(code_str)) {
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate, NewRangeError(MessageTemplate::kInvalidArgument),
          Nothing<icu::UnicodeString>());
    }

    icu::UnicodeString result;
    ldn->regionDisplayName(code_str.c_str(), result);
    return Just(result);
  }
};

class ScriptDisplayNames : public LocaleDisplayNamesCommon {
 public:
  explicit ScriptDisplayNames(const icu::Locale& locale, bool fallback)
      : LocaleDisplayNamesCommon(locale, Style::kLong, fallback) {}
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

    if (!IsUnicodeScriptSubtag(code_str)) {
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate, NewRangeError(MessageTemplate::kInvalidArgument),
          Nothing<icu::UnicodeString>());
    }

    icu::UnicodeString result;
    ldn->scriptDisplayName(code_str.c_str(), result);
    return Just(result);
  }
};

class CurrencyDisplayNames : public LocaleDisplayNamesCommon {
 public:
  CurrencyDisplayNames(const icu::Locale& locale, Style style, bool fallback)
      : LocaleDisplayNamesCommon(locale, style, fallback) {}
  virtual ~CurrencyDisplayNames() {}
  virtual const char* type() const { return "currency"; }
  virtual Maybe<icu::UnicodeString> of(Isolate* isolate,
                                       const char* code) const {
    std::string code_str(code);
    std::transform(
        code_str.begin(), code_str.end(), code_str.begin(),
        [](unsigned char c) -> unsigned char { return std::toupper(c); });

    if (!Intl::IsWellFormedCurrencyCode(code_str)) {
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate, NewRangeError(MessageTemplate::kInvalidArgument),
          Nothing<icu::UnicodeString>());
    }

    icu::UnicodeString result;
    ldn->keyValueDisplayName("currency", code_str.c_str(), result);

    return Just(result);
  }

 private:
  static bool IsValidCode(const std::string& code) {
    return code.length() == 3 && 'A' <= code[0] && code[0] <= 'Z' &&
           'A' <= code[1] && code[1] <= 'Z' && 'A' <= code[2] && code[2] <= 'Z';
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

class PatternIndex {
 public:
  PatternIndex()
      : table({{"era", UDATPG_ERA_FIELD},
               {"year", UDATPG_YEAR_FIELD},
               {"quarter", UDATPG_QUARTER_FIELD},
               {"month", UDATPG_MONTH_FIELD},
               {"weekOfYear", UDATPG_WEEK_OF_YEAR_FIELD},
               {"weekday", UDATPG_WEEKDAY_FIELD},
               {"day", UDATPG_DAY_FIELD},
               {"dayPeriod", UDATPG_DAYPERIOD_FIELD},
               {"hour", UDATPG_HOUR_FIELD},
               {"minute", UDATPG_MINUTE_FIELD},
               {"second", UDATPG_SECOND_FIELD},
               {"zone", UDATPG_ZONE_FIELD}}) {}
  virtual ~PatternIndex() {}
  UDateTimePatternField Get(const std::string& key) const {
    auto found = table.find(key);
    if (found == table.end()) {
      // Use UDATPG_FIELD_COUNT to indicate not found.
      return UDATPG_FIELD_COUNT;
    }
    return found->second;
  }

 private:
  std::map<std::string, UDateTimePatternField> table;
};

V8_DECLARE_ONCE(initialize_pattern_index);
static const PatternIndex* kPatternIndex;
void InitializePatternIndex() { kPatternIndex = new PatternIndex(); }

UDateTimePatternField StringToUDateTimePatternField(const char* code) {
  base::CallOnce(&initialize_pattern_index, &InitializePatternIndex);
  return kPatternIndex->Get(code);
}

class DateFieldDisplayNames : public DisplayNamesInternal {
 public:
  DateFieldDisplayNames(const icu::Locale& locale, Style style)
      : icu_locale(locale), width(StyleToUDateTimePGDisplayWidth(style)) {
    UErrorCode status = U_ZERO_ERROR;
    generator.reset(
        icu::DateTimePatternGenerator::createInstance(locale, status));
    CHECK(U_SUCCESS(status));
  }
  virtual ~DateFieldDisplayNames() {}
  virtual const char* type() const { return "dateField"; }
  virtual const char* style() const {
    return UDateTimePGDisplayWidthToString(width);
  }
  virtual icu::Locale locale() const { return icu_locale; }
  virtual Maybe<icu::UnicodeString> of(Isolate* isolate,
                                       const char* code) const {
    UDateTimePatternField field = StringToUDateTimePatternField(code);
    if (field == UDATPG_FIELD_COUNT) {
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate, NewRangeError(MessageTemplate::kInvalidArgument),
          Nothing<icu::UnicodeString>());
    }
    return Just(generator->getFieldDisplayName(field, this->width));
  }

 private:
  icu::Locale icu_locale;
  UDateTimePGDisplayWidth width;
  std::unique_ptr<icu::DateTimePatternGenerator> generator;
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

enum DateSymbolCall {
  kGetMonths,
  kGetWeekdays,
  kGetQuarters,
  kGetAmPmStrings,

  kCount
};

class SymbolIndex {
 public:
  SymbolIndex()
      : table({{"january", {DateSymbolCall::kGetMonths, 0}},
               {"february", {DateSymbolCall::kGetMonths, 1}},
               {"march", {DateSymbolCall::kGetMonths, 2}},
               {"april", {DateSymbolCall::kGetMonths, 3}},
               {"may", {DateSymbolCall::kGetMonths, 4}},
               {"june", {DateSymbolCall::kGetMonths, 5}},
               {"july", {DateSymbolCall::kGetMonths, 6}},
               {"august", {DateSymbolCall::kGetMonths, 7}},
               {"september", {DateSymbolCall::kGetMonths, 8}},
               {"october", {DateSymbolCall::kGetMonths, 9}},
               {"november", {DateSymbolCall::kGetMonths, 10}},
               {"december", {DateSymbolCall::kGetMonths, 11}},
               {"sunday", {DateSymbolCall::kGetWeekdays, 1}},
               {"monday", {DateSymbolCall::kGetWeekdays, 2}},
               {"tuesday", {DateSymbolCall::kGetWeekdays, 3}},
               {"wednesday", {DateSymbolCall::kGetWeekdays, 4}},
               {"thursday", {DateSymbolCall::kGetWeekdays, 5}},
               {"friday", {DateSymbolCall::kGetWeekdays, 6}},
               {"saturday", {DateSymbolCall::kGetWeekdays, 7}},
               {"q1", {DateSymbolCall::kGetQuarters, 0}},
               {"q2", {DateSymbolCall::kGetQuarters, 1}},
               {"q3", {DateSymbolCall::kGetQuarters, 2}},
               {"q4", {DateSymbolCall::kGetQuarters, 3}},
               {"am", {DateSymbolCall::kGetAmPmStrings, 0}},
               {"pm", {DateSymbolCall::kGetAmPmStrings, 1}}}) {}

  Maybe<std::pair<DateSymbolCall, int32_t>> Get(const std::string& key) const {
    auto found = table.find(key);
    if (found == table.end()) {
      return Nothing<std::pair<DateSymbolCall, int32_t>>();
    }
    return Just(found->second);
  }

 private:
  std::map<std::string, std::pair<DateSymbolCall, int32_t>> table;
};

V8_DECLARE_ONCE(initialize_symbol_index);
static const SymbolIndex* kSymbolIndex;
void InitializeSymbolIndex() { kSymbolIndex = new SymbolIndex(); }

class DateSymbolDisplayNames : public DisplayNamesInternal {
 public:
  DateSymbolDisplayNames(const icu::Locale& locale, Style style)
      : icu_locale(locale), width_type(StyleToDtWidthType(style)) {
    UErrorCode status = U_ZERO_ERROR;
    symbols.reset(icu::DateFormatSymbols::createForLocale(locale, status));
    CHECK(U_SUCCESS(status));
    base::CallOnce(&initialize_symbol_index, &InitializeSymbolIndex);
  }
  virtual ~DateSymbolDisplayNames() {}
  virtual const char* type() const { return "dateSymbol"; }
  virtual const char* style() const {
    return DtWidthTypeAsString(this->width_type);
  }
  virtual icu::Locale locale() const { return icu_locale; }
  virtual Maybe<icu::UnicodeString> of(Isolate* isolate,
                                       const char* code) const {
    Maybe<std::pair<DateSymbolCall, int32_t>> maybe_index =
        kSymbolIndex->Get(code);
    if (maybe_index.IsNothing()) {
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate, NewRangeError(MessageTemplate::kInvalidArgument),
          Nothing<icu::UnicodeString>());
    }
    std::pair<DateSymbolCall, int32_t> pair = maybe_index.FromJust();
    const icu::UnicodeString* data = nullptr;
    int32_t count;
    switch (pair.first) {
      case DateSymbolCall::kGetMonths:
        data = symbols->getMonths(count, icu::DateFormatSymbols::STANDALONE,
                                  width_type);
        CHECK_EQ(count, 12);
        break;
      case DateSymbolCall::kGetWeekdays:
        data = symbols->getWeekdays(count, icu::DateFormatSymbols::STANDALONE,
                                    width_type);
        CHECK_EQ(count, 8);
        break;
      case DateSymbolCall::kGetQuarters:
        data =
            symbols->getQuarters(count, icu::DateFormatSymbols::STANDALONE,
                                 (width_type == icu::DateFormatSymbols::NARROW)
                                     ? icu::DateFormatSymbols::ABBREVIATED
                                     : width_type);
        CHECK_EQ(count, 4);
        break;
      case DateSymbolCall::kGetAmPmStrings:
        data = symbols->getAmPmStrings(count);
        CHECK_EQ(count, 2);
        break;
      default:
        UNREACHABLE();
    }
    CHECK_GT(count, pair.second);
    return Just(data[pair.second]);
  }

 private:
  icu::Locale icu_locale;
  icu::DateFormatSymbols::DtWidthType width_type;
  std::unique_ptr<icu::DateFormatSymbols> symbols;
};

DisplayNamesInternal* CreateInternal(const icu::Locale& locale, Style style,
                                     Type type, bool fallback) {
  switch (type) {
    case Type::kLanguage:
      return new LanguageDisplayNames(locale, style, fallback);
    case Type::kRegion:
      return new RegionDisplayNames(locale, fallback);
    case Type::kScript:
      return new ScriptDisplayNames(locale, fallback);
    case Type::kCurrency:
      return new CurrencyDisplayNames(locale, style, fallback);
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

  Maybe<Fallback> maybe_fallback = Intl::GetStringOption<Fallback>(
      isolate, options, "fallback", service, {"code", "none"},
      {Fallback::kCode, Fallback::kNone}, Fallback::kCode);
  MAYBE_RETURN(maybe_fallback, MaybeHandle<JSDisplayNames>());
  Fallback fallback = maybe_fallback.FromJust();

  DisplayNamesInternal* internal =
      CreateInternal(r.icu_locale, style, type, fallback == Fallback::kCode);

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
  Handle<String> fallback =
      internal->fallback() ? factory->code_string() : factory->none_string();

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
  CHECK(JSReceiver::CreateDataProperty(isolate, options,
                                       factory->fallback_string(), fallback,
                                       Just(kDontThrow))
            .FromJust());

  return options;
}

MaybeHandle<Object> JSDisplayNames::Of(Isolate* isolate,
                                       Handle<JSDisplayNames> display_names,
                                       Handle<String> code) {
  DisplayNamesInternal* internal =
      display_names->display_names_internal()->raw();
  Maybe<icu::UnicodeString> maybe_result =
      internal->of(isolate, code->ToCString().get());
  MAYBE_RETURN(maybe_result, Handle<Object>());
  icu::UnicodeString result = maybe_result.FromJust();
  if (result.isBogus()) {
    return isolate->factory()->undefined_value();
  }
  return Intl::ToString(isolate, result);
}

std::set<std::string> JSDisplayNames::GetAvailableLocales() {
  int32_t num_locales = 0;
  const icu::Locale* icu_available_locales =
      icu::Locale::getAvailableLocales(num_locales);
  return Intl::BuildLocaleSet(icu_available_locales, num_locales);
}

}  // namespace internal
}  // namespace v8
