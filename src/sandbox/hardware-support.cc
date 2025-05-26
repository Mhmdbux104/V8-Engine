// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/sandbox/hardware-support.h"

#include "src/base/platform/memory-protection-key.h"
#include "src/base/platform/platform.h"

namespace v8 {
namespace internal {

#ifdef V8_ENABLE_SANDBOX_HARDWARE_SUPPORT

int SandboxHardwareSupport::sandbox_pkey_ =
    base::MemoryProtectionKey::kNoMemoryProtectionKey;
int SandboxHardwareSupport::extension_pkey_ =
    base::MemoryProtectionKey::kNoMemoryProtectionKey;

// static
bool SandboxHardwareSupport::TryActivateBeforeThreadCreation() {
  DCHECK(!IsActive());

  if (!base::MemoryProtectionKey::HasMemoryProtectionKeyAPIs()) {
    return false;
  }

  sandbox_pkey_ = base::MemoryProtectionKey::AllocateKey();
  if (sandbox_pkey_ == base::MemoryProtectionKey::kNoMemoryProtectionKey) {
    return false;
  }

  extension_pkey_ = base::MemoryProtectionKey::AllocateKey();
  if (extension_pkey_ == base::MemoryProtectionKey::kNoMemoryProtectionKey) {
    base::MemoryProtectionKey::FreeKey(sandbox_pkey_);
    sandbox_pkey_ = base::MemoryProtectionKey::kNoMemoryProtectionKey;
    return false;
  }

  DCHECK(IsActive());

  EnableForCurrentThread();

  return true;
}

// static
bool SandboxHardwareSupport::IsActive() {
  DCHECK_IMPLIES(
      sandbox_pkey_ != base::MemoryProtectionKey::kNoMemoryProtectionKey,
      extension_pkey_ != base::MemoryProtectionKey::kNoMemoryProtectionKey &&
          extension_pkey_ != sandbox_pkey_);
  DCHECK_IMPLIES(
      sandbox_pkey_ == base::MemoryProtectionKey::kNoMemoryProtectionKey,
      extension_pkey_ == base::MemoryProtectionKey::kNoMemoryProtectionKey);
  return sandbox_pkey_ != base::MemoryProtectionKey::kNoMemoryProtectionKey;
}

// static
void SandboxHardwareSupport::EnableForCurrentThread() {
  if (!IsActive()) return;

  // Signal handlers may run without access to any non-default pkeys (for
  // example on older Linux kernels). As such, they must all be registered with
  // SA_ONSTACK and we must have an alternative stack available. Otherwise,
  // they will immediately segfault as they cannot access the stack (to which
  // we assign a pkey below). Here we ensure that an alternative stack is
  // available for the main thread (which is currently the only thread that
  // uses a stack with a non-default pkey).
  // Note: this should happen before we assign a pkey to the stack below in
  // case a signal is ever delivered between these two operations.
  base::OS::EnsureAlternativeSignalStackIsAvailableForCurrentThread();

  // The current hardware sandboxing prototype still requires full write access
  // to the regular stack in sandboxed mode. To support that, we need to assign
  // the extension_pkey_ to it here. For now, only the main thread should ever
  // execute sandboxed code, but in the future we might have to do the same for
  // other thread's stacks.
  CHECK(
      base::MemoryProtectionKey::SetKeyForCurrentThreadsStack(extension_pkey_));
}

// static
void SandboxHardwareSupport::RegisterSandboxMemory(Address addr, size_t size) {
  if (!IsActive()) return;

  CHECK(base::MemoryProtectionKey::SetPermissionsAndKey(
      {addr, size}, v8::PageAllocator::Permission::kNoAccess, sandbox_pkey_));
}

void SandboxHardwareSupport::RegisterUnsafeSandboxExtensionMemory(Address addr,
                                                                  size_t size) {
  if (!IsActive()) return;

  // TODO(saelo): do we want to do this here?
  addr = RoundDown(addr, 0x1000);
  CHECK(base::MemoryProtectionKey::SetPermissionsAndKey(
      {addr, size}, v8::PageAllocator::Permission::kReadWrite,
      extension_pkey_));
}

// static
void SandboxHardwareSupport::RegisterReadOnlyMemoryInsideSandbox(
    Address addr, size_t size, PageAllocator::Permission perm) {
  if (!IsActive()) return;

  // Reset the pkey of the read-only page to the default pkey, since some
  // SBXCHECKs will safely read read-only data from the heap.
  CHECK(base::MemoryProtectionKey::SetPermissionsAndKey(
      {addr, size}, perm, base::MemoryProtectionKey::kDefaultProtectionKey));
}

// static
void SandboxHardwareSupport::EnterSandboxedExecutionModeForCurrentThread() {
  if (!IsActive()) return;

  DCHECK_EQ(CurrentSandboxingMode(), CodeSandboxingMode::kUnsandboxed);
  base::MemoryProtectionKey::SetPermissionsForKey(
      base::MemoryProtectionKey::kDefaultProtectionKey,
      base::MemoryProtectionKey::Permission::kDisableWrite);
}

// static
void SandboxHardwareSupport::ExitSandboxedExecutionModeForCurrentThread() {
  if (!IsActive()) return;

  base::MemoryProtectionKey::SetPermissionsForKey(
      base::MemoryProtectionKey::kDefaultProtectionKey,
      base::MemoryProtectionKey::Permission::kNoRestrictions);
}

// static
CodeSandboxingMode SandboxHardwareSupport::CurrentSandboxingMode() {
  if (base::MemoryProtectionKey::GetKeyPermission(
          base::MemoryProtectionKey::kDefaultProtectionKey) ==
      base::MemoryProtectionKey::Permission::kDisableWrite) {
    return CodeSandboxingMode::kSandboxed;
  } else {
    return CodeSandboxingMode::kUnsandboxed;
  }
}

#ifdef DEBUG
// DisallowSandboxAccess scopes can be arbitrarily nested and even attached to
// heap-allocated objects (so their lifetime isn't necessarily tied to a stack
// frame). For that to work correctly, we need to track the activation count in
// a per-thread global variable.
thread_local unsigned disallow_sandbox_access_activation_counter_ = 0;
// AllowSandboxAccess scopes on the other hand cannot be nested. There must be
// at most a single one active at any point in time. These are supposed to only
// be used for short sequences of code that's otherwise running with an active
// DisallowSandboxAccess scope.
thread_local bool has_active_allow_sandbox_access_scope_ = false;

DisallowSandboxAccess::DisallowSandboxAccess() {
  pkey_ = SandboxHardwareSupport::sandbox_pkey_;
  if (pkey_ == base::MemoryProtectionKey::kNoMemoryProtectionKey) {
    return;
  }

  // Using a DisallowSandboxAccess inside an AllowSandboxAccess isn't currently
  // allowed, but we could add support for that in the future if needed.
  DCHECK_WITH_MSG(!has_active_allow_sandbox_access_scope_,
                  "DisallowSandboxAccess cannot currently be nested inside an "
                  "AllowSandboxAccess");

  if (disallow_sandbox_access_activation_counter_ == 0) {
    DCHECK_EQ(base::MemoryProtectionKey::GetKeyPermission(pkey_),
              base::MemoryProtectionKey::Permission::kNoRestrictions);
    base::MemoryProtectionKey::SetPermissionsForKey(
        pkey_, base::MemoryProtectionKey::Permission::kDisableAccess);
  }
  disallow_sandbox_access_activation_counter_ += 1;
}

DisallowSandboxAccess::~DisallowSandboxAccess() {
  if (pkey_ == base::MemoryProtectionKey::kNoMemoryProtectionKey) {
    return;
  }

  DCHECK_NE(disallow_sandbox_access_activation_counter_, 0);
  disallow_sandbox_access_activation_counter_ -= 1;
  if (disallow_sandbox_access_activation_counter_ == 0) {
    DCHECK_EQ(base::MemoryProtectionKey::GetKeyPermission(pkey_),
              base::MemoryProtectionKey::Permission::kDisableAccess);
    base::MemoryProtectionKey::SetPermissionsForKey(
        pkey_, base::MemoryProtectionKey::Permission::kNoRestrictions);
  }
}

AllowSandboxAccess::AllowSandboxAccess() {
  if (disallow_sandbox_access_activation_counter_ == 0) {
    // This means that either scope enforcement is disabled due to a lack of
    // PKEY support on the system or that there is no active
    // DisallowSandboxAccess. In both cases, we don't need to do anything here
    // and this scope object is just a no-op.
    pkey_ = base::MemoryProtectionKey::kNoMemoryProtectionKey;
    return;
  }

  DCHECK_WITH_MSG(!has_active_allow_sandbox_access_scope_,
                  "AllowSandboxAccess scopes cannot be nested");
  has_active_allow_sandbox_access_scope_ = true;

  pkey_ = SandboxHardwareSupport::sandbox_pkey_;
  // We must have an active DisallowSandboxAccess so PKEYs must be supported.
  DCHECK_NE(pkey_, base::MemoryProtectionKey::kNoMemoryProtectionKey);

  DCHECK_EQ(base::MemoryProtectionKey::GetKeyPermission(pkey_),
            base::MemoryProtectionKey::Permission::kDisableAccess);
  base::MemoryProtectionKey::SetPermissionsForKey(
      pkey_, base::MemoryProtectionKey::Permission::kNoRestrictions);
}

AllowSandboxAccess::~AllowSandboxAccess() {
  if (pkey_ == base::MemoryProtectionKey::kNoMemoryProtectionKey) {
    // There was no DisallowSandboxAccess scope active when this
    // AllowSandboxAccess scope was created, and we don't expect one to have
    // been created in the meantime.
    DCHECK_EQ(disallow_sandbox_access_activation_counter_, 0);
    return;
  }

  // There was an active DisallowSandboxAccess scope when this
  // AllowSandboxAccess scope was created, and we expect it to still be there.
  DCHECK_GT(disallow_sandbox_access_activation_counter_, 0);

  DCHECK(has_active_allow_sandbox_access_scope_);
  has_active_allow_sandbox_access_scope_ = false;

  DCHECK_EQ(base::MemoryProtectionKey::GetKeyPermission(pkey_),
            base::MemoryProtectionKey::Permission::kNoRestrictions);
  base::MemoryProtectionKey::SetPermissionsForKey(
      pkey_, base::MemoryProtectionKey::Permission::kDisableAccess);
}
#endif  // DEBUG

#endif  // V8_ENABLE_SANDBOX_HARDWARE_SUPPORT

}  // namespace internal
}  // namespace v8
