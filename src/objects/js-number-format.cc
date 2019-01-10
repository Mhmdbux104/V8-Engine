// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_INTL_SUPPORT
#error Internationalization is expected to be enabled.
#endif  // V8_INTL_SUPPORT

#include "src/objects/js-number-format.h"

#include <set>
#include <string>

#include "src/isolate.h"
#include "src/objects-inl.h"
#include "src/objects/intl-objects.h"
#include "src/objects/js-number-format-inl.h"
#include "unicode/currunit.h"
#include "unicode/decimfmt.h"
#include "unicode/locid.h"
#include "unicode/nounit.h"
#include "unicode/numberformatter.h"
#include "unicode/numfmt.h"
#include "unicode/ucurr.h"
#include "unicode/uloc.h"
#include "unicode/unumberformatter.h"

namespace v8 {
namespace internal {

namespace {

UNumberUnitWidth ToUNumberUnitWidth(
    JSNumberFormat::CurrencyDisplay currency_display) {
  switch (currency_display) {
    case JSNumberFormat::CurrencyDisplay::SYMBOL:
      return UNumberUnitWidth::UNUM_UNIT_WIDTH_SHORT;
    case JSNumberFormat::CurrencyDisplay::CODE:
      return UNumberUnitWidth::UNUM_UNIT_WIDTH_ISO_CODE;
    case JSNumberFormat::CurrencyDisplay::NAME:
      return UNumberUnitWidth::UNUM_UNIT_WIDTH_FULL_NAME;
    case JSNumberFormat::CurrencyDisplay::NARROW_SYMBOL:
      return UNumberUnitWidth::UNUM_UNIT_WIDTH_NARROW;
    case JSNumberFormat::CurrencyDisplay::COUNT:
      UNREACHABLE();
  }
}

UNumberUnitWidth ToUNumberUnitWidth(JSNumberFormat::UnitDisplay unit_display) {
  switch (unit_display) {
    case JSNumberFormat::UnitDisplay::SHORT:
      return UNumberUnitWidth::UNUM_UNIT_WIDTH_SHORT;
    case JSNumberFormat::UnitDisplay::LONG:
      return UNumberUnitWidth::UNUM_UNIT_WIDTH_FULL_NAME;
    case JSNumberFormat::UnitDisplay::NARROW:
      return UNumberUnitWidth::UNUM_UNIT_WIDTH_NARROW;
    case JSNumberFormat::UnitDisplay::COUNT:
      UNREACHABLE();
  }
}

UNumberSignDisplay ToUNumberSignDisplay(
    JSNumberFormat::SignDisplay sign_display,
    JSNumberFormat::CurrencySign currency_sign) {
  switch (sign_display) {
    case JSNumberFormat::SignDisplay::AUTO:
      if (currency_sign == JSNumberFormat::CurrencySign::ACCOUNTING) {
        return UNumberSignDisplay::UNUM_SIGN_ACCOUNTING;
      }
      CHECK(currency_sign == JSNumberFormat::CurrencySign::STANDARD);
      return UNumberSignDisplay::UNUM_SIGN_AUTO;
    case JSNumberFormat::SignDisplay::NEVER:
      return UNumberSignDisplay::UNUM_SIGN_NEVER;
    case JSNumberFormat::SignDisplay::ALWAYS:
      if (currency_sign == JSNumberFormat::CurrencySign::ACCOUNTING) {
        return UNumberSignDisplay::UNUM_SIGN_ACCOUNTING_ALWAYS;
      }
      CHECK(currency_sign == JSNumberFormat::CurrencySign::STANDARD);
      return UNumberSignDisplay::UNUM_SIGN_ALWAYS;
    case JSNumberFormat::SignDisplay::EXCEPT_ZERO:
      if (currency_sign == JSNumberFormat::CurrencySign::ACCOUNTING) {
        return UNumberSignDisplay::UNUM_SIGN_ACCOUNTING_EXCEPT_ZERO;
      }
      CHECK(currency_sign == JSNumberFormat::CurrencySign::STANDARD);
      return UNumberSignDisplay::UNUM_SIGN_EXCEPT_ZERO;
    case JSNumberFormat::SignDisplay::COUNT:
      UNREACHABLE();
  }
}

icu::number::Notation ToICUNotation(
    JSNumberFormat::Notation notation,
    JSNumberFormat::CompactDisplay compact_display) {
  switch (notation) {
    case JSNumberFormat::Notation::STANDARD:
      return icu::number::Notation::simple();
    case JSNumberFormat::Notation::SCIENTIFIC:
      return icu::number::Notation::scientific();
    case JSNumberFormat::Notation::ENGINEERING:
      return icu::number::Notation::engineering();
    case JSNumberFormat::Notation::COMPACT:
      if (compact_display == JSNumberFormat::CompactDisplay::SHORT) {
        return icu::number::Notation::compactShort();
      }
      CHECK(compact_display == JSNumberFormat::CompactDisplay::LONG);
      return icu::number::Notation::compactLong();
    case JSNumberFormat::Notation::COUNT:
      UNREACHABLE();
  }
}

const std::vector<icu::MeasureUnit>* GetUnitList(Isolate* isolate) {
  const std::vector<icu::MeasureUnit>* list = isolate->get_icu_units();
  if (list != nullptr) return list;

  int32_t max = 0;
  int32_t total = 0;
  UErrorCode status = U_ZERO_ERROR;
  std::unique_ptr<icu::StringEnumeration> all_types(
      icu::MeasureUnit::getAvailableTypes(status));
  CHECK(U_SUCCESS(status));
  while (const char* type = all_types->next(nullptr, status)) {
    CHECK(U_SUCCESS(status));
    // skip "currency" or "none" type
    if (strcmp(type, "currency") == 0) continue;
    if (strcmp(type, "none") == 0) continue;
    int32_t len = icu::MeasureUnit::getAvailable(type, nullptr, 0, status);
    status = U_ZERO_ERROR;
    if (max < len) max = len;
    total += len;
  }
  std::unique_ptr<icu::MeasureUnit[]> all_units(new icu::MeasureUnit[max]);
  all_types.reset(icu::MeasureUnit::getAvailableTypes(status));
  CHECK(U_SUCCESS(status));
  std::vector<icu::MeasureUnit>* new_list = new std::vector<icu::MeasureUnit>();
  new_list->reserve(total);
  while (const char* type = all_types->next(nullptr, status)) {
    CHECK(U_SUCCESS(status));
    // skip "currency" or "none" type
    if (strcmp(type, "currency") == 0) continue;
    if (strcmp(type, "none") == 0) continue;
    int32_t len =
        icu::MeasureUnit::getAvailable(type, all_units.get(), max, status);
    CHECK(U_SUCCESS(status));
    new_list->insert(new_list->end(), &all_units.get()[0],
                     &all_units.get()[len]);
  }
  std::sort(new_list->begin(), new_list->end(),
            [](icu::MeasureUnit a, icu::MeasureUnit b) {
              return strcmp(a.getSubtype(), b.getSubtype()) < 0;
            });

  isolate->set_icu_units(new_list);
  return new_list;
}

const char* index_to_unit(Isolate* isolate, size_t index) {
  const std::vector<icu::MeasureUnit>* unit_list = GetUnitList(isolate);
  CHECK(index > 0 && index <= unit_list->size());
  return unit_list->at(index - 1).getSubtype();
}

struct UnitWithIndex {
  size_t index;
  icu::MeasureUnit unit;
};

struct UnitPair {
  UnitWithIndex numerator;
  UnitWithIndex denominator;
};

Maybe<UnitWithIndex> IsSanctionedUnitIdentifier(Isolate* isolate,
                                                const std::string& unit) {
  const std::vector<icu::MeasureUnit>* unit_list = GetUnitList(isolate);
  UErrorCode status = U_ZERO_ERROR;
  CHECK(U_SUCCESS(status));
  std::vector<const icu::MeasureUnit>::iterator it = std::find_if(
      unit_list->begin(), unit_list->end(), [=](icu::MeasureUnit candidate) {
        return unit == candidate.getSubtype();
      });
  if (it == unit_list->end()) return Nothing<UnitWithIndex>();
  // +1 here because we reserve 0 for undefined.
  size_t index = std::distance(unit_list->begin(), it) + 1;
  return Just<UnitWithIndex>({index, *it});
}

Maybe<UnitPair> IsWellFormedUnitIdentifier(Isolate* isolate,
                                           const std::string& unit) {
  // 1. If the result of IsSanctionedUnitIdentifier(unitIdentifier) is true,
  // then
  Maybe<UnitWithIndex> maybe_numerator =
      IsSanctionedUnitIdentifier(isolate, unit);
  if (maybe_numerator.IsJust()) {
    // a. Return true.
    return Just<UnitPair>(
        {maybe_numerator.FromJust(), {0, icu::NoUnit::base()}});
  }
  // 2. If the substring "-per-" does not occur exactly once in unitIdentifier,
  // then
  size_t first_per = unit.find("-per-");
  if (first_per == std::string::npos ||
      unit.find("-per-", first_per + 5) != std::string::npos) {
    // a. Return false.
    return Nothing<UnitPair>();
  }
  // 3. Let numerator be the substring of unitIdentifier from the beginning to
  // just before "-per-".
  std::string numerator = unit.substr(0, first_per);

  // 4. If the result of IsSanctionedUnitIdentifier(numerator) is false, then
  maybe_numerator = IsSanctionedUnitIdentifier(isolate, numerator);
  if (maybe_numerator.IsNothing()) {
    // a. Return false.
    return Nothing<UnitPair>();
  }
  // 5. Let denominator be the substring of unitIdentifier from just after
  // "-per-" to the end.
  std::string denominator = unit.substr(first_per + 5);

  // 6. If the result of IsSanctionedUnitIdentifier(denominator) is false, then
  Maybe<UnitWithIndex> maybe_denominator =
      IsSanctionedUnitIdentifier(isolate, denominator);
  if (maybe_denominator.IsNothing()) {
    // a. Return false.
    return Nothing<UnitPair>();
  }
  // 7. Return true.
  return Just<UnitPair>(
      {maybe_numerator.FromJust(), maybe_denominator.FromJust()});
}

}  // namespace

namespace {
// ecma-402/#sec-currencydigits
// The currency is expected to an all upper case string value.
int CurrencyDigits(const icu::UnicodeString& currency) {
  UErrorCode status = U_ZERO_ERROR;
  uint32_t fraction_digits = ucurr_getDefaultFractionDigits(
      reinterpret_cast<const UChar*>(currency.getBuffer()), &status);
  // For missing currency codes, default to the most common, 2
  return U_SUCCESS(status) ? fraction_digits : 2;
}

bool IsAToZ(char ch) { return IsInRange(AsciiAlphaToLower(ch), 'a', 'z'); }

// ecma402/#sec-iswellformedcurrencycode
bool IsWellFormedCurrencyCode(const std::string& currency) {
  // Verifies that the input is a well-formed ISO 4217 currency code.
  // ecma402/#sec-currency-codes
  // 2. If the number of elements in normalized is not 3, return false.
  if (currency.length() != 3) return false;
  // 1. Let normalized be the result of mapping currency to upper case as
  //   described in 6.1.
  //
  // 3. If normalized contains any character that is not in
  // the range "A" to "Z" (U+0041 to U+005A), return false.
  //
  // 4. Return true.
  // Don't uppercase to test. It could convert invalid code into a valid one.
  // For example \u00DFP (Eszett+P) becomes SSP.
  return (IsAToZ(currency[0]) && IsAToZ(currency[1]) && IsAToZ(currency[2]));
}

}  // anonymous namespace

// static
// ecma402 #sec-intl.numberformat.prototype.resolvedoptions
Handle<JSObject> JSNumberFormat::ResolvedOptions(
    Isolate* isolate, Handle<JSNumberFormat> number_format_holder) {
  Factory* factory = isolate->factory();

  // 4. Let options be ! ObjectCreate(%ObjectPrototype%).
  Handle<JSObject> options = factory->NewJSObject(isolate->object_function());

  Handle<String> locale =
      Handle<String>(number_format_holder->locale(), isolate);

  std::unique_ptr<char[]> locale_str = locale->ToCString();
  icu::Locale icu_locale = Intl::CreateICULocale(locale_str.get());

  std::string numbering_system = Intl::GetNumberingSystem(icu_locale);

  // 5. For each row of Table 4, except the header row, in table order, do
  // Table 4: Resolved Options of NumberFormat Instances
  //  Internal Slot                    Property
  //    [[Locale]]                      "locale"
  //    [[NumberingSystem]]             "numberingSystem"
  //    [[Style]]                       "style"
  //    [[Currency]]                    "currency"
  //    [[CurrencyDisplay]]             "currencyDisplay"
  //    [[MinimumIntegerDigits]]        "minimumIntegerDigits"
  //    [[MinimumFractionDigits]]       "minimumFractionDigits"
  //    [[MaximumFractionDigits]]       "maximumFractionDigits"
  //    [[MinimumSignificantDigits]]    "minimumSignificantDigits"
  //    [[MaximumSignificantDigits]]    "maximumSignificantDigits"
  //    [[UseGrouping]]                 "useGrouping"
  CHECK(JSReceiver::CreateDataProperty(
            isolate, options, factory->locale_string(), locale, kDontThrow)
            .FromJust());
  if (!numbering_system.empty()) {
    CHECK(JSReceiver::CreateDataProperty(
              isolate, options, factory->numberingSystem_string(),
              factory->NewStringFromAsciiChecked(numbering_system.c_str()),
              kDontThrow)
              .FromJust());
  }
  CHECK(JSReceiver::CreateDataProperty(
            isolate, options, factory->style_string(),
            number_format_holder->StyleAsString(), kDontThrow)
            .FromJust());
  if (number_format_holder->style() == Style::CURRENCY) {
    CHECK(JSReceiver::CreateDataProperty(
              isolate, options, factory->currency_string(),
              factory->NewStringFromAsciiChecked(
                  number_format_holder->currency().c_str()),
              kDontThrow)
              .FromJust());

    CHECK(JSReceiver::CreateDataProperty(
              isolate, options, factory->currencyDisplay_string(),
              number_format_holder->CurrencyDisplayAsString(), kDontThrow)
              .FromJust());
    if (FLAG_harmony_intl_numberformat_unified) {
      CHECK(JSReceiver::CreateDataProperty(
                isolate, options, factory->currencySign_string(),
                number_format_holder->CurrencySignAsString(), kDontThrow)
                .FromJust());
    }
  }

  if (FLAG_harmony_intl_numberformat_unified) {
    if (number_format_holder->unit_index() > 0) {
      CHECK(JSReceiver::CreateDataProperty(
                isolate, options, factory->unit_string(),
                number_format_holder->unit(isolate), kDontThrow)
                .FromJust());
    }
    if (number_format_holder->style() == Style::UNIT ||
        number_format_holder->style() == Style::PERCENT) {
      CHECK(JSReceiver::CreateDataProperty(
                isolate, options, factory->unitDisplay_string(),
                number_format_holder->UnitDisplayAsString(), kDontThrow)
                .FromJust());
    }
  }

  CHECK(JSReceiver::CreateDataProperty(
            isolate, options, factory->minimumIntegerDigits_string(),
            factory->NewNumberFromInt(
                number_format_holder->minimum_integer_digits()),
            kDontThrow)
            .FromJust());
  CHECK(JSReceiver::CreateDataProperty(
            isolate, options, factory->minimumFractionDigits_string(),
            factory->NewNumberFromInt(
                number_format_holder->minimum_fraction_digits()),
            kDontThrow)
            .FromJust());
  CHECK(JSReceiver::CreateDataProperty(
            isolate, options, factory->maximumFractionDigits_string(),
            factory->NewNumberFromInt(
                number_format_holder->maximum_fraction_digits()),
            kDontThrow)
            .FromJust());
  if (number_format_holder->minimum_significant_digits() > 0) {
    CHECK(JSReceiver::CreateDataProperty(
              isolate, options, factory->minimumSignificantDigits_string(),
              factory->NewNumberFromInt(
                  number_format_holder->minimum_significant_digits()),
              kDontThrow)
              .FromJust());
    CHECK(JSReceiver::CreateDataProperty(
              isolate, options, factory->maximumSignificantDigits_string(),
              factory->NewNumberFromInt(
                  number_format_holder->maximum_significant_digits()),
              kDontThrow)
              .FromJust());
  }

  CHECK(JSReceiver::CreateDataProperty(
            isolate, options, factory->useGrouping_string(),
            factory->ToBoolean(number_format_holder->use_grouping()),
            kDontThrow)
            .FromJust());
  if (FLAG_harmony_intl_numberformat_unified) {
    CHECK(JSReceiver::CreateDataProperty(
              isolate, options, factory->notation_string(),
              number_format_holder->NotationAsString(), kDontThrow)
              .FromJust());
    CHECK(JSReceiver::CreateDataProperty(
              isolate, options, factory->compactDisplay_string(),
              number_format_holder->CompactDisplayAsString(), kDontThrow)
              .FromJust());
    CHECK(JSReceiver::CreateDataProperty(
              isolate, options, factory->signDisplay_string(),
              number_format_holder->SignDisplayAsString(), kDontThrow)
              .FromJust());
  }
  return options;
}

// ecma402/#sec-unwrapnumberformat
MaybeHandle<JSNumberFormat> JSNumberFormat::UnwrapNumberFormat(
    Isolate* isolate, Handle<JSReceiver> format_holder) {
  // old code copy from NumberFormat::Unwrap that has no spec comment and
  // compiled but fail unit tests.
  Handle<Context> native_context =
      Handle<Context>(isolate->context()->native_context(), isolate);
  Handle<JSFunction> constructor = Handle<JSFunction>(
      JSFunction::cast(native_context->intl_number_format_function()), isolate);
  Handle<Object> object;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, object,
      Intl::LegacyUnwrapReceiver(isolate, format_holder, constructor,
                                 format_holder->IsJSNumberFormat()),
      JSNumberFormat);
  // 4. If ... or nf does not have an [[InitializedNumberFormat]] internal slot,
  // then
  if (!object->IsJSNumberFormat()) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR(isolate,
                    NewTypeError(MessageTemplate::kIncompatibleMethodReceiver,
                                 isolate->factory()->NewStringFromAsciiChecked(
                                     "UnwrapNumberFormat")),
                    JSNumberFormat);
  }
  // 5. Return nf.
  return Handle<JSNumberFormat>::cast(object);
}

