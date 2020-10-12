// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
#ifndef V8_OBJECTS_JS_SUPPORTED_VALUES_H_
#define V8_OBJECTS_JS_SUPPORTED_VALUES_H_

#ifndef V8_INTL_SUPPORT
#error Internationalization is expected to be enabled.
#endif  // V8_INTL_SUPPORT

#include "src/base/bit-field.h"
#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-segmenter.h"
#include "src/objects/managed.h"
#include "src/objects/objects.h"
#include "unicode/uversion.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

class JSSupportedValues
    : public TorqueGeneratedJSSupportedValues<JSSupportedValues, JSObject> {
 public:
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSSupportedValues> Iterator(
      Isolate* isolate, Handle<JSSupportedValues> values);

  enum class Key {
    kCalendar,
    kCollation,
    kCurrency,
    kNumberingSystem,
    kTimeZone,
    kUnit
  };

  V8_WARN_UNUSED_RESULT static MaybeHandle<JSSupportedValues> Create(
      Isolate* isolate, Key key);

  inline void set_key(Key key);
  inline Key key() const;

  static Maybe<Key> ConvertKey(const std::string& key);

  Handle<String> KeyAsString(Isolate* isolate) const;

  // Bit positions in |flags|.
  DEFINE_TORQUE_GENERATED_JS_SUPPORTED_VALUES_FLAGS()

  STATIC_ASSERT(Key::kCalendar <= KeyBits::kMax);
  STATIC_ASSERT(Key::kCollation <= KeyBits::kMax);
  STATIC_ASSERT(Key::kCurrency <= KeyBits::kMax);
  STATIC_ASSERT(Key::kNumberingSystem <= KeyBits::kMax);
  STATIC_ASSERT(Key::kTimeZone <= KeyBits::kMax);
  STATIC_ASSERT(Key::kUnit <= KeyBits::kMax);

  DECL_PRINTER(JSSupportedValues)

  TQ_OBJECT_CONSTRUCTORS(JSSupportedValues)
};

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_JS_SUPPORTED_VALUES_H_
