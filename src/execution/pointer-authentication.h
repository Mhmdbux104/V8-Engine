// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_EXECUTION_POINTER_AUTHENTICATION_H_
#define V8_EXECUTION_POINTER_AUTHENTICATION_H_

#include "include/v8.h"
#include "src/base/macros.h"
#include "src/common/globals.h"

#ifdef V8_ENABLE_CONTROL_FLOW_INTEGRITY

#ifdef V8_TARGET_ARCH_ARM64
#include "src/execution/arm64/pointer-authentication-arm64.h"
#else
#error "V8_ENABLE_CONTROL_FLOW_INTEGRITY should imply V8_TARGET_ARCH_ARM64"
#endif

#else

namespace v8 {
namespace internal {

// Dummy implementation of the PointerAuthentication class, to be used when
// CFI is not enabled.
class PointerAuthentication : public AllStatic {
 public:
  // Load return address from {pc_address}.
  V8_INLINE static Address AuthenticatePC(Address* pc_address,
                                          unsigned offset_from_sp) {
    USE(offset_from_sp);
    return *pc_address;
  }

  // Returns {pc} unmodified.
  V8_INLINE static Address StripPAC(Address pc) { return pc; }

  // Return {pc} without signing.
  V8_INLINE static Address SignPCWithSP(Address pc, Address sp) {
    USE(sp);
    return pc;
  }

  // Store {new_pc} to {pc_address} without signing.
  V8_INLINE static void ReplacePC(Address* pc_address, Address new_pc,
                                  int offset_from_sp) {
    USE(offset_from_sp);
    *pc_address = new_pc;
  }

  // Do nothing.
  V8_INLINE static void ReplaceContext(Address* pc_address, Address old_context,
                                       Address new_context) {
    USE(pc_address);
    USE(old_context);
    USE(new_context);
  }
};

}  // namespace internal
}  // namespace v8
#endif

#endif  // V8_EXECUTION_POINTER_AUTHENTICATION_H_