// static
MaybeHandle<JSNumberFormat> JSNumberFormat::Initialize(
    Isolate* isolate, Handle<JSNumberFormat> number_format,
    Handle<Object> locales, Handle<Object> options_obj) {
  // set the flags to 0 ASAP.
  number_format->set_flags1(0);
  number_format->set_flags2(0);
  Factory* factory = isolate->factory();

  // 1. Let requestedLocales be ? CanonicalizeLocaleList(locales).
  Maybe<std::vector<std::string>> maybe_requested_locales =
      Intl::CanonicalizeLocaleList(isolate, locales);
  MAYBE_RETURN(maybe_requested_locales, Handle<JSNumberFormat>());
  std::vector<std::string> requested_locales =
      maybe_requested_locales.FromJust();

  // 2. If options is undefined, then
  if (options_obj->IsUndefined(isolate)) {
    // 2. a. Let options be ObjectCreate(null).
    options_obj = isolate->factory()->NewJSObjectWithNullProto();
  } else {
    // 3. Else
    // 3. a. Let options be ? ToObject(options).
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, options_obj,
        Object::ToObject(isolate, options_obj, "Intl.NumberFormat"),
        JSNumberFormat);
  }

  // At this point, options_obj can either be a JSObject or a JSProxy only.
  Handle<JSReceiver> options = Handle<JSReceiver>::cast(options_obj);

  // 4. Let opt be a new Record.
  // 5. Let matcher be ? GetOption(options, "localeMatcher", "string", «
  // "lookup", "best fit" », "best fit").
  // 6. Set opt.[[localeMatcher]] to matcher.
  Maybe<Intl::MatcherOption> maybe_locale_matcher =
      Intl::GetLocaleMatcher(isolate, options, "Intl.NumberFormat");
  MAYBE_RETURN(maybe_locale_matcher, MaybeHandle<JSNumberFormat>());
  Intl::MatcherOption matcher = maybe_locale_matcher.FromJust();

  // 7. Let localeData be %NumberFormat%.[[LocaleData]].
  // 8. Let r be ResolveLocale(%NumberFormat%.[[AvailableLocales]],
  // requestedLocales, opt,  %NumberFormat%.[[RelevantExtensionKeys]],
  // localeData).
  std::set<std::string> relevant_extension_keys{"nu"};
  Intl::ResolvedLocale r =
      Intl::ResolveLocale(isolate, JSNumberFormat::GetAvailableLocales(),
                          requested_locales, matcher, relevant_extension_keys);

  // 9. Set numberFormat.[[Locale]] to r.[[locale]].
  Handle<String> locale_str =
      isolate->factory()->NewStringFromAsciiChecked(r.locale.c_str());
  number_format->set_locale(*locale_str);

  // 11. Let dataLocale be r.[[dataLocale]].

  icu::number::LocalizedNumberFormatter icu_number_formatter =
      icu::number::NumberFormatter::withLocale(r.icu_locale)
          .roundingMode(UNUM_ROUND_HALFUP);

  // 12. Let style be ? GetOption(options, "style", "string",  « "decimal",
  // "percent", "currency" », "decimal").
  const char* service = "Intl.NumberFormat";

  std::vector<const char*> style_str_values({"decimal", "percent", "currency"});
  std::vector<Style> style_enum_values(
      {Style::DECIMAL, Style::PERCENT, Style::CURRENCY});
  if (FLAG_harmony_intl_numberformat_unified) {
    style_str_values.push_back("unit");
    style_enum_values.push_back(Style::UNIT);
  }
  Maybe<Style> maybe_style = Intl::GetStringOption<Style>(
      isolate, options, "style", service, style_str_values, style_enum_values,
      Style::DECIMAL);
  MAYBE_RETURN(maybe_style, MaybeHandle<JSNumberFormat>());
  Style style = maybe_style.FromJust();

  // 13. Set numberFormat.[[Style]] to style.
  number_format->set_style(style);

  // 14. Let currency be ? GetOption(options, "currency", "string", undefined,
  // undefined).
  std::unique_ptr<char[]> currency_cstr;
  const std::vector<const char*> empty_values = {};
  Maybe<bool> found_currency = Intl::GetStringOption(
      isolate, options, "currency", empty_values, service, &currency_cstr);
  MAYBE_RETURN(found_currency, MaybeHandle<JSNumberFormat>());

  std::string currency;
  // 15. If currency is not undefined, then
  if (found_currency.FromJust()) {
    DCHECK_NOT_NULL(currency_cstr.get());
    currency = currency_cstr.get();
    // 15. a. If the result of IsWellFormedCurrencyCode(currency) is false,
    // throw a RangeError exception.
    if (!IsWellFormedCurrencyCode(currency)) {
      THROW_NEW_ERROR(
          isolate,
          NewRangeError(MessageTemplate::kInvalidCurrencyCode,
                        factory->NewStringFromAsciiChecked(currency.c_str())),
          JSNumberFormat);
    }
  }

  // 16. If style is "currency" and currency is undefined, throw a TypeError
  // exception.
  if (style == Style::CURRENCY && !found_currency.FromJust()) {
    THROW_NEW_ERROR(isolate, NewTypeError(MessageTemplate::kCurrencyCode),
                    JSNumberFormat);
  }
  // 17. If style is "currency", then
  int c_digits = 0;
  icu::UnicodeString currency_ustr;
  if (style == Style::CURRENCY) {
    // a. Let currency be the result of converting currency to upper case as
    //    specified in 6.1
    std::transform(currency.begin(), currency.end(), currency.begin(), toupper);
    // c. Let cDigits be CurrencyDigits(currency).
    currency_ustr = currency.c_str();
    c_digits = CurrencyDigits(currency_ustr);
  }

  // 18. Let currencyDisplay be ? GetOption(options, "currencyDisplay",
  // "string", « "code",  "symbol", "name" », "symbol").
  std::vector<const char*> currency_display_str_values(
      {"code", "symbol", "name"});
  std::vector<CurrencyDisplay> currency_display_enum_values(
      {CurrencyDisplay::CODE, CurrencyDisplay::SYMBOL, CurrencyDisplay::NAME});
  if (FLAG_harmony_intl_numberformat_unified) {
    currency_display_str_values.push_back("narrow-symbol");
    currency_display_enum_values.push_back(CurrencyDisplay::NARROW_SYMBOL);
  }
  Maybe<CurrencyDisplay> maybe_currency_display =
      Intl::GetStringOption<CurrencyDisplay>(
          isolate, options, "currencyDisplay", service,
          currency_display_str_values, currency_display_enum_values,
          CurrencyDisplay::SYMBOL);
  MAYBE_RETURN(maybe_currency_display, MaybeHandle<JSNumberFormat>());
  CurrencyDisplay currency_display = maybe_currency_display.FromJust();

  CurrencySign currency_sign = CurrencySign::STANDARD;
  if (FLAG_harmony_intl_numberformat_unified) {
    // Let currencySign be ? GetOption(options, "currencySign", "string", «
    // "standard",  "accounting" », "standard").
    Maybe<CurrencySign> maybe_currency_sign =
        Intl::GetStringOption<CurrencySign>(
            isolate, options, "currencySign", service,
            {"standard", "accounting"},
            {CurrencySign::STANDARD, CurrencySign::ACCOUNTING},
            CurrencySign::STANDARD);
    MAYBE_RETURN(maybe_currency_sign, MaybeHandle<JSNumberFormat>());
    currency_sign = maybe_currency_sign.FromJust();

    // Let unit be ? GetOption(options, "unit", "string", undefined, undefined).
    std::unique_ptr<char[]> unit_cstr;
    Maybe<bool> found_unit = Intl::GetStringOption(
        isolate, options, "unit", empty_values, service, &unit_cstr);
    MAYBE_RETURN(found_unit, MaybeHandle<JSNumberFormat>());

    std::string unit;
    if (found_unit.FromJust()) {
      DCHECK_NOT_NULL(unit_cstr.get());
      unit = unit_cstr.get();
    }

    // Let unitDisplay be ? GetOption(options, "unitDisplay", "string", «
    // "short", "narrow", "long" »,  "short").
    Maybe<UnitDisplay> maybe_unit_display = Intl::GetStringOption<UnitDisplay>(
        isolate, options, "unitDisplay", service, {"short", "narrow", "long"},
        {UnitDisplay::SHORT, UnitDisplay::NARROW, UnitDisplay::LONG},
        UnitDisplay::SHORT);
    MAYBE_RETURN(maybe_unit_display, MaybeHandle<JSNumberFormat>());
    UnitDisplay unit_display = maybe_unit_display.FromJust();

    // If style is "percent", then
    if (style == Style::PERCENT) {
      // Let unit be "concentr-percent".
      unit = "percent";
    }
    // If style is "unit" or "percent", then
    if (style == Style::PERCENT || style == Style::UNIT) {
      // If unit is undefined, throw a TypeError exception.
      if (unit == "") {
        THROW_NEW_ERROR(
            isolate,
            NewTypeError(MessageTemplate::kInvalidUnit,
                         factory->NewStringFromStaticChars("Intl.NumberFormat"),
                         factory->NewStringFromStaticChars("")),
            JSNumberFormat);
      }

      // If the result of IsWellFormedUnitIdentifier(unit) is false, throw a
      // RangeError exception.
      Maybe<UnitPair> maybe_wellformed =
          IsWellFormedUnitIdentifier(isolate, unit);
      if (maybe_wellformed.IsNothing()) {
        THROW_NEW_ERROR(
            isolate,
            NewRangeError(
                MessageTemplate::kInvalidUnit,
                factory->NewStringFromStaticChars("Intl.NumberFormat"),
                factory->NewStringFromAsciiChecked(unit.c_str())),
            JSNumberFormat);
      }
      UnitPair unit_pair = maybe_wellformed.FromJust();

      // Set intlObj.[[Unit]] to unit.
      number_format->set_unit_index(unit_pair.numerator.index);
      number_format->set_per_unit_index(unit_pair.denominator.index);
      if (unit_pair.numerator.index > 0) {
        icu_number_formatter =
            icu_number_formatter.unit(unit_pair.numerator.unit);
      }
      if (unit_pair.denominator.index > 0) {
        icu_number_formatter =
            icu_number_formatter.perUnit(unit_pair.denominator.unit);
      }

      // Set intlObj.[[UnitDisplay]] to unitDisplay.
      number_format->set_unit_display(unit_display);
      // The default unitWidth is SHORT in ICU and that mapped from
      // Symbol so we can skip the setting for optimization.
      if (unit_display != UnitDisplay::SHORT) {
        icu_number_formatter =
            icu_number_formatter.unitWidth(ToUNumberUnitWidth(unit_display));
      }
    }
  }

  if (style == Style::PERCENT) {
    icu_number_formatter = icu_number_formatter.unit(icu::NoUnit::percent())
                               .scale(icu::number::Scale::powerOfTen(2));
  }

  UErrorCode status = U_ZERO_ERROR;
  if (style == Style::CURRENCY) {
    // 19. If style is "currency", set  numberFormat.[[CurrencyDisplay]] to
    // currencyDisplay.
    number_format->set_currency_display(currency_display);

    // 17.b. Set numberFormat.[[Currency]] to currency.
    if (!currency_ustr.isEmpty()) {
      Handle<String> currency_string;
      ASSIGN_RETURN_ON_EXCEPTION(isolate, currency_string,
                                 Intl::ToString(isolate, currency_ustr),
                                 JSNumberFormat);
      number_format->set_currency(currency_ustr);

      icu_number_formatter = icu_number_formatter.unit(
          icu::CurrencyUnit(currency_ustr.getBuffer(), status));
      CHECK(U_SUCCESS(status));
      // The default unitWidth is SHORT in ICU and that mapped from
      // Symbol so we can skip the setting for optimization.
      if (currency_display != CurrencyDisplay::SYMBOL) {
        icu_number_formatter = icu_number_formatter.unitWidth(
            ToUNumberUnitWidth(currency_display));
      }
      CHECK(U_SUCCESS(status));
    }
    if (FLAG_harmony_intl_numberformat_unified) {
      number_format->set_currency_sign(currency_sign);
    }
  }

  // 20. If style is "currency", then
  int mnfd_default, mxfd_default;
  if (style == Style::CURRENCY) {
    //  a. Let mnfdDefault be cDigits.
    //  b. Let mxfdDefault be cDigits.
    mnfd_default = c_digits;
    mxfd_default = c_digits;
  } else {
    // 21. Else,
    // a. Let mnfdDefault be 0.
    mnfd_default = 0;
    // b. If style is "percent", then
    if (style == Style::PERCENT) {
      // i. Let mxfdDefault be 0.
      mxfd_default = 0;
    } else {
      // c. Else,
      // i. Let mxfdDefault be 3.
      mxfd_default = 3;
    }
  }
  // 22. Perform ? SetNumberFormatDigitOptions(numberFormat, options,
  // mnfdDefault, mxfdDefault).
  Intl::NumberFormatDigitOptions digit_options;
  Maybe<bool> maybe_set_number_for_digit_options =
      Intl::SetNumberFormatDigitOptions(isolate, options, mnfd_default,
                                        mxfd_default, &digit_options);
  MAYBE_RETURN(maybe_set_number_for_digit_options, Handle<JSNumberFormat>());

  number_format->set_minimum_integer_digits(
      digit_options.minimum_integer_digits);
  number_format->set_minimum_fraction_digits(
      digit_options.minimum_fraction_digits);
  number_format->set_maximum_fraction_digits(
      digit_options.maximum_fraction_digits);
  icu::number::Precision precision = icu::number::Precision::minMaxFraction(
      digit_options.minimum_fraction_digits,
      digit_options.maximum_fraction_digits);
  if (digit_options.minimum_significant_digits > 0) {
    precision = precision.minMaxSignificantDigits(
        digit_options.minimum_significant_digits,
        digit_options.maximum_significant_digits);
    number_format->set_minimum_significant_digits(
        digit_options.minimum_significant_digits);
    number_format->set_maximum_significant_digits(
        digit_options.maximum_significant_digits);
  }
  icu_number_formatter = icu_number_formatter.precision(precision);
  if (digit_options.minimum_integer_digits > 1) {
    icu_number_formatter =
        icu_number_formatter.integerWidth(icu::number::IntegerWidth::zeroFillTo(
            digit_options.minimum_integer_digits));
  }

  if (FLAG_harmony_intl_numberformat_unified) {
    // Let notation be ? GetOption(options, "notation", "string", « "standard",
    // "scientific",  "engineering", "compact" », "standard").
    Maybe<Notation> maybe_notation = Intl::GetStringOption<Notation>(
        isolate, options, "notation", service,
        {"standard", "scientific", "engineering", "compact"},
        {Notation::STANDARD, Notation::SCIENTIFIC, Notation::ENGINEERING,
         Notation::COMPACT},
        Notation::STANDARD);
    MAYBE_RETURN(maybe_notation, MaybeHandle<JSNumberFormat>());
    Notation notation = maybe_notation.FromJust();

    // Set numberFormat.[[Notation]] to notation.
    number_format->set_notation(notation);

    // Let compactDisplay be ? GetOption(options, "compactDisplay", "string", «
    // "short", "long" »,  "short").
    Maybe<CompactDisplay> maybe_compact_display =
        Intl::GetStringOption<CompactDisplay>(
            isolate, options, "compactDisplay", service, {"short", "long"},
            {CompactDisplay::SHORT, CompactDisplay::LONG},
            CompactDisplay::SHORT);
    MAYBE_RETURN(maybe_compact_display, MaybeHandle<JSNumberFormat>());
    CompactDisplay compact_display = maybe_compact_display.FromJust();

    // Set numberFormat.[[CompactDisplay]] to compactDisplay.
    number_format->set_compact_display(compact_display);
    // The default notation in ICU is Simple, which mapped from STANDARD
    // so we can skip setting it.
    if (notation != Notation::STANDARD) {
      icu_number_formatter = icu_number_formatter.notation(
          ToICUNotation(notation, compact_display));
    }
  }
  // 23. Let useGrouping be ? GetOption(options, "useGrouping", "boolean",
  // undefined, true).
  bool use_grouping = true;
  Maybe<bool> found_use_grouping = Intl::GetBoolOption(
      isolate, options, "useGrouping", service, &use_grouping);
  MAYBE_RETURN(found_use_grouping, MaybeHandle<JSNumberFormat>());
  // 24. Set numberFormat.[[UseGrouping]] to useGrouping.
  number_format->set_use_grouping(use_grouping);
  if (!use_grouping) {
    icu_number_formatter = icu_number_formatter.grouping(
        UNumberGroupingStrategy::UNUM_GROUPING_OFF);
  }

  if (FLAG_harmony_intl_numberformat_unified) {
    // Let signDisplay be ? GetOption(options, "signDisplay", "string", «
    // "auto", "never", "always",  "except-zero" », "auto").
    Maybe<SignDisplay> maybe_sign_display = Intl::GetStringOption<SignDisplay>(
        isolate, options, "signDisplay", service,
        {"auto", "never", "always", "except-zero"},
        {SignDisplay::AUTO, SignDisplay::NEVER, SignDisplay::ALWAYS,
         SignDisplay::EXCEPT_ZERO},
        SignDisplay::AUTO);
    MAYBE_RETURN(maybe_sign_display, MaybeHandle<JSNumberFormat>());
    SignDisplay sign_display = maybe_sign_display.FromJust();

    // Set numberFormat.[[SignDisplay]] to signDisplay.
    number_format->set_sign_display(sign_display);

    // The default sign in ICU is UNUM_SIGN_AUTO which is mapped from
    // SignDisplay::AUTO and CurrencySign::STANDARD so we can skip setting
    // under that values for optimization.
    if (sign_display != SignDisplay::AUTO ||
        currency_sign != CurrencySign::STANDARD) {
      icu_number_formatter = icu_number_formatter.sign(
          ToUNumberSignDisplay(sign_display, currency_sign));
    }
  }

  // 25. Let dataLocaleData be localeData.[[<dataLocale>]].
  //
  // 26. Let patterns be dataLocaleData.[[patterns]].
  //
  // 27. Assert: patterns is a record (see 11.3.3).
  //
  // 28. Let stylePatterns be patterns.[[<style>]].
  //
  // 29. Set numberFormat.[[PositivePattern]] to
  // stylePatterns.[[positivePattern]].
  //
  // 30. Set numberFormat.[[NegativePattern]] to
  // stylePatterns.[[negativePattern]].
  //
  Handle<Managed<icu::number::LocalizedNumberFormatter>>
      managed_number_formatter =
          Managed<icu::number::LocalizedNumberFormatter>::FromRawPtr(
              isolate, 0,
              new icu::number::LocalizedNumberFormatter(icu_number_formatter));
  number_format->set_icu_number_formatter(*managed_number_formatter);
  number_format->set_bound_format(*factory->undefined_value());

  // 31. Return numberFormat.
  return number_format;
}

