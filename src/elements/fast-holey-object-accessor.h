// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_FAST_HOLEY_OBJECT_ACCESSOR_H_
#define V8_FAST_HOLEY_OBJECT_ACCESSOR_H_

#include "src/elements.h"
#include "src/elements/fast-smi-or-object-accessor.h"

namespace v8 {
namespace internal {

class FastHoleyObjectAccessor
    : public FastSmiOrObjectAccessor<FastHoleyObjectAccessor,
                                     ElementsKindTraits<FAST_HOLEY_ELEMENTS> > {
 public:
  explicit FastHoleyObjectAccessor(const char* name)
      : FastSmiOrObjectAccessor<FastHoleyObjectAccessor,
                                ElementsKindTraits<FAST_HOLEY_ELEMENTS> >(
            name) {}
};

}  // namespace internal
}  // namespace v8

#endif  // V8_FAST_HOLEY_OBJECT_ACCESSOR_H_
