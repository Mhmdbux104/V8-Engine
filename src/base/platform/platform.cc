// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/base/platform/platform.h"
#include "src/base/build_config.h"

#ifdef V8_USE_ADDRESS_SANITIZER
#include <sanitizer/asan_interface.h>
#endif  // V8_USE_ADDRESS_SANITIZER

namespace v8 {
namespace base {

// static
void* Stack::GetStackSlot(void* slot) {
#ifdef V8_USE_ADDRESS_SANITIZER
  void* fake_stack = __asan_get_current_fake_stack();
  if (fake_stack) {
    void* fake_frame_start;
    void* real_frame = __asan_addr_is_in_fake_stack(fake_stack, slot,
                                                    &fake_frame_start, nullptr);
    if (real_frame) {
      return reinterpret_cast<void*>(
          reinterpret_cast<uintptr_t>(real_frame) +
          (reinterpret_cast<uintptr_t>(slot) -
           reinterpret_cast<uintptr_t>(fake_frame_start)));
    }
  }
#endif  // V8_USE_ADDRESS_SANITIZER
  return slot;
}

// static
void* Stack::GetCurrentStackPosition() {
#if V8_CC_MSVC
  return _AddressOfReturnAddress();
#else
  return __builtin_frame_address(0);
#endif
}

}  // namespace base
}  // namespace v8
