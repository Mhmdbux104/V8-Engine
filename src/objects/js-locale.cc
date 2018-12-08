// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_INTL_SUPPORT
#error Internationalization is expected to be enabled.
#endif  // V8_INTL_SUPPORT

#include "src/objects/js-locale.h"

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
#include "unicode/char16ptr.h"
#include "unicode/locid.h"
#include "unicode/strenum.h"
#include "unicode/uloc.h"
#include "unicode/uvernum.h"
#include "unicode/uversion.h"

namespace v8 {
namespace internal {

namespace {

const char* CaseFirstCString(Intl::CaseFirst case_first) {
  switch (case_first) {
    case Intl::CaseFirst::kUpper:
      return "upper";
    case Intl::CaseFirst::kLower:
      return "lower";
    case Intl::CaseFirst::kFalse:
      return "false";
    case Intl::CaseFirst::kUndefined:
      UNREACHABLE();
  }
}

const char* HourCycleCString(Intl::HourCycle hour_cycle) {
  switch (hour_cycle) {
    case Intl::HourCycle::kH11:
      return "h11";
    case Intl::HourCycle::kH12:
      return "h12";
    case Intl::HourCycle::kH23:
      return "h23";
    case Intl::HourCycle::kH24:
      return "h24";
    case Intl::HourCycle::kUndefined:
      UNREACHABLE();
  }
}

#define IN_RANGE(a, b, c) (((a) <= (b)) && ((b) <= (c)))
// (3*8alphanum)
bool isAlphanum(const std::string& str, size_t min, size_t max) {
  if (!IN_RANGE(min, str.length(), max)) return false;
  for (size_t i = 0; i < str.length(); i++) {
    char c = str[i];
    if (!(IN_RANGE('a', c, 'z') || IN_RANGE('A', c, 'Z') ||
          IN_RANGE('0', c, '9'))) {
      return false;
    }
  }
  return true;
}

bool isAlphanumList(const std::string& str, size_t min, size_t max) {
  if (str.length() <= max) return isAlphanum(str, min, max);
  size_t begin = 0;
  for (size_t end; (end = str.find("-", begin)) != std::string::npos;
       begin = end + 1) {
    if (!isAlphanum(str.substr(begin, end), min, max)) {
      return false;
    }
  }
  return isAlphanum(str.substr(begin), min, max);
}

// (3*8alphanum) *("-" (3*8alphanum))
bool is38AlphanumList(const std::string& str) {
  return isAlphanumList(str, 3, 8);
}

bool isAlpha(const std::string& str, size_t min, size_t max) {
  if (!IN_RANGE(min, str.length(), max)) return false;
  for (size_t i = 0; i < str.length(); i++) {
    char c = str[i];
    if (!(IN_RANGE('a', c, 'z') || IN_RANGE('A', c, 'Z'))) {
      return false;
    }
  }
  return true;
}

bool isDigit(const std::string& str, size_t min, size_t max) {
  if (!IN_RANGE(min, str.length(), max)) return false;
  for (size_t i = 0; i < str.length(); i++) {
    char c = str[i];
    if (!IN_RANGE('0', c, '9')) return false;
  }
  return true;
}
#undef IN_RANGE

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

Maybe<std::string> LocaleToLanguageTag(Isolate* isolate,
                                       const icu::Locale& locale) {
  CHECK(locale.isBogus() == FALSE);
  // ICU63 Replace with
  // locale.toLanguageTag(status);
  UErrorCode status = U_ZERO_ERROR;
  char buffer[ULOC_FULLNAME_CAPACITY];
  uloc_toLanguageTag(locale.getName(), buffer, ULOC_FULLNAME_CAPACITY, TRUE,
                     &status);
  if (U_FAILURE(status) || (locale.isBogus() == TRUE)) {
    THROW_NEW_ERROR_RETURN_VALUE(
        isolate,
        NewRangeError(
            MessageTemplate::kInvalidLanguageTag,
            isolate->factory()->NewStringFromAsciiChecked(locale.getName())),
        Nothing<std::string>());
  }
  return Just(std::string(buffer));
}

std::string LocaleToString(const icu::Locale& locale) {
  CHECK(locale.isBogus() == FALSE);
  UErrorCode status = U_ZERO_ERROR;
  char buffer[ULOC_FULLNAME_CAPACITY];
  uloc_toLanguageTag(locale.getName(), buffer, ULOC_FULLNAME_CAPACITY, TRUE,
                     &status);
  CHECK(U_SUCCESS(status));
  return buffer;
}

std::string LocaleGetBaseName(const icu::Locale& locale) {
  CHECK(locale.isBogus() == FALSE);
  UErrorCode status = U_ZERO_ERROR;
  char buffer[ULOC_FULLNAME_CAPACITY];
  uloc_toLanguageTag(locale.getBaseName(), buffer, ULOC_FULLNAME_CAPACITY, TRUE,
                     &status);
  CHECK(U_SUCCESS(status));
  return buffer;
}

std::string LocaleGetUnicodeKeywordValue(const icu::Locale& locale,
                                         const char* key) {
  CHECK(locale.isBogus() == FALSE);
  // ICU63 Replace with
  // locale.getUnicodeKeywordValue(&status)
  UErrorCode status = U_ZERO_ERROR;
  char buffer[ULOC_FULLNAME_CAPACITY];
  int32_t len = locale.getKeywordValue(uloc_toLegacyKey(key), buffer,
                                       ULOC_FULLNAME_CAPACITY, status);
  buffer[len] = '\0';  // null terminate
  CHECK(U_SUCCESS(status));
  if (len > 0) {
    return uloc_toUnicodeLocaleType(key, buffer);
  } else {
    return "";
  }
}

class LocaleBuilder {
 public:
  LocaleBuilder() {}
  virtual ~LocaleBuilder() {}
  LocaleBuilder& setLanguageTag(const char* tag, UErrorCode& status) {
    if (U_SUCCESS(status)) {
      status = U_ZERO_ERROR;
      char buffer[ULOC_FULLNAME_CAPACITY];
      int32_t parsed_length;
      uloc_forLanguageTag(tag, buffer, ULOC_FULLNAME_CAPACITY, &parsed_length,
                          &status);
      if (parsed_length == 0 ||
          static_cast<size_t>(parsed_length) != std::strlen(tag)) {
        status = U_ILLEGAL_ARGUMENT_ERROR;
      }
      if (U_SUCCESS(status)) {
        icu::Locale temp(buffer);
        return setLocale(temp, status);
      }
    }
    return *this;
  }
  LocaleBuilder& setLanguage(const char* language, UErrorCode& status) {
    if (U_SUCCESS(status)) {
      if (isValidLanguage(language)) {
        language_ = language;
      } else {
        status = U_ILLEGAL_ARGUMENT_ERROR;
      }
    }
    return *this;
  }
  LocaleBuilder& setScript(const char* script, UErrorCode& status) {
    if (U_SUCCESS(status)) {
      if (isValidScript(script)) {
        script_ = script;
      } else {
        status = U_ILLEGAL_ARGUMENT_ERROR;
      }
    }
    return *this;
  }
  LocaleBuilder& setRegion(const char* region, UErrorCode& status) {
    if (U_SUCCESS(status)) {
      if (isValidRegion(region)) {
        region_ = region;
      } else {
        status = U_ILLEGAL_ARGUMENT_ERROR;
      }
    }
    return *this;
  }
  LocaleBuilder& setVariant(const char* variant, UErrorCode& status) {
    if (U_SUCCESS(status)) {
      variant_ = variant;
    }
    return *this;
  }
  LocaleBuilder& setExtension(char key, const char* value, UErrorCode& status) {
    if (U_SUCCESS(status)) {
      // TBD
    }
    return *this;
  }
  LocaleBuilder& setUnicodeKeywordValue(const char* key, const char* value,
                                        UErrorCode& status) {
    if (U_SUCCESS(status)) {
      key_value_.setKeywordValue(uloc_toLegacyKey(key),
                                 uloc_toLegacyType(key, value), status);
    }
    return *this;
  }
  LocaleBuilder& addUnicodeLocaleAttribute(const char* attribute,
                                           UErrorCode& status) {
    if (U_SUCCESS(status)) {
      // TBD
    }
    return *this;
  }
  LocaleBuilder& removeUnicodeLocaleAttribute(const char* attribute,
                                              UErrorCode& status) {
    if (U_SUCCESS(status)) {
      // TBD
    }
    return *this;
  }
  LocaleBuilder& clear() {
    language_.clear();
    script_.clear();
    region_.clear();
    variant_.clear();
    clearExtensions();
    return *this;
  }
  LocaleBuilder& clearExtensions() {
    key_value_ = icu::Locale();
    return *this;
  }
  LocaleBuilder& setKeywordValue(const char* key, const char* value,
                                 UErrorCode& status) {
    if (U_SUCCESS(status)) {
      key_value_.setKeywordValue(key, value, status);
    }
    return *this;
  }
  LocaleBuilder& setLocale(const icu::Locale& locale, UErrorCode& status) {
    if (U_SUCCESS(status)) {
      language_ = locale.getLanguage();
      script_ = locale.getScript();
      region_ = locale.getCountry();
      variant_ = locale.getVariant();
      copyKeyValue(locale, &key_value_, status);
    }
    return *this;
  }
  icu::Locale build(UErrorCode& status) {
    if (U_SUCCESS(status)) {
      icu::Locale product(
          (script_.empty() ? language_.c_str()
                           : (language_ + "-" + script_).c_str()),
          region_.c_str(), variant_.c_str());
      copyKeyValue(key_value_, &product, status);
      if (U_SUCCESS(status)) {
        return product;
      }
    }
    icu::Locale bogus;
    bogus.setToBogus();
    return bogus;
  }

