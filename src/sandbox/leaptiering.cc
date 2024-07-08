// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/sandbox/leaptiering.h"

#include "src/objects/code-inl.h"
#include "src/sandbox/leaptiering-table-inl.h"

#ifdef V8_ENABLE_SANDBOX

namespace v8 {
namespace internal {

void UpdateLeaptieringEntry(LeaptieringHandle handle, Tagged<Code> new_code,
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

#endif  // V8_ENABLE_SANDBOX
