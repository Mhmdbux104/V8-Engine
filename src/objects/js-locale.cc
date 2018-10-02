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

// ecma402 #sec-apply-options-to-tag
// 10.b.ii. Set tag to tag with the substring corresponding to the language
// production replaced by the string language.
std::string ReplaceLanguage(const std::string& tag,
                            const std::string& language) {
  icu::Locale tag_locale(tag.c_str());
  std::string lang = language;
  if (strlen(tag_locale.getScript()) > 0) {
    lang += "-";
    lang += tag_locale.getScript();
  }
  icu::Locale replaced_locale(lang.c_str(), tag_locale.getCountry());
  return ReplaceCommon(tag, tag_locale, replaced_locale);
}

// ecma402 #sec-apply-options-to-tag
// 12.b.
// i. If tag does not contain a region production, then
//  1. Set tag to tag with the substring corresponding to the region
//     production replaced by the string region.
// ii. Else,
//  1. Set tag to tag with the substring corresponding to the region production
//     replaced by the string region.
std::string ReplaceRegion(const std::string& tag, const std::string& region) {
  icu::Locale tag_locale(tag.c_str());
  std::string lang = tag_locale.getLanguage();
  if (strlen(tag_locale.getScript()) > 0) {
    lang += "-";
    lang += tag_locale.getScript();
  }
  icu::Locale replaced_locale(lang.c_str(), region.c_str());
  return ReplaceCommon(tag, tag_locale, replaced_locale);
}

// ecma402 #sec-apply-options-to-tag
// 12.a.
// i. If tag does not contain a script production, then
// 1. Set tag to the concatenation of the language production of tag, "-",
// script, and the rest of tag.
// ii. Else,
// 1. Set tag to tag with the substring corresponding to the script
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

bool IsLowerAscii(char c) { return 'a' <= c && c <= 'z'; }
bool IsDigit(char digit) { return '0' <= digit && digit <= '9'; }
bool IsAlphaNum(char c) { return IsLowerAscii(c) || IsDigit(c); }

// Return the length of alpha matched.
size_t AlphaLength(const std::string& tag, size_t pos) {
  size_t length = 0;
  for (; pos < tag.length() && IsLowerAscii(tag[pos]); pos++) {
    length++;
  }
  return length;
}

// Return the length of digit matched.
size_t DigitLength(const std::string& tag, size_t pos) {
  size_t length = 0;
  for (; pos < tag.length() && IsDigit(tag[pos]); pos++) {
    length++;
  }
  return length;
}

// Return the length of Alphanum matched.
size_t AlphaNumLength(const std::string& tag, size_t pos) {
  size_t length = 0;
  for (; pos < tag.length() && IsAlphaNum(tag[pos]); pos++) {
    length++;
  }
  return length;
}

// Return the position it reach the matched extlang.
size_t ScanExtLang(const std::string& tag, size_t pos) {
  // extlang   = 3ALPHA              ; selected ISO 639 codes
  //             *2("-" 3ALPHA)      ; permanently reserved
  if (AlphaLength(tag, pos) != 3) return 0;
  pos += 3;  // length of 3ALPHA
  for (int i = 0; i < 2; i++) {
    if ((tag.length() >= pos + 4) && tag[pos] == '-') {
      if (AlphaLength(tag, pos + 1) != 3) return 0;
      pos += 4;  // length of "-" 3ALPHA
    }
  }
  return pos;
}

// Assumes the input is a lowercase ascii string.
bool MatchesLanguageProduction(const std::string& tag) {
  // Based on https://tools.ietf.org/html/rfc5646#section-2.1:
  //
  // language  = 2*3ALPHA            ; shortest ISO 639 code
  //             ["-" extlang]       ; sometimes followed by
  //                                 ; extended language subtags
  //           / 4ALPHA              ; or reserved for future use
  //           / 5*8ALPHA            ; or registered language subtag
  //

  size_t alpha_length = AlphaLength(tag, 0);
  if (alpha_length == 2 || alpha_length == 3) {
    if ((tag.length() >= alpha_length + 4) && (tag[alpha_length] == '-')) {
      // extlang
      return tag.length() == ScanExtLang(tag, alpha_length + 1);
    }
    return tag.length() == alpha_length;
  } else if (4 <= alpha_length && alpha_length <= 8) {
    return tag.length() == alpha_length;
  }
  return false;
}

