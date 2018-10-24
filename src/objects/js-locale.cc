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

#if 0
JSLocale::CaseFirst GetCaseFirst(const char* str) {
  if (strcmp(str, "upper") == 0) return JSLocale::CaseFirst::UPPER;
  if (strcmp(str, "lower") == 0) return JSLocale::CaseFirst::LOWER;
  if (strcmp(str, "false") == 0) return JSLocale::CaseFirst::FALSE_VALUE;
  UNREACHABLE();
}

JSLocale::HourCycle GetHourCycle(const char* str) {
  if (strcmp(str, "h11") == 0) return JSLocale::HourCycle::H11;
  if (strcmp(str, "h12") == 0) return JSLocale::HourCycle::H12;
  if (strcmp(str, "h23") == 0) return JSLocale::HourCycle::H23;
  if (strcmp(str, "h24") == 0) return JSLocale::HourCycle::H24;
  UNREACHABLE();
}

JSLocale::Numeric GetNumeric(const char* str) {
  return strcmp(str, "true") == 0 ? JSLocale::Numeric::TRUE_VALUE
                                  : JSLocale::Numeric::FALSE_VALUE;
}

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

  const std::vector<const char*> hour_cycle_values = {"h11", "h12", "h23",
                                                      "h24"};
  const std::vector<const char*> case_first_values = {"upper", "lower",
                                                      "false"};
  const std::vector<const char*> empty_values = {};
  const std::array<OptionData, 6> kOptionToUnicodeTagMap = {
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
    MAYBE_RETURN(maybe_found, Nothing<bool>());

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
          if (strcmp(bcp47_key, "kn") == 0) {
            locale_holder->set_numeric(GetNumeric(bcp47_value));
          } else if (strcmp(bcp47_key, "ca") == 0) {
            Handle<String> bcp47_handle =
                factory->NewStringFromAsciiChecked(bcp47_value);
            locale_holder->set_calendar(*bcp47_handle);
          } else if (strcmp(bcp47_key, "kf") == 0) {
            locale_holder->set_case_first(GetCaseFirst(bcp47_value));
          } else if (strcmp(bcp47_key, "co") == 0) {
            Handle<String> bcp47_handle =
                factory->NewStringFromAsciiChecked(bcp47_value);
            locale_holder->set_collation(*bcp47_handle);
          } else if (strcmp(bcp47_key, "hc") == 0) {
            locale_holder->set_hour_cycle(GetHourCycle(bcp47_value));
          } else if (strcmp(bcp47_key, "nu") == 0) {
            Handle<String> bcp47_handle =
                factory->NewStringFromAsciiChecked(bcp47_value);
            locale_holder->set_numbering_system(*bcp47_handle);
          }
      }
    }
  }

  uenum_close(keywords);

  return true;
}
#endif

Maybe<bool> GetStringOption(Isolate* isolate, Handle<JSReceiver> options,
                            const char* name, const char* method,
                            std::string* out) {
  const std::vector<const char*> empty_values{};
  std::unique_ptr<char[]> value = nullptr;
  Maybe<bool> maybe = Intl::GetStringOption(isolate, options, name,
                                            empty_values, method, &value);
  MAYBE_RETURN(maybe, Nothing<bool>());
  if (maybe.FromJust()) {
    DCHECK_NOT_NULL(value.get());
    *out = value.get();
    return Just(true);
  }
  return Just(false);
}

Maybe<icu::Locale> LocaleForLanguageTag(Isolate* isolate,
                                        const std::string& tag) {
  // ICU63 Replace the following with
  // icu::Locale locale = icu::Locale::forLanguageTag(tag, status);
  UErrorCode status = U_ZERO_ERROR;
  char buffer[ULOC_FULLNAME_CAPACITY];
  // uloc_forLanguageTag checks the structrual validity. If the input BCP47
  // language tag is parsed all the way to the end, it indicates that the input
  // is structurally valid.
  int parsed_length;
  uloc_forLanguageTag(tag.c_str(), buffer, ULOC_FULLNAME_CAPACITY,
                      &parsed_length, &status);
  icu::Locale locale(buffer);
  if (U_FAILURE(status) || locale.isBogus() ||
      static_cast<size_t>(parsed_length) != tag.length()) {
    THROW_NEW_ERROR_RETURN_VALUE(
        isolate,
        NewRangeError(
            MessageTemplate::kInvalidLanguageTag,
            isolate->factory()->NewStringFromAsciiChecked(tag.c_str())),
        Nothing<icu::Locale>());
  }
  return Just(locale);
}

