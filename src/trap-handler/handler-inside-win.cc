// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// PLEASE READ BEFORE CHANGING THIS FILE!
//
// This file implements the out of bounds signal handler for
// WebAssembly. Exception handlers are notoriously difficult to get
// right, and getting it wrong can lead to security
// vulnerabilities. In order to minimize this risk, here are some
// rules to follow.
//
// 1. Do not introduce any new external dependencies. This file needs
//    to be self contained so it is easy to audit everything that a
//    signal handler might do.
//
// 2. Any changes must be reviewed by someone from the crash reporting
//    or security team. See OWNERS for suggested reviewers.
//
// For more information, see https://goo.gl/yMeyUY.
//
// This file contains most of the code that actually runs in an exception
// handler context. Some additional code is used both inside and outside the
// signal handler. This code can be found in handler-shared.cc.

#include "src/trap-handler/trap-handler-internal.h"

namespace v8 {
namespace internal {
namespace trap_handler {

bool TryHandleWebAssemblySignalWindows(LPEXCEPTION_POINTERS exception) {
  LeaveWasmScope scope;
  if (!scope.WasThreadInWasm()) {
    return false;
  }

  const PEXCEPTION_RECORD exception_record = exception->ExceptionRecord;

  if (exception_record->ExceptionCode != EXCEPTION_ACCESS_VIOLATION) {
    return false;
  }

  uintptr_t const fault_addr =
      reinterpret_cast<uintptr_t>(exception_record->ExceptionAddress);
  uintptr_t landing_pad = 0;

  if (TryFindLandingPad(fault_addr, &landing_pad)) {
    PCONTEXT context = exception->ContextRecord;
    context->Rip = landing_pad;
    return true;
  }

  return false;
}

LONG UnhandledExceptionFilter(LPEXCEPTION_POINTERS exception) {
  if (!TryHandleWebAssemblyTrapWindows(exception)) {
    return EXCEPTION_CONTINUE_EXECUTION;
  }
  return EXCEPTION_CONTINUE_SEARCH;
}

}  // namespace trap_handler
}  // namespace internal

bool TryHandleWebAssemblySignalWindows(LPEXCEPTION_POINTERS exception) {
  return internal::trap_handler::TryHandleWebAssemblySignalWindows(exception);
}
}  // namespace v8
