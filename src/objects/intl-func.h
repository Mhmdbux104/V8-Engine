// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_INTL_SUPPORT
#error Internationalization is expected to be enabled.
#endif  // V8_INTL_SUPPORT

#ifndef V8_OBJECTS_INTL_FUNC_H_
#define V8_OBJECTS_INTL_FUNC_H_

#include <set>
#include <string>

#include "src/contexts.h"
#include "src/intl.h"
#include "src/objects.h"
#include "unicode/uversion.h"

namespace v8 {
namespace internal {

template <typename T>
class Handle;

/**
 * This file define all the Locale Sensitive Functions of the ECMAScript
 * Language Specification stated in ECMA 402, including
 * Properties of the String, Number, Date, and Array Prototype Object.
 */
class IntlFunc {
 public:
  V8_WARN_UNUSED_RESULT static Object* StringLocaleConvertCase(
      Isolate* isolate, Handle<String> s, bool is_upper,
      Handle<String> lang_arg);

  V8_WARN_UNUSED_RESULT static Object* StringLocaleConvertCase(
      Isolate* isolate, Handle<String> s, bool is_upper,
      Handle<Object> lang_arg);

  V8_WARN_UNUSED_RESULT static Object* StringLocaleCompare(
      Isolate* isolate, Handle<String> s1, Handle<String> s2,
      Handle<Object> locales, Handle<Object> options);

  V8_WARN_UNUSED_RESULT static Object* InternalCompare(
      Isolate* isolate, Handle<JSObject> collator, Handle<String> s1,
      Handle<String> s2);

  V8_WARN_UNUSED_RESULT static Object* NumberToLocaleString(
      Isolate* isolate, Handle<Object> num, Handle<Object> locales,
      Handle<Object> options);
};

}  // namespace internal
}  // namespace v8

#endif  // V8_OBJECTS_INTL_FUNC_H_