Handle<String> JSNumberFormat::StyleAsString() const {
  switch (style()) {
    case Style::DECIMAL:
      return GetReadOnlyRoots().decimal_string_handle();
    case Style::PERCENT:
      return GetReadOnlyRoots().percent_string_handle();
    case Style::CURRENCY:
      return GetReadOnlyRoots().currency_string_handle();
    case Style::UNIT:
      return GetReadOnlyRoots().unit_string_handle();
    case Style::COUNT:
      UNREACHABLE();
  }
}

Handle<String> JSNumberFormat::CurrencyDisplayAsString() const {
  switch (currency_display()) {
    case CurrencyDisplay::CODE:
      return GetReadOnlyRoots().code_string_handle();
    case CurrencyDisplay::SYMBOL:
      return GetReadOnlyRoots().symbol_string_handle();
    case CurrencyDisplay::NAME:
      return GetReadOnlyRoots().name_string_handle();
    case CurrencyDisplay::NARROW_SYMBOL:
      return GetReadOnlyRoots().narrow_symbol_string_handle();
    case CurrencyDisplay::COUNT:
      UNREACHABLE();
  }
}

Handle<String> JSNumberFormat::CurrencySignAsString() const {
  switch (currency_sign()) {
    case CurrencySign::STANDARD:
      return GetReadOnlyRoots().standard_string_handle();
    case CurrencySign::ACCOUNTING:
      return GetReadOnlyRoots().accounting_string_handle();
    case CurrencySign::COUNT:
      UNREACHABLE();
  }
}

