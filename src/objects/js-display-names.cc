// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_INTL_SUPPORT
#error Internationalization is expected to be enabled.
#endif  // V8_INTL_SUPPORT

#include <memory>
#include <vector>

#include "src/objects/js-display-names-inl.h"
#include "src/objects/js-display-names.h"

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/intl-objects.h"
#include "src/objects/managed.h"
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

// Type: identifying the types of the display names.
//
// ecma402/#sec-properties-of-intl-displaynames-instances
enum class Type {
  kLanguage,
  kRegion,
  kScript,
  kCurrency,
  kWeekday,
  kMonth,
  kQuarter,
  kDayPeriod,
  kDateTimeField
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

UDisplayContext ToUDisplayContext(JSDisplayNames::Style style) {
  switch (style) {
    case JSDisplayNames::Style::kLong:
      return UDISPCTX_LENGTH_FULL;
    case JSDisplayNames::Style::kShort:
    case JSDisplayNames::Style::kNarrow:
      return UDISPCTX_LENGTH_SHORT;
  }
}

// Abstract class for all different types.
class DisplayNamesInternal {
 public:
  DisplayNamesInternal() {}
  virtual ~DisplayNamesInternal() {}
  virtual const char* type() const = 0;
  virtual icu::Locale locale() const = 0;
  virtual Maybe<icu::UnicodeString> of(Isolate* isolate,
                                       const char* code) const = 0;
  virtual const char* calendar() const { return nullptr; }
};

class LocaleDisplayNamesCommon : public DisplayNamesInternal {
 public:
  LocaleDisplayNamesCommon(const icu::Locale& locale,
                           JSDisplayNames::Style style, bool fallback)
      : style(style) {
    UDisplayContext sub =
        fallback ? UDISPCTX_SUBSTITUTE : UDISPCTX_NO_SUBSTITUTE;
    UDisplayContext display_context[] = {ToUDisplayContext(style),
                                         UDISPCTX_DIALECT_NAMES,
                                         UDISPCTX_CAPITALIZATION_NONE, sub};
    this->ldn =
        icu::LocaleDisplayNames::createInstance(locale, display_context, 4);
  }

  virtual ~LocaleDisplayNamesCommon() { delete ldn; }

  virtual icu::Locale locale() const { return ldn->getLocale(); }

 protected:
  icu::LocaleDisplayNames* ldn;
  JSDisplayNames::Style style;
};

class LanguageNames : public LocaleDisplayNamesCommon {
 public:
  LanguageNames(const icu::Locale& locale, JSDisplayNames::Style style,
                bool fallback)
      : LocaleDisplayNamesCommon(locale, style, fallback) {}
  virtual ~LanguageNames() {}
  virtual const char* type() const { return "language"; }
  virtual Maybe<icu::UnicodeString> of(Isolate* isolate,
                                       const char* code) const {
    UErrorCode status = U_ZERO_ERROR;
    icu::Locale l =
        icu::Locale(icu::Locale::forLanguageTag(code, status).getBaseName());
    std::string checked = l.toLanguageTag<std::string>(status);

    if (U_FAILURE(status)) {
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate, NewRangeError(MessageTemplate::kInvalidArgument),
          Nothing<icu::UnicodeString>());
    }

    icu::UnicodeString result;
    ldn->localeDisplayName(checked.c_str(), result);

    return Just(result);
  }
};

