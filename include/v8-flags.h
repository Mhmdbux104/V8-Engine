// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_V8_FLAGS_H_
#define INCLUDE_V8_FLAGS_H_

#include "v8config.h"  // NOLINT(build/include_directory)

namespace v8 {

/**
 * Returns whether V8 is running in JIT-less mode.
 */
V8_EXPORT bool IsJitless();

}  // namespace v8

#endif  // INCLUDE_V8_FLAGS_H_