// Assumes the input is a lowercase ascii string
bool MatchesScriptProduction(const std::string& tag) {
  // Based on https://tools.ietf.org/html/rfc5646#section-2.1:
  //
  // script        = 4ALPHA              ; ISO 15924 code
  return tag.length() == 4 && AlphaLength(tag, 0) == 4;
}

// Assumes the input is a lowercase ascii string
bool MatchesRegionProduction(const std::string& tag) {
  // Based on https://tools.ietf.org/html/rfc5646#section-2.1:
  //
  // region        = 2ALPHA              ; ISO 3166-1 code
  //               / 3DIGIT              ; UN M.49 code

  return (tag.length() == 2 && AlphaLength(tag, 0) == 2) ||
         (tag.length() == 3 && DigitLength(tag, 0) == 3);
}

// Assumes the input is a lowercase ascii string
bool MatchesGrandfatheredProduction(const std::string& tag) {
  // Based on https://tools.ietf.org/html/rfc5646#section-2.1:
  //
  // grandfathered = irregular           ; non-redundant tags registered
  //               / regular             ; during the RFC 3066 era
  //
  // irregular     = "en-GB-oed"         ; irregular tags do not match
  //               / "i-ami"             ; the 'langtag' production and
  //               / "i-bnn"             ; would not otherwise be
  //               / "i-default"         ; considered 'well-formed'
  //               / "i-enochian"        ; These tags are all valid,
  //               / "i-hak"             ; but most are deprecated
  //               / "i-klingon"         ; in favor of more modern
  //               / "i-lux"             ; subtags or subtag
  //               / "i-mingo"           ; combination
  //               / "i-navajo"
  //               / "i-pwn"
  //               / "i-tao"
  //               / "i-tay"
  //               / "i-tsu"
  //               / "sgn-BE-FR"
  //               / "sgn-BE-NL"
  //               / "sgn-CH-DE"
  //
  // regular       = "art-lojban"        ; these tags match the 'langtag'
  //               / "cel-gaulish"       ; production, but their subtags
  //               / "no-bok"            ; are not extended language
  //               / "no-nyn"            ; or variant subtags: their meaning
  //               / "zh-guoyu"          ; is defined by their registration
  //               / "zh-hakka"          ; and all of these are deprecated
  //               / "zh-min"            ; in favor of a more modern
  //               / "zh-min-nan"        ; subtag or sequence of subtags
  //               / "zh-xiang"

  const char* tag_cstr = tag.c_str();

  // length of the following list is between 5 to 11.
  if (tag.length() < 5 || tag.length() > 11) return false;
#define GRANDFATHERED_TAGS_LIST(V) \
  V("art-lojban", 10)              \
  V("cel-gaulish", 11)             \
  V("en-gb-oed", 9)                \
  V("i-ami", 5)                    \
  V("i-bnn", 5)                    \
  V("i-default", 9)                \
  V("i-enochian", 10)              \
  V("i-hak", 5)                    \
  V("i-klingon", 9)                \
  V("i-lux", 5)                    \
  V("i-mingo", 7)                  \
  V("i-navajo", 8)                 \
  V("i-pwn", 5)                    \
  V("i-tao", 5)                    \
  V("i-tay", 5)                    \
  V("i-tsu", 5)                    \
  V("no-bok", 6)                   \
  V("no-nyn", 6)                   \
  V("sgn-be-fr", 9)                \
  V("sgn-be-nl", 9)                \
  V("sgn-ch-de", 9)                \
  V("zh-guoyu", 8)                 \
  V("zh-hakka", 8)                 \
  V("zh-min", 6)                   \
  V("zh-min-nan", 10)              \
  V("zh-xiang", 8)

#define CHECK_IF_GRANDFATHERED_TAG(T, S) \
  if (strncmp(tag_cstr, T, S) == 0) {    \
    return true;                         \
  }
  GRANDFATHERED_TAGS_LIST(CHECK_IF_GRANDFATHERED_TAG);
  return false;
#undef GRANDFATHERED_TAGS_LIST
#undef CHECK_IF_GRANDFATHERED_TAG
}

