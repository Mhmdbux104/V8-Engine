// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_INTL_SUPPORT
#error Internationalization is expected to be enabled.
#endif  // V8_INTL_SUPPORT

#include "src/objects/js-locale.h"

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "src/api.h"
#include "src/global-handles.h"
#include "src/heap/factory.h"
#include "src/isolate.h"
#include "src/objects-inl.h"
#include "src/objects/intl-objects.h"
#include "src/objects/js-locale-inl.h"
#include "unicode/locid.h"
#include "unicode/uloc.h"
#include "unicode/unistr.h"
#include "unicode/uvernum.h"
#include "unicode/uversion.h"

#if U_ICU_VERSION_MAJOR_NUM >= 59
#include "unicode/char16ptr.h"
#endif

namespace v8 {
namespace internal {

namespace {

struct OptionData {
  const char* name;
  const char* key;
  const std::vector<const char*>* possible_values;
  bool is_bool_value;
};

// Inserts tags from options into locale string.
Maybe<bool> InsertOptionsIntoLocale(Isolate* isolate,
                                    Handle<JSReceiver> options,
                                    char* icu_locale) {
  CHECK(isolate);
  CHECK(icu_locale);

  static std::vector<const char*> hour_cycle_values = {"h11", "h12", "h23",
                                                       "h24"};
  static std::vector<const char*> case_first_values = {"upper", "lower",
                                                       "false"};
  static std::vector<const char*> empty_values = {};
  static const std::array<OptionData, 6> kOptionToUnicodeTagMap = {
      {{"calendar", "ca", &empty_values, false},
       {"collation", "co", &empty_values, false},
       {"hourCycle", "hc", &hour_cycle_values, false},
       {"caseFirst", "kf", &case_first_values, false},
       {"numeric", "kn", &empty_values, true},
       {"numberingSystem", "nu", &empty_values, false}}};

  // TODO(cira): Pass in values as per the spec to make this to be
  // spec compliant.

  for (const auto& option_to_bcp47 : kOptionToUnicodeTagMap) {
    std::unique_ptr<char[]> value_str = nullptr;
    bool value_bool = false;
    Maybe<bool> maybe_found =
        option_to_bcp47.is_bool_value
            ? Intl::GetBoolOption(isolate, options, option_to_bcp47.name,
                                  "locale", &value_bool)
            : Intl::GetStringOption(isolate, options, option_to_bcp47.name,
                                    *(option_to_bcp47.possible_values),
                                    "locale", &value_str);
    if (maybe_found.IsNothing()) return maybe_found;

    // TODO(cira): Use fallback value if value is not found to make
    // this spec compliant.
    if (!maybe_found.FromJust()) continue;

    if (option_to_bcp47.is_bool_value) {
      value_str = value_bool ? isolate->factory()->true_string()->ToCString()
                             : isolate->factory()->false_string()->ToCString();
    }
    DCHECK_NOT_NULL(value_str.get());

    // Convert bcp47 key and value into legacy ICU format so we can use
    // uloc_setKeywordValue.
    const char* key = uloc_toLegacyKey(option_to_bcp47.key);
    DCHECK_NOT_NULL(key);

    // Overwrite existing, or insert new key-value to the locale string.
    const char* value = uloc_toLegacyType(key, value_str.get());
    UErrorCode status = U_ZERO_ERROR;
    if (value) {
      // TODO(cira): ICU puts artificial limit on locale length, while BCP47
      // doesn't. Switch to C++ API when it's ready.
      // Related ICU bug - https://ssl.icu-project.org/trac/ticket/13417.
      uloc_setKeywordValue(key, value, icu_locale, ULOC_FULLNAME_CAPACITY,
                           &status);
      if (U_FAILURE(status) || status == U_STRING_NOT_TERMINATED_WARNING) {
        return Just(false);
      }
    } else {
      return Just(false);
    }
  }

  return Just(true);
}

// Fills in the JSLocale object slots with Unicode tag/values.
bool PopulateLocaleWithUnicodeTags(Isolate* isolate, const char* icu_locale,
                                   Handle<JSLocale> locale_holder) {
  CHECK(isolate);
  CHECK(icu_locale);

  Factory* factory = isolate->factory();

  UErrorCode status = U_ZERO_ERROR;
  UEnumeration* keywords = uloc_openKeywords(icu_locale, &status);
  if (!keywords) return true;

  char value[ULOC_FULLNAME_CAPACITY];
  while (const char* keyword = uenum_next(keywords, nullptr, &status)) {
    uloc_getKeywordValue(icu_locale, keyword, value, ULOC_FULLNAME_CAPACITY,
                         &status);
    if (U_FAILURE(status)) {
      status = U_ZERO_ERROR;
      continue;
    }

    // Ignore those we don't recognize - spec allows that.
    const char* bcp47_key = uloc_toUnicodeLocaleKey(keyword);
    if (bcp47_key) {
      const char* bcp47_value = uloc_toUnicodeLocaleType(bcp47_key, value);
      if (bcp47_value) {
          Handle<String> bcp47_handle =
              factory->NewStringFromAsciiChecked(bcp47_value);
          if (strcmp(bcp47_key, "kn") == 0) {
            locale_holder->set_numeric(*bcp47_handle);
          } else if (strcmp(bcp47_key, "ca") == 0) {
            locale_holder->set_calendar(*bcp47_handle);
          } else if (strcmp(bcp47_key, "kf") == 0) {
            locale_holder->set_case_first(*bcp47_handle);
          } else if (strcmp(bcp47_key, "co") == 0) {
            locale_holder->set_collation(*bcp47_handle);
          } else if (strcmp(bcp47_key, "hc") == 0) {
            locale_holder->set_hour_cycle(*bcp47_handle);
          } else if (strcmp(bcp47_key, "nu") == 0) {
            locale_holder->set_numbering_system(*bcp47_handle);
          }
      }
    }
  }

  uenum_close(keywords);

  return true;
}

namespace {

std::string ReplaceCommon(const std::string& tag, const icu::Locale& tag_locale,
                          const icu::Locale& replaced_locale) {
  CHECK(!replaced_locale.isBogus());
  char langtag[ULOC_FULLNAME_CAPACITY];
  UErrorCode status = U_ZERO_ERROR;
  int length = uloc_toLanguageTag(replaced_locale.getName(), langtag,
                                  ULOC_FULLNAME_CAPACITY, false, &status);
  CHECK(U_SUCCESS(status));
  DCHECK_GT(length, 0);
  std::string replaced(langtag, length);
  size_t region_length = strlen(tag_locale.getCountry());
  size_t script_length = strlen(tag_locale.getScript());
  size_t other_pos = strlen(tag_locale.getLanguage()) +
                     (script_length > 0 ? 1 : 0)                    // for '-'
                     + script_length + (region_length > 0 ? 1 : 0)  // for '-'
                     + region_length;
  replaced += tag.substr(other_pos);
  return replaced;
}

std::string ReplaceLanguage(const std::string& tag,
                            const std::string& language) {
  icu::Locale tag_locale(tag.c_str());
  std::string lang = language;
  if (tag_locale.getScript() != nullptr && strlen(tag_locale.getScript()) > 0) {
    lang += "-";
    lang += tag_locale.getScript();
  }
  icu::Locale replaced_locale(lang.c_str(), tag_locale.getCountry());
  return ReplaceCommon(tag, tag_locale, replaced_locale);
}

std::string ReplaceRegion(const std::string& tag, const std::string& region) {
  icu::Locale tag_locale(tag.c_str());
  std::string lang = tag_locale.getLanguage();
  if (tag_locale.getScript() != nullptr && strlen(tag_locale.getScript()) > 0) {
    lang += "-";
    lang += tag_locale.getScript();
  }
  icu::Locale replaced_locale(lang.c_str(), region.c_str());
  return ReplaceCommon(tag, tag_locale, replaced_locale);
}

std::string ReplaceScript(const std::string& tag, const std::string& script) {
  icu::Locale tag_locale(tag.c_str());
  std::string lang = tag_locale.getLanguage();
  if (script.length() > 0) {
    lang += "-";
    lang += script.c_str();
  }
  icu::Locale replaced_locale(lang.c_str(), tag_locale.getCountry());
  return ReplaceCommon(tag, tag_locale, replaced_locale);
}

}  // namespace

MaybeHandle<String> ApplyOptionsToTag(Isolate* isolate, Handle<String> tag,
                                      Handle<JSReceiver> options) {
  const char* method = "Intl.Locale";
  Factory* factory = isolate->factory();
  std::string tag_str(tag->ToCString().get());

  // 2. If IsStructurallyValidLanguageTag(tag) is false, throw a RangeError
  // exception.
  if (!Intl::IsStructurallyValidLanguageTag(isolate, tag_str)) {
    THROW_NEW_ERROR(isolate,
                    NewRangeError(MessageTemplate::kInvalidLanguageTag, tag),
                    String);
  }

  // 3. Let language be ? GetOption(options, "language", "string",
  // undefined, undefined).
  static std::vector<const char*> empty_values = {};
  std::unique_ptr<char[]> language_str = nullptr;
  Maybe<bool> maybe_found_language = Intl::GetStringOption(
      isolate, options, "language", empty_values, method, &language_str);
  // 4. If language is not undefined, then
  if (!maybe_found_language.IsNothing() && language_str.get() != nullptr) {
    std::string lang(language_str.get());
    // a. If language does not match the language production, throw a RangeError
    // exception.
    // b. If  language matches the grandfathered production, throw a RangeError
    // exception.
    if (!Intl::MatchesLanguageProduction(isolate, lang) ||
        Intl::MatchesGrandfatheredProduction(isolate, lang)) {
      THROW_NEW_ERROR(
          isolate,
          NewRangeError(MessageTemplate::kValueOutOfRange,
                        factory->NewStringFromAsciiChecked(language_str.get()),
                        factory->NewStringFromAsciiChecked(method),
                        factory->NewStringFromStaticChars("language")),
          String);
    }
  }

  // 5. Let script be ? GetOption(options, "script", "string", undefined,
  // undefined).
  std::unique_ptr<char[]> script_str = nullptr;
  Maybe<bool> maybe_found_script =
      Intl::GetStringOption(isolate, options, "script", empty_values,
                            "ApplyOptionsToTag", &script_str);

  // 6. If script is not undefined, then
  if (!maybe_found_script.IsNothing() && script_str.get() != nullptr) {
    // a. If script does not match the script production, throw a RangeError
    // exception.
    std::string script(script_str.get());
    if (!Intl::MatchesScriptProduction(isolate, script)) {
      THROW_NEW_ERROR(
          isolate,
          NewRangeError(MessageTemplate::kValueOutOfRange,
                        factory->NewStringFromAsciiChecked(script_str.get()),
                        factory->NewStringFromAsciiChecked(method),
                        factory->NewStringFromStaticChars("script")),
          String);
    }
  }

  // 7. Let region be ? GetOption(options, "region", "string", undefined,
  // undefined).
  std::unique_ptr<char[]> region_str = nullptr;
  Maybe<bool> maybe_found_region =
      Intl::GetStringOption(isolate, options, "region", empty_values,
                            "ApplyOptionsToTag", &region_str);

  // 8. If region is not undefined, then
  if (!maybe_found_region.IsNothing() && region_str.get() != nullptr) {
    // a. If region does not match the region production, throw a RangeError
    // exception.
    std::string region(region_str.get());
    if (!Intl::MatchesRegionProduction(isolate, region)) {
      THROW_NEW_ERROR(
          isolate,
          NewRangeError(MessageTemplate::kValueOutOfRange,
                        factory->NewStringFromAsciiChecked(region_str.get()),
                        factory->NewStringFromAsciiChecked(method),
                        factory->NewStringFromStaticChars("region")),
          String);
    }
  }

  // 9. If tag matches the grandfathered production,
  if (Intl::MatchesGrandfatheredProduction(isolate, tag_str)) {
    // a. Set tag to CanonicalizeLanguageTag(tag).
    Maybe<std::string> maybe_canonicalize_language_tag =
        Intl::CanonicalizeLanguageTag(isolate, tag);
    MAYBE_RETURN(maybe_canonicalize_language_tag, Handle<String>());
    tag_str = maybe_canonicalize_language_tag.FromJust();
    tag = factory->NewStringFromAsciiChecked(tag_str.c_str());
  }

  // 10. If language is not undefined,
  if (!maybe_found_language.IsNothing() && language_str.get() != nullptr) {
    // a. If tag matches the privateuse or grandfathered production,
    if (Intl::MatchesGrandfatheredProduction(isolate, tag_str) ||
        Intl::MatchesPrivateUseProduction(isolate, tag_str)) {
      // i. Set tag to language.
      tag_str = language_str.get();
      tag = factory->NewStringFromAsciiChecked(tag_str.c_str());
      // ii. If tag matches the grandfathered production,
      if (Intl::MatchesGrandfatheredProduction(isolate, tag_str)) {
        // 1. Set tag to CanonicalizeLanguageTag(tag).
        Maybe<std::string> maybe_canonicalize_language_tag =
            Intl::CanonicalizeLanguageTag(isolate, tag);
        MAYBE_RETURN(maybe_canonicalize_language_tag, Handle<String>());
        tag_str = maybe_canonicalize_language_tag.FromJust();
        tag = factory->NewStringFromAsciiChecked(tag_str.c_str());
      }
    } else {
      // b. Else,
      // i. Assert: tag matches the langtag production.
      // ii. Set tag to tag with the substring corresponding to the language
      // production replaced by the string language.
      tag_str = ReplaceLanguage(tag_str, language_str.get());
      tag = factory->NewStringFromAsciiChecked(tag_str.c_str());
    }
  }

  // 11. If tag matches the privateuse or grandfathered production,
  if (Intl::MatchesGrandfatheredProduction(isolate, tag_str) ||
      Intl::MatchesPrivateUseProduction(isolate, tag_str)) {
    // a. If script is not undefined, or if region is not undefined, throw a
    // RangeError exception.
    if (!maybe_found_script.IsNothing() && script_str.get() != nullptr) {
      THROW_NEW_ERROR(
          isolate,
          NewRangeError(MessageTemplate::kValueOutOfRange,
                        factory->NewStringFromAsciiChecked(script_str.get()),
                        factory->NewStringFromAsciiChecked(method),
                        factory->NewStringFromStaticChars("script")),
          String);
    }
    if (!maybe_found_region.IsNothing() && region_str.get() != nullptr) {
      THROW_NEW_ERROR(
          isolate,
          NewRangeError(MessageTemplate::kValueOutOfRange,
                        factory->NewStringFromAsciiChecked(region_str.get()),
                        factory->NewStringFromAsciiChecked(method),
                        factory->NewStringFromStaticChars("region")),
          String);
    }
  } else {
    // 12. Else,
    // a. If script is not undefined, then
    if (!maybe_found_script.IsNothing() && script_str.get() != nullptr) {
      // i. If tag does not contain a script production, then
      // 1. Set tag to the concatenation of the language production of tag, "-",
      // script, and the rest of tag.
      // ii. Else,
      // 1. Set tag to tag with the substring corresponding to the script
      // production replaced by the string script.
      tag_str = ReplaceScript(tag_str, script_str.get());
      tag = factory->NewStringFromAsciiChecked(tag_str.c_str());
    }

    // b. If region is not undefined, then
    if (!maybe_found_region.IsNothing() && region_str.get() != nullptr) {
      // i. If tag does not contain a region production, then
      // 1. Set tag to the concatenation of the language production of tag, the
      // substring corresponding to the "-" script production if present, "-",
      // region, and the rest of tag.
      // ii. Else,
      // 1. Set tag to tag with the substring corresponding to the region
      // production replaced by the string region.
      tag_str = ReplaceRegion(tag_str, region_str.get());
      tag = factory->NewStringFromAsciiChecked(tag_str.c_str());
    }
  }

  // 13. Return CanonicalizeLanguageTag(tag).
  Maybe<std::string> maybe_canonicalize_language_tag =
      Intl::CanonicalizeLanguageTag(isolate, tag);
  MAYBE_RETURN(maybe_canonicalize_language_tag, Handle<String>());
  tag_str = maybe_canonicalize_language_tag.FromJust();
  return factory->NewStringFromAsciiChecked(tag_str.c_str());
}

}  // namespace

MaybeHandle<JSLocale> JSLocale::InitializeLocale(Isolate* isolate,
                                                 Handle<JSLocale> locale_holder,
                                                 Handle<String> locale,
                                                 Handle<JSReceiver> options) {
  static const char* const kMethod = "Intl.Locale";
  v8::Isolate* v8_isolate = reinterpret_cast<v8::Isolate*>(isolate);
  UErrorCode status = U_ZERO_ERROR;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, locale, ApplyOptionsToTag(isolate, locale, options), JSLocale);

