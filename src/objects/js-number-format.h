// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_INTL_SUPPORT
#error Internationalization is expected to be enabled.
#endif  // V8_INTL_SUPPORT

#ifndef V8_OBJECTS_JS_NUMBER_FORMAT_H_
#define V8_OBJECTS_JS_NUMBER_FORMAT_H_

#include <set>
#include <string>

#include "src/heap/factory.h"
#include "src/isolate.h"
#include "src/objects.h"
#include "src/objects/intl-objects.h"
#include "src/objects/managed.h"
#include "unicode/numberformatter.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace U_ICU_NAMESPACE {
class NumberFormat;
}  //  namespace U_ICU_NAMESPACE

namespace v8 {
namespace internal {

class JSNumberFormat : public JSObject {
 public:
  // ecma402/#sec-initializenumberformat
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSNumberFormat> Initialize(
      Isolate* isolate, Handle<JSNumberFormat> number_format,
      Handle<Object> locales, Handle<Object> options);

  // ecma402/#sec-unwrapnumberformat
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSNumberFormat> UnwrapNumberFormat(
      Isolate* isolate, Handle<JSReceiver> format_holder);

  // ecma402/#sec-intl.numberformat.prototype.resolvedoptions
  static Handle<JSObject> ResolvedOptions(Isolate* isolate,
                                          Handle<JSNumberFormat> number_format);

  V8_WARN_UNUSED_RESULT static MaybeHandle<JSArray> FormatToParts(
      Isolate* isolate, Handle<JSNumberFormat> number_format, double number);

  // A utility function used by JSRelativeTimeFormat::FormatToParts().
  // Format the number by using the icu::NumberFormat to get the field
  // information. It add an object into the result array, starting from the
  // start_index and return the total number of elements in the result array.
  // For each object added as element, it set the substring of the field as
  // "value", the field type as "type". If the unit is not null, it also set
  // unit as "unit" to each added object.
  V8_WARN_UNUSED_RESULT static Maybe<int> FormatToParts(
      Isolate* isolate, Handle<JSArray> result, int start_index,
      const icu::NumberFormat& fmt, double number, Handle<String> unit);

  V8_WARN_UNUSED_RESULT static MaybeHandle<String> FormatNumber(
      Isolate* isolate,
      const icu::number::LocalizedNumberFormatter& number_format,
      double number);

  static std::set<std::string> GetAvailableLocales();

  Handle<String> StyleAsString() const;
  Handle<String> CurrencyDisplayAsString() const;

  DECL_BOOLEAN_ACCESSORS(use_grouping)

  DECL_CAST2(JSNumberFormat)
  DECL_PRINTER(JSNumberFormat)
  DECL_VERIFIER(JSNumberFormat)

  // [[Style]] is one of the values "decimal", "percent", "currency",
  // or "unit" identifying the style of the number format.
  // Note: "unit" is added in proposal-unified-intl-numberformat
  enum class Style {
    DECIMAL,
    PERCENT,
    CURRENCY,
    UNIT,

    COUNT
  };
  inline void set_style(Style style);
  inline Style style() const;

  // [[CurrencyDisplay]] is one of the values "code", "symbol", "name",
  // or "narrow-symbol" identifying the display of the currency number format.
  // Note: "narrow-symbol" is added in proposal-unified-intl-numberformat
  enum class CurrencyDisplay {
    CODE,
    SYMBOL,
    NAME,
    NARROW_SYMBOL,

    COUNT
  };
  inline void set_currency_display(CurrencyDisplay currency_display);
  inline CurrencyDisplay currency_display() const;

  inline void set_currency(const char16_t* currency);
  inline std::string currency() const;

  // The following are newly added in proposal-unified-intl-numberformat

  // [[CurrencySign]] is one of the String values "standard" or "accounting",
  // specifying whether to render negative numbers in accounting format, often
  // signified by parenthesis. It is only used when [[Style]] has the value
  // "currency" and when [[SignDisplay]] is not "never".
  enum class CurrencySign {
    STANDARD,
    ACCOUNTING,

