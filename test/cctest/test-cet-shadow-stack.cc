// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/v8-external.h"
#include "include/v8-function.h"
#include "include/v8-isolate.h"
#include "include/v8-local-handle.h"
#include "include/v8-template.h"
#include "src/base/win32-headers.h"
#include "src/init/v8.h"
#include "test/cctest/cctest.h"

namespace {

void* return_address;

// Bug() simulates a ROP. The first time we are called we save the
// address we will return to and return to it (like a normal function
// call). The second time we return to the saved address. If called
// from a different function the second time, this redirects control
// flow and should be different from the return address in the shadow
// stack.
NOINLINE void Bug() {
  void* pvAddressOfReturnAddress = base::Stack::GetCurrentStackPosition();
  if (!return_address) {
    return_address = *reinterpret_cast<void**>(pvAddressOfReturnAddress);
  } else {
    *reinterpret_cast<void**>(pvAddressOfReturnAddress) = return_address;
  }
}

NOINLINE void A() { Bug(); }

NOINLINE void B() { Bug(); }

}  // namespace

UNINITIALIZEDTEST(CETShadowStack) {
  if (base::OS::IsHardwareEnforcedShadowStacksEnabled()) {
    A();
    // TODO(mvstanton): Mark that B() should fail with an uncatchable exception.
    B();
  }
}
