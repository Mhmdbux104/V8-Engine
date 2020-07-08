// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_DEOPTIMIZER_DEOPTIMIZER_POINTER_AUTH_DUMMY_H_
#define V8_DEOPTIMIZER_DEOPTIMIZER_POINTER_AUTH_DUMMY_H_

#include "src/base/macros.h"
#include "src/common/globals.h"
#include "src/deoptimizer/deoptimizer.h"

namespace v8 {
namespace internal {

// Return {pc} unmodified.
V8_INLINE Address Deoptimizer::SignAndCheckPC(Address pc, Address sp) {
  USE(sp);
  return pc;
}

}  // namespace internal
}  // namespace v8

#endif  // V8_DEOPTIMIZER_DEOPTIMIZER_POINTER_AUTH_DUMMY_H_
