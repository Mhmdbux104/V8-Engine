// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/base/platform/platform.h"

namespace v8::base {

thread_local void* Stack::thread_stack_start_ = nullptr;

}  // namespace v8::base
