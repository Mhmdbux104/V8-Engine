// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CPPGC_PLATFORM_H_
#define V8_HEAP_CPPGC_PLATFORM_H_

#include "include/cppgc/platform.h"
#include "src/base/macros.h"

namespace cppgc {
namespace internal {

PageAllocator* GetPageAllocator();

// Gets the start of the stack of the current thread.
//
// TODO(chromium:1056170): This should move to platform as an API the embedder
// must implement. The default implementation can live on V8's default platform.
V8_EXPORT_PRIVATE void* GetStackStart();

}  // namespace internal
}  // namespace cppgc

#endif  // V8_HEAP_CPPGC_PLATFORM_H_
