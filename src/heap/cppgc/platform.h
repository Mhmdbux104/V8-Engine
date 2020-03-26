// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CPPGC_PLATFORM_H_
#define V8_HEAP_CPPGC_PLATFORM_H_

#include "include/cppgc/platform.h"

namespace cppgc {
namespace internal {

PageAllocator* GetPageAllocator();

// Gets the start of the stack of the current thread.
void* GetStackStart();

}  // namespace internal
}  // namespace cppgc

#endif  // V8_HEAP_CPPGC_PLATFORM_H_