Maybe<std::string> LocaleToLanguageTag(Isolate* isolate,
                                       const icu::Locale& locale) {
  // ICU63 Replace with
  // locale.toLanguageTag(status);
  UErrorCode status = U_ZERO_ERROR;
  char buffer[ULOC_FULLNAME_CAPACITY];
  uloc_toLanguageTag(locale.getName(), buffer, ULOC_FULLNAME_CAPACITY, TRUE,
                     &status);
  if (U_FAILURE(status) || locale.isBogus()) {
    THROW_NEW_ERROR_RETURN_VALUE(
        isolate,
        NewRangeError(
            MessageTemplate::kInvalidLanguageTag,
            isolate->factory()->NewStringFromAsciiChecked(locale.getName())),
        Nothing<std::string>());
  }
  return Just(std::string(buffer));
}

std::string LocaleGetUnicodeKeywordValue(const icu::Locale& locale,
                                         const char* key) {
  // ICU63 Replace with
  // locale.getUnicodeKeywordValue(&status)
  UErrorCode status = U_ZERO_ERROR;
  char buffer[ULOC_FULLNAME_CAPACITY];
  locale.getKeywordValue(uloc_toLegacyKey(key), buffer, ULOC_FULLNAME_CAPACITY,
                         status);
  CHECK(U_SUCCESS(status));
  return uloc_toLegacyType(key, buffer);
}

Maybe<icu::Locale> ApplyOptionsToTag(Isolate* isolate, const char* tag,
                                     Handle<JSReceiver> options,
                                     const char* method) {
  // 2. If IsStructurallyValidLanguageTag(tag) is false, throw a RangeError
  // exception.
  Maybe<icu::Locale> maybe_locale = LocaleForLanguageTag(isolate, tag);
  MAYBE_RETURN(maybe_locale, Nothing<icu::Locale>());
  icu::Locale locale = maybe_locale.FromJust();

  // 3. Let language be ? GetOption(options, "language", "string", undefined,
  // undefined).
  std::string language;
  Maybe<bool> maybe_language =
      GetStringOption(isolate, options, "language", method, &language);
  MAYBE_RETURN(maybe_language, Nothing<icu::Locale>());

  // 5. Let script be ? GetOption(options, "script", "string", undefined,
  // undefined).
  std::string script;
  Maybe<bool> maybe_script =
      GetStringOption(isolate, options, "script", method, &script);
  MAYBE_RETURN(maybe_script, Nothing<icu::Locale>());

  // 7. Let region be ? GetOption(options, "region", "string", undefined,
  // undefined).
  std::string region;
  Maybe<bool> maybe_region =
      GetStringOption(isolate, options, "region", method, &region);
  MAYBE_RETURN(maybe_region, Nothing<icu::Locale>());

  // 13. Return CanonicalizeLanguageTag(tag).
  Maybe<std::string> maybe_language_tag = LocaleToLanguageTag(isolate, locale);
  MAYBE_RETURN(maybe_language_tag, Nothing<icu::Locale>());

  Maybe<std::string> maybe_canonicalized =
      Intl::CanonicalizeLanguageTag(isolate, maybe_language_tag.FromJust());
  MAYBE_RETURN(maybe_canonicalized, Nothing<icu::Locale>());

  Maybe<icu::Locale> maybe_canonicalized_locale =
      LocaleForLanguageTag(isolate, maybe_canonicalized.FromJust());
  MAYBE_RETURN(maybe_canonicalized_locale, Nothing<icu::Locale>());
  return Just(maybe_canonicalized_locale.FromJust());
}
}  // namespace

