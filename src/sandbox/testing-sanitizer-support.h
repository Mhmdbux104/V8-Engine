// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Declares sanitizer support for the sandbox test harness.
// The underlying implementation is decided at build-time.
//
// This setup accommodates `__has_feature(undefined_behavior_sanitizer)`
// evaluating true when `-fsanitize=array-bounds` is enabled, but not
// exposing `__sanitizer_set_death_callback()`. This should not be
// thought of as "real" UBSan, c.f. the GN condition `is_ubsan`.

#ifndef V8_SANDBOX_TESTING_SANITIZER_SUPPORT_H_
#define V8_SANDBOX_TESTING_SANITIZER_SUPPORT_H_

namespace v8::internal {

void SetSanitizerDeathCallback(void (*callback)(void));
void UnsetSanitizerDeathCallback();

}  // namespace v8::internal

#endif  // V8_SANDBOX_TESTING_SANITIZER_SUPPORT_H_
