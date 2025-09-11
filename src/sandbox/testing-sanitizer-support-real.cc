// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <sanitizer/common_interface_defs.h>

#include "src/base/macros.h"
#include "src/sandbox/testing-sanitizer-support.h"

#ifdef V8_USE_ADDRESS_SANITIZER
#include <sanitizer/asan_interface.h>

#include "src/base/virtual-address-space.h"
#endif  // V8_USE_ADDRESS_SANITIZER

namespace v8::internal {

void SetSanitizerDeathCallback(void (*callback)(void)) {
  __sanitizer_set_death_callback(callback);
}

void UnsetSanitizerDeathCallback() { __sanitizer_set_death_callback(nullptr); }

}  // namespace v8::internal
