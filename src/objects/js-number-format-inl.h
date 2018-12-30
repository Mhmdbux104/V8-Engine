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
SMI_ACCESSORS(JSNumberFormat, flags1, kFlags1Offset)
SMI_ACCESSORS(JSNumberFormat, flags2, kFlags2Offset)

inline bool JSNumberFormat::use_grouping() const {
  return UseGroupingBits::decode(flags1());
}

inline void JSNumberFormat::set_use_grouping(bool use_grouping) {
  set_flags1(UseGroupingBits::update(flags1(), use_grouping));
}

inline int JSNumberFormat::minimum_integer_digits() const {
  return MinimumIntegerDigitsBits::decode(flags1());
}

inline void JSNumberFormat::set_minimum_integer_digits(int digits) {
  DCHECK_GE(21, digits);
  int hints = flags1();
  hints = MinimumIntegerDigitsBits::update(hints, digits);
  set_flags1(hints);
}

inline int JSNumberFormat::minimum_fraction_digits() const {
  return MinimumFractionDigitsBits::decode(flags1());
}

inline void JSNumberFormat::set_minimum_fraction_digits(int digits) {
  DCHECK_GE(20, digits);
  int hints = flags1();
  hints = MinimumFractionDigitsBits::update(hints, digits);
  set_flags1(hints);
}

inline int JSNumberFormat::maximum_fraction_digits() const {
  return MaximumFractionDigitsBits::decode(flags1());
}

inline void JSNumberFormat::set_maximum_fraction_digits(int digits) {
  DCHECK_GE(20, digits);
  int hints = flags1();
  hints = MaximumFractionDigitsBits::update(hints, digits);
  set_flags1(hints);
}

inline int JSNumberFormat::minimum_significant_digits() const {
  return MinimumSignificantDigitsBits::decode(flags1());
}

inline void JSNumberFormat::set_minimum_significant_digits(int digits) {
  DCHECK_GE(21, digits);
  int hints = flags1();
  hints = MinimumSignificantDigitsBits::update(hints, digits);
  set_flags1(hints);
}

inline int JSNumberFormat::maximum_significant_digits() const {
  return MaximumSignificantDigitsBits::decode(flags1());
}

inline void JSNumberFormat::set_maximum_significant_digits(int digits) {
  DCHECK_GE(21, digits);
  int hints = flags1();
  hints = MaximumSignificantDigitsBits::update(hints, digits);
  set_flags1(hints);
}

// Since MinimumSignificantDigitsBits are 5 bits and can hold up max 32,
// but the range of (Min|Max)SignificantDigits are 1-21, we use the max to
// indicate that field is unset (undefined).
inline void JSNumberFormat::unset_significant_digits() {
  int hints = flags1();
  hints = MinimumSignificantDigitsBits::update(
      hints, MinimumSignificantDigitsBits::kMax);
  set_flags1(hints);
}

inline bool JSNumberFormat::is_significant_digits_unset() const {
  return MinimumSignificantDigitsBits::kMax ==
         MinimumSignificantDigitsBits::decode(flags1());
}

inline void JSNumberFormat::set_style(Style style) {
  DCHECK_LT(style, Style::COUNT);
  int hints = flags1();
  hints = StyleBits::update(hints, style);
  set_flags1(hints);
}

inline JSNumberFormat::Style JSNumberFormat::style() const {
  return StyleBits::decode(flags1());
}

inline void JSNumberFormat::set_currency_display(
    CurrencyDisplay currency_display) {
  DCHECK_LT(currency_display, CurrencyDisplay::COUNT);
  int hints = flags1();
  hints = CurrencyDisplayBits::update(hints, currency_display);
  set_flags1(hints);
}

inline JSNumberFormat::CurrencyDisplay JSNumberFormat::currency_display()
    const {
  return CurrencyDisplayBits::decode(flags1());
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
  int hints = flags2();
  hints = CurrencyBits::update(hints, num);
  set_flags2(hints);
}

inline std::string JSNumberFormat::currency() const {
  int num = CurrencyBits::decode(flags2());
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
