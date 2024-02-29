// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// This file contains tests that run only on Liftoff, and each test verifies
// that the code was compiled by Liftoff. The default behavior is that each
// function is first attempted to be compiled by Liftoff, and if it fails, fall
// back to TurboFan. However we want to enforce that Liftoff is the tier that
// compiles these functions, in order to verify correctness of SIMD
// implementation in Liftoff.

#include "src/codegen/assembler-inl.h"
#include "src/wasm/wasm-opcodes.h"
#include "test/cctest/cctest.h"
#include "test/cctest/wasm/wasm-run-utils.h"
#include "test/common/wasm/test-signatures.h"
#include "test/common/wasm/wasm-macro-gen.h"

namespace v8 {
namespace internal {
namespace wasm {
namespace test_run_wasm_f16 {

TEST(F16Load) {
  WasmRunner<float> r(TestExecutionTier::kTurbofan);
  _Float16* memory = r.builder().AddMemoryElems<_Float16>(4);
  r.Build({WASM_F16_LOAD_MEM(WASM_ZERO)});
  r.builder().WriteMemory(&memory[0], 2.75f16);
  CHECK_EQ(2.75f, r.Call());
}

TEST(F16Store) {
  WasmRunner<int32_t> r(TestExecutionTier::kTurbofan);
  _Float16* memory = r.builder().AddMemoryElems<_Float16>(4);
  r.Build({WASM_F16_STORE_MEM(WASM_ZERO, WASM_F32(2.75)), WASM_ZERO});
  r.Call();
  CHECK_EQ(r.builder().ReadMemory(&memory[0]), 2.75f16);
}

}  // namespace test_run_wasm_f16
}  // namespace wasm
}  // namespace internal
}  // namespace v8