  // Get ICU locale format, and canonicalize it.
  char icu_result[ULOC_FULLNAME_CAPACITY];
  char icu_canonical[ULOC_FULLNAME_CAPACITY];

  if (locale->length() == 0) {
    THROW_NEW_ERROR(isolate, NewRangeError(MessageTemplate::kLocaleNotEmpty),
                    JSLocale);
  }

  v8::String::Utf8Value bcp47_locale(v8_isolate, v8::Utils::ToLocal(locale));
  CHECK_LT(0, bcp47_locale.length());
  CHECK_NOT_NULL(*bcp47_locale);

  int icu_length = uloc_forLanguageTag(
      *bcp47_locale, icu_result, ULOC_FULLNAME_CAPACITY, nullptr, &status);

  if (U_FAILURE(status) || status == U_STRING_NOT_TERMINATED_WARNING ||
      icu_length == 0) {
    THROW_NEW_ERROR(
        isolate,
        NewRangeError(MessageTemplate::kLocaleBadParameters,
                      isolate->factory()->NewStringFromAsciiChecked(kMethod),
                      locale_holder),
        JSLocale);
    return MaybeHandle<JSLocale>();
  }

  Maybe<bool> error = InsertOptionsIntoLocale(isolate, options, icu_result);
  MAYBE_RETURN(error, MaybeHandle<JSLocale>());
  if (!error.FromJust()) {
    THROW_NEW_ERROR(
        isolate,
        NewRangeError(MessageTemplate::kLocaleBadParameters,
                      isolate->factory()->NewStringFromAsciiChecked(kMethod),
                      locale_holder),
        JSLocale);
    return MaybeHandle<JSLocale>();
  }
  DCHECK(error.FromJust());

