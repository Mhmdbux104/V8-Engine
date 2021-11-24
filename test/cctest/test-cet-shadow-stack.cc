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
V8_NOINLINE void Bug() {
  void* pvAddressOfReturnAddress = _AddressOfReturnAddress();
  if (!return_address) {
    return_address = *reinterpret_cast<void**>(pvAddressOfReturnAddress);
  } else {
    *reinterpret_cast<void**>(pvAddressOfReturnAddress) = return_address;
  }
}

V8_NOINLINE void A() { Bug(); }

V8_NOINLINE void B() { Bug(); }

}  // namespace

UNINITIALIZED_TEST(CETShadowStack) {
  if (base::OS::IsHardwareEnforcedShadowStacksEnabled()) {
    A();
    // TODO(mvstanton): Mark that B() should fail with an uncatchable exception.
    B();
  }
}

namespace v8 {
namespace internal {

TEST(CETSimpleFunctions) {
  if (!i::FLAG_use_ic) return;
  if (i::FLAG_always_opt) return;
  FLAG_allow_natives_syntax = true;

  CcTest::InitializeVM();
  {
    LocalContext context;
    v8::HandleScope scope(context->GetIsolate());
    // Eager deopt within function.
    CompileRun(
        "function foo(a) { return a.x; };"
        "%PrepareFunctionForOptimization(foo);"
        "let a = { x : 3 };"
        "foo(a); foo(a);"
        "%OptimizeFunctionOnNextCall(foo);"
        "foo(a);"
        "foo({ y : 3, x : 3 });");
  }
  {
    LocalContext context;
    v8::HandleScope scope(context->GetIsolate());
    // Eager deopt in an inlined function.
    CompileRun(
        "function bar(a) { return a.x; }"
        "function foo(a) { return bar(a); };"
        "%PrepareFunctionForOptimization(bar);"
        "%PrepareFunctionForOptimization(foo);"
        "let a = { x : 3 };"
        "foo(a); foo(a);"
        "%OptimizeFunctionOnNextCall(foo);"
        "foo(a);"
        "foo({ y : 3, x : 3 });");
  }
  printf("success\n");
}
}  // namespace internal
}  // namespace v8
