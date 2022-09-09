// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_INTL_SUPPORT
#error Internationalization is expected to be enabled.
#endif  // V8_INTL_SUPPORT

#ifndef V8_OBJECTS_JS_DURATION_FORMAT_H_
#define V8_OBJECTS_JS_DURATION_FORMAT_H_

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/managed.h"
#include "src/objects/objects.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace U_ICU_NAMESPACE {
class Locale;
namespace number {
class LocalizedNumberFormatter;
}  //  namespace number
}  // namespace U_ICU_NAMESPACE

namespace v8 {
namespace internal {

#include "torque-generated/src/objects/js-duration-format-tq.inc"

class JSDurationFormat
    : public TorqueGeneratedJSDurationFormat<JSDurationFormat, JSObject> {
 public:
  // Creates duration format object with properties derived from input
  // locales and options.
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSDurationFormat> New(
      Isolate* isolate, Handle<Map> map, Handle<Object> locales,
      Handle<Object> options);

  V8_WARN_UNUSED_RESULT static Handle<JSObject> ResolvedOptions(
      Isolate* isolate, Handle<JSDurationFormat> format_holder);

  V8_WARN_UNUSED_RESULT static MaybeHandle<String> Format(
      Isolate* isolate, Handle<JSDurationFormat> df, Handle<Object> duration);

  V8_WARN_UNUSED_RESULT static MaybeHandle<JSArray> FormatToParts(
      Isolate* isolate, Handle<JSDurationFormat> df, Handle<Object> duration);

  V8_EXPORT_PRIVATE static const std::set<std::string>& GetAvailableLocales();

  enum class Display { kAuto, kAlways };

  enum class Style {
    kLong,
    kShort,
    kNarrow,
    kDigital,
  };

  enum class FieldStyle {
    kLong,
    kShort,
    kNarrow,
    kNumeric,
    k2Digit,
    kUndefined
  };

#define DECLARE_INLINE_SETTER_GETTER(T, n) \
  inline void set_##n(T display);          \
  inline T n() const;

#define DECLARE_INLINE_DISPLAY_SETTER_GETTER(f) \
  DECLARE_INLINE_SETTER_GETTER(Display, f##_display);

#define DECLARE_INLINE_FIELD_STYLE_SETTER_GETTER(f) \
  DECLARE_INLINE_SETTER_GETTER(FieldStyle, f##_style);

  DECLARE_INLINE_DISPLAY_SETTER_GETTER(years);
  DECLARE_INLINE_DISPLAY_SETTER_GETTER(months);
  DECLARE_INLINE_DISPLAY_SETTER_GETTER(weeks);
  DECLARE_INLINE_DISPLAY_SETTER_GETTER(days);
  DECLARE_INLINE_DISPLAY_SETTER_GETTER(hours);
  DECLARE_INLINE_DISPLAY_SETTER_GETTER(minutes);
  DECLARE_INLINE_DISPLAY_SETTER_GETTER(seconds);
  DECLARE_INLINE_DISPLAY_SETTER_GETTER(milliseconds);
  DECLARE_INLINE_DISPLAY_SETTER_GETTER(microseconds);
  DECLARE_INLINE_DISPLAY_SETTER_GETTER(nanoseconds);

  DECLARE_INLINE_SETTER_GETTER(Style, style);

  DECLARE_INLINE_FIELD_STYLE_SETTER_GETTER(years);
  DECLARE_INLINE_FIELD_STYLE_SETTER_GETTER(months);
  DECLARE_INLINE_FIELD_STYLE_SETTER_GETTER(weeks);
  DECLARE_INLINE_FIELD_STYLE_SETTER_GETTER(days);
  DECLARE_INLINE_FIELD_STYLE_SETTER_GETTER(hours);
  DECLARE_INLINE_FIELD_STYLE_SETTER_GETTER(minutes);
  DECLARE_INLINE_FIELD_STYLE_SETTER_GETTER(seconds);
  DECLARE_INLINE_FIELD_STYLE_SETTER_GETTER(milliseconds);
  DECLARE_INLINE_FIELD_STYLE_SETTER_GETTER(microseconds);
  DECLARE_INLINE_FIELD_STYLE_SETTER_GETTER(nanoseconds);

#undef DECLARE_INLINE_SETTER_GETTER
#undef DECLARE_INLINE_STYLE_SETTER_GETTER
#undef DECLARE_INLINE_FIELD_STYLE_SETTER_GETTER

  inline void set_fractional_digits(int32_t digits);
  inline int32_t fractional_digits() const;

  // Bit positions in |flags|.
  DEFINE_TORQUE_GENERATED_JS_DURATION_FORMAT_DISPLAY_FLAGS()
  DEFINE_TORQUE_GENERATED_JS_DURATION_FORMAT_STYLE_FLAGS()

#define STATIC_ASSERT_DISPLAY(f)                        \
  static_assert(Display::kAuto <= f##DisplayBit::kMax); \
  static_assert(Display::kAlways <= f##DisplayBit::kMax);

  STATIC_ASSERT_DISPLAY(Years);
  STATIC_ASSERT_DISPLAY(Months);
  STATIC_ASSERT_DISPLAY(Weeks);
  STATIC_ASSERT_DISPLAY(Days);
  STATIC_ASSERT_DISPLAY(Hours);
  STATIC_ASSERT_DISPLAY(Minutes);
  STATIC_ASSERT_DISPLAY(Seconds);
  STATIC_ASSERT_DISPLAY(Milliseconds);
  STATIC_ASSERT_DISPLAY(Microseconds);
  STATIC_ASSERT_DISPLAY(Nanoseconds);
#undef STATIC_ASSERT_DISPLAY

  static_assert(Style::kLong <= StyleBits::kMax);
  static_assert(Style::kShort <= StyleBits::kMax);
  static_assert(Style::kNarrow <= StyleBits::kMax);
  static_assert(Style::kDigital <= StyleBits::kMax);

#define STATIC_ASSERT_STYLE_COMMON(T, f)          \
  static_assert(T::kLong <= f##StyleBits::kMax);  \
  static_assert(T::kShort <= f##StyleBits::kMax); \
  static_assert(T::kNarrow <= f##StyleBits::kMax);

#define STATIC_ASSERT_FIELD_STYLE3(f) STATIC_ASSERT_STYLE_COMMON(FieldStyle, f)

#define STATIC_ASSERT_FIELD_STYLE4(f) \
  STATIC_ASSERT_FIELD_STYLE3(f)       \
  static_assert(FieldStyle::kNumeric <= f##StyleBits::kMax);

#define STATIC_ASSERT_FIELD_STYLE5(f) \
  STATIC_ASSERT_FIELD_STYLE4(f)       \
  static_assert(FieldStyle::k2Digit <= f##StyleBits::kMax);

  STATIC_ASSERT_FIELD_STYLE3(Years);
  STATIC_ASSERT_FIELD_STYLE3(Months);
  STATIC_ASSERT_FIELD_STYLE3(Weeks);
  STATIC_ASSERT_FIELD_STYLE3(Days);
  STATIC_ASSERT_FIELD_STYLE5(Hours);
  STATIC_ASSERT_FIELD_STYLE5(Minutes);
  STATIC_ASSERT_FIELD_STYLE5(Seconds);
  STATIC_ASSERT_FIELD_STYLE4(Milliseconds);
  STATIC_ASSERT_FIELD_STYLE4(Microseconds);
  STATIC_ASSERT_FIELD_STYLE4(Nanoseconds);

#undef STATIC_ASSERT_STYLE_COMMON
#undef STATIC_ASSERT_FIELD_STYLE3
#undef STATIC_ASSERT_FIELD_STYLE5
#undef STATIC_ASSERT_STYLE

  DECL_ACCESSORS(icu_locale, Managed<icu::Locale>)
  DECL_ACCESSORS(icu_number_formatter,
                 Managed<icu::number::LocalizedNumberFormatter>)

  DECL_PRINTER(JSDurationFormat)

  TQ_OBJECT_CONSTRUCTORS(JSDurationFormat)
};

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_JS_DURATION_FORMAT_H_
