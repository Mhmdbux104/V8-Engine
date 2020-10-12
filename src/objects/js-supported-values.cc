// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_INTL_SUPPORT
#error Internationalization is expected to be enabled.
#endif  // V8_INTL_SUPPORT

#include "src/objects/js-supported-values.h"

#include "src/objects/js-supported-values-inl.h"

namespace v8 {
namespace internal {

/*
namespace {

std::string CanonicalizeCalendar(const std::string& calendar) {
  // Maps ICU calendar names to LDML/BCP47 types for key 'ca'.
  // See typeMap section in third_party/icu/source/data/misc/keyTypeData.txt
  // and
  // http://www.unicode.org/repos/cldr/tags/latest/common/bcp47/calendar.xml
  if (calendar == "gregorian") return "gregory";
  if (calendar == "ethiopic-amete-alem") return "ethioaa";
  return calendar;
}

// #sec-availablecalendars
std::vector<std::string> AvailableCalendars() {
  std::vector<std::string> available;
  UErrorCode status = U_ZERO_ERROR;
  UEnumeration* ids =
      ucal_getKeywordValuesForLocale("calendar", "", false, &status);
  int32_t n, count = uenum_count(ids, &status);

  for (n = 0; U_SUCCESS(status) && (n < count); ++n) {
    int32_t len;
    const char* next = uenum_next(ids, &len, &status);
    if (U_SUCCESS(status)) {
      std::string canonicalized = CanonicalizeCalendar(next);
      printf("%s\n", canonicalized.c_str());
      available.push_back(canonicalized);
    }
  }

  uenum_close(ids);
  return available;
}

// #sec-availablecollations
std::vector<std::string> AvailableCollations() {
  std::vector<std::string> available;
  UErrorCode status = U_ZERO_ERROR;
  UEnumeration* ids =
      ucol_getKeywordValues("collation", &status);
  int32_t n, count = uenum_count(ids, &status);

  for (n = 0; U_SUCCESS(status) && (n < count); ++n) {
    int32_t len;
    const char* next = uenum_next(ids, &len, &status);
    if (U_SUCCESS(status)) {
      printf("%s\n", next);
      available.push_back(next);
    }
  }

  uenum_close(ids);
  return available;
}

// #sec-availablecurrencies
std::vector<std::string> AvailableCurrencies() {
  std::vector<std::string> available;
  UErrorCode status = U_ZERO_ERROR;
  UEnumeration* ids =
      ucurr_openISOCurrencies(UCURR_COMMON | UCURR_NON_DEPRECATED, &status);
  int32_t n, count = uenum_count(ids, &status);

  for (n = 0; U_SUCCESS(status) && (n < count); ++n) {
    int32_t len;
    const char* next = uenum_next(ids, &len, &status);
    if (U_SUCCESS(status)) {
      printf("%s\n", next);
      available.push_back(next);
    }
  }

  uenum_close(ids);
  return available;
}

// #sec-availablenumberingsystems
std::vector<std::string> AvailableNumberingSystems() {
  std::vector<std::string> available;
    UErrorCode status = U_ZERO_ERROR;
  std::unique_ptr<icu::StringEnumeration> enumeration(
      icu::NumberingSystem::getAvailableNames(status));
  if (U_FAILURE(status)) {
    return available;
  }
  int32_t length;
  for (const char* item = enumeration->next(&length, status);
       U_SUCCESS(status) && item != nullptr;
       item = enumeration->next(&length, status)) {
    std::unique_ptr<icu::NumberingSystem> numbering_system(
        icu::NumberingSystem::createInstanceByName(item, status));
    // Filter out those cannot be created.
    if (U_FAILURE(status)) {
      status = U_ZERO_ERROR;
      continue;
    }
    // Skip algorithmic one since chrome filter out the resource.
    if (numbering_system->isAlgorithmic()) {
      continue;
    }
    printf("%s\n", item);
    available.push_back(item);
  }
  return available;
}

// #sec-availabletimezones
std::vector<std::string> AvailableTimeZones(std::string region) {
  printf("region: %s\n", region.c_str());
  std::vector<std::string> available;
  UErrorCode status = U_ZERO_ERROR;
  std::unique_ptr<icu::StringEnumeration> enumeration(
      region.empty() ?
      icu::TimeZone::createEnumeration() :
      icu::TimeZone::createTimeZoneIDEnumeration(
          UCAL_ZONE_TYPE_CANONICAL_LOCATION,
          region.c_str(),
          nullptr, status));
  int32_t length;
  for (const char* item = enumeration->next(&length, status);
       U_SUCCESS(status) && item != nullptr;
       item = enumeration->next(&length, status)) {
    printf("%s\n", item);
    available.push_back(item);
  }
  return available;
}

// #sec-availableunits
std::vector<std::string> AvailableUnits() {
  return std::vector<std::string>(
      {"acre",       "bit",        "byte",
       "celsius",    "centimeter", "day",
       "degree",     "fahrenheit", "fluid-ounce",
       "foot",       "gallon",     "gigabit",
       "gigabyte",   "gram",       "hectare",
       "hour",       "inch",       "kilobit",
       "kilobyte",   "kilogram",   "kilometer",
       "liter",      "megabit",    "megabyte",
       "meter",      "mile",       "mile-scandinavian",
       "millimeter", "milliliter", "millisecond",
       "minute",     "month",      "ounce",
       "percent",    "petabyte",   "pound",
       "second",     "stone",      "terabit",
       "terabyte",   "week",       "yard",
       "year"});
}

}  // namespace

*/

MaybeHandle<JSSupportedValues> JSSupportedValues::Iterator(
    Isolate* isolate, Handle<JSSupportedValues> values) {
  printf("JSSupportedValues::Iterator %d\n", values->key());
  return values;
}

MaybeHandle<JSSupportedValues> JSSupportedValues::Create(Isolate* isolate,
                                                         Key key) {
  // 1. Let internalSlotsList be « [[List]] ».
  // 2. Let values be ! OrdinaryObjectCreate(%SupportedValues.prototype%,
  // internalSlotsList).
  Handle<Map> map(isolate->native_context()->intl_supported_values_map(),
                  isolate);
  Handle<JSObject> result = isolate->factory()->NewJSObjectFromMap(map);

  Handle<JSSupportedValues> values = Handle<JSSupportedValues>::cast(result);
  values->set_flags(0);

  // 3. Set values.[[List]] to list.
  values->set_key(key);

  // 4.Return values.
  return values;
}

Maybe<JSSupportedValues::Key> JSSupportedValues::ConvertKey(
    const std::string& key) {
  if (key == "calendar") return Just(JSSupportedValues::Key::kCalendar);
  if (key == "collation") return Just(JSSupportedValues::Key::kCollation);
  if (key == "currency") return Just(JSSupportedValues::Key::kCurrency);
  if (key == "numberingSystem")
    return Just(JSSupportedValues::Key::kNumberingSystem);
  if (key == "timeZone") return Just(JSSupportedValues::Key::kTimeZone);
  return Nothing<Key>();
}

Handle<String> JSSupportedValues::KeyAsString(Isolate* isolate) const {
  Factory* factory = isolate->factory();
  switch (key()) {
    case Key::kCalendar:
      return factory->calendar_string();
    case Key::kCollation:
      return factory->collation_string();
    case Key::kCurrency:
      return factory->currency_string();
    case Key::kNumberingSystem:
      return factory->numberingSystem_string();
    case Key::kTimeZone:
      return factory->timeZone_string();
    case Key::kUnit:
      return factory->unit_string();
  }
  UNREACHABLE();
}
}  // namespace internal
}  // namespace v8
