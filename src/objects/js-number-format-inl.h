// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_INTL_SUPPORT
#error Internationalization is expected to be enabled.
#endif  // V8_INTL_SUPPORT

#ifndef V8_OBJECTS_JS_NUMBER_FORMAT_INL_H_
#define V8_OBJECTS_JS_NUMBER_FORMAT_INL_H_

#include "src/objects-inl.h"
#include "src/objects/js-number-format.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

OBJECT_CONSTRUCTORS_IMPL(JSNumberFormat, JSObject)

ACCESSORS2(JSNumberFormat, locale, String, kLocaleOffset)
ACCESSORS2(JSNumberFormat, icu_number_formatter,
           Managed<icu::number::LocalizedNumberFormatter>,
           kICUNumberFormatterOffset)
ACCESSORS(JSNumberFormat, bound_format, Object, kBoundFormatOffset)
SMI_ACCESSORS(JSNumberFormat, flags, kFlagsOffset)
SMI_ACCESSORS(JSNumberFormat, digits_settings, kDigitsSettingsOffset)

BIT_FIELD_ACCESSORS(JSNumberFormat, flags, use_grouping,
                    JSNumberFormat::UseGroupingBits)

BIT_FIELD_ACCESSORS(JSNumberFormat, digits_settings, minimum_integer_digits,
                    JSNumberFormat::MinimumIntegerDigitsBits)
BIT_FIELD_ACCESSORS(JSNumberFormat, digits_settings, minimum_fraction_digits,
                    JSNumberFormat::MinimumFractionDigitsBits)
BIT_FIELD_ACCESSORS(JSNumberFormat, digits_settings, maximum_fraction_digits,
                    JSNumberFormat::MaximumFractionDigitsBits)
BIT_FIELD_ACCESSORS(JSNumberFormat, digits_settings, minimum_significant_digits,
                    JSNumberFormat::MinimumSignificantDigitsBits)
BIT_FIELD_ACCESSORS(JSNumberFormat, digits_settings, maximum_significant_digits,
                    JSNumberFormat::MaximumSignificantDigitsBits)

inline void JSNumberFormat::set_style(Style style) {
  DCHECK_LT(style, Style::COUNT);
  int hints = flags();
  hints = StyleBits::update(hints, style);
  set_flags(hints);
}

inline JSNumberFormat::Style JSNumberFormat::style() const {
  return StyleBits::decode(flags());
}

inline void JSNumberFormat::set_currency_display(
    CurrencyDisplay currency_display) {
  DCHECK_LT(currency_display, CurrencyDisplay::COUNT);
  int hints = flags();
  hints = CurrencyDisplayBits::update(hints, currency_display);
  set_flags(hints);
}

inline JSNumberFormat::CurrencyDisplay JSNumberFormat::currency_display()
    const {
  return CurrencyDisplayBits::decode(flags());
}

// Since currency code must be ISO 4217, which is 3 alpha, there are
// maximum 26^3 = 17576 possibile different values, which can be encoded
// by 15 bits (log2(26^3) = 14.1+ < 15). Instead of storing the currenty as
// String, we store it as 15 bits in the flags.
inline void JSNumberFormat::set_currency(const char16_t* currency) {
  if (currency[0] == '\0') return;
  int ch1 = toupper(currency[0]);
  if (ch1 < 'A' || ch1 > 'Z') return;
  if (currency[1] == '\0') return;
  int ch2 = toupper(currency[1]);
  if (ch2 < 'A' || ch2 > 'Z') return;
  if (currency[2] == '\0') return;
  int ch3 = toupper(currency[2]);
  if (ch3 < 'A' || ch3 > 'Z') return;
  if (currency[3] != '\0') return;

  int num = (ch1 - 'A') + (ch2 - 'A') * 26 + (ch3 - 'A') * 26 * 26;
  int hints = flags();
  hints = CurrencyBits::update(hints, num);
  set_flags(hints);
}

inline std::string JSNumberFormat::currency() const {
  int num = CurrencyBits::decode(flags());
  char currency[4] = "AAA";
  DCHECK_LT(num, 26 * 26 * 26);
  currency[0] += num % 26;
  num /= 26;
  DCHECK_LT(num, 26 * 26);
  currency[1] += num % 26;
  num /= 26;
  DCHECK_LT(num, 26);
  currency[2] += num;
  return currency;
}

CAST_ACCESSOR2(JSNumberFormat);

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_JS_NUMBER_FORMAT_INL_H_
