// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMMON_EXTERNAL_PTR_H_
#define V8_COMMON_EXTERNAL_PTR_H_

#include "src/common/globals.h"

namespace v8 {
namespace internal {

// See v8:TODO for details about V8 heap sandbox.
constexpr uint32_t kExternalPointerSalt32 =
    0x7fffffff & static_cast<uint32_t>(kHeapObjectTagMask);

static_assert(static_cast<int32_t>(kExternalPointerSalt32) >= 0,
              "Salt value must be positive for better assembly code");

constexpr Address kExternalPointerSalt = kExternalPointerSalt32;

}  // namespace internal
}  // namespace v8

#endif  // V8_COMMON_EXTERNAL_PTR_H_