    COUNT
  };

  // [[UnitDisplay]] is one of the String values "short", "narrow", or "long",
  // specifying whether to display the unit as a symbol, narrow symbol, or
  // localized long name if formatting with the "unit" or "percent" style. It is
  // only used when [[Style]] has the value "unit" or "percent".
  enum class UnitDisplay {
    SHORT,
    NARROW,
    LONG,

    COUNT
  };

  // [[Notation]] is one of the String values "standard", "scientific",
  // "engineering", or "compact", specifying whether the number should be
  // displayed without scaling, scaled to the units place with the power of ten
  // in scientific notation, scaled to the nearest thousand with the power of
  // ten in scientific notation, or scaled to the nearest locale-dependent
  // compact decimal notation power of ten with the corresponding compact
  // decimal notation affix.

  enum class Notation {
    STANDARD,
    SCIENTIFIC,
    ENGINEERING,
    COMPACT,

    COUNT
  };

  // [[CompactDisplay]] is one of the String values "short" or "long",
  // specifying whether to display compact notation affixes in short form ("5K")
  // or long form ("5 thousand") if formatting with the "compact" notation. It
  // is only used when [[Notation]] has the value "compact".
  enum class CompactDisplay {
    SHORT,
    LONG,

    COUNT
  };

  // [[SignDisplay]] is one of the String values "auto", "always", "never", or
  // "except-zero", specifying whether to show the sign on negative numbers
  // only, positive and negative numbers including zero, neither positive nor
  // negative numbers, or positive and negative numbers but not zero.
  enum class SignDisplay {
    AUTO,
    ALWAYS,
    NEVER,
    EXCEPT_ZERO,

    COUNT
  };

// Layout description.
#define JS_NUMBER_FORMAT_FIELDS(V)          \
  V(kLocaleOffset, kTaggedSize)             \
  V(kICUNumberFormatterOffset, kTaggedSize) \
  V(kBoundFormatOffset, kTaggedSize)        \
  V(kFlagsOffset, kTaggedSize)              \
  V(kDigitsSettingsOffset, kTaggedSize)     \
  /* Total size. */                         \
  V(kSize, 0)

  DEFINE_FIELD_OFFSET_CONSTANTS(JSObject::kHeaderSize, JS_NUMBER_FORMAT_FIELDS)
#undef JS_NUMBER_FORMAT_FIELDS

// Bit positions in |flags|.
#define FLAGS_BIT_FIELDS(V, _)                  \
  V(StyleBits, Style, 2, _)                     \
  V(CurrencyDisplayBits, CurrencyDisplay, 2, _) \
  V(CurrencyBits, int, 15, _)                   \
  V(CurrencySignBits, CurrencySign, 2, _)       \
  V(UseGroupingBits, bool, 1, _)                \
  V(UnitDisplayBits, UnitDisplay, 2, _)         \
  V(NotationBits, Notation, 2, _)               \
  V(CompactDisplayBits, CompactDisplay, 1, _)   \
  V(SignDisplayBits, SignDisplay, 2, _)

  DEFINE_BIT_FIELDS(FLAGS_BIT_FIELDS)
#undef FLAGS_BIT_FIELDS

  STATIC_ASSERT(Style::DECIMAL <= StyleBits::kMax);
  STATIC_ASSERT(Style::PERCENT <= StyleBits::kMax);
  STATIC_ASSERT(Style::CURRENCY <= StyleBits::kMax);
  STATIC_ASSERT(Style::UNIT <= StyleBits::kMax);

  STATIC_ASSERT(CurrencyDisplay::CODE <= CurrencyDisplayBits::kMax);
  STATIC_ASSERT(CurrencyDisplay::SYMBOL <= CurrencyDisplayBits::kMax);
  STATIC_ASSERT(CurrencyDisplay::NAME <= CurrencyDisplayBits::kMax);
  STATIC_ASSERT(CurrencyDisplay::NARROW_SYMBOL <= CurrencyDisplayBits::kMax);

