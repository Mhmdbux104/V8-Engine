// Copyright 2021 the V8 project authors. All rights reserved.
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

namespace v8 {
namespace internal {

class DurationFormatInternal;

#include "torque-generated/src/objects/js-duration-format-tq.inc"

class JSDurationFormat
    : public TorqueGeneratedJSDurationFormat<JSDurationFormat, JSObject> {
 public:
  // Creates duration format object with properties derived from input
  // locales and options.
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSDurationFormat> New(Isolate* isolate, Handle<Map> map,
                                         Handle<Object> locales,
                                         Handle<Object> options);

  V8_WARN_UNUSED_RESULT static Handle<JSObject> ResolvedOptions(Isolate* isolate,
                                          Handle<JSDurationFormat> format_holder);

  V8_WARN_UNUSED_RESULT static MaybeHandle<String> Format(
      Isolate* isolate, Handle<Object> value_obj,
      Handle<JSDurationFormat> format);

  V8_WARN_UNUSED_RESULT static MaybeHandle<JSArray> FormatToParts(
      Isolate* isolate, Handle<Object> value_obj,
      Handle<JSDurationFormat> format);

  V8_EXPORT_PRIVATE static const std::set<std::string>& GetAvailableLocales();

  enum class Style {
    kUndefined,
    kLong,
    kShort,
    kNarrow,
    kDigital,
    kNumeric,
    k2Digit,
  };

  inline void set_style(Style style);
  inline Style style() const;

  DECL_ACCESSORS(internal, Managed<DurationFormatInternal>)

  // Bit positions in |flags|.
  DEFINE_TORQUE_GENERATED_JS_DURATION_FORMAT_FLAGS()

  STATIC_ASSERT(Style::kUndefined <= StyleBits::kMax);
  STATIC_ASSERT(Style::kLong <= StyleBits::kMax);
  STATIC_ASSERT(Style::kShort <= StyleBits::kMax);
  STATIC_ASSERT(Style::kNarrow <= StyleBits::kMax);
  STATIC_ASSERT(Style::kDigital <= StyleBits::kMax);
  STATIC_ASSERT(Style::kNumeric <= StyleBits::kMax);
  STATIC_ASSERT(Style::k2Digit <= StyleBits::kMax);

  DECL_PRINTER(JSDurationFormat)

  TQ_OBJECT_CONSTRUCTORS(JSDurationFormat)
};

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_JS_DURATION_FORMAT_H_