MaybeHandle<JSLocale> JSLocale::Initialize(Isolate* isolate,
                                           Handle<JSLocale> locale_holder,
                                           Handle<String> tag,
                                           Handle<JSReceiver> options) {
  static const char* const kMethod = "Intl.Locale";
  // UErrorCode status = U_ZERO_ERROR;

  // Note: Step 1-11 is in builtins-intl.cc
  // 12. Set tag to ? ApplyOptionsToTag(tag, options).
  Maybe<icu::Locale> maybe_apply_option =
      ApplyOptionsToTag(isolate, tag->ToCString().get(), options, kMethod);
  MAYBE_RETURN(maybe_apply_option, Handle<JSLocale>());
  icu::Locale locale = maybe_apply_option.FromJust();

  // 13. Let opt be a new Record.

  // 14. Let calendar be ? GetOption(options, "calendar", "string", undefined,
  // undefined).
  std::string calendar;
  Maybe<bool> maybe_calendar =
      GetStringOption(isolate, options, "calendar", kMethod, &calendar);
  MAYBE_RETURN(maybe_calendar, Handle<JSLocale>());

  // 15. If calendar is not undefined, then
  if (maybe_calendar.FromJust()) {
    // a. If calendar does not match the (3*8alphanum) *("-" (3*8alphanum))
    // sequence, throw a RangeError exception.
  }

  // 16. Set opt.[[ca]] to calendar.

  // 17. Let collation be ? GetOption(options, "collation", "string", undefined,
  // undefined).
  std::string collation;
  Maybe<bool> maybe_collation =
      GetStringOption(isolate, options, "collation", kMethod, &collation);
  MAYBE_RETURN(maybe_collation, Handle<JSLocale>());

  // 18. If collation is not undefined, then
  if (maybe_collation.FromJust()) {
    // a. If collation does not match the (3*8alphanum) *("-" (3*8alphanum))
    // sequence, throw a RangeError exception.
  }

  // 19. Set opt.[[co]] to collation.

  // 20. Let hc be ? GetOption(options, "hourCycle", "string", « "h11", "h12",
  // "h23",  "h24" », undefined).
  Maybe<Intl::HourCycle> maybe_hour_cycle =
      Intl::GetHourCycle(isolate, options, kMethod);
  MAYBE_RETURN(maybe_hour_cycle, Handle<JSLocale>());

  // 21. Set opt.[[hc]] to hc.

  // 22. Let kf be ? GetOption(options, "caseFirst", "string", « "upper",
  // "lower",  "false" », undefined).
  Maybe<Intl::CaseFirst> maybe_case_first =
      Intl::GetCaseFirst(isolate, options, kMethod);
  MAYBE_RETURN(maybe_case_first, Handle<JSLocale>());

  // 23. Set opt.[[kf]] to kf.

  // 24. Let kn be ? GetOption(options, "numeric", "boolean", undefined,
  // undefined).
  bool numeric = false;
  Maybe<bool> maybe_numeric =
      Intl::GetBoolOption(isolate, options, "numeric", kMethod, &numeric);
  MAYBE_RETURN(maybe_numeric, Handle<JSLocale>());

  // 25. If kn is not undefined, set kn to ! ToString(kn).

  // 26. Set opt.[[kn]] to kn.

  // 27. Let numberingSystem be ? GetOption(options, "numberingSystem",
  // "string", undefined, undefined).
  std::string numbering_system;
  Maybe<bool> maybe_numbering_system = GetStringOption(
      isolate, options, "numberingSystem", kMethod, &numbering_system);
  MAYBE_RETURN(maybe_numbering_system, Handle<JSLocale>());

  // 28. If numberingSystem is not undefined, then
  if (maybe_numbering_system.FromJust()) {
    // a. If numberingSystem does not match the  (3*8alphanum) *("-"
    // (3*8alphanum)) sequence, throw a RangeError exception.
  }

  // 29. Set opt.[[nu]] to numberingSystem.

  // 30. Let r be ! ApplyUnicodeExtensionToTag(tag, opt, relevantExtensionKeys).

  // 31. Set locale.[[Locale]] to r.[[locale]].
  Handle<Managed<icu::Locale>> managed_locale =
      Managed<icu::Locale>::FromRawPtr(isolate, 0, locale.clone());
  locale_holder->set_icu_locale(*managed_locale);

  // 32. Set locale.[[Calendar]] to r.[[ca]].

  // 33. Set locale.[[Collation]] to r.[[co]].

  // 34. Set locale.[[HourCycle]] to r.[[hc]].

  // 35. If relevantExtensionKeys contains "kf", then

  // a. Set locale.[[CaseFirst]] to r.[[kf]].

  // 36. If relevantExtensionKeys contains "kn", then

  // a. Set locale.[[Numeric]] to ! SameValue(r.[[kn]], "true").

  // 37. Set locale.[[NumberingSystem]] to r.[[nu]].

  // 38. Return locale.
  return locale_holder;
}

namespace {
Handle<String> UnicodeKeywordValue(Isolate* isolate, Handle<JSLocale> locale,
                                   const char* key) {
  return isolate->factory()->NewStringFromAsciiChecked(
      LocaleGetUnicodeKeywordValue(*(locale->icu_locale()->raw()), key)
          .c_str());
}
}  // namespace

Handle<String> JSLocale::Language(Isolate* isolate, Handle<JSLocale> locale) {
  return Handle<String>();
}

Handle<String> JSLocale::Script(Isolate* isolate, Handle<JSLocale> locale) {
  return Handle<String>();
}

Handle<String> JSLocale::Region(Isolate* isolate, Handle<JSLocale> locale) {
  return Handle<String>();
}

