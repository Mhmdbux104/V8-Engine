// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_SLOW_STRING_WRAPPER_ACCESSOR_H_
#define V8_SLOW_STRING_WRAPPER_ACCESSOR_H_

#include "src/elements.h"
#include "src/elements/dictionary-accessor.h"
#include "src/elements/string-wrapper-accessor.h"

namespace v8 {
namespace internal {

class SlowStringWrapperAccessor
    : public StringWrapperAccessor<
          SlowStringWrapperAccessor, DictionaryAccessor,
          ElementsKindTraits<SLOW_STRING_WRAPPER_ELEMENTS>> {
 public:
  explicit SlowStringWrapperAccessor(const char* name)
      : StringWrapperAccessor<SlowStringWrapperAccessor, DictionaryAccessor,
                              ElementsKindTraits<SLOW_STRING_WRAPPER_ELEMENTS>>(
            name) {}

  static bool HasAccessorsImpl(JSObject* holder,
                               FixedArrayBase* backing_store) {
    return DictionaryAccessor::HasAccessorsImpl(holder, backing_store);
  }
};

}  // namespace internal
}  // namespace v8

#endif  // V8_SLOW_STRING_WRAPPER_ACCESSOR_H_
