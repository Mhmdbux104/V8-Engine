// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/common/code-memory-access-inl.h"

namespace v8 {
namespace internal {

#if V8_HAS_PTHREAD_JIT_WRITE_PROTECT || V8_HAS_PKU_JIT_WRITE_PROTECT
thread_local int RwxMemoryWriteScope::code_space_write_nesting_level_ = 0;
#endif  // V8_HAS_PTHREAD_JIT_WRITE_PROTECT || V8_HAS_PKU_JIT_WRITE_PROTECT

#if V8_HAS_PKU_JIT_WRITE_PROTECT

ResetPKUPermissionsForThreadSpawning::ResetPKUPermissionsForThreadSpawning() {
  if (!base::MemoryProtectionKey::IsSupported()) return;
  was_writable_ = base::MemoryProtectionKey::GetKeyPermission() ==
                  base::MemoryProtectionKey::kNoRestrictions;
  if (was_writable_) {
    base::MemoryProtectionKey::SetPermissionsForKey(
        base::MemoryProtectionKey::kDisableWrite);
  }
}

ResetPKUPermissionsForThreadSpawning::~ResetPKUPermissionsForThreadSpawning() {
  if (!base::MemoryProtectionKey::IsSupported()) return;
  if (was_writable_) {
    base::MemoryProtectionKey::SetPermissionsForKey(
        base::MemoryProtectionKey::kNoRestrictions);
  }
}
#endif  // V8_HAS_PKU_JIT_WRITE_PROTECT

RwxMemoryWriteScopeForTesting::RwxMemoryWriteScopeForTesting()
    : RwxMemoryWriteScope("For Testing") {}

RwxMemoryWriteScopeForTesting::~RwxMemoryWriteScopeForTesting() {}

}  // namespace internal
}  // namespace v8