Handle<String> JSLocale::BaseName(Isolate* isolate, Handle<JSLocale> locale) {
  return Handle<String>();
}

Handle<String> JSLocale::Calendar(Isolate* isolate, Handle<JSLocale> locale) {
  return UnicodeKeywordValue(isolate, locale, "ca");
}

Handle<String> JSLocale::CaseFirst(Isolate* isolate, Handle<JSLocale> locale) {
  return UnicodeKeywordValue(isolate, locale, "kf");
}

Handle<String> JSLocale::Collation(Isolate* isolate, Handle<JSLocale> locale) {
  return UnicodeKeywordValue(isolate, locale, "co");
}

Handle<String> JSLocale::HourCycle(Isolate* isolate, Handle<JSLocale> locale) {
  return UnicodeKeywordValue(isolate, locale, "hc");
}

Handle<Object> JSLocale::Numeric(Isolate* isolate, Handle<JSLocale> locale) {
  Factory* factory = isolate->factory();
  std::string numeric =
      LocaleGetUnicodeKeywordValue(*(locale->icu_locale()->raw()), "kn");
  return (numeric == "true") ? factory->true_value() : factory->false_value();
}

Handle<String> JSLocale::NumberingSystem(Isolate* isolate,
                                         Handle<JSLocale> locale) {
  return UnicodeKeywordValue(isolate, locale, "nu");
}

Handle<String> JSLocale::Locale(Isolate* isolate, Handle<JSLocale> locale) {
  return Handle<String>();
}

#if 0
MaybeHandle<JSLocale> JSLocale::Initialize(Isolate* isolate,
                                           Handle<JSLocale> locale_holder,
                                           Handle<String> locale,
                                           Handle<JSReceiver> options) {
  locale_holder->set_flags(0);
  static const char* const kMethod = "Intl.Locale";
  v8::Isolate* v8_isolate = reinterpret_cast<v8::Isolate*>(isolate);
  UErrorCode status = U_ZERO_ERROR;

  // Get ICU locale format, and canonicalize it.
  char icu_result[ULOC_FULLNAME_CAPACITY];

  if (locale->length() == 0) {
    THROW_NEW_ERROR(isolate, NewRangeError(MessageTemplate::kLocaleNotEmpty),
                    JSLocale);
  }

  v8::String::Utf8Value bcp47_locale(v8_isolate, v8::Utils::ToLocal(locale));
  CHECK_LT(0, bcp47_locale.length());
  CHECK_NOT_NULL(*bcp47_locale);

  int parsed_length = 0;
  int icu_length =
      uloc_forLanguageTag(*bcp47_locale, icu_result, ULOC_FULLNAME_CAPACITY,
                          &parsed_length, &status);

  if (U_FAILURE(status) ||
      parsed_length < static_cast<int>(bcp47_locale.length()) ||
      status == U_STRING_NOT_TERMINATED_WARNING || icu_length == 0) {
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

  if (!PopulateLocaleWithUnicodeTags(isolate, icu_result, locale_holder)) {
    THROW_NEW_ERROR(
        isolate,
        NewRangeError(MessageTemplate::kLocaleBadParameters,
                      isolate->factory()->NewStringFromAsciiChecked(kMethod),
                      locale_holder),
        JSLocale);
  }

  // Extract language, script and region parts.
  char icu_language[ULOC_LANG_CAPACITY];
  uloc_getLanguage(icu_result, icu_language, ULOC_LANG_CAPACITY, &status);

  char icu_script[ULOC_SCRIPT_CAPACITY];
  uloc_getScript(icu_result, icu_script, ULOC_SCRIPT_CAPACITY, &status);

  char icu_region[ULOC_COUNTRY_CAPACITY];
  uloc_getCountry(icu_result, icu_region, ULOC_COUNTRY_CAPACITY, &status);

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
  uloc_getBaseName(icu_result, icu_base_name, ULOC_FULLNAME_CAPACITY, &status);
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
  uloc_toLanguageTag(icu_result, bcp47_result, ULOC_FULLNAME_CAPACITY, true,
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
#endif

namespace {

Handle<String> MorphLocale(Isolate* isolate, Handle<String> language_tag,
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

Handle<String> JSLocale::Maximize(Isolate* isolate, Handle<String> locale) {
  return MorphLocale(isolate, locale, uloc_addLikelySubtags);
}

Handle<String> JSLocale::Minimize(Isolate* isolate, Handle<String> locale) {
  return MorphLocale(isolate, locale, uloc_minimizeSubtags);
}

}  // namespace internal
}  // namespace v8
