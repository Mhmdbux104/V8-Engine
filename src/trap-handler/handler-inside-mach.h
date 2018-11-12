// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_TRAP_HANDLER_HANDLER_INSIDE_MACH_H_
#define V8_TRAP_HANDLER_HANDLER_INSIDE_MACH_H_

#include <mach/mach.h>

#include "src/base/macros.h"

namespace v8 {
namespace internal {
namespace trap_handler {

bool TryHandleWasmTrap(mach_port_t exception_port, exception_type_t exception,
                       const mach_exception_data_t code,
                       mach_msg_type_number_t code_count, int* flavor,
                       const x86_thread_state64_t* old_state,
                       mach_msg_type_number_t old_state_count,
                       x86_thread_state64_t* new_state,
                       mach_msg_type_number_t* new_state_count);

}  // namespace trap_handler
}  // namespace internal
}  // namespace v8

#endif  // V8_TRAP_HANDLER_HANDLER_INSIDE_MACH_H_
