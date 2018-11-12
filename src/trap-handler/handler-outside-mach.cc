// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// PLEASE READ BEFORE CHANGING THIS FILE!
//
// This file implements the support code for the out of bounds signal handler.
// Nothing in here actually runs in the signal handler, but the code here
// manipulates data structures used by the signal handler so we still need to be
// careful. In order to minimize this risk, here are some rules to follow.
//
// 1. Avoid introducing new external dependencies. The files in src/trap-handler
//    should be as self-contained as possible to make it easy to audit the code.
//
// 2. Any changes must be reviewed by someone from the crash reporting
//    or security team. Se OWNERS for suggested reviewers.
//
// For more information, see https://goo.gl/yMeyUY.
//
// For the code that runs in the signal handler itself, see handler-inside.cc.

#include <dispatch/dispatch.h>
#include <mach/mach.h>

#include "mach/mach_exc.h"
#include "mach/mach_excServer.h"
#include "src/trap-handler/handler-inside-mach.h"
#include "src/trap-handler/trap-handler-internal.h"

namespace v8 {
namespace internal {
namespace trap_handler {

namespace {
mach_port_t g_exception_port = MACH_PORT_NULL;
dispatch_source_t g_source = nullptr;
dispatch_semaphore_t g_source_canceled;
}  // namespace

bool RegisterDefaultTrapHandler() {
  CHECK_EQ(g_exception_port, MACH_PORT_NULL);
  CHECK_NULL(g_source);

  kern_return_t kr = mach_port_allocate(
      mach_task_self(), MACH_PORT_RIGHT_RECEIVE, &g_exception_port);
  if (kr != KERN_SUCCESS) return false;

  kr = mach_port_insert_right(mach_task_self(), g_exception_port,
                              g_exception_port, MACH_MSG_TYPE_MAKE_SEND);
  if (kr != KERN_SUCCESS) {
    mach_port_deallocate(mach_task_self(), g_exception_port);
    return false;
  }

  kr = task_set_exception_ports(
      mach_task_self(), EXC_MASK_BAD_ACCESS, g_exception_port,
      EXCEPTION_STATE | MACH_EXCEPTION_CODES, x86_THREAD_STATE64);
  if (kr != KERN_SUCCESS) {
    mach_port_deallocate(mach_task_self(), g_exception_port);
    return false;
  }

  g_source_canceled = dispatch_semaphore_create(0);
  g_source = dispatch_source_create(
      DISPATCH_SOURCE_TYPE_MACH_RECV, g_exception_port, 0,
      dispatch_get_global_queue(DISPATCH_QUEUE_PRIORITY_DEFAULT, 0));
  if (g_source == nullptr) {
    mach_port_deallocate(mach_task_self(), g_exception_port);
    return false;
  }

  dispatch_source_set_event_handler(g_source, ^{
    mach_msg_server(mach_exc_server, sizeof(__RequestUnion__mach_exc_subsystem),
                    g_exception_port, MACH_RCV_TIMEOUT);
  });

  dispatch_source_set_cancel_handler(g_source, ^{
    CHECK_EQ(task_set_exception_ports(mach_task_self(), EXC_MASK_BAD_ACCESS,
                                      MACH_PORT_NULL, 0, 0),
             KERN_SUCCESS);
    if (g_exception_port != MACH_PORT_NULL) {
      mach_port_deallocate(mach_task_self(), g_exception_port);
      g_exception_port = MACH_PORT_NULL;
    }
    dispatch_semaphore_signal(g_source_canceled);
  });

  dispatch_resume(g_source);
  return true;
}

void RemoveTrapHandler() {
  if (g_source != nullptr) {
    dispatch_source_cancel(g_source);
    g_source = nullptr;
    dispatch_semaphore_wait(g_source_canceled, DISPATCH_TIME_FOREVER);
  }
}

}  // namespace trap_handler
}  // namespace internal
}  // namespace v8
