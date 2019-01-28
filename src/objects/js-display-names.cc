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
};

enum class Type {
  kStandard,
  kDialect,
};

enum class Capitalization {
  kNone,
  kBeginning,
  kMiddle,
  kUI,
  kStandalone,
};

Handle<String> UDisplayContextToString(Isolate* isolate,
                                       UDisplayContext display_context) {
  switch (display_context) {
    case UDISPCTX_CAPITALIZATION_NONE:
      return ReadOnlyRoots(isolate).none_string_handle();
    case UDISPCTX_CAPITALIZATION_FOR_BEGINNING_OF_SENTENCE:
      return ReadOnlyRoots(isolate).beginning_string_handle();
    case UDISPCTX_CAPITALIZATION_FOR_MIDDLE_OF_SENTENCE:
      return ReadOnlyRoots(isolate).middle_string_handle();
    case UDISPCTX_CAPITALIZATION_FOR_UI_LIST_OR_MENU:
      return ReadOnlyRoots(isolate).ui_string_handle();
    case UDISPCTX_CAPITALIZATION_FOR_STANDALONE:
      return ReadOnlyRoots(isolate).standalone_string_handle();
    case UDISPCTX_STANDARD_NAMES:
      return ReadOnlyRoots(isolate).standard_string_handle();
    case UDISPCTX_DIALECT_NAMES:
      return ReadOnlyRoots(isolate).dialect_string_handle();
    case UDISPCTX_LENGTH_SHORT:
      return ReadOnlyRoots(isolate).short_string_handle();
    case UDISPCTX_LENGTH_FULL:
      return ReadOnlyRoots(isolate).long_string_handle();

    case UDISPCTX_SUBSTITUTE:
    case UDISPCTX_NO_SUBSTITUTE:
      UNREACHABLE();
  }
}

UDisplayContext ToUDisplayContext(Style style) {
  switch (style) {
    case Style::kLong:
      return UDISPCTX_LENGTH_FULL;
    case Style::kShort:
      return UDISPCTX_LENGTH_SHORT;
  }
}

UDisplayContext ToUDisplayContext(Type type) {
  switch (type) {
    case Type::kStandard:
      return UDISPCTX_STANDARD_NAMES;
    case Type::kDialect:
      return UDISPCTX_DIALECT_NAMES;
  }
}

UDisplayContext ToUDisplayContext(Capitalization capitalization) {
  switch (capitalization) {
    case Capitalization::kNone:
      return UDISPCTX_CAPITALIZATION_NONE;
    case Capitalization::kBeginning:
      return UDISPCTX_CAPITALIZATION_FOR_BEGINNING_OF_SENTENCE;
    case Capitalization::kMiddle:
      return UDISPCTX_CAPITALIZATION_FOR_MIDDLE_OF_SENTENCE;
    case Capitalization::kUI:
      return UDISPCTX_CAPITALIZATION_FOR_UI_LIST_OR_MENU;
    case Capitalization::kStandalone:
      return UDISPCTX_CAPITALIZATION_FOR_STANDALONE;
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
      isolate, options, "style", service, {"long", "short"},
      {Style::kLong, Style::kShort}, Style::kLong);
  MAYBE_RETURN(maybe_style, MaybeHandle<JSDisplayNames>());
  Style style = maybe_style.FromJust();

  Maybe<Type> maybe_type = Intl::GetStringOption<Type>(
      isolate, options, "type", service, {"standard", "dialect"},
      {Type::kStandard, Type::kDialect}, Type::kStandard);
  MAYBE_RETURN(maybe_type, MaybeHandle<JSDisplayNames>());
  Type type = maybe_type.FromJust();

  Maybe<Capitalization> maybe_capitalization =
      Intl::GetStringOption<Capitalization>(
          isolate, options, "capitalization", service,
          {"none", "beginning", "middle", "ui", "standalone"},
          {Capitalization::kNone, Capitalization::kBeginning,
           Capitalization::kMiddle, Capitalization::kUI,
           Capitalization::kStandalone},
          Capitalization::kNone);
  MAYBE_RETURN(maybe_capitalization, MaybeHandle<JSDisplayNames>());
  Capitalization capitalization = maybe_capitalization.FromJust();

  UDisplayContext display_context[] = {
      ToUDisplayContext(style),
      ToUDisplayContext(type),
      ToUDisplayContext(capitalization),
  };
  icu::LocaleDisplayNames* ldn =
      icu::LocaleDisplayNames::createInstance(r.icu_locale, display_context, 3);
  Handle<Managed<icu::LocaleDisplayNames>> managed_display_names =
      Managed<icu::LocaleDisplayNames>::FromRawPtr(isolate, 0, ldn);

  display_names->set_icu_locale_display_names(*managed_display_names);

  UErrorCode status = U_ZERO_ERROR;
  icu::TimeZoneNames* tzn =
      icu::TimeZoneNames::createInstance(r.icu_locale, status);
  Handle<Managed<icu::TimeZoneNames>> managed_time_zone_names =
      Managed<icu::TimeZoneNames>::FromRawPtr(isolate, 0, tzn);

  display_names->set_icu_time_zone_names(*managed_time_zone_names);

  return display_names;
}

