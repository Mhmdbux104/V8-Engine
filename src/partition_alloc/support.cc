// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/partition_alloc/support.h"

#if defined(V8_ENABLE_PARTITION_ALLOC)
#include <partition_alloc/shim/allocator_shim.h>
#endif

namespace v8::internal {

void InitializePartitionAlloc() {
#if defined(V8_ENABLE_PARTITION_ALLOC)
  allocator_shim::ConfigurePartitionsForTesting();
#endif
}

}  // namespace v8::internal
