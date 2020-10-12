// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
#ifndef V8_OBJECTS_JS_SUPPORTED_VALUES_INL_H_
#define V8_OBJECTS_JS_SUPPORTED_VALUES_INL_H_

#ifndef V8_INTL_SUPPORT
#error Internationalization is expected to be enabled.
#endif  // V8_INTL_SUPPORT

#include "src/objects/js-supported-values.h"
#include "src/objects/objects-inl.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

TQ_OBJECT_CONSTRUCTORS_IMPL(JSSupportedValues)

inline void JSSupportedValues::set_key(Key key) {
  DCHECK_GE(KeyBits::kMax, key);
  set_flags(KeyBits::update(flags(), key));
}

inline JSSupportedValues::Key JSSupportedValues::key() const {
  return KeyBits::decode(flags());
}

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_JS_SUPPORTED_VALUES_INL_H_
