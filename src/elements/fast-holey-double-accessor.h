// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_FAST_HOLEY_DOUBLE_ACCESSOR_H_
#define V8_FAST_HOLEY_DOUBLE_ACCESSOR_H_

#include "src/elements.h"
#include "src/elements/fast-double-accessor.h"

namespace v8 {
namespace internal {

class FastHoleyDoubleAccessor
    : public FastDoubleAccessor<
          FastHoleyDoubleAccessor,
          ElementsKindTraits<FAST_HOLEY_DOUBLE_ELEMENTS> > {
 public:
  explicit FastHoleyDoubleAccessor(const char* name)
      : FastDoubleAccessor<FastHoleyDoubleAccessor,
                           ElementsKindTraits<FAST_HOLEY_DOUBLE_ELEMENTS> >(
            name) {}
};

}  // namespace internal
}  // namespace v8

#endif  // V8_FAST_HOLEY_DOUBLE_ACCESSOR_H_
