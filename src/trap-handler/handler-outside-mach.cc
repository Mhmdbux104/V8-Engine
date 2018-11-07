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

#include "mach/mach_excServer.h"
#include "src/trap-handler/handler-inside-mach.h"
#include "src/trap-handler/trap-handler-internal.h"

namespace v8 {
namespace internal {
namespace trap_handler {

namespace {
void* mach_exception_handler(void* port) {
  mach_msg_server(mach_exc_server, 2048, *reinterpret_cast<mach_port_t*>(port),
                  0);
  return 0;
}
mach_port_t exception_port = MACH_PORT_NULL;

// dispatch_source_t source;
//
// void ah_handle() {
//   printf("ah_handle\n");
//   mach_msg_size_t msg_size =
//     sizeof(union __RequestUnion__mach_exc_subsystem);
//   mach_msg_size_t reply_size =
//     sizeof(union __ReplyUnion__mach_exc_subsystem);i
//   mach_msg_header_t* msg =
//     (mach_msg_header_t*)malloc(msg_size);
//   mach_msg_header_t* reply =
//     (mach_msg_header_t*)malloc(reply_size); mach_msg_return_t rt;
//
//   rt = mach_msg(msg, MACH_RCV_MSG, 0, msg_size, exception_port, 0,
//       MACH_PORT_NULL);
//   if (rt != MACH_MSG_SUCCESS) return;
//   boolean_t result = i::trap_handler::HandleWasmTrap(msg, reply);
//   if (!result) return;
//   rt = mach_msg(reply, MACH_SEND_MSG, reply->msgh_size, 0, MACH_PORT_NULL, 0,
//   MACH_PORT_NULL);
// }
}  // namespace

bool RegisterDefaultTrapHandler() {
  mach_port_allocate(mach_task_self(), MACH_PORT_RIGHT_RECEIVE,
                     &exception_port);

  mach_port_insert_right(mach_task_self(), exception_port, exception_port,
                         MACH_MSG_TYPE_MAKE_SEND);

  task_set_exception_ports(
      mach_task_self(), EXC_MASK_BAD_ACCESS, exception_port,
      EXCEPTION_STATE | MACH_EXCEPTION_CODES, MACHINE_THREAD_STATE);

  //   source = dispatch_source_create(
  //       DISPATCH_SOURCE_TYPE_MACH_RECV, (uintptr_t)&exception_port, 0,
  //       dispatch_get_global_queue(DISPATCH_QUEUE_PRIORITY_DEFAULT, 0));
  //   dispatch_source_set_event_handler(source, ^{
  //     printf("execute block\n");
  //     ah_handle();
  //   });
  pthread_attr_t attr;
  pthread_attr_init(&attr);
  pthread_t returned_thread;
  pthread_create(&returned_thread, &attr, mach_exception_handler,
                 static_cast<void*>(&exception_port));
  return true;
}

void RemoveTrapHandler() {}

}  // namespace trap_handler
}  // namespace internal
}  // namespace v8