Handle<String> JSNumberFormat::unit(Isolate* isolate) const {
  std::string unit;
  size_t unit_index = this->unit_index();
  if (unit_index == 0) {
    return isolate->factory()->NewStringFromAsciiChecked(unit.c_str());
  }
  unit = index_to_unit(isolate, unit_index);
  size_t per_unit_index = this->per_unit_index();
  if (per_unit_index > 0) {
    unit.append("-per-").append(index_to_unit(isolate, per_unit_index));
  }
  return isolate->factory()->NewStringFromAsciiChecked(unit.c_str());
}

Handle<String> JSNumberFormat::UnitDisplayAsString() const {
  switch (unit_display()) {
    case UnitDisplay::SHORT:
      return GetReadOnlyRoots().short_string_handle();
    case UnitDisplay::NARROW:
      return GetReadOnlyRoots().narrow_string_handle();
    case UnitDisplay::LONG:
      return GetReadOnlyRoots().long_string_handle();
    case UnitDisplay::COUNT:
      UNREACHABLE();
  }
}

Handle<String> JSNumberFormat::NotationAsString() const {
  switch (notation()) {
    case Notation::STANDARD:
      return GetReadOnlyRoots().standard_string_handle();
    case Notation::SCIENTIFIC:
      return GetReadOnlyRoots().scientific_string_handle();
    case Notation::ENGINEERING:
      return GetReadOnlyRoots().engineering_string_handle();
    case Notation::COMPACT:
      return GetReadOnlyRoots().compact_string_handle();
    case Notation::COUNT:
      UNREACHABLE();
  }
}

