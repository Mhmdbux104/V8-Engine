// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
#ifndef V8_PARTITION_ALLOC_SUPPORT_H_
#define V8_PARTITION_ALLOC_SUPPORT_H_

namespace v8::internal {

// Initializes PartitionAlloc, if available.
//
// This depends on the GN flag: `v8_enable_partition_alloc`.
void InitializePartitionAlloc();

}  // namespace v8::internal

#endif  // V8_PARTITION_ALLOC_SUPPORT_H_
