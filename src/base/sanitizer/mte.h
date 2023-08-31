// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Helper functions for Arm's Memory Tagging Extension (MTE).

#ifndef V8_BASE_SANITIZER_MTE_H_
#define V8_BASE_SANITIZER_MTE_H_

#include "v8config.h"

namespace v8::base {
// SuspendTagCheckingScope stops checking MTE tags whilst it's alive. This is
// useful for traversing the stack during garbage collection.
struct SuspendTagCheckingScope final {
  // MTE only works on AArch64 Android and Linux.
  SuspendTagCheckingScope() noexcept;
  ~SuspendTagCheckingScope();
};

}  // namespace v8::base

#endif  // V8_BASE_SANITIZER_MTE_H_