Handle<String> JSNumberFormat::CompactDisplayAsString() const {
  switch (compact_display()) {
    case CompactDisplay::SHORT:
      return GetReadOnlyRoots().short_string_handle();
    case CompactDisplay::LONG:
      return GetReadOnlyRoots().long_string_handle();
    case CompactDisplay::COUNT:
      UNREACHABLE();
  }
}

Handle<String> JSNumberFormat::SignDisplayAsString() const {
  switch (sign_display()) {
    case SignDisplay::AUTO:
      return GetReadOnlyRoots().auto_string_handle();
    case SignDisplay::NEVER:
      return GetReadOnlyRoots().never_string_handle();
    case SignDisplay::ALWAYS:
      return GetReadOnlyRoots().always_string_handle();
    case SignDisplay::EXCEPT_ZERO:
      return GetReadOnlyRoots().except_zero_string_handle();
    case SignDisplay::COUNT:
      UNREACHABLE();
  }
}

std::string JSNumberFormat::currency() const {
  int index = currency_index();
  if (index == 0) {
    // index 0 indicate undefined
    return "";
  }
  UErrorCode status = U_ZERO_ERROR;
  UEnumeration* all_currency_codes =
      ucurr_openISOCurrencies(UCurrCurrencyType::UCURR_ALL, &status);
  CHECK(U_SUCCESS(status));
  CHECK_LE(index, uenum_count(all_currency_codes, &status));
  CHECK(U_SUCCESS(status));
  int32_t len;
  std::string result;
  while (const char* current = uenum_next(all_currency_codes, &len, &status)) {
    CHECK(U_SUCCESS(status));
    if (0 == --index) {
      result = std::string(current, len);
      break;
    }
  }
  uenum_close(all_currency_codes);
  return result;
}

