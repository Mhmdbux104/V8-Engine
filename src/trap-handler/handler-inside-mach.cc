// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// PLEASE READ BEFORE CHANGING THIS FILE!
//
// This file implements the out of bounds trap handler for
// WebAssembly. Exception handlers are notoriously difficult to get
// right, and getting it wrong can lead to security
// vulnerabilities. In order to minimize this risk, here are some
// rules to follow.
//
// 1. Do not introduce any new external dependencies. This file needs
//    to be self contained so it is easy to audit everything that a
//    trap handler might do.
//
// 2. Any changes must be reviewed by someone from the crash reporting
//    or security team. See OWNERS for suggested reviewers.
//
// For more information, see https://goo.gl/yMeyUY.
//
// This file contains most of the code that actually runs in an exception
// handler context. Some additional code is used both inside and outside the
// trap handler. This code can be found in handler-shared.cc.

#include "src/trap-handler/handler-inside-mach.h"

#include <mach/exception_types.h>
#include <mach/mach.h>

#include "mach/mach_excServer.h"
#include "src/trap-handler/trap-handler-internal.h"
#include "src/trap-handler/trap-handler.h"

kern_return_t catch_mach_exception_raise(mach_port_t exception_port,
                                         mach_port_t thread, mach_port_t task,
                                         exception_type_t exception,
                                         mach_exception_data_t code,
                                         mach_msg_type_number_t codeCnt) {
  // We need this function to implement the interface, but we do not handle any
  // exceptions here.
  return KERN_FAILURE;
}

kern_return_t catch_mach_exception_raise_state(
    mach_port_t exception_port, exception_type_t exception,
    const mach_exception_data_t code, mach_msg_type_number_t codeCnt,
    int* flavor, const thread_state_t old_state,
    mach_msg_type_number_t old_stateCnt, thread_state_t new_state,
    mach_msg_type_number_t* new_stateCnt) {
  // We expect an x86_thraed_state_t here, we cannot handle anything else.
  if (*flavor != x86_THREAD_STATE) {
    return KERN_FAILURE;
  }

  if (i::trap_handler::TryHandleWasmTrap(
          exception_port, exception, code, codeCnt, flavor,
          reinterpret_cast<x86_thread_state_t*>(old_state), old_stateCnt,
          new_state, new_stateCnt)) {
    return KERN_SUCCESS;
  }
  return KERN_FAILURE;
}

kern_return_t catch_mach_exception_raise_state_identity(
    mach_port_t exception_port, mach_port_t thread, mach_port_t task,
    exception_type_t exception, mach_exception_data_t code,
    mach_msg_type_number_t codeCnt, int* flavor, thread_state_t old_state,
    mach_msg_type_number_t old_stateCnt, thread_state_t new_state,
    mach_msg_type_number_t* new_stateCnt) {
  // We need this function to implement the interface, but we do not handle any
  // exceptions here.
  return KERN_FAILURE;
}

namespace v8 {
namespace internal {
namespace trap_handler {

bool TryHandleWasmTrap(mach_port_t exception_port, exception_type_t exception,
                       const mach_exception_data_t code,
                       mach_msg_type_number_t code_count, int* flavor,
                       const x86_thread_state_t* old_state,
                       mach_msg_type_number_t old_state_count,
                       thread_state_t new_state,
                       mach_msg_type_number_t* new_state_count) {
  // TODO(ahaas): Check if the exception happened within WebAssembly code.

  if (exception != EXC_BAD_ACCESS) {
    return false;
  }

  if (old_state->tsh.flavor != x86_THREAD_STATE64) {
    // We did not get the right kind of state, we cannot do anything here.
    return false;
  }

  if (old_state_count > *new_state_count) {
    // Not enough memory was allocated to set a new state. I don't think that
    // this can happen, but better safe than sorry.
    return false;
  }

  uintptr_t fault_addr = static_cast<uintptr_t>(old_state->uts.ts64.__rip);
  uintptr_t landing_pad = 0;

  if (TryFindLandingPad(fault_addr, &landing_pad)) {
    // We found a landing pad, so now we have to create a new state where the
    // thread can continue.
    memcpy(new_state, old_state, sizeof(x86_thread_state_t));
    *new_state_count = old_state_count;
    reinterpret_cast<x86_thread_state_t*>(new_state)->uts.ts64.__rip =
        landing_pad;
    return true;
  }

  return false;
}

}  // namespace trap_handler
}  // namespace internal
}  // namespace v8
