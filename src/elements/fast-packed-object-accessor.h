// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_FAST_PACKED_OBJECT_ACCESSOR_H_
#define V8_FAST_PACKED_OBJECT_ACCESSOR_H_

#include "src/elements.h"
#include "src/elements/fast-smi-or-object-accessor.h"

namespace v8 {
namespace internal {

class FastPackedObjectAccessor
    : public FastSmiOrObjectAccessor<FastPackedObjectAccessor,
                                     ElementsKindTraits<FAST_ELEMENTS> > {
 public:
  explicit FastPackedObjectAccessor(const char* name)
      : FastSmiOrObjectAccessor<FastPackedObjectAccessor,
                                ElementsKindTraits<FAST_ELEMENTS> >(name) {}
};

}  // namespace internal
}  // namespace v8

#endif  // V8_FAST_PACKED_OBJECT_ACCESSOR_H_