  uloc_canonicalize(icu_result, icu_canonical, ULOC_FULLNAME_CAPACITY, &status);
  if (U_FAILURE(status) || status == U_STRING_NOT_TERMINATED_WARNING) {
    THROW_NEW_ERROR(
        isolate,
        NewRangeError(MessageTemplate::kLocaleBadParameters,
                      isolate->factory()->NewStringFromAsciiChecked(kMethod),
                      locale_holder),
        JSLocale);
    return MaybeHandle<JSLocale>();
  }

  if (!PopulateLocaleWithUnicodeTags(isolate, icu_canonical, locale_holder)) {
    THROW_NEW_ERROR(
        isolate,
        NewRangeError(MessageTemplate::kLocaleBadParameters,
                      isolate->factory()->NewStringFromAsciiChecked(kMethod),
                      locale_holder),
        JSLocale);
    return MaybeHandle<JSLocale>();
  }

  // Extract language, script and region parts.
  char icu_language[ULOC_LANG_CAPACITY];
  uloc_getLanguage(icu_canonical, icu_language, ULOC_LANG_CAPACITY, &status);

  char icu_script[ULOC_SCRIPT_CAPACITY];
  uloc_getScript(icu_canonical, icu_script, ULOC_SCRIPT_CAPACITY, &status);

