// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_SANDBOX_HARDWARE_SUPPORT_H_
#define V8_SANDBOX_HARDWARE_SUPPORT_H_

#include "include/v8-platform.h"
#include "src/common/globals.h"
#include "src/sandbox/code-sandboxing-mode.h"

namespace v8 {
namespace internal {

#ifdef V8_ENABLE_SANDBOX_HARDWARE_SUPPORT

class V8_EXPORT_PRIVATE SandboxHardwareSupport {
 public:
  // Try to active hardware sandboxing support. This will attempt to allocate
  // the memory protection keys needed for sandbox hardware support.
  //
  // This function should be called once before any threads are created so that
  // new threads inherit access to the new pkeys.
  //
  // This function returns true on success, false otherwise. It can generally
  // fail for one of two reasons:
  //   1. the current system doesn't support memory protection keys, or
  //   2. there are no allocatable memory protection keys left.
  static bool TryActivateBeforeThreadCreation();

  // Returns true if sandbox hardware support is active.
  //
  // This will return true iff TryActivateBeforeThreadCreation() was called
  // before and succeeded in allocating the memory protection keys.
  static bool IsActive();

  // Enable sandbox hardware support for the current thread.
  //
  // Any thread that wishes to use EnterSandbox/ExitSandbox must first call
  // this function. Internally, this will ensure that the thread's stack memory
  // is correctly set up for hardware sandboxing.
  static void EnableForCurrentThread();

  // Register the memory for the sandbox.
  //
  // This will set up the memory protection keys for the sandbox address space.
  static void RegisterSandboxMemory(Address addr, size_t size);

  // Make additional out-of-sandbox memory accessible to sandboxed code.
  //
  // Any use of this function should be considered to be a temporary exception
  // and be accompanied with a comment describing how and when to get rid of it
  // (ideally linking to a bug). Eventually, for hardware sandbox support to
  // become robust, there must be no remaining uses of this function.
  static void RegisterUnsafeSandboxExtensionMemory(Address addr, size_t size);

  // Register read-only memory inside the sandbox.
  // Currently read-only in-sandbox memory is still accessible even with an
  // active DisallowSandboxAccess scope, and this function configures the
  // memory protection keys accordingly.
  static void RegisterReadOnlyMemoryInsideSandbox(
      Address addr, size_t size, PageAllocator::Permission current_permissions);

  // Enter and exit sandboxed execution mode for the current thread.
  //
  // When in sandboxed execution mode, out-of-sandbox memory is no longer
  // writable by the current thread (with the exception of "extension" memory
  // registered via RegisterUnsafeSandboxExtensionMemory). This is achieved by
  // removing write access for the default PKEY (key zero).
  static void EnterSandboxedExecutionModeForCurrentThread();
  static void ExitSandboxedExecutionModeForCurrentThread();

  // Returns the sandboxing mode of the current thread.
  static CodeSandboxingMode CurrentSandboxingMode();

  // For use in generated code.
  static Address is_active_flag_address() {
    return reinterpret_cast<Address>(&is_active_);
  }

 private:
  friend class DisallowSandboxAccess;
  friend class AllowSandboxAccess;

  // This PKEY is used for all (writable) memory inside the sandbox. It can be
  // used for two different purposes:
  //
  // 1. To allow write access to in-sandbox memory while removing write access
  //    to (most of) the remaining memory of the process (by disabling write
  //    access to the default PKEY) when executing sandboxed code.
  //
  // 2. To remove read access from (untrusted) in-sandbox memory. This can be
  //    used to get a certain level of guarantees that code cannot be influenced
  //    by attacker-controlled data. See DisallowSandboxAccess.
  //
  static int sandbox_pkey_;

  // This PKEY is used for out-of-sandbox memory that must still be writable
  // even to sandboxed code. An example of such memory is the main thread's
  // stack, which must be at least partially writable by sandboxed code. This
  // key therefore effectively extends the sandbox.
  //
  // Ideally, at some point in the future this key will no longer be needed so
  // that sandboxed code cannot write to any out-of-sandbox memory.
  static int extension_pkey_;