// Assumes the input is a lowercase ascii string
bool MatchesPrivateUseProduction(const std::string& tag) {
  // Based on https://tools.ietf.org/html/rfc5646#section-2.1:
  //
  // privateuse    = "x" 1*("-" (1*8alphanum))

  // x- and another char is at least 3 characters.
  if (tag.length() < 3 || tag[0] != 'x') return false;
  size_t pos = 1;  // start after 'x'
  while (pos < tag.length()) {
    if (tag[pos++] != '-') return false;
    size_t alphanum_len = AlphaNumLength(tag, pos);
    if ((alphanum_len < 1) || (8 < alphanum_len)) return false;
    pos += alphanum_len;
  }
  return true;
}

char AsciiToLower(char c) {
  if (c < 'A' || c > 'Z') {
    return c;
  }
  return c | (1 << 5);
}

// ecma402 #sec-apply-options-to-tag
Maybe<std::string> ApplyOptionsToTag(Isolate* isolate,
                                     const std::string& input_tag_str,
                                     Handle<JSReceiver> options) {
  std::string tag_str(input_tag_str);
  const char* kMethod = "Intl.Locale";
  Factory* factory = isolate->factory();

  // 2. If IsStructurallyValidLanguageTag(tag) is false, throw a RangeError
  // exception.
  if (!Intl::IsStructurallyValidLanguageTag(isolate, tag_str)) {
    THROW_NEW_ERROR_RETURN_VALUE(
        isolate,
        NewRangeError(MessageTemplate::kInvalidLanguageTag,
                      factory->NewStringFromAsciiChecked(tag_str.c_str())),
        Nothing<std::string>());
  }

  // 3. Let language be ? GetOption(options, "language", "string",
  // undefined, undefined).
  static std::vector<const char*> empty_values = {};
  std::unique_ptr<char[]> language_str = nullptr;
  Maybe<bool> maybe_found_language = Intl::GetStringOption(
      isolate, options, "language", empty_values, kMethod, &language_str);
  MAYBE_RETURN(maybe_found_language, Nothing<std::string>());
  // 4. If language is not undefined, then
  if (maybe_found_language.FromJust()) {
    // per the contract of GetStringOption, language_str is non-null
    DCHECK_NOT_NULL(language_str.get());
    std::string lang(language_str.get());
    std::transform(lang.begin(), lang.end(), lang.begin(), AsciiToLower);
    // a. If language does not match the language production, throw a RangeError
    // exception.
    // b. If  language matches the grandfathered production, throw a RangeError
    // exception.
    if (!MatchesLanguageProduction(lang) ||
        MatchesGrandfatheredProduction(lang)) {
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate,
          NewRangeError(MessageTemplate::kValueOutOfRange,
                        factory->NewStringFromAsciiChecked(language_str.get()),
                        factory->NewStringFromAsciiChecked(kMethod),
                        factory->NewStringFromStaticChars("language")),
          Nothing<std::string>());
    }
  }

  // 5. Let script be ? GetOption(options, "script", "string", undefined,
  // undefined).
  std::unique_ptr<char[]> script_str = nullptr;
  Maybe<bool> maybe_found_script =
      Intl::GetStringOption(isolate, options, "script", empty_values,
                            "ApplyOptionsToTag", &script_str);
  MAYBE_RETURN(maybe_found_script, Nothing<std::string>());

  // 6. If script is not undefined, then
  if (maybe_found_script.FromJust()) {
    // per the contract of GetStringOption, script_str is non-null
    DCHECK_NOT_NULL(script_str.get());
    // a. If script does not match the script production, throw a RangeError
    // exception.
    std::string script(script_str.get());
    std::transform(script.begin(), script.end(), script.begin(), AsciiToLower);
    if (!MatchesScriptProduction(script)) {
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate,
          NewRangeError(MessageTemplate::kValueOutOfRange,
                        factory->NewStringFromAsciiChecked(script_str.get()),
                        factory->NewStringFromAsciiChecked(kMethod),
                        factory->NewStringFromStaticChars("script")),
          Nothing<std::string>());
    }
  }

  // 7. Let region be ? GetOption(options, "region", "string", undefined,
  // undefined).
  std::unique_ptr<char[]> region_str = nullptr;
  Maybe<bool> maybe_found_region =
      Intl::GetStringOption(isolate, options, "region", empty_values,
                            "ApplyOptionsToTag", &region_str);
  MAYBE_RETURN(maybe_found_region, Nothing<std::string>());

  // 8. If region is not undefined, then
  if (maybe_found_region.FromJust()) {
    // per the contract of GetStringOption, region_str is non-null
    DCHECK_NOT_NULL(region_str.get());
    // a. If region does not match the region production, throw a RangeError
    // exception.
    std::string region(region_str.get());
    std::transform(region.begin(), region.end(), region.begin(), AsciiToLower);
    if (!MatchesRegionProduction(region)) {
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate,
          NewRangeError(MessageTemplate::kValueOutOfRange,
                        factory->NewStringFromAsciiChecked(region_str.get()),
                        factory->NewStringFromAsciiChecked(kMethod),
                        factory->NewStringFromStaticChars("region")),
          Nothing<std::string>());
    }
  }

  // 9. If tag matches the grandfathered production,
  std::transform(tag_str.begin(), tag_str.end(), tag_str.begin(), AsciiToLower);
  if (MatchesGrandfatheredProduction(tag_str)) {
    // a. Set tag to CanonicalizeLanguageTag(tag).
    Maybe<std::string> maybe_canonicalize_language_tag =
        Intl::CanonicalizeLanguageTag(isolate, tag_str);
    MAYBE_RETURN(maybe_canonicalize_language_tag, Nothing<std::string>());
    tag_str = maybe_canonicalize_language_tag.FromJust();
  }

  // 10. If language is not undefined,
  if (maybe_found_language.FromJust()) {
    // per the contract of GetStringOption, language_str is non-null
    DCHECK_NOT_NULL(language_str.get());
    std::transform(tag_str.begin(), tag_str.end(), tag_str.begin(),
                   AsciiToLower);
    // a. If tag matches the privateuse or grandfathered production,
    if (MatchesGrandfatheredProduction(tag_str) ||
        MatchesPrivateUseProduction(tag_str)) {
      // i. Set tag to language.
      tag_str = language_str.get();
      std::transform(tag_str.begin(), tag_str.end(), tag_str.begin(),
                     AsciiToLower);
      // ii. If tag matches the grandfathered production,
      if (MatchesGrandfatheredProduction(tag_str)) {
        // 1. Set tag to CanonicalizeLanguageTag(tag).
        Maybe<std::string> maybe_canonicalize_language_tag =
            Intl::CanonicalizeLanguageTag(isolate, tag_str);
        MAYBE_RETURN(maybe_canonicalize_language_tag, Nothing<std::string>());
        tag_str = maybe_canonicalize_language_tag.FromJust();
      }
    } else {
      // b. Else,
      // i. Assert: tag matches the langtag production.
      // ii. Set tag to tag with the substring corresponding to the language
      // production replaced by the string language.
      tag_str = ReplaceLanguage(tag_str, language_str.get());
    }
  }

  // 11. If tag matches the privateuse or grandfathered production,
  std::transform(tag_str.begin(), tag_str.end(), tag_str.begin(), AsciiToLower);
  if (MatchesGrandfatheredProduction(tag_str) ||
      MatchesPrivateUseProduction(tag_str)) {
    // a. If script is not undefined, or ... throw a RangeError exception.
    if (maybe_found_script.FromJust()) {
      // per the contract of GetStringOption, script_str is non-null
      DCHECK_NOT_NULL(script_str.get());
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate,
          NewRangeError(MessageTemplate::kValueOutOfRange,
                        factory->NewStringFromAsciiChecked(script_str.get()),
                        factory->NewStringFromAsciiChecked(kMethod),
                        factory->NewStringFromStaticChars("script")),
          Nothing<std::string>());
    }
    // a. ... if region is not undefined, throw a RangeError exception.
    if (maybe_found_region.FromJust()) {
      // per the contract of GetStringOption, region_str is non-null
      DCHECK_NOT_NULL(region_str.get());
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate,
          NewRangeError(MessageTemplate::kValueOutOfRange,
                        factory->NewStringFromAsciiChecked(region_str.get()),
                        factory->NewStringFromAsciiChecked(kMethod),
                        factory->NewStringFromStaticChars("region")),
          Nothing<std::string>());
    }
  } else {
    // 12. Else,
    // a. If script is not undefined, then
    if (maybe_found_script.FromJust()) {
      // per the contract of GetStringOption, script_str is non-null
      DCHECK_NOT_NULL(script_str.get());
      // i. If tag does not contain a script production, then
      // 1. Set tag to the concatenation of the language production of tag, "-",
      // script, and the rest of tag.
      // ii. Else,
      // 1. Set tag to tag with the substring corresponding to the script
      // production replaced by the string script.
      tag_str = ReplaceScript(tag_str, script_str.get());
    }

    // b. If region is not undefined, then
    if (maybe_found_region.FromJust()) {
      // per the contract of GetStringOption, region_str is non-null
      DCHECK_NOT_NULL(region_str.get());
      // i. If tag does not contain a region production, then
      // 1. Set tag to the concatenation of the language production of tag, the
      // substring corresponding to the "-" script production if present, "-",
      // region, and the rest of tag.
      // ii. Else,
      // 1. Set tag to tag with the substring corresponding to the region
      // production replaced by the string region.
      tag_str = ReplaceRegion(tag_str, region_str.get());
    }
  }

  // 13. Return CanonicalizeLanguageTag(tag).
  Maybe<std::string> maybe_canonicalize_language_tag =
      Intl::CanonicalizeLanguageTag(isolate, tag_str);
  MAYBE_RETURN(maybe_canonicalize_language_tag, Nothing<std::string>());
  tag_str = maybe_canonicalize_language_tag.FromJust();
  return Just(tag_str);
}

}  // namespace