void JSNumberFormat::set_currency(const icu::UnicodeString& currency) {
  UErrorCode status = U_ZERO_ERROR;
  UEnumeration* all_currency_codes =
      ucurr_openISOCurrencies(UCurrCurrencyType::UCURR_ALL, &status);
  CHECK(U_SUCCESS(status));
  int total = uenum_count(all_currency_codes, &status);
  int index = 1;
  int32_t len;
  while (const UChar* current =
             uenum_unext(all_currency_codes, &len, &status)) {
    CHECK(U_SUCCESS(status));
    if (currency == current) {
      set_currency_index(index);
      break;
    }
    index++;
  }
  uenum_close(all_currency_codes);
  CHECK_LE(index - 1, total);
}

MaybeHandle<String> JSNumberFormat::FormatNumber(
    Isolate* isolate,
    const icu::number::LocalizedNumberFormatter& number_format, double number) {
  UErrorCode status = U_ZERO_ERROR;
  icu::UnicodeString result =
      number_format.formatDouble(number, status).toString();
  if (U_FAILURE(status)) {
    // This happen because of icu data trimming trim out "unit".
    // See https://bugs.chromium.org/p/v8/issues/detail?id=8641
    THROW_NEW_ERROR(isolate, NewTypeError(MessageTemplate::kIcuError), String);
  }

  return isolate->factory()->NewStringFromTwoByte(Vector<const uint16_t>(
      reinterpret_cast<const uint16_t*>(result.getBuffer()), result.length()));
}