  static bool is_active_;
};
#endif  // V8_ENABLE_SANDBOX_HARDWARE_SUPPORT

// Enter sandboxed execution mode.
//
// If hardware sandbox support is active, this will disallow write access to
// non-sandbox memory for the current thread until ExitSandbox() is called.
// The exception to this is memory registered via
// RegisterUnsafeSandboxExtensionMemory, which at the moment for example
// includes the main thread's stack memory.
inline void EnterSandbox() {
#ifdef V8_ENABLE_SANDBOX_HARDWARE_SUPPORT
  SandboxHardwareSupport::EnterSandboxedExecutionModeForCurrentThread();
#endif
}

// Exit sandboxed execution mode.
//
// This will re-enable write access to out-of-sandbox memory.
inline void ExitSandbox() {
#ifdef V8_ENABLE_SANDBOX_HARDWARE_SUPPORT
  SandboxHardwareSupport::ExitSandboxedExecutionModeForCurrentThread();
#endif
}

// Scope object to enter sandboxed execution mode during its lifetime.
class V8_NODISCARD V8_ALLOW_UNUSED SandboxedExecutionScope {
 public:
  SandboxedExecutionScope() {
    // Workaround: in a component build where the call to ExitSandbox goes to a
    // different shared object, the loader needs to resolve the symbol and
    // patch the PLT/GOT the first time the function is called. This, however,
    // is not possible if we're running in sandboxed execution mode as the
    // GOT is not writable. As such, here we invoke the function once before
    // entering sandboxed execution mode to make sure that it is available in
    // the PLT/GOT afterwards.
    // TODO(saelo): find a better solution for this.
    ExitSandbox();

    EnterSandbox();
  }
  ~SandboxedExecutionScope() { ExitSandbox(); }

  SandboxedExecutionScope(const SandboxedExecutionScope&) = delete;
  SandboxedExecutionScope& operator=(const SandboxedExecutionScope&) = delete;
};

// Scope object to document and enforce that code does not access in-sandbox
// data. This provides a certain level of guarantees that code cannot be
// influenced by (possibly) attacker-controlled data inside the sandbox.
// In DEBUG builds with sandbox hardware support enabled, this property is
// enforced at runtime by removing read and write access to the sandbox address
// space. The only exception are read-only pages, which will still be readable.
//
// These scopes can be arbitrarily nested and can be allocated both on the
// stack and on the heap. Sandbox access will be disallowed as long as at least
// one scope remains active.
class V8_NODISCARD V8_ALLOW_UNUSED DisallowSandboxAccess {
 public:
#if defined(DEBUG) && defined(V8_ENABLE_SANDBOX_HARDWARE_SUPPORT)
  DisallowSandboxAccess();
  ~DisallowSandboxAccess();

  // Copying and assigning these scope objects is not allowed as it would not
  // work correctly.
  DisallowSandboxAccess(const DisallowSandboxAccess&) = delete;
  DisallowSandboxAccess& operator=(const DisallowSandboxAccess&) = delete;

 private:
  int pkey_;
#endif  // DEBUG && V8_ENABLE_SANDBOX_HARDWARE_SUPPORT
};

// Scope object to grant a temporary exception from a DisallowSandboxAccess.
// This scope object will re-enable access to in-sandbox memory during its
// lifetime even if one or more DisallowSandboxAccess scopes are currently
// active. However, in contrast to DisallowSandboxAccess these scopes cannot be
// nested and should only be used sparingly and for short durations. It is also
// currently not possible to have have another DisallowSandboxAccess inside an
// AllowSandboxAccess scope, although that could be implemented if needed.
class V8_NODISCARD V8_ALLOW_UNUSED AllowSandboxAccess {
 public:
#if defined(DEBUG) && defined(V8_ENABLE_SANDBOX_HARDWARE_SUPPORT)
  AllowSandboxAccess();
  ~AllowSandboxAccess();

  // Copying and assigning these scope objects is not allowed as it would not
  // work correctly.
  AllowSandboxAccess(const AllowSandboxAccess&) = delete;
  AllowSandboxAccess& operator=(const AllowSandboxAccess&) = delete;

 private:
  int pkey_;
#endif  // DEBUG && V8_ENABLE_SANDBOX_HARDWARE_SUPPORT
};

}  // namespace internal
}  // namespace v8

#endif  // V8_SANDBOX_HARDWARE_SUPPORT_H_
