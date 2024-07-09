// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_SANDBOX_JS_DISPATCH_INL_H_
#define V8_SANDBOX_JS_DISPATCH_INL_H_

#include "include/v8-internal.h"
#include "src/base/atomic-utils.h"
#include "src/sandbox/js-dispatch-table-inl.h"
#include "src/sandbox/js-dispatch.h"

namespace v8 {
namespace internal {

V8_INLINE void InitializeLeaptieringHandle(Address field_address,
                                           IsolateForSandbox isolate,
                                           uint16_t parameter_count) {
#ifdef V8_ENABLE_SANDBOX
  JSDispatchTable::Space* space =
      isolate.GetJSDispatchTableSpaceFor(field_address);
  JSDispatchHandle handle =
      GetProcessWideJSDispatchTable()->AllocateAndInitializeEntry(
          space, parameter_count);

  // Use a Release_Store to ensure that the store of the pointer into the table
  // is not reordered after the store of the handle. Otherwise, other threads
  // may access an uninitialized table entry and crash.
  auto location = reinterpret_cast<JSDispatchHandle*>(field_address);
  base::AsAtomic32::Release_Store(location, handle);
#else
  UNREACHABLE();
#endif
}

V8_INLINE uint16_t GetLeaptieringEntryParameterCount(JSDispatchHandle handle) {
#ifdef V8_ENABLE_SANDBOX
  return GetProcessWideJSDispatchTable()->GetParameterCount(handle);
#else
  UNREACHABLE();
#endif
}

}  // namespace internal
}  // namespace v8

#endif  // V8_SANDBOX_JS_DISPATCH_INL_H_
