// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_SANDBOX_LEAPTIERING_H_
#define V8_SANDBOX_LEAPTIERING_H_

#include "src/common/globals.h"
#include "src/sandbox/code-entrypoint-tag.h"

namespace v8 {
namespace internal {

V8_INLINE void InitializeLeaptieringHandle(Address field_address,
                                           IsolateForSandbox isolate,
                                           Tagged<HeapObject> host,
                                           uint16_t parameter_count);

V8_INLINE uint16_t GetLeaptieringEntryParameterCount(LeaptieringHandle handle);

V8_INLINE void UpdateLeaptieringEntry(LeaptieringHandle handle,
                                      Tagged<Code> new_code,
                                      Address new_entrypoint);

}  // namespace internal
}  // namespace v8

#endif  // V8_SANDBOX_LEAPTIERING_H_
