// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/thread-id.h"
#include "src/base/lazy-instance.h"
#include "src/base/platform/platform.h"

namespace v8 {
namespace internal {

// static
int ThreadId::GetCurrentThreadId() {
  int result = base::OS::GetCurrentThreadId();
  DCHECK_NE(kInvalidId, result);
  return result;
}

}  // namespace internal
}  // namespace v8
