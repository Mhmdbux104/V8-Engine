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
  DCHECK_GE(MinimumIntegerDigitsBits::kMax, digits);
  DCHECK_GE(21, digits);
  int hints = flags1();
  hints = MinimumIntegerDigitsBits::update(hints, digits);
  set_flags1(hints);
}

inline int JSNumberFormat::minimum_fraction_digits() const {
  return MinimumFractionDigitsBits::decode(flags1());
}

inline void JSNumberFormat::set_minimum_fraction_digits(int digits) {
  DCHECK_GE(MinimumFractionDigitsBits::kMax, digits);
  DCHECK_GE(20, digits);
  int hints = flags1();
  hints = MinimumFractionDigitsBits::update(hints, digits);
  set_flags1(hints);
}

inline int JSNumberFormat::maximum_fraction_digits() const {
  return MaximumFractionDigitsBits::decode(flags1());
}

inline void JSNumberFormat::set_maximum_fraction_digits(int digits) {
  DCHECK_GE(MaximumFractionDigitsBits::kMax, digits);
  DCHECK_GE(20, digits);
  int hints = flags1();
  hints = MaximumFractionDigitsBits::update(hints, digits);
  set_flags1(hints);
}

inline int JSNumberFormat::minimum_significant_digits() const {
  return MinimumSignificantDigitsBits::decode(flags1());
}

inline void JSNumberFormat::set_minimum_significant_digits(int digits) {
  DCHECK_GT(MinimumSignificantDigitsBits::kMax, digits);
  DCHECK_GE(21, digits);
  int hints = flags1();
  hints = MinimumSignificantDigitsBits::update(hints, digits);
  set_flags1(hints);
}

inline int JSNumberFormat::maximum_significant_digits() const {
  return MaximumSignificantDigitsBits::decode(flags1());
}

inline void JSNumberFormat::set_maximum_significant_digits(int digits) {
  DCHECK_GT(MaximumSignificantDigitsBits::kMax, digits);
  DCHECK_GE(21, digits);
  int hints = flags1();
  hints = MaximumSignificantDigitsBits::update(hints, digits);
  set_flags1(hints);
}

inline bool JSNumberFormat::is_significant_digits_unset() const {
  return MinimumSignificantDigitsBits::kMax ==
         MinimumSignificantDigitsBits::decode(flags1());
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

inline JSNumberFormat::CurrencySign JSNumberFormat::currency_sign() const {
  return CurrencySignBits::decode(flags1());
}

inline void JSNumberFormat::set_currency_sign(CurrencySign currency_sign) {
  DCHECK_LT(currency_sign, CurrencySign::COUNT);
  int hints = flags1();
  hints = CurrencySignBits::update(hints, currency_sign);
  set_flags1(hints);
}

inline JSNumberFormat::UnitDisplay JSNumberFormat::unit_display() const {
  return UnitDisplayBits::decode(flags2());
}

inline void JSNumberFormat::set_unit_display(UnitDisplay unit_display) {
  DCHECK_LT(unit_display, UnitDisplay::COUNT);
  int hints = flags1();
  hints = UnitDisplayBits::update(hints, unit_display);
  set_flags1(hints);
}

inline JSNumberFormat::Notation JSNumberFormat::notation() const {
  return NotationBits::decode(flags2());
}

inline void JSNumberFormat::set_notation(Notation notation) {
  DCHECK_LT(notation, Notation::COUNT);
  int hints = flags1();
  hints = NotationBits::update(hints, notation);
  set_flags1(hints);
}

inline JSNumberFormat::CompactDisplay JSNumberFormat::compact_display() const {
  return CompactDisplayBits::decode(flags2());
}

inline void JSNumberFormat::set_compact_display(
    CompactDisplay compact_display) {
  DCHECK_LT(compact_display, CompactDisplay::COUNT);
  int hints = flags1();
  hints = CompactDisplayBits::update(hints, compact_display);
  set_flags1(hints);
}

inline JSNumberFormat::SignDisplay JSNumberFormat::sign_display() const {
  return SignDisplayBits::decode(flags2());
}

inline void JSNumberFormat::set_sign_display(SignDisplay sign_display) {
  DCHECK_LT(sign_display, SignDisplay::COUNT);
  int hints = flags2();
  hints = SignDisplayBits::update(hints, sign_display);
  set_flags1(hints);
}

inline int JSNumberFormat::unit_index() const {
  return UnitIndexBits::decode(flags2());
}

inline void JSNumberFormat::set_unit_index(int unit_index) {
  DCHECK_LE(unit_index, UnitIndexBits::kMax);
  int hints = flags2();
  hints = UnitIndexBits::update(hints, unit_index);
  set_flags1(hints);
}

// Since currency code must be ISO 4217, which is 3 alpha, there are
// maximum 26^3 = 17576 possibile different values, which can be encoded
// by 15 bits (log2(26^3) = 14.1+ < 15). Instead of storing the currenty as
// String, we store it as 15 bits in the flags.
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

inline void JSNumberFormat::set_currency(const char16_t* currency) {
  CHECK(currency[0]);
  CHECK(currency[1]);
  CHECK(currency[2]);
  CHECK(!currency[3]);
  int ch1 = tolower(currency[0]);
  int ch2 = tolower(currency[1]);
  int ch3 = tolower(currency[2]);
  CHECK('a' <= (ch1) && (ch1) <= 'z');
  CHECK('a' <= (ch2) && (ch2) <= 'z');
  CHECK('a' <= (ch3) && (ch3) <= 'z');

  int num = (ch1 - 'a') + (ch2 - 'a') * 26 + (ch3 - 'a') * 26 * 26;
  int hints = flags2();
  hints = CurrencyBits::update(hints, num);
  set_flags2(hints);
}

CAST_ACCESSOR2(JSNumberFormat);

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_JS_NUMBER_FORMAT_INL_H_