Handle<JSObject> JSDisplayNames::ResolvedOptions(
    Isolate* isolate, Handle<JSDisplayNames> display_names) {
  Factory* factory = isolate->factory();
  Handle<JSObject> options = factory->NewJSObject(isolate->object_function());
  icu::LocaleDisplayNames* ldn =
      display_names->icu_locale_display_names()->raw();

  Maybe<std::string> maybe_locale = Intl::ToLanguageTag(ldn->getLocale());

  CHECK(maybe_locale.IsJust());
  Handle<String> locale = isolate->factory()->NewStringFromAsciiChecked(
      maybe_locale.FromJust().c_str());

  Handle<String> style = UDisplayContextToString(
      isolate, ldn->getContext(UDISPCTX_TYPE_DISPLAY_LENGTH));

  Handle<String> type = UDisplayContextToString(
      isolate, ldn->getContext(UDISPCTX_TYPE_DIALECT_HANDLING));

  Handle<String> capitalization = UDisplayContextToString(
      isolate, ldn->getContext(UDISPCTX_TYPE_CAPITALIZATION));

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
                                       factory->capitalization_string(),
                                       capitalization, Just(kDontThrow))
            .FromJust());
  return options;
}

MaybeHandle<String> JSDisplayNames::OfLanguage(
    Isolate* isolate, Handle<JSDisplayNames> display_names,
    Handle<String> code) {
  icu::LocaleDisplayNames* ldn =
      display_names->icu_locale_display_names()->raw();
  std::unique_ptr<char[]> code_cstr = code->ToCString();
  std::string code_str(code_cstr.get());
  icu::UnicodeString result;
  ldn->localeDisplayName(code_str.c_str(), result);
  return Intl::ToString(isolate, result);
}

MaybeHandle<String> JSDisplayNames::OfRegion(
    Isolate* isolate, Handle<JSDisplayNames> display_names,
    Handle<String> code) {
  icu::LocaleDisplayNames* ldn =
      display_names->icu_locale_display_names()->raw();
  std::unique_ptr<char[]> code_cstr = code->ToCString();
  std::string code_str(code_cstr.get());
  std::transform(
      code_str.begin(), code_str.end(), code_str.begin(),
      [](unsigned char c) -> unsigned char { return std::toupper(c); });
  icu::UnicodeString result;
  ldn->regionDisplayName(code_str.c_str(), result);
  return Intl::ToString(isolate, result);
}

MaybeHandle<String> JSDisplayNames::OfScript(
    Isolate* isolate, Handle<JSDisplayNames> display_names,
    Handle<String> code) {
  icu::LocaleDisplayNames* ldn =
      display_names->icu_locale_display_names()->raw();
  std::unique_ptr<char[]> code_cstr = code->ToCString();
  std::string code_str(code_cstr.get());
  code_str[0] = std::toupper(code_str[0]);
  std::transform(
      code_str.begin() + 1, code_str.end(), code_str.begin() + 1,
      [](unsigned char c) -> unsigned char { return std::tolower(c); });
  icu::UnicodeString result;
  ldn->scriptDisplayName(code_str.c_str(), result);
  return Intl::ToString(isolate, result);
}

MaybeHandle<String> JSDisplayNames::OfCurrency(
    Isolate* isolate, Handle<JSDisplayNames> display_names,
    Handle<String> code) {
  icu::LocaleDisplayNames* ldn =
      display_names->icu_locale_display_names()->raw();
  std::unique_ptr<char[]> code_cstr = code->ToCString();
  std::string code_str(code_cstr.get());
  std::transform(
      code_str.begin(), code_str.end(), code_str.begin(),
      [](unsigned char c) -> unsigned char { return std::toupper(c); });
  icu::UnicodeString result;
  ldn->keyValueDisplayName("currency", code_str.c_str(), result);
  return Intl::ToString(isolate, result);
}

MaybeHandle<String> JSDisplayNames::OfMetaZone(
    Isolate* isolate, Handle<JSDisplayNames> display_names,
    Handle<String> code) {
  icu::TimeZoneNames* tzn = display_names->icu_time_zone_names()->raw();
  icu::UnicodeString code_ustr = Intl::ToICUUnicodeString(isolate, code);
  icu::UnicodeString result;
  tzn->getMetaZoneDisplayName(code_ustr, UTZNM_LONG_STANDARD, result);
  return Intl::ToString(isolate, result);
}

MaybeHandle<String> JSDisplayNames::OfMonth(
    Isolate* isolate, Handle<JSDisplayNames> display_names,
    Handle<String> code) {
  return Handle<String>();
}

MaybeHandle<String> JSDisplayNames::OfTimeZone(
    Isolate* isolate, Handle<JSDisplayNames> display_names,
    Handle<String> code) {
  icu::TimeZoneNames* tzn = display_names->icu_time_zone_names()->raw();
  icu::UnicodeString code_ustr = Intl::ToICUUnicodeString(isolate, code);
  icu::UnicodeString result;
  tzn->getExemplarLocationName(code_ustr, result);
  return Intl::ToString(isolate, result);
}

MaybeHandle<String> JSDisplayNames::OfWeekday(
    Isolate* isolate, Handle<JSDisplayNames> display_names,
    Handle<String> code) {
  return Handle<String>();
}

std::set<std::string> JSDisplayNames::GetAvailableLocales() {
  int32_t num_locales = 0;
  const icu::Locale* icu_available_locales =
      icu::Locale::getAvailableLocales(num_locales);
  return Intl::BuildLocaleSet(icu_available_locales, num_locales);
}

}  // namespace internal
}  // namespace v8