 private:
  bool isValidLanguage(const char* language) {
    //    language      = (2*3ALPHA [ extlang ]) ; shortest ISO 639 code
    //                  / 4ALPHA                 ; reserved for future use
    //                  / 5*8ALPHA               ; registered language subtag
    // TODO(ftang) not handling the [extlang] yet
    return isAlpha(language, 2, 8);
  }
  bool isValidScript(const char* script) {
    // script        = 4ALPHA              ; ISO 15924 code
    return isAlpha(script, 4, 4);
  }
  bool isValidRegion(const char* region) {
    // region        = 2ALPHA              ; ISO 3166-1 code
    //               / 3DIGIT              ; UN M.49 code
    return isAlpha(region, 2, 2) || isDigit(region, 3, 3);
  }
  bool isValidVariant(const char* variant) {
    //    variant       = 5*8alphanum            ; registered variants
    //                  / (DIGIT 3alphanum)
    return isAlphanumList(variant, 5, 8) ||
           (('0' <= variant[0]) && (variant[0] <= '9') &&
            isAlphanumList(++variant, 3, 3));
  }
  static void copyKeyValue(const icu::Locale& from, icu::Locale* to,
                           UErrorCode& status) {
    icu::StringEnumeration* str_enum = from.createKeywords(status);
    if (U_SUCCESS(status) && str_enum != nullptr) {
      std::unique_ptr<icu::StringEnumeration> iter(str_enum);
      char value[ULOC_FULLNAME_CAPACITY];
      const char* key;
      while (U_SUCCESS(status) &&
             nullptr != (key = iter->next(nullptr, status))) {
        value[0] = '\0';
        from.getKeywordValue(key, value, ULOC_FULLNAME_CAPACITY, status);
        to->setKeywordValue(key, value, status);
      }
    }
  }
  std::string language_;
  std::string script_;
  std::string region_;
  std::string variant_;
  icu::Locale key_value_;  // we use a dummy locale for storage of key value
};

Maybe<bool> ApplyOptionsToTag(Isolate* isolate, const char* tag,
                              Handle<JSReceiver> options,
                              LocaleBuilder* builder, const char* method) {
  // 2. If IsStructurallyValidLanguageTag(tag) is false, throw a RangeError
  // exception.
  UErrorCode status = U_ZERO_ERROR;
  builder->setLanguageTag(tag, status);
  if (U_FAILURE(status)) {
    THROW_NEW_ERROR_RETURN_VALUE(
        isolate,
        NewRangeError(MessageTemplate::kInvalidLanguageTag,
                      isolate->factory()->NewStringFromAsciiChecked(tag)),
        Nothing<bool>());
  }

  // 3. Let language be ? GetOption(options, "language", "string", undefined,
  // undefined).
  std::string language;
  Maybe<bool> is_language_defined =
      GetStringOption(isolate, options, "language", method, &language);
  MAYBE_RETURN(is_language_defined, Nothing<bool>());

  // 4. If language is not undefined, then
  // a. If language does not match the language production, throw a RangeError
  // exception.
  if (is_language_defined.FromJust()) {
    builder->setLanguage(language.c_str(), status);
    if (U_FAILURE(status)) {
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate,
          NewRangeError(
              MessageTemplate::kInvalidValueFor,
              isolate->factory()->NewStringFromAsciiChecked(language.c_str()),
              isolate->factory()->script_string()),
          Nothing<bool>());
    }
  }

