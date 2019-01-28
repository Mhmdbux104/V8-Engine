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
#include "unicode/uldnames.h"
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

class ICUDisplayNamesWrapper {
 public:
  explicit ICUDisplayNamesWrapper(ULocaleDisplayNames* uldn) : uldn(uldn) {}
  virtual ~ICUDisplayNamesWrapper() { uldn_close(uldn); }
  ULocaleDisplayNames* uldn;
};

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
  UErrorCode status = U_ZERO_ERROR;
  ULocaleDisplayNames* uldn =
      uldn_openForContext(r.icu_locale.getName(), display_context, 3, &status);
  ICUDisplayNamesWrapper* wrapper = new ICUDisplayNamesWrapper(uldn);
  Handle<Managed<ICUDisplayNamesWrapper>> managed_wrapper =
      Managed<ICUDisplayNamesWrapper>::FromRawPtr(isolate, 0, wrapper);

  display_names->set_u_locale_display_names(*managed_wrapper);

  return display_names;
}

Handle<JSObject> JSDisplayNames::ResolvedOptions(
    Isolate* isolate, Handle<JSDisplayNames> display_names) {
  Factory* factory = isolate->factory();
  Handle<JSObject> options = factory->NewJSObject(isolate->object_function());
  ULocaleDisplayNames* uldn =
      display_names->u_locale_display_names()->raw()->uldn;

  Handle<String> locale =
      isolate->factory()->NewStringFromAsciiChecked(uldn_getLocale(uldn));

  UErrorCode status = U_ZERO_ERROR;
  UDisplayContext style_context =
      uldn_getContext(uldn, UDISPCTX_TYPE_DISPLAY_LENGTH, &status);
  CHECK(U_SUCCESS(status));
  Handle<String> style = UDisplayContextToString(isolate, style_context);

  UDisplayContext type_context =
      uldn_getContext(uldn, UDISPCTX_TYPE_DIALECT_HANDLING, &status);
  CHECK(U_SUCCESS(status));
  Handle<String> type = UDisplayContextToString(isolate, type_context);

  UDisplayContext capitalization_context =
      uldn_getContext(uldn, UDISPCTX_TYPE_CAPITALIZATION, &status);
  CHECK(U_SUCCESS(status));
  Handle<String> capitalization =
      UDisplayContextToString(isolate, capitalization_context);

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

namespace {

// Common fnuction shared by OfLangauge, OfRegion, and OfScript
MaybeHandle<String> GetName(Isolate* isolate,
                            Handle<JSDisplayNames> display_names,
                            Handle<String> code,
                            void(canonicalize_func)(std::string*),
                            int32_t (*name_func)(const ULocaleDisplayNames*,
                                                 const char*, UChar*, int32_t,
                                                 UErrorCode*)) {
  ULocaleDisplayNames* uldn =
      display_names->u_locale_display_names()->raw()->uldn;
  std::unique_ptr<char[]> code_cstr = code->ToCString();
  std::string code_str(code_cstr.get());
  // First call find out the expected length;
  UErrorCode status = U_ZERO_ERROR;
  (canonicalize_func)(&code_str);
  int32_t length = (name_func)(uldn, code_cstr.get(), nullptr, 0, &status);
  icu::UnicodeString result;
  UChar* buffer = reinterpret_cast<UChar*>(result.getBuffer(length + 1));
  status = U_ZERO_ERROR;
  length = (name_func)(uldn, code_str.c_str(), buffer, length + 1, &status);
  result.releaseBuffer(length);
  CHECK(U_SUCCESS(status));
  return Intl::ToString(isolate, result);
}

}  // namespace

MaybeHandle<String> JSDisplayNames::OfLanguage(
    Isolate* isolate, Handle<JSDisplayNames> display_names,
    Handle<String> code) {
  return GetName(
      isolate, display_names, code,
      [](std::string* code) {
        // TBD
      },
      &uldn_localeDisplayName);
}

MaybeHandle<String> JSDisplayNames::OfRegion(
    Isolate* isolate, Handle<JSDisplayNames> display_names,
    Handle<String> code) {
  return GetName(
      isolate, display_names, code,
      [](std::string* code) {
        std::transform(
            code->begin(), code->end(), code->begin(),
            [](unsigned char c) -> unsigned char { return std::toupper(c); });
      },
      &uldn_regionDisplayName);
}

MaybeHandle<String> JSDisplayNames::OfScript(
    Isolate* isolate, Handle<JSDisplayNames> display_names,
    Handle<String> code) {
  return GetName(
      isolate, display_names, code,
      [](std::string* code) {
        (*code)[0] = std::toupper(code->at(0));
        std::transform(
            ++(code->begin()), code->end(), ++(code->begin()),
            [](unsigned char c) -> unsigned char { return std::tolower(c); });
      },
      &uldn_scriptDisplayName);
}

std::set<std::string> JSDisplayNames::GetAvailableLocales() {
  int32_t num_locales = 0;
  const icu::Locale* icu_available_locales =
      icu::Locale::getAvailableLocales(num_locales);
  return Intl::BuildLocaleSet(icu_available_locales, num_locales);
}

}  // namespace internal
}  // namespace v8
