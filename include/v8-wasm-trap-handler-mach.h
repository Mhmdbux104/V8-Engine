// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_TRAP_HANDLER_MACH_H_
#define V8_WASM_TRAP_HANDLER_MACH_H_

#include <mach/exception_types.h>
#include <mach/mach.h>

namespace v8 {
/**
 * This function determines whether a memory access violation has been an
 * out-of-bounds memory access in WebAssembly. If so, it will modify the
 * new_state parameter and add a return address where the execution can
 * continue after the exception handling, and return true. Otherwise, false
 * will be returned.
 *
 * The parameters to this function correspond to those passed to a mach
 * exception handler. Use this function only on MacOSX.
 */
bool TryHandleWebAssemblyTrapMach(
    mach_port_t exception_port, exception_type_t exception,
    const mach_exception_data_t code, mach_msg_type_number_t code_count,
    int* flavor, const x86_thread_state64_t* old_state,
    mach_msg_type_number_t old_state_count, x86_thread_state64_t* new_state,
    mach_msg_type_number_t* new_state_count);

}  // namespace v8
#endif  // V8_WASM_TRAP_HANDLER_MACH_H_