class RegionNames : public LocaleDisplayNamesCommon {
 public:
  explicit RegionNames(const icu::Locale& locale, JSDisplayNames::Style style,
                       bool fallback)
      : LocaleDisplayNamesCommon(locale, style, fallback) {}
  virtual ~RegionNames() {}
  virtual const char* type() const { return "region"; }
  virtual Maybe<icu::UnicodeString> of(Isolate* isolate,
                                       const char* code) const {
    std::string code_str(code);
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

class ScriptNames : public LocaleDisplayNamesCommon {
 public:
  explicit ScriptNames(const icu::Locale& locale, JSDisplayNames::Style style,
                       bool fallback)
      : LocaleDisplayNamesCommon(locale, style, fallback) {}
  virtual ~ScriptNames() {}
  virtual const char* type() const { return "script"; }
  virtual Maybe<icu::UnicodeString> of(Isolate* isolate,
                                       const char* code) const {
    std::string code_str(code);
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

class CurrencyNames : public LocaleDisplayNamesCommon {
 public:
  CurrencyNames(const icu::Locale& locale, JSDisplayNames::Style style,
                bool fallback)
      : LocaleDisplayNamesCommon(locale, style, fallback) {}
  virtual ~CurrencyNames() {}
  virtual const char* type() const { return "currency"; }
  virtual Maybe<icu::UnicodeString> of(Isolate* isolate,
                                       const char* code) const {
    std::string code_str(code);
    if (!Intl::IsWellFormedCurrency(code_str)) {
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate, NewRangeError(MessageTemplate::kInvalidArgument),
          Nothing<icu::UnicodeString>());
    }

    icu::UnicodeString result;
    ldn->keyValueDisplayName("currency", code_str.c_str(), result);

    return Just(result);
  }
};

UDateTimePGDisplayWidth StyleToUDateTimePGDisplayWidth(
    JSDisplayNames::Style style) {
  switch (style) {
    case JSDisplayNames::Style::kLong:
      return UDATPG_WIDE;
    case JSDisplayNames::Style::kShort:
      return UDATPG_ABBREVIATED;
    case JSDisplayNames::Style::kNarrow:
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
               {"timeZoneName", UDATPG_ZONE_FIELD}}) {}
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

class DateTimeFieldNames : public DisplayNamesInternal {
 public:
  DateTimeFieldNames(const icu::Locale& locale, JSDisplayNames::Style style)
      : icu_locale(locale), width(StyleToUDateTimePGDisplayWidth(style)) {
    UErrorCode status = U_ZERO_ERROR;
    generator.reset(
        icu::DateTimePatternGenerator::createInstance(locale, status));
    CHECK(U_SUCCESS(status));
  }
  virtual ~DateTimeFieldNames() {}
  virtual const char* type() const { return "dateTimeField"; }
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

icu::DateFormatSymbols::DtWidthType StyleToDtWidthType(
    JSDisplayNames::Style style, Type type) {
  switch (style) {
    case JSDisplayNames::Style::kLong:
      return icu::DateFormatSymbols::WIDE;
    case JSDisplayNames::Style::kShort:
      return icu::DateFormatSymbols::SHORT;
    case JSDisplayNames::Style::kNarrow:
      if (type == Type::kQuarter) {
        return icu::DateFormatSymbols::ABBREVIATED;
      } else {
        return icu::DateFormatSymbols::NARROW;
      }
  }
}

class DateFormatSymbolsNames : public DisplayNamesInternal {
 public:
  DateFormatSymbolsNames(const char* type,
                         const icu::DateFormatSymbols* symbols,
                         const icu::UnicodeString* array, int32_t length,
                         const char* calendar, int32_t(index_func)(const char*))
      : type_(type),
        symbols(symbols),
        array(array),
        length(length),
        calendar_(calendar),
        index_func(index_func) {}

  virtual ~DateFormatSymbolsNames() {}

  const char* type() const override { return type_; }

  const char* calendar() const override {
    if (calendar_.empty()) {
      return nullptr;
    }
    return calendar_.c_str();
  }

  icu::Locale locale() const override {
    UErrorCode status = U_ZERO_ERROR;
    return symbols->getLocale(ULocDataLocaleType::ULOC_ACTUAL_LOCALE, status);
  }

  Maybe<icu::UnicodeString> of(Isolate* isolate,
                               const char* code) const override {
    int32_t index = (index_func)(code);
    if (index < 0 || index >= length) {
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate, NewRangeError(MessageTemplate::kInvalidArgument),
          Nothing<icu::UnicodeString>());
    }
    return Just(array[index]);
  }

 private:
  const char* type_;
  std::unique_ptr<const icu::DateFormatSymbols> symbols;
  const icu::UnicodeString* array;
  int32_t length;
  std::string calendar_;
  int32_t (*index_func)(const char*);
};

DateFormatSymbolsNames* CreateDateFormatSymbolsNames(
    const char* type, const icu::Locale& locale,
    icu::DateFormatSymbols::DtWidthType width_type,
    int32_t(index_func)(const char*),
    const icu::UnicodeString*(getter)(icu::DateFormatSymbols*, int32_t&,
                                      icu::DateFormatSymbols::DtWidthType)) {
  UErrorCode status = U_ZERO_ERROR;
  std::unique_ptr<icu::DateFormatSymbols> symbols(
      icu::DateFormatSymbols::createForLocale(locale, status));
  if (U_FAILURE(status)) {
    return nullptr;
  }
  int32_t count = 0;
  const icu::UnicodeString* data = (*getter)(symbols.get(), count, width_type);
  std::string calendar =
      locale.getUnicodeKeywordValue<std::string>("ca", status);

  return new DateFormatSymbolsNames(type, symbols.release(), data, count,
                                    calendar.c_str(), index_func);
}

const char* gWeekday = "weekday";
const char* gMonth = "month";
const char* gQuarter = "quarter";
const char* gDayPeriod = "dayPeriod";

DisplayNamesInternal* CreateInternal(const icu::Locale& locale,
                                     JSDisplayNames::Style style, Type type,
                                     bool fallback) {
  switch (type) {
    case Type::kLanguage:
      return new LanguageNames(locale, style, fallback);
    case Type::kRegion:
      return new RegionNames(locale, style, fallback);
    case Type::kScript:
      return new ScriptNames(locale, style, fallback);
    case Type::kCurrency:
      return new CurrencyNames(locale, style, fallback);
    case Type::kDateTimeField:
      return new DateTimeFieldNames(locale, style);
    case Type::kMonth:
      return CreateDateFormatSymbolsNames(
          gMonth, locale, StyleToDtWidthType(style, type),
          [](auto* code) -> int32_t { return atoi(code) - 1; },
          [](auto* symbols, auto& count,
             auto width_type) -> const icu::UnicodeString* {
            return symbols->getMonths(count, icu::DateFormatSymbols::STANDALONE,
                                      width_type);
          });
    case Type::kWeekday:
      return CreateDateFormatSymbolsNames(
          gWeekday, locale, StyleToDtWidthType(style, type),
          [](auto* code) -> int32_t {
            int32_t i = atoi(code);
            if (i == 7) return 1;
            if (i > 0 && i < 7) return i + 1;
            return -1;
          },
          [](auto* symbols, auto& count,
             auto width_type) -> const icu::UnicodeString* {
            return symbols->getWeekdays(
                count, icu::DateFormatSymbols::STANDALONE, width_type);
          });
    case Type::kQuarter:

      return CreateDateFormatSymbolsNames(
          gQuarter, locale, StyleToDtWidthType(style, type),
          [](auto* code) -> int32_t { return atoi(code) - 1; },
          [](auto* symbols, auto& count,
             auto width_type) -> const icu::UnicodeString* {
            return symbols->getQuarters(
                count, icu::DateFormatSymbols::STANDALONE, width_type);
          });
    case Type::kDayPeriod:
      return CreateDateFormatSymbolsNames(
          gDayPeriod, locale, StyleToDtWidthType(style, type),
          [](auto* code) -> int32_t {
            if (strcmp("am", code) == 0) {
              return 0;
            } else if (strcmp("pm", code) == 0) {
              return 1;
            } else {
              return -1;
            }
          },
          [](auto* symbols, auto& count,
             auto width_type) -> const icu::UnicodeString* {
            return symbols->getAmPmStrings(count);
          });
    default:
      UNREACHABLE();
  }
}
// ecma402 #sec-Intl.DisplayNames
MaybeHandle<JSDisplayNames> JSDisplayNames::New(Isolate* isolate,
                                                Handle<Map> map,
                                                Handle<Object> locales,
                                                Handle<Object> input_options) {
  const char* service = "Intl.DisplayNames";
  Factory* factory = isolate->factory();
  Handle<JSDisplayNames> display_names =
      Handle<JSDisplayNames>::cast(factory->NewFastOrSlowJSObjectFromMap(map));
  DisallowHeapAllocation no_gc;
  display_names->set_flags(0);

  Handle<JSReceiver> options;
  // 3. Let requestedLocales be ? CanonicalizeLocaleList(locales).
  Maybe<std::vector<std::string>> maybe_requested_locales =
      Intl::CanonicalizeLocaleList(isolate, locales);
  MAYBE_RETURN(maybe_requested_locales, Handle<JSDisplayNames>());
  std::vector<std::string> requested_locales =
      maybe_requested_locales.FromJust();

  // 4. If options is undefined, then
  if (input_options->IsUndefined(isolate)) {
    // 4. a. Let options be ObjectCreate(null).
    options = factory->NewJSObjectWithNullProto();
    // 5. Else
  } else {
    // 5. a. Let options be ? ToObject(options).
    ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                               Object::ToObject(isolate, input_options),
                               JSDisplayNames);
  }

  // Note: No need to create a record. It's not observable.
  // 6. Let opt be a new Record.

  // 7. Let localeData be %DisplayNames%.[[LocaleData]].

  // 8. Let matcher be ? GetOption(options, "localeMatcher", "string", «
  // "lookup", "best fit" », "best fit").
  Maybe<Intl::MatcherOption> maybe_locale_matcher =
      Intl::GetLocaleMatcher(isolate, options, "Intl.DisplayNames");
  MAYBE_RETURN(maybe_locale_matcher, MaybeHandle<JSDisplayNames>());

  // 9. Set opt.[[localeMatcher]] to matcher.
  Intl::MatcherOption matcher = maybe_locale_matcher.FromJust();

  std::unique_ptr<char[]> calendar_str = nullptr;
  const std::vector<const char*> empty_values = {};
  // 10. Let calendar be ? GetOption(options, "calendar",
  //    "string", undefined, undefined).
  Maybe<bool> maybe_calendar = Intl::GetStringOption(
      isolate, options, "calendar", empty_values, service, &calendar_str);
  MAYBE_RETURN(maybe_calendar, MaybeHandle<JSDisplayNames>());
  // 11. If calendar is not undefined, then
  if (maybe_calendar.FromJust() && calendar_str != nullptr) {
    // a. If calendar does not match the (3*8alphanum) *("-" (3*8alphanum))
    //    sequence, throw a RangeError exception.
    if (!Intl::IsWellFormedCalendar(calendar_str.get())) {
      THROW_NEW_ERROR(
          isolate,
          NewRangeError(MessageTemplate::kInvalid, factory->calendar_string(),
                        factory->NewStringFromAsciiChecked(calendar_str.get())),
          JSDisplayNames);
    }
  }

  // 12. Set opt.[[ca]] to calendar.

  // ecma402/#sec-Intl.DisplayNames-internal-slots
  // The value of the [[RelevantExtensionKeys]] internal slot is
  // « "ca" ».
  std::set<std::string> relevant_extension_keys = {"ca"};
  // 13. Let r be ResolveLocale(%DisplayNames%.[[AvailableLocales]],
  //     requestedLocales, opt, %DisplayNames%.[[RelevantExtensionKeys]]).
  Intl::ResolvedLocale r =
      Intl::ResolveLocale(isolate, JSDisplayNames::GetAvailableLocales(),
                          requested_locales, matcher, relevant_extension_keys);

  icu::Locale icu_locale = r.icu_locale;
  UErrorCode status = U_ZERO_ERROR;
  if (calendar_str != nullptr &&
      Intl::IsValidCalendar(icu_locale, calendar_str.get())) {
    icu_locale.setUnicodeKeywordValue("ca", calendar_str.get(), status);
    CHECK(U_SUCCESS(status));
  }

  // 14. Let s be ? GetOption(options, "style", "string",
  //                          «"long", "short", "narrow"», "long").
  Maybe<Style> maybe_style = Intl::GetStringOption<Style>(
      isolate, options, "style", "Intl.DisplayNames",
      {"long", "short", "narrow"},
      {Style::kLong, Style::kShort, Style::kNarrow}, Style::kLong);
  MAYBE_RETURN(maybe_style, MaybeHandle<JSDisplayNames>());
  Style style_enum = maybe_style.FromJust();

  // 15. Set displayNames.[[Style]] to style.
  display_names->set_style(style_enum);

  // 16. Let type be ? GetOption(options, "type", "string", « "language",
  //     "region", "script", "currency", "weekday", "month", "quarter",
  //     "dayPeriod", "dateTimeField" », "language").
  Maybe<Type> maybe_type = Intl::GetStringOption<Type>(
      isolate, options, "type", "Intl.DisplayNames",
      {"language", "region", "script", "currency", "weekday", "month",
       "quarter", "dayPeriod", "dateTimeField"},
      {
          Type::kLanguage,
          Type::kRegion,
          Type::kScript,
          Type::kCurrency,
          Type::kWeekday,
          Type::kMonth,
          Type::kQuarter,
          Type::kDayPeriod,
          Type::kDateTimeField,
      },
      Type::kLanguage);
  MAYBE_RETURN(maybe_type, MaybeHandle<JSDisplayNames>());
  Type type_enum = maybe_type.FromJust();

  // 17. Set displayNames.[[Type]] to type.

  // 18. Let fallback be ? GetOption(options, "fallback", "string",
  //     « "code", "none" », "code").
  Maybe<Fallback> maybe_fallback = Intl::GetStringOption<Fallback>(
      isolate, options, "fallback", "Intl.DisplayNames", {"code", "none"},
      {Fallback::kCode, Fallback::kNone}, Fallback::kCode);
  MAYBE_RETURN(maybe_fallback, MaybeHandle<JSDisplayNames>());
  Fallback fallback_enum = maybe_fallback.FromJust();

  // 19. Set displayNames.[[Fallback]] to fallback.
  display_names->set_fallback(fallback_enum);

  // 20. Set displayNames.[[Locale]] to the value of r.[[Locale]].

  // Let calendar be r.[[ca]].

  // Set displayNames.[[Calendar]] to calendar.

  // Let dataLocale be r.[[dataLocale]].

  // Let dataLocaleData be localeData.[[<dataLocale>]].

  // Let types be dataLocaleData.[[types]].

  // Assert: types is a Record (see 1.3.3).

  // Let typeFields be types.[[<type>]].

  // Assert: typeFields is a Record (see 1.3.3).

  // Let styleFields be typeFields.[[<style>]].

  // Assert: styleFields is a Record (see 1.3.3).

  // Set displayNames.[[Fields]] to styleFields.

  DisplayNamesInternal* internal = CreateInternal(
      icu_locale, style_enum, type_enum, fallback_enum == Fallback::kCode);
  if (internal == nullptr) {
    THROW_NEW_ERROR(isolate, NewTypeError(MessageTemplate::kIcuError),
                    JSDisplayNames);
  }

  Handle<Managed<DisplayNamesInternal>> managed_internal =
      Managed<DisplayNamesInternal>::FromRawPtr(isolate, 0, internal);

  display_names->set_internal(*managed_internal);

  // Return displayNames.
  return display_names;
}

// ecma402 #sec-Intl.DisplayNames.prototype.resolvedOptions
Handle<JSObject> JSDisplayNames::ResolvedOptions(
    Isolate* isolate, Handle<JSDisplayNames> display_names) {
  Factory* factory = isolate->factory();
  // 4. Let options be ! ObjectCreate(%ObjectPrototype%).
  Handle<JSObject> options = factory->NewJSObject(isolate->object_function());

  DisplayNamesInternal* internal = display_names->internal()->raw();

  Maybe<std::string> maybe_locale = Intl::ToLanguageTag(internal->locale());
  CHECK(maybe_locale.IsJust());
  Handle<String> locale = isolate->factory()->NewStringFromAsciiChecked(
      maybe_locale.FromJust().c_str());
  Handle<String> style = display_names->StyleAsString();
  Handle<String> type = factory->NewStringFromAsciiChecked(internal->type());
  Handle<String> fallback = display_names->FallbackAsString();

  CHECK(JSReceiver::CreateDataProperty(isolate, options,
                                       factory->locale_string(), locale,
                                       Just(kDontThrow))
            .FromJust());
  if (internal->calendar() != nullptr) {
    CHECK(JSReceiver::CreateDataProperty(
              isolate, options, factory->calendar_string(),
              factory->NewStringFromAsciiChecked(internal->calendar()),
              Just(kDontThrow))
              .FromJust());
  }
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

// ecma402 #sec-Intl.DisplayNames.prototype.of
MaybeHandle<Object> JSDisplayNames::Of(Isolate* isolate,
                                       Handle<JSDisplayNames> display_names,
                                       Handle<Object> code_obj) {
  Handle<String> code;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, code, Object::ToString(isolate, code_obj),
                             Object);
  DisplayNamesInternal* internal = display_names->internal()->raw();
  Maybe<icu::UnicodeString> maybe_result =
      internal->of(isolate, code->ToCString().get());
  MAYBE_RETURN(maybe_result, Handle<Object>());
  icu::UnicodeString result = maybe_result.FromJust();
  if (result.isBogus()) {
    return isolate->factory()->undefined_value();
  }
  return Intl::ToString(isolate, result).ToHandleChecked();
}

namespace {

struct CheckCalendar {
  static const char* key() { return "calendar"; }
  static const char* path() { return nullptr; }
};

}  // namespace

const std::set<std::string>& JSDisplayNames::GetAvailableLocales() {
  static base::LazyInstance<
      Intl::AvailableLocales<icu::Locale, CheckCalendar>>::type
      available_locales = LAZY_INSTANCE_INITIALIZER;
  return available_locales.Pointer()->Get();
}

Handle<String> JSDisplayNames::StyleAsString() const {
  switch (style()) {
    case Style::kLong:
      return GetReadOnlyRoots().long_string_handle();
    case Style::kShort:
      return GetReadOnlyRoots().short_string_handle();
    case Style::kNarrow:
      return GetReadOnlyRoots().narrow_string_handle();
  }
  UNREACHABLE();
}

Handle<String> JSDisplayNames::FallbackAsString() const {
  switch (fallback()) {
    case Fallback::kCode:
      return GetReadOnlyRoots().code_string_handle();
    case Fallback::kNone:
      return GetReadOnlyRoots().none_string_handle();
  }
  UNREACHABLE();
}

}  // namespace internal
}  // namespace v8
