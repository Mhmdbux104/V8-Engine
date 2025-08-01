// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/v8-function.h"
#include "test/cctest/wasm/wasm-runner.h"
#include "test/common/wasm/test-signatures.h"
#include "test/common/wasm/wasm-macro-gen.h"

namespace v8::internal::wasm {

WASM_EXEC_TEST(ContNewResumeReturn) {
  TestSignatures sigs;
  WasmRunner<uint32_t> r(execution_tier);
  /*ModuleTypeIndex cont_index = */ r.builder().AddCont(sigs.i_v());

  constexpr uint32_t kResult = 42;

  // Build constant return function: return 42
  WasmFunctionCompiler& const_func = r.NewFunction(sigs.i_v());
  const_func.Build({WASM_I32V(kResult)});

  // Build the main test function.
  r.Build({WASM_REF_FUNC(ToByte(const_func.function_index()))});
  // r.Build({WASM_REF_FUNC(const_func.function_index()),
  // WASM_CONT_NEW(ToByte(cont_index)),
  //          WASM_RESUME(ToByte(cont_index), 0), WASM_RETURN0});

  CHECK_EQ(kResult, r.Call());
}

}  // namespace v8::internal::wasm