  char icu_region[ULOC_COUNTRY_CAPACITY];
  uloc_getCountry(icu_canonical, icu_region, ULOC_COUNTRY_CAPACITY, &status);

  if (U_FAILURE(status) || status == U_STRING_NOT_TERMINATED_WARNING) {
    THROW_NEW_ERROR(
        isolate,
        NewRangeError(MessageTemplate::kLocaleBadParameters,
                      isolate->factory()->NewStringFromAsciiChecked(kMethod),
                      locale_holder),
        JSLocale);
    return MaybeHandle<JSLocale>();
  }

  Factory* factory = isolate->factory();

  // NOTE: One shouldn't use temporary handles, because they can go out of
  // scope and be garbage collected before properly assigned.
  // DON'T DO THIS: locale_holder->set_language(*f->NewStringAscii...);
  Handle<String> language = factory->NewStringFromAsciiChecked(icu_language);
  locale_holder->set_language(*language);

  if (strlen(icu_script) != 0) {
    Handle<String> script = factory->NewStringFromAsciiChecked(icu_script);
    locale_holder->set_script(*script);
  }

  if (strlen(icu_region) != 0) {
    Handle<String> region = factory->NewStringFromAsciiChecked(icu_region);
    locale_holder->set_region(*region);
  }

  char icu_base_name[ULOC_FULLNAME_CAPACITY];
  uloc_getBaseName(icu_canonical, icu_base_name, ULOC_FULLNAME_CAPACITY,
                   &status);
  // We need to convert it back to BCP47.
  char bcp47_result[ULOC_FULLNAME_CAPACITY];
  uloc_toLanguageTag(icu_base_name, bcp47_result, ULOC_FULLNAME_CAPACITY, true,
                     &status);
  if (U_FAILURE(status) || status == U_STRING_NOT_TERMINATED_WARNING) {
    THROW_NEW_ERROR(
        isolate,
        NewRangeError(MessageTemplate::kLocaleBadParameters,
                      isolate->factory()->NewStringFromAsciiChecked(kMethod),
                      locale_holder),
        JSLocale);
    return MaybeHandle<JSLocale>();
  }
  Handle<String> base_name = factory->NewStringFromAsciiChecked(bcp47_result);
  locale_holder->set_base_name(*base_name);

