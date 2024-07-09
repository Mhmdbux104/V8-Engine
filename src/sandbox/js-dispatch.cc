// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/sandbox/js-dispatch.h"

#include "src/objects/code-inl.h"
#include "src/sandbox/js-dispatch-table-inl.h"

#ifdef V8_ENABLE_SANDBOX

namespace v8 {
namespace internal {

void UpdateLeaptieringEntry(JSDispatchHandle handle, Tagged<Code> new_code,
                            Address new_entrypoint) {
#ifdef V8_ENABLE_SANDBOX
  JSDispatchTable* table = GetProcessWideJSDispatchTable();
  table->SetCode(handle, new_code);
#else
  UNREACHABLE();
#endif
}

}  // namespace internal
}  // namespace v8

#endif  // V8_ENABLE_SANDBOX
