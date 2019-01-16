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

  UErrorCode status = U_ZERO_ERROR;
  ULocaleDisplayNames* uldn =
      uldn_open(r.icu_locale.getName(), ULDN_STANDARD_NAMES, &status);
  ICUDisplayNamesWrapper* wrapper = new ICUDisplayNamesWrapper(uldn);
  Handle<Managed<ICUDisplayNamesWrapper>> managed_wrapper =
      Managed<ICUDisplayNamesWrapper>::FromRawPtr(isolate, 0, wrapper);

  display_names->set_u_locale_display_names(*managed_wrapper);

  return display_names;
}

Handle<JSObject> JSDisplayNames::ResolvedOptions(
    Isolate* isolate, Handle<JSDisplayNames> format_holder) {
  Factory* factory = isolate->factory();
  Handle<JSObject> result = factory->NewJSObject(isolate->object_function());
  return result;
}

namespace {

// Common fnuction shared by Langauge/Region/Script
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

MaybeHandle<String> JSDisplayNames::Language(
    Isolate* isolate, Handle<JSDisplayNames> display_names,
    Handle<String> code) {
  return GetName(
      isolate, display_names, code,
      [](std::string* code) {
        std::transform(
            code->begin(), code->end(), code->begin(),
            [](unsigned char c) -> unsigned char { return std::tolower(c); });
      },
      &uldn_languageDisplayName);
}

MaybeHandle<String> JSDisplayNames::Locale(Isolate* isolate,
                                           Handle<JSDisplayNames> display_names,
                                           Handle<String> code) {
  return GetName(
      isolate, display_names, code, [](std::string* code) {},
      &uldn_localeDisplayName);
}

MaybeHandle<String> JSDisplayNames::Region(Isolate* isolate,
                                           Handle<JSDisplayNames> display_names,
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

MaybeHandle<String> JSDisplayNames::Script(Isolate* isolate,
                                           Handle<JSDisplayNames> display_names,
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

namespace {

Handle<JSArray> CreateArrayFromList(Isolate* isolate,
                                    const char* const* elements) {
  PropertyAttributes attr = static_cast<PropertyAttributes>(NONE);
  Factory* factory = isolate->factory();
  // Let array be ! ArrayCreate(0).
  Handle<JSArray> array = factory->NewJSArray(0);

  int i = 0;
  for (const char* const* element = elements; *element != nullptr; element++) {
    Handle<String> value = factory->NewStringFromAsciiChecked(*element);
    JSObject::AddDataElement(array, i++, value, attr);
  }
  return array;
}

}  // namespace

MaybeHandle<JSArray> JSDisplayNames::SupportedLanguagesOf(Isolate* isolate,
                                                          Handle<Object> type) {
  return CreateArrayFromList(isolate, uloc_getISOLanguages());
}

MaybeHandle<JSArray> JSDisplayNames::SupportedRegionsOf(Isolate* isolate,
                                                        Handle<Object> type) {
  return CreateArrayFromList(isolate, uloc_getISOCountries());
}

MaybeHandle<JSArray> JSDisplayNames::SupportedScriptsOf(Isolate* isolate) {
  PropertyAttributes attr = static_cast<PropertyAttributes>(NONE);
  Factory* factory = isolate->factory();
  // Let array be ! ArrayCreate(0).
  Handle<JSArray> array = factory->NewJSArray(0);
  for (int i = USCRIPT_ARABIC; i < USCRIPT_CODE_LIMIT; i++) {
    UScriptCode script = static_cast<UScriptCode>(i);
    const char* iso15924 = uscript_getShortName(script);
    Handle<String> value = factory->NewStringFromAsciiChecked(iso15924);
    printf("%d %s\n", i, iso15924);
    JSObject::AddDataElement(array, i - USCRIPT_ARABIC, value, attr);
  }
  return array;
}

std::set<std::string> JSDisplayNames::GetAvailableLocales() {
  int32_t num_locales = 0;
  const icu::Locale* icu_available_locales =
      icu::Locale::getAvailableLocales(num_locales);
  return Intl::BuildLocaleSet(icu_available_locales, num_locales);
}

}  // namespace internal
}  // namespace v8