MaybeHandle<JSLocale> JSLocale::InitializeLocale(Isolate* isolate,
                                                 Handle<JSLocale> locale_holder,
                                                 Handle<String> in_locale,
                                                 Handle<JSReceiver> options) {
  static const char* const kMethod = "Intl.Locale";
  UErrorCode status = U_ZERO_ERROR;
  std::string locale = in_locale->ToCString().get();
  Maybe<std::string> maybe_apply_options_to_tag =
      ApplyOptionsToTag(isolate, locale, options);
  MAYBE_RETURN(maybe_apply_options_to_tag, MaybeHandle<JSLocale>());

  locale = maybe_apply_options_to_tag.FromJust();

  // Get ICU locale format, and canonicalize it.
  char icu_result[ULOC_FULLNAME_CAPACITY];
  char icu_canonical[ULOC_FULLNAME_CAPACITY];

  int icu_length = uloc_forLanguageTag(
      locale.c_str(), icu_result, ULOC_FULLNAME_CAPACITY, nullptr, &status);

  if (U_FAILURE(status) || status == U_STRING_NOT_TERMINATED_WARNING ||
      icu_length == 0) {
    THROW_NEW_ERROR(
        isolate,
        NewRangeError(MessageTemplate::kLocaleBadParameters,
                      isolate->factory()->NewStringFromAsciiChecked(kMethod),
                      locale_holder),
        JSLocale);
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
  }

  uloc_canonicalize(icu_result, icu_canonical, ULOC_FULLNAME_CAPACITY, &status);
  if (U_FAILURE(status) || status == U_STRING_NOT_TERMINATED_WARNING) {
    THROW_NEW_ERROR(
        isolate,
        NewRangeError(MessageTemplate::kLocaleBadParameters,
                      isolate->factory()->NewStringFromAsciiChecked(kMethod),
                      locale_holder),
        JSLocale);
  }

  if (!PopulateLocaleWithUnicodeTags(isolate, icu_canonical, locale_holder)) {
    THROW_NEW_ERROR(
        isolate,
        NewRangeError(MessageTemplate::kLocaleBadParameters,
                      isolate->factory()->NewStringFromAsciiChecked(kMethod),
                      locale_holder),
        JSLocale);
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