  // 5. Let script be ? GetOption(options, "script", "string", undefined,
  // undefined).
  std::string script;
  Maybe<bool> is_script_defined =
      GetStringOption(isolate, options, "script", method, &script);
  MAYBE_RETURN(is_script_defined, Nothing<bool>());

  // 6. If script is not undefined, then
  if (is_script_defined.FromJust()) {
    // a. If script does not match the script production, throw a RangeError
    // exception.
    builder->setScript(script.c_str(), status);
    if (U_FAILURE(status)) {
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate,
          NewRangeError(
              MessageTemplate::kInvalidValueFor,
              isolate->factory()->NewStringFromAsciiChecked(script.c_str()),
              isolate->factory()->script_string()),
          Nothing<bool>());
    }
  }

  // 7. Let region be ? GetOption(options, "region", "string", undefined,
  // undefined).
  std::string region;
  Maybe<bool> is_region_defined =
      GetStringOption(isolate, options, "region", method, &region);
  MAYBE_RETURN(is_region_defined, Nothing<bool>());

  // 8. If region is not undefined, then
  if (is_region_defined.FromJust()) {
    // a. If region does not match the region production, throw a RangeError
    // exception.
    builder->setRegion(region.c_str(), status);
    if (U_FAILURE(status)) {
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate,
          NewRangeError(
              MessageTemplate::kInvalidValueFor,
              isolate->factory()->NewStringFromAsciiChecked(region.c_str()),
              isolate->factory()->region_string()),
          Nothing<bool>());
    }
  }

