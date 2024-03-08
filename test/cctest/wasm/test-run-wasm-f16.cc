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
#include "test/cctest/wasm/wasm-simd-utils.h"
#include "test/common/wasm/test-signatures.h"
#include "test/common/wasm/wasm-macro-gen.h"

namespace v8 {
namespace internal {
namespace wasm {
namespace test_run_wasm_f16 {

WASM_EXEC_TEST(F16Load) {
  WasmRunner<float> r(execution_tier);
  _Float16* memory = r.builder().AddMemoryElems<_Float16>(4);
  r.Build({WASM_F16_LOAD_MEM(WASM_ZERO)});
  r.builder().WriteMemory(&memory[0], 2.75f16);
  CHECK_EQ(2.75f, r.Call());
}

WASM_EXEC_TEST(F16Store) {
  WasmRunner<int32_t> r(execution_tier);
  _Float16* memory = r.builder().AddMemoryElems<_Float16>(4);
  r.Build({WASM_F16_STORE_MEM(WASM_ZERO, WASM_F32(2.75)), WASM_ZERO});
  r.Call();
  CHECK_EQ(r.builder().ReadMemory(&memory[0]), 2.75f16);
}

WASM_EXEC_TEST(F16x8Splat) {
  WasmRunner<int32_t, float> r(execution_tier);
  // Set up a global to hold output vector.
  _Float16* g = r.builder().AddGlobal<_Float16>(kWasmS128);
  uint8_t param1 = 0;
  r.Build({WASM_GLOBAL_SET(0, WASM_SIMD_F16x8_SPLAT(WASM_LOCAL_GET(param1))),
           WASM_ONE});

  FOR_FLOAT32_INPUTS(x) {
    r.Call(x);
    _Float16 expected = x;
    for (int i = 0; i < 8; i++) {
      _Float16 actual = LANE(g, i);
      if (std::isnan(expected)) {
        CHECK(std::isnan(actual));
      } else {
        CHECK_EQ(actual, expected);
      }
    }
  }
}

WASM_EXEC_TEST(F16x8ReplaceLane) {
  WasmRunner<int32_t> r(execution_tier);
  // Set up a global to hold input/output vector.
  _Float16* g = r.builder().AddGlobal<_Float16>(kWasmS128);
  // Build function to replace each lane with its (FP) index.
  uint8_t temp1 = r.AllocateLocal(kWasmS128);
  r.Build({WASM_LOCAL_SET(temp1, WASM_SIMD_F16x8_SPLAT(WASM_F32(3.14159f))),
           WASM_LOCAL_SET(temp1, WASM_SIMD_F16x8_REPLACE_LANE(
                                     0, WASM_LOCAL_GET(temp1), WASM_F32(0.0f))),
           WASM_LOCAL_SET(temp1, WASM_SIMD_F16x8_REPLACE_LANE(
                                     1, WASM_LOCAL_GET(temp1), WASM_F32(1.0f))),
           WASM_LOCAL_SET(temp1, WASM_SIMD_F16x8_REPLACE_LANE(
                                     2, WASM_LOCAL_GET(temp1), WASM_F32(2.0f))),
           WASM_LOCAL_SET(temp1, WASM_SIMD_F16x8_REPLACE_LANE(
                                     3, WASM_LOCAL_GET(temp1), WASM_F32(3.0f))),
           WASM_LOCAL_SET(temp1, WASM_SIMD_F16x8_REPLACE_LANE(
                                     4, WASM_LOCAL_GET(temp1), WASM_F32(4.0f))),
           WASM_LOCAL_SET(temp1, WASM_SIMD_F16x8_REPLACE_LANE(
                                     5, WASM_LOCAL_GET(temp1), WASM_F32(5.0f))),
           WASM_LOCAL_SET(temp1, WASM_SIMD_F16x8_REPLACE_LANE(
                                     6, WASM_LOCAL_GET(temp1), WASM_F32(6.0f))),
           WASM_GLOBAL_SET(0, WASM_SIMD_F16x8_REPLACE_LANE(
                                  7, WASM_LOCAL_GET(temp1), WASM_F32(7.0f))),
           WASM_ONE});

  r.Call();
  for (int i = 0; i < 8; i++) {
    CHECK_EQ(static_cast<_Float16>(i), LANE(g, i));
  }
}

WASM_EXEC_TEST(F16x8ExtractLane) {
  WasmRunner<float> r(execution_tier);
  r.AllocateLocal(kWasmF32);
  r.AllocateLocal(kWasmS128);
  r.Build({WASM_LOCAL_SET(0, WASM_SIMD_F16x8_EXTRACT_LANE(
                                 0, WASM_SIMD_F16x8_SPLAT(WASM_F32(30.5)))),
           WASM_LOCAL_SET(1, WASM_SIMD_F16x8_SPLAT(WASM_LOCAL_GET(0))),
           WASM_SIMD_F16x8_EXTRACT_LANE(1, WASM_LOCAL_GET(1))});
  CHECK_EQ(30.5, r.Call());
}

bool signbit(_Float16 f) { return base::bit_cast<int16_t>(f) & 0x8000; }

_Float16 Add(_Float16 a, _Float16 b) { return a + b; }

_Float16 Sub(_Float16 a, _Float16 b) { return a - b; }

_Float16 Mul(_Float16 a, _Float16 b) { return a * b; }

_Float16 JSMax(_Float16 x, _Float16 y) {
  if (std::isnan(x)) return x;
  if (std::isnan(y)) return y;
  return x > y ? x : y;
}

_Float16 JSMin(_Float16 x, _Float16 y) {
  if (std::isnan(x)) return x;
  if (std::isnan(y)) return y;
  return x > y ? y : x;
}

_Float16 Divide(_Float16 x, _Float16 y) {
  if (y != 0) return x / y;
  // std::numeric_limits returns 0 for all _Float16 functions,
  // so use bit cast here.
  static _Float16 qNan = base::bit_cast<_Float16>((uint16_t)0x7e00u);
  static _Float16 inf = base::bit_cast<_Float16>((uint16_t)0x7c00u);
  static _Float16 neginf = base::bit_cast<_Float16>((uint16_t)0xfc00u);
  if (x == 0 || x != x) return qNan;
  if ((x >= 0) == (signbit(y) == 0)) {
    return inf;
  }
  return neginf;
}

WASM_EXEC_TEST(F16x8Add) {
  RunF16x8BinOpTest(execution_tier, kExprF16x8Add, Add);
}

WASM_EXEC_TEST(F16x8Sub) {
  RunF16x8BinOpTest(execution_tier, kExprF16x8Sub, Sub);
}
WASM_EXEC_TEST(F16x8Mul) {
  RunF16x8BinOpTest(execution_tier, kExprF16x8Mul, Mul);
}
WASM_EXEC_TEST(F16x8Div) {
  RunF16x8BinOpTest(execution_tier, kExprF16x8Div, Divide);
}
WASM_EXEC_TEST(F16x8Min) {
  RunF16x8BinOpTest(execution_tier, kExprF16x8Min, JSMin);
}
WASM_EXEC_TEST(F16x8Max) {
  RunF16x8BinOpTest(execution_tier, kExprF16x8Max, JSMax);
}

WASM_EXEC_TEST(F16x8Pmin) {
  RunF16x8BinOpTest(execution_tier, kExprF16x8Pmin, Minimum);
}

WASM_EXEC_TEST(F16x8Pmax) {
  RunF16x8BinOpTest(execution_tier, kExprF16x8Pmax, Maximum);
}

_Float16 Abs(_Float16 a) {
  return static_cast<_Float16>(std::abs(static_cast<float>(a)));
  ;
}

_Float16 NegateF16(_Float16 a) { return -a; }

_Float16 Sqrt(_Float16 a) {
  return static_cast<_Float16>(std::sqrt(static_cast<float>(a)));
}

WASM_EXEC_TEST(F16x8Abs) {
  RunF16x8UnOpTest(execution_tier, kExprF16x8Abs, Abs);
}

WASM_EXEC_TEST(F16x8Neg) {
  RunF16x8UnOpTest(execution_tier, kExprF16x8Neg, NegateF16);
}

WASM_EXEC_TEST(F16x8Sqrt) {
  RunF16x8UnOpTest(execution_tier, kExprF16x8Sqrt, Sqrt);
}

_Float16 Ceil(_Float16 a) {
  return static_cast<_Float16>(ceilf(static_cast<float>(a)));
}

WASM_EXEC_TEST(F16x8Ceil) {
  RunF16x8UnOpTest(execution_tier, kExprF16x8Ceil, Ceil, true);
}

_Float16 Floor(_Float16 a) {
  return static_cast<_Float16>(floorf(static_cast<float>(a)));
}

WASM_EXEC_TEST(F16x8Floor) {
  RunF16x8UnOpTest(execution_tier, kExprF16x8Floor, Floor, true);
}

_Float16 Trunc(_Float16 a) {
  return static_cast<_Float16>(truncf(static_cast<float>(a)));
}

WASM_EXEC_TEST(F16x8Trunc) {
  RunF16x8UnOpTest(execution_tier, kExprF16x8Trunc, Trunc, true);
}

_Float16 NearbyInt(_Float16 a) {
  return static_cast<_Float16>(nearbyintf(static_cast<float>(a)));
}

WASM_EXEC_TEST(F16x8NearestInt) {
  RunF16x8UnOpTest(execution_tier, kExprF16x8NearestInt, NearbyInt, true);
}

}  // namespace test_run_wasm_f16
}  // namespace wasm
}  // namespace internal
}  // namespace v8