  // Produce final representation of the locale string, for toString().
  uloc_toLanguageTag(icu_canonical, bcp47_result, ULOC_FULLNAME_CAPACITY, true,
                     &status);
  if (U_FAILURE(status) || status == U_STRING_NOT_TERMINATED_WARNING) {
    THROW_NEW_ERROR(
        isolate,
        NewRangeError(MessageTemplate::kLocaleBadParameters,
                      isolate->factory()->NewStringFromAsciiChecked(kMethod),
                      locale_holder),
        JSLocale);
    return MaybeHandle<JSLocale>();
  }
  Handle<String> locale_handle =
      factory->NewStringFromAsciiChecked(bcp47_result);
  locale_holder->set_locale(*locale_handle);

  return locale_holder;
}

namespace {

Handle<String> MorphLocale(Isolate* isolate, String* language_tag,
                           int32_t (*morph_func)(const char*, char*, int32_t,
                                                 UErrorCode*)) {
  Factory* factory = isolate->factory();
  char localeBuffer[ULOC_FULLNAME_CAPACITY];
  char morphBuffer[ULOC_FULLNAME_CAPACITY];

  UErrorCode status = U_ZERO_ERROR;
  // Convert from language id to locale.
  int32_t parsed_length;
  int32_t length =
      uloc_forLanguageTag(language_tag->ToCString().get(), localeBuffer,
                          ULOC_FULLNAME_CAPACITY, &parsed_length, &status);
  CHECK(parsed_length == language_tag->length());
  DCHECK(U_SUCCESS(status));
  DCHECK_GT(length, 0);
  DCHECK_NOT_NULL(morph_func);
  // Add the likely subtags or Minimize the subtags on the locale id
  length =
      (*morph_func)(localeBuffer, morphBuffer, ULOC_FULLNAME_CAPACITY, &status);
  DCHECK(U_SUCCESS(status));
  DCHECK_GT(length, 0);
  // Returns a well-formed language tag
  length = uloc_toLanguageTag(morphBuffer, localeBuffer, ULOC_FULLNAME_CAPACITY,
                              false, &status);
  DCHECK(U_SUCCESS(status));
  DCHECK_GT(length, 0);
  std::string lang(localeBuffer, length);
  std::replace(lang.begin(), lang.end(), '_', '-');

  return factory->NewStringFromAsciiChecked(lang.c_str());
}

}  // namespace

Handle<String> JSLocale::Maximize(Isolate* isolate, String* locale) {
  return MorphLocale(isolate, locale, uloc_addLikelySubtags);
}

Handle<String> JSLocale::Minimize(Isolate* isolate, String* locale) {
  return MorphLocale(isolate, locale, uloc_minimizeSubtags);
}

}  // namespace internal
}  // namespace v8