namespace {

bool cmp_NumberFormatSpan(const NumberFormatSpan& a,
                          const NumberFormatSpan& b) {
  // Regions that start earlier should be encountered earlier.
  if (a.begin_pos < b.begin_pos) return true;
  if (a.begin_pos > b.begin_pos) return false;
  // For regions that start in the same place, regions that last longer should
  // be encountered earlier.
  if (a.end_pos < b.end_pos) return false;
  if (a.end_pos > b.end_pos) return true;
  // For regions that are exactly the same, one of them must be the "literal"
  // backdrop we added, which has a field_id of -1, so consider higher field_ids
  // to be later.
  return a.field_id < b.field_id;
}

// The list comes from third_party/icu/source/i18n/unicode/unum.h.
// They're mapped to NumberFormat part types mentioned throughout
// https://tc39.github.io/ecma402/#sec-partitionnumberpattern .
Handle<String> IcuNumberFieldIdToNumberType(int32_t field_id, double number,
                                            Isolate* isolate) {
  switch (static_cast<UNumberFormatFields>(field_id)) {
    case UNUM_INTEGER_FIELD:
      if (std::isfinite(number)) return isolate->factory()->integer_string();
      if (std::isnan(number)) return isolate->factory()->nan_string();
      return isolate->factory()->infinity_string();
    case UNUM_FRACTION_FIELD:
      return isolate->factory()->fraction_string();
    case UNUM_DECIMAL_SEPARATOR_FIELD:
      return isolate->factory()->decimal_string();
    case UNUM_GROUPING_SEPARATOR_FIELD:
      return isolate->factory()->group_string();
    case UNUM_CURRENCY_FIELD:
      return isolate->factory()->currency_string();
    case UNUM_PERCENT_FIELD:
      return isolate->factory()->percentSign_string();
    case UNUM_SIGN_FIELD:
      return number < 0 ? isolate->factory()->minusSign_string()
                        : isolate->factory()->plusSign_string();

    case UNUM_EXPONENT_SYMBOL_FIELD:
    case UNUM_EXPONENT_SIGN_FIELD:
    case UNUM_EXPONENT_FIELD:
      // We should never get these because we're not using any scientific
      // formatter.
      UNREACHABLE();
      return Handle<String>();

    case UNUM_PERMILL_FIELD:
      // We're not creating any permill formatter, and it's not even clear how
      // that would be possible with the ICU API.
      UNREACHABLE();
      return Handle<String>();

    default:
      UNREACHABLE();
      return Handle<String>();
  }
}
}  // namespace

