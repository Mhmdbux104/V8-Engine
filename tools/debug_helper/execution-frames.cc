// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "debug-helper-internal.h"
#include "src/execution/frames.h"

extern "C" {
V8_DEBUG_HELPER_EXPORT bool _v8_debug_helper_IsTypeMarker(uint64_t payload) {
  return v8::internal::StackFrame::IsTypeMarker(static_cast<intptr_t>(payload));
}
}
