// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_FAST_STRING_WRAPPER_ACCESSOR_H_
#define V8_FAST_STRING_WRAPPER_ACCESSOR_H_

#include "src/elements.h"
#include "src/elements/fast-holey-object-accessor.h"
#include "src/elements/string-wrapper-accessor.h"

namespace v8 {
namespace internal {

class FastStringWrapperAccessor
    : public StringWrapperAccessor<
          FastStringWrapperAccessor, FastHoleyObjectAccessor,
          ElementsKindTraits<FAST_STRING_WRAPPER_ELEMENTS>> {
 public:
  explicit FastStringWrapperAccessor(const char* name)
      : StringWrapperAccessor<FastStringWrapperAccessor,
                              FastHoleyObjectAccessor,
                              ElementsKindTraits<FAST_STRING_WRAPPER_ELEMENTS>>(
            name) {}

  static Handle<SeededNumberDictionary> NormalizeImpl(
      Handle<JSObject> object, Handle<FixedArrayBase> elements) {
    return FastHoleyObjectAccessor::NormalizeImpl(object, elements);
  }
};

}  // namespace internal
}  // namespace v8

#endif  // V8_FAST_STRING_WRAPPER_ACCESSOR_H_