  STATIC_ASSERT(26 * 26 * 26 <= CurrencyBits::kMax);

  STATIC_ASSERT(CurrencySign::STANDARD <= CurrencySignBits::kMax);
  STATIC_ASSERT(CurrencySign::ACCOUNTING <= CurrencySignBits::kMax);

  STATIC_ASSERT(UnitDisplay::SHORT <= UnitDisplayBits::kMax);
  STATIC_ASSERT(UnitDisplay::NARROW <= UnitDisplayBits::kMax);
  STATIC_ASSERT(UnitDisplay::LONG <= UnitDisplayBits::kMax);

  STATIC_ASSERT(Notation::STANDARD <= NotationBits::kMax);
  STATIC_ASSERT(Notation::SCIENTIFIC <= NotationBits::kMax);
  STATIC_ASSERT(Notation::ENGINEERING <= NotationBits::kMax);
  STATIC_ASSERT(Notation::COMPACT <= NotationBits::kMax);

  STATIC_ASSERT(CompactDisplay::SHORT <= CompactDisplayBits::kMax);
  STATIC_ASSERT(CompactDisplay::LONG <= CompactDisplayBits::kMax);

  STATIC_ASSERT(SignDisplay::AUTO <= SignDisplayBits::kMax);
  STATIC_ASSERT(SignDisplay::ALWAYS <= SignDisplayBits::kMax);
  STATIC_ASSERT(SignDisplay::NEVER <= SignDisplayBits::kMax);
  STATIC_ASSERT(SignDisplay::EXCEPT_ZERO <= SignDisplayBits::kMax);

// Bit positions in |digits_settings|.
#define DIGITS_SETTINGS_BIT_FIELDS(V, _)     \
  V(MinimumIntegerDigitsBits, int, 5, _)     \
  V(MinimumFractionDigitsBits, int, 5, _)    \
  V(MaximumFractionDigitsBits, int, 5, _)    \
  V(MinimumSignificantDigitsBits, int, 5, _) \
  V(MaximumSignificantDigitsBits, int, 5, _)

  DEFINE_BIT_FIELDS(DIGITS_SETTINGS_BIT_FIELDS)
#undef DIGITS_SETTINGS_BIT_FIELDS

  DECL_INT_ACCESSORS(minimum_integer_digits);
  DECL_INT_ACCESSORS(minimum_fraction_digits);
  DECL_INT_ACCESSORS(maximum_fraction_digits);
  DECL_INT_ACCESSORS(minimum_significant_digits);
  DECL_INT_ACCESSORS(maximum_significant_digits);

  STATIC_ASSERT(21 <= MinimumIntegerDigitsBits::kMax);
  STATIC_ASSERT(20 <= MinimumFractionDigitsBits::kMax);
  STATIC_ASSERT(20 <= MaximumFractionDigitsBits::kMax);
  STATIC_ASSERT(21 <= MinimumSignificantDigitsBits::kMax);
  STATIC_ASSERT(21 <= MaximumSignificantDigitsBits::kMax);

  DECL_ACCESSORS2(locale, String)
  DECL_ACCESSORS2(icu_number_formatter,
                  Managed<icu::number::LocalizedNumberFormatter>)
  DECL_ACCESSORS(bound_format, Object)
  DECL_INT_ACCESSORS(flags)
  DECL_INT_ACCESSORS(digits_settings)

  OBJECT_CONSTRUCTORS(JSNumberFormat, JSObject);
};

struct NumberFormatSpan {
  int32_t field_id;
  int32_t begin_pos;
  int32_t end_pos;

  NumberFormatSpan() = default;
  NumberFormatSpan(int32_t field_id, int32_t begin_pos, int32_t end_pos)
      : field_id(field_id), begin_pos(begin_pos), end_pos(end_pos) {}
};

std::vector<NumberFormatSpan> FlattenRegionsToParts(
    std::vector<NumberFormatSpan>* regions);

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_JS_NUMBER_FORMAT_H_