// Flattens a list of possibly-overlapping "regions" to a list of
// non-overlapping "parts". At least one of the input regions must span the
// entire space of possible indexes. The regions parameter will sorted in-place
// according to some criteria; this is done for performance to avoid copying the
// input.
std::vector<NumberFormatSpan> FlattenRegionsToParts(
    std::vector<NumberFormatSpan>* regions) {
  // The intention of this algorithm is that it's used to translate ICU "fields"
  // to JavaScript "parts" of a formatted string. Each ICU field and JavaScript
  // part has an integer field_id, which corresponds to something like "grouping
  // separator", "fraction", or "percent sign", and has a begin and end
  // position. Here's a diagram of:

  // var nf = new Intl.NumberFormat(['de'], {style:'currency',currency:'EUR'});
  // nf.formatToParts(123456.78);

  //               :       6
  //  input regions:    0000000211 7
  // ('-' means -1):    ------------
  // formatted string: "123.456,78 €"
  // output parts:      0006000211-7

  // To illustrate the requirements of this algorithm, here's a contrived and
  // convoluted example of inputs and expected outputs:

  //              :          4
  //              :      22 33    3
  //              :      11111   22
  // input regions:     0000000  111
  //              :     ------------
  // formatted string: "abcdefghijkl"
  // output parts:      0221340--231
  // (The characters in the formatted string are irrelevant to this function.)

  // We arrange the overlapping input regions like a mountain range where
  // smaller regions are "on top" of larger regions, and we output a birds-eye
  // view of the mountains, so that smaller regions take priority over larger
  // regions.
  std::sort(regions->begin(), regions->end(), cmp_NumberFormatSpan);
  std::vector<size_t> overlapping_region_index_stack;
  // At least one item in regions must be a region spanning the entire string.
  // Due to the sorting above, the first item in the vector will be one of them.
  overlapping_region_index_stack.push_back(0);
  NumberFormatSpan top_region = regions->at(0);
  size_t region_iterator = 1;
  int32_t entire_size = top_region.end_pos;

  std::vector<NumberFormatSpan> out_parts;

  // The "climber" is a cursor that advances from left to right climbing "up"
  // and "down" the mountains. Whenever the climber moves to the right, that
  // represents an item of output.
  int32_t climber = 0;
  while (climber < entire_size) {
    int32_t next_region_begin_pos;
    if (region_iterator < regions->size()) {
      next_region_begin_pos = regions->at(region_iterator).begin_pos;
    } else {
      // finish off the rest of the input by proceeding to the end.
      next_region_begin_pos = entire_size;
    }

    if (climber < next_region_begin_pos) {
      while (top_region.end_pos < next_region_begin_pos) {
        if (climber < top_region.end_pos) {
          // step down
          out_parts.push_back(NumberFormatSpan(top_region.field_id, climber,
                                               top_region.end_pos));
          climber = top_region.end_pos;
        } else {
          // drop down
        }
        overlapping_region_index_stack.pop_back();
        top_region = regions->at(overlapping_region_index_stack.back());
      }
      if (climber < next_region_begin_pos) {
        // cross a plateau/mesa/valley
        out_parts.push_back(NumberFormatSpan(top_region.field_id, climber,
                                             next_region_begin_pos));
        climber = next_region_begin_pos;
      }
    }
    if (region_iterator < regions->size()) {
      overlapping_region_index_stack.push_back(region_iterator++);
      top_region = regions->at(overlapping_region_index_stack.back());
    }
  }
  return out_parts;
}

namespace {
Maybe<int> ConstructParts(Isolate* isolate, const icu::UnicodeString& formatted,
                          icu::FieldPositionIterator* fp_iter,
                          Handle<JSArray> result, int start_index,
                          double number, Handle<String> unit) {
  int32_t length = formatted.length();
  int index = start_index;
  if (length == 0) return Just(index);

  std::vector<NumberFormatSpan> regions;
  // Add a "literal" backdrop for the entire string. This will be used if no
  // other region covers some part of the formatted string. It's possible
  // there's another field with exactly the same begin and end as this backdrop,
  // in which case the backdrop's field_id of -1 will give it lower priority.
  regions.push_back(NumberFormatSpan(-1, 0, formatted.length()));

  {
    icu::FieldPosition fp;
    while (fp_iter->next(fp)) {
      regions.push_back(NumberFormatSpan(fp.getField(), fp.getBeginIndex(),
                                         fp.getEndIndex()));
    }
  }

  std::vector<NumberFormatSpan> parts = FlattenRegionsToParts(&regions);

  for (auto it = parts.begin(); it < parts.end(); it++) {
    NumberFormatSpan part = *it;
    Handle<String> field_type_string =
        part.field_id == -1
            ? isolate->factory()->literal_string()
            : IcuNumberFieldIdToNumberType(part.field_id, number, isolate);
    Handle<String> substring;
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(
        isolate, substring,
        Intl::ToString(isolate, formatted, part.begin_pos, part.end_pos),
        Nothing<int>());
    if (unit.is_null()) {
      Intl::AddElement(isolate, result, index, field_type_string, substring);
    } else {
      Intl::AddElement(isolate, result, index, field_type_string, substring,
                       isolate->factory()->unit_string(), unit);
    }
    ++index;
  }
  JSObject::ValidateElements(*result);
  return Just(index);
}

}  // namespace

Maybe<int> JSNumberFormat::FormatToParts(Isolate* isolate,
                                         Handle<JSArray> result,
                                         int start_index,
                                         const icu::NumberFormat& fmt,
                                         double number, Handle<String> unit) {
  icu::UnicodeString formatted;
  icu::FieldPositionIterator fp_iter;
  UErrorCode status = U_ZERO_ERROR;
  fmt.format(number, formatted, &fp_iter, status);
  if (U_FAILURE(status)) {
    THROW_NEW_ERROR_RETURN_VALUE(
        isolate, NewTypeError(MessageTemplate::kIcuError), Nothing<int>());
  }
  return ConstructParts(isolate, formatted, &fp_iter, result, start_index,
                        number, unit);
}

MaybeHandle<JSArray> JSNumberFormat::FormatToParts(
    Isolate* isolate, Handle<JSNumberFormat> number_format, double number) {
  Factory* factory = isolate->factory();
  icu::number::LocalizedNumberFormatter* fmt =
      number_format->icu_number_formatter()->raw();
  CHECK_NOT_NULL(fmt);

  Handle<JSArray> result = factory->NewJSArray(0);

  UErrorCode status = U_ZERO_ERROR;
  icu::number::FormattedNumber formatted_number =
      fmt->formatDouble(number, status);
  icu::UnicodeString formatted = formatted_number.toString(status);
  icu::FieldPositionIterator fp_iter;
  formatted_number.getAllFieldPositions(fp_iter, status);
  CHECK(U_SUCCESS(status));

  Maybe<int> maybe_format_to_parts = ConstructParts(
      isolate, formatted, &fp_iter, result, 0, number, Handle<String>());
  MAYBE_RETURN(maybe_format_to_parts, Handle<JSArray>());

  return result;
}

std::set<std::string> JSNumberFormat::GetAvailableLocales() {
  int32_t num_locales = 0;
  const icu::Locale* icu_available_locales =
      icu::NumberFormat::getAvailableLocales(num_locales);
  return Intl::BuildLocaleSet(icu_available_locales, num_locales);
}

}  // namespace internal
}  // namespace v8
