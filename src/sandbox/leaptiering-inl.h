// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_SANDBOX_LEAPTIERING_INL_H_
#define V8_SANDBOX_LEAPTIERING_INL_H_

#include "include/v8-internal.h"
#include "src/base/atomic-utils.h"
#include "src/objects/code-inl.h"
#include "src/sandbox/leaptiering-table-inl.h"
#include "src/sandbox/leaptiering.h"

namespace v8 {
namespace internal {

V8_INLINE void InitializeLeaptieringHandle(Address field_address,
                                           IsolateForSandbox isolate,
                                           uint16_t parameter_count) {
#ifdef V8_ENABLE_SANDBOX
  LeaptieringTable::Space* space =
      isolate.GetLeaptieringSpaceFor(field_address);
  LeaptieringHandle handle =
      GetProcessWideLeaptieringTable()->AllocateAndInitializeEntry(
          space, kNullAddress, kNullAddress, parameter_count);

  // Use a Release_Store to ensure that the store of the pointer into the table
  // is not reordered after the store of the handle. Otherwise, other threads
  // may access an uninitialized table entry and crash.
  auto location = reinterpret_cast<LeaptieringHandle*>(field_address);
  base::AsAtomic32::Release_Store(location, handle);
#else
  UNREACHABLE();
#endif
}

V8_INLINE uint16_t GetLeaptieringEntryParameterCount(LeaptieringHandle handle) {
#ifdef V8_ENABLE_SANDBOX
  return GetProcessWideLeaptieringTable()->GetParameterCount(handle);
#else
  UNREACHABLE();
#endif
}

V8_INLINE void UpdateLeaptieringEntry(LeaptieringHandle handle,
                                      Tagged<Code> new_code,
                                      Address new_entrypoint) {
#ifdef V8_ENABLE_SANDBOX
  LeaptieringTable* table = GetProcessWideLeaptieringTable();

  // The parameter count of the entry must match that of the code, unless the
  // code does not assume a particular parameter count (so uses the
  // kDontAdaptArgumentsSentinel).
  SBXCHECK(new_code->parameter_count() == kDontAdaptArgumentsSentinel ||
           new_code->parameter_count() == table->GetParameterCount(handle));

  table->SetObjectAndEntrypoint(handle, new_code.ptr(), new_entrypoint);
#else
  UNREACHABLE();
#endif
}

}  // namespace internal
}  // namespace v8

#endif  // V8_SANDBOX_LEAPTIERING_INL_H_