  icu::Locale locale = builder->build(status);
  if (U_FAILURE(status) || locale.isBogus()) {
    THROW_NEW_ERROR_RETURN_VALUE(
        isolate, NewRangeError(MessageTemplate::kLocaleBadParameters),
        Nothing<bool>());
  }

  // 13. Return CanonicalizeLanguageTag(tag).
  Maybe<std::string> maybe_language_tag = LocaleToLanguageTag(isolate, locale);
  MAYBE_RETURN(maybe_language_tag, Nothing<bool>());

  Maybe<std::string> maybe_canonicalized =
      Intl::CanonicalizeLanguageTag(isolate, maybe_language_tag.FromJust());
  MAYBE_RETURN(maybe_canonicalized, Nothing<bool>());

  builder->setLanguageTag(maybe_canonicalized.FromJust().c_str(), status);
  if (U_FAILURE(status)) {
    THROW_NEW_ERROR_RETURN_VALUE(
        isolate,
        NewRangeError(MessageTemplate::kInvalidLanguageTag,
                      isolate->factory()->NewStringFromAsciiChecked(tag)),
        Nothing<bool>());
  }

  return Just(true);
}

}  // namespace

MaybeHandle<JSLocale> JSLocale::Initialize(Isolate* isolate,
                                           Handle<JSLocale> locale_holder,
                                           Handle<String> tag,
                                           Handle<JSReceiver> options) {
  Factory* factory = isolate->factory();
  static const char* const kMethod = "Intl.Locale";

  // Note: Step 1-11 is in builtins-intl.cc
  // 12. Set tag to ? ApplyOptionsToTag(tag, options).
  LocaleBuilder builder;
  Maybe<bool> maybe_apply_option = ApplyOptionsToTag(
      isolate, tag->ToCString().get(), options, &builder, kMethod);
  MAYBE_RETURN(maybe_apply_option, Handle<JSLocale>());

  // 13. Let opt be a new Record.

  UErrorCode status = U_ZERO_ERROR;
  // 14. Let calendar be ? GetOption(options, "calendar", "string", undefined,
  // undefined).
  std::string calendar;
  Maybe<bool> is_calendar_defined =
      GetStringOption(isolate, options, "calendar", kMethod, &calendar);
  MAYBE_RETURN(is_calendar_defined, Handle<JSLocale>());

  // 15. If calendar is not undefined, then
  if (is_calendar_defined.FromJust()) {
    // a. If calendar does not match the (3*8alphanum) *("-" (3*8alphanum))
    // sequence, throw a RangeError exception.
    builder.setUnicodeKeywordValue("ca", calendar.c_str(), status);
    if (U_FAILURE(status) || !is38AlphanumList(calendar)) {
      THROW_NEW_ERROR(
          isolate,
          NewRangeError(MessageTemplate::kInvalidValueFor,
                        factory->NewStringFromAsciiChecked(calendar.c_str()),
                        factory->calendar_string()),
          JSLocale);
    }
  }

  // 16. Set opt.[[ca]] to calendar.

  // 17. Let collation be ? GetOption(options, "collation", "string", undefined,
  // undefined).
  std::string collation;
  Maybe<bool> is_collation_defined =
      GetStringOption(isolate, options, "collation", kMethod, &collation);
  MAYBE_RETURN(is_collation_defined, Handle<JSLocale>());

  // 18. If collation is not undefined, then
  if (is_collation_defined.FromJust()) {
    // a. If collation does not match the (3*8alphanum) *("-" (3*8alphanum))
    // sequence, throw a RangeError exception.
    builder.setUnicodeKeywordValue("co", collation.c_str(), status);
    if (U_FAILURE(status) || !is38AlphanumList(collation)) {
      THROW_NEW_ERROR(
          isolate,
          NewRangeError(MessageTemplate::kInvalidValueFor,
                        factory->NewStringFromAsciiChecked(collation.c_str()),
                        factory->collation_string()),
          JSLocale);
    }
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
  Maybe<bool> is_numbering_system_defined = GetStringOption(
      isolate, options, "numberingSystem", kMethod, &numbering_system);
  MAYBE_RETURN(is_numbering_system_defined, Handle<JSLocale>());

  // 28. If numberingSystem is not undefined, then
  if (is_numbering_system_defined.FromJust()) {
    // a. If numberingSystem does not match the  (3*8alphanum) *("-"
    // (3*8alphanum)) sequence, throw a RangeError exception.
    builder.setUnicodeKeywordValue("nu", numbering_system.c_str(), status);
    if (U_FAILURE(status) || !is38AlphanumList(numbering_system)) {
      THROW_NEW_ERROR(isolate,
                      NewRangeError(MessageTemplate::kInvalidValueFor,
                                    factory->NewStringFromAsciiChecked(
                                        numbering_system.c_str()),
                                    factory->numberingSystem_string()),
                      JSLocale);
    }
  }

  // 29. Set opt.[[nu]] to numberingSystem.

  // 30. Let r be ! ApplyUnicodeExtensionToTag(tag, opt, relevantExtensionKeys).
  {  // ApplyUnicodeExtensionToTag
    Intl::HourCycle hour_cycle = maybe_hour_cycle.FromJust();
    if (hour_cycle != Intl::HourCycle::kUndefined) {
      builder.setUnicodeKeywordValue("hc", HourCycleCString(hour_cycle),
                                     status);
      if (U_FAILURE(status)) {
        THROW_NEW_ERROR(isolate,
                        NewRangeError(MessageTemplate::kInvalidValueFor,
                                      factory->NewStringFromAsciiChecked(
                                          HourCycleCString(hour_cycle)),
                                      factory->hourCycle_string()),
                        JSLocale);
      }
    }
    Intl::CaseFirst case_first = maybe_case_first.FromJust();
    if (case_first != Intl::CaseFirst::kUndefined) {
      builder.setUnicodeKeywordValue("kf", CaseFirstCString(case_first),
                                     status);
      if (U_FAILURE(status)) {
        THROW_NEW_ERROR(isolate,
                        NewRangeError(MessageTemplate::kInvalidValueFor,
                                      factory->NewStringFromAsciiChecked(
                                          CaseFirstCString(case_first)),
                                      factory->caseFirst_string()),
                        JSLocale);
      }
    }
    if (maybe_numeric.FromJust()) {
      builder.setUnicodeKeywordValue("kn", numeric ? "true" : "false", status);
      if (U_FAILURE(status)) {
        THROW_NEW_ERROR(isolate,
                        NewRangeError(MessageTemplate::kInvalidValueFor,
                                      factory->NewStringFromAsciiChecked(
                                          numeric ? "true" : "false"),
                                      factory->numeric_string()),
                        JSLocale);
      }
    }
  }

  icu::Locale locale = builder.build(status);
  if (U_FAILURE(status) || locale.isBogus()) {
    THROW_NEW_ERROR(isolate,
                    NewRangeError(MessageTemplate::kLocaleBadParameters),
                    JSLocale);
  }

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

Handle<Object> JSLocale::Language(Isolate* isolate, Handle<JSLocale> locale) {
  Factory* factory = isolate->factory();
  const char* language = locale->icu_locale()->raw()->getLanguage();
  if (language == nullptr || *language == '\0') {
    return factory->undefined_value();
  }
  return factory->NewStringFromAsciiChecked(language);
}

Handle<Object> JSLocale::Script(Isolate* isolate, Handle<JSLocale> locale) {
  Factory* factory = isolate->factory();
  const char* script = locale->icu_locale()->raw()->getScript();
  if (script == nullptr || *script == '\0') {
    return factory->undefined_value();
  }
  return factory->NewStringFromAsciiChecked(script);
}

Handle<Object> JSLocale::Region(Isolate* isolate, Handle<JSLocale> locale) {
  Factory* factory = isolate->factory();
  const char* region = locale->icu_locale()->raw()->getCountry();
  if (region == nullptr || *region == '\0') {
    return factory->undefined_value();
  }
  return factory->NewStringFromAsciiChecked(region);
}

Handle<String> JSLocale::BaseName(Isolate* isolate, Handle<JSLocale> locale) {
  return isolate->factory()->NewStringFromAsciiChecked(
      LocaleGetBaseName(*(locale->icu_locale()->raw())).c_str());
}

Handle<Object> JSLocale::Calendar(Isolate* isolate, Handle<JSLocale> locale) {
  return UnicodeKeywordValue(isolate, locale, "ca");
}

Handle<Object> JSLocale::CaseFirst(Isolate* isolate, Handle<JSLocale> locale) {
  return UnicodeKeywordValue(isolate, locale, "kf");
}

Handle<Object> JSLocale::Collation(Isolate* isolate, Handle<JSLocale> locale) {
  return UnicodeKeywordValue(isolate, locale, "co");
}

Handle<Object> JSLocale::HourCycle(Isolate* isolate, Handle<JSLocale> locale) {
  return UnicodeKeywordValue(isolate, locale, "hc");
}

Handle<Object> JSLocale::Numeric(Isolate* isolate, Handle<JSLocale> locale) {
  Factory* factory = isolate->factory();
  std::string numeric =
      LocaleGetUnicodeKeywordValue(*(locale->icu_locale()->raw()), "kn");
  return (numeric == "true") ? factory->true_value() : factory->false_value();
}

Handle<Object> JSLocale::NumberingSystem(Isolate* isolate,
                                         Handle<JSLocale> locale) {
  return UnicodeKeywordValue(isolate, locale, "nu");
}

Handle<String> JSLocale::ToString(Isolate* isolate, Handle<JSLocale> locale) {
  return isolate->factory()->NewStringFromAsciiChecked(
      LocaleToString(*(locale->icu_locale()->raw())).c_str());
}

namespace {

Handle<String> MorphLocale(Isolate* isolate, String language_tag,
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

Handle<String> JSLocale::Maximize(Isolate* isolate, String locale) {
  return MorphLocale(isolate, locale, uloc_addLikelySubtags);
}

Handle<String> JSLocale::Minimize(Isolate* isolate, String locale) {
  return MorphLocale(isolate, locale, uloc_minimizeSubtags);
}

}  // namespace internal
}  // namespace v8
