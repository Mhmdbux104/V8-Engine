// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/sandbox/testing-sanitizer-support.h"

namespace v8::internal {

void SetSanitizerDeathCallback(void (*_)(void)) {}
void UnsetSanitizerDeathCallback() {}

}  // namespace v8::internal
