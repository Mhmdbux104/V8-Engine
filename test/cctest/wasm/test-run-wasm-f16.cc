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

#include "src/base/overflowing-math.h"
#include "src/codegen/assembler-inl.h"
#include "src/wasm/wasm-opcodes.h"
#include "test/cctest/cctest.h"
#include "test/cctest/wasm/wasm-run-utils.h"
#include "test/cctest/wasm/wasm-simd-utils.h"
#include "test/common/wasm/test-signatures.h"
#include "test/common/wasm/wasm-macro-gen.h"
#include "third_party/fp16/src/include/fp16.h"

namespace v8 {
namespace internal {
namespace wasm {
namespace test_run_wasm_f16 {

WASM_EXEC_TEST(F16Load) {
  i::v8_flags.experimental_wasm_fp16 = true;
  WasmRunner<float> r(TestExecutionTier::kLiftoff);
  float16* memory = r.builder().AddMemoryElems<float16>(4);
  r.Build({WASM_F16_LOAD_MEM(WASM_ZERO)});
  r.builder().WriteMemory(&memory[0], fp16_ieee_from_fp32_value(2.75));
  CHECK_EQ(2.75f, r.Call());
}

WASM_EXEC_TEST(F16Store) {
  i::v8_flags.experimental_wasm_fp16 = true;
  WasmRunner<int32_t> r(TestExecutionTier::kLiftoff);
  float16* memory = r.builder().AddMemoryElems<float16>(4);
  r.Build({WASM_F16_STORE_MEM(WASM_ZERO, WASM_F32(2.75)), WASM_ZERO});
  r.Call();
  CHECK_EQ(r.builder().ReadMemory(&memory[0]), fp16_ieee_from_fp32_value(2.75));
}

WASM_EXEC_TEST(F16x8Splat) {
  i::v8_flags.experimental_wasm_fp16 = true;
  WasmRunner<int32_t, float> r(TestExecutionTier::kLiftoff);
  // Set up a global to hold output vector.
  float16* g = r.builder().AddGlobal<float16>(kWasmS128);
  uint8_t param1 = 0;
  r.Build({WASM_GLOBAL_SET(0, WASM_SIMD_F16x8_SPLAT(WASM_LOCAL_GET(param1))),
           WASM_ONE});

  FOR_FLOAT32_INPUTS(x) {
    r.Call(x);
    float16 expected = fp16_ieee_from_fp32_value(x);
    for (int i = 0; i < 8; i++) {
      float16 actual = LANE(g, i);
      if (std::isnan(x)) {
        CHECK(isnan(actual));
      } else {
        CHECK_EQ(actual, expected);
      }
    }
  }
}

WASM_EXEC_TEST(F16x8ReplaceLane) {
  i::v8_flags.experimental_wasm_fp16 = true;
  WasmRunner<int32_t> r(TestExecutionTier::kLiftoff);
  // Set up a global to hold input/output vector.
  float16* g = r.builder().AddGlobal<float16>(kWasmS128);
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
    CHECK_EQ(fp16_ieee_from_fp32_value(i), LANE(g, i));
  }
}

WASM_EXEC_TEST(F16x8ExtractLane) {
  i::v8_flags.experimental_wasm_fp16 = true;
  WasmRunner<float> r(TestExecutionTier::kLiftoff);
  r.AllocateLocal(kWasmF32);
  r.AllocateLocal(kWasmS128);
  r.Build({WASM_LOCAL_SET(0, WASM_SIMD_F16x8_EXTRACT_LANE(
                                 0, WASM_SIMD_F16x8_SPLAT(WASM_F32(30.5)))),
           WASM_LOCAL_SET(1, WASM_SIMD_F16x8_SPLAT(WASM_LOCAL_GET(0))),
           WASM_SIMD_F16x8_EXTRACT_LANE(7, WASM_LOCAL_GET(1))});
  CHECK_EQ(30.5, r.Call());
}

#define CBIN_OP_LIST(V) \
  V(Add, +)             \
  V(Sub, -)             \
  V(Mul, *)

#define CBIN_OP(OpName, COp) \
  float OpName(float a, float b) { return a COp b; }

CBIN_OP_LIST(CBIN_OP)

#undef CBIN_OP
#undef CBIN_OP_LIST

#define BIN_OP_LIST(V) \
  V(Add, Add)          \
  V(Sub, Sub)          \
  V(Mul, Mul)          \
  V(Div, base::Divide) \
  V(Min, JSMin)        \
  V(Max, JSMax)        \
  V(Pmin, Minimum)     \
  V(Pmax, Maximum)

#define TEST_BIN_OP(WasmName, COp)                                       \
  float16 WasmName##F16(float16 a, float16 b) {                          \
    return fp16_ieee_from_fp32_value(                                    \
        COp(fp16_ieee_to_fp32_value(a), fp16_ieee_to_fp32_value(b)));    \
  }                                                                      \
  WASM_EXEC_TEST(F16x8##WasmName) {                                      \
    i::v8_flags.experimental_wasm_fp16 = true;                           \
    RunF16x8BinOpTest(TestExecutionTier::kLiftoff, kExprF16x8##WasmName, \
                      WasmName##F16);                                    \
  }

BIN_OP_LIST(TEST_BIN_OP)

#undef TEST_BIN_OP
#undef BIN_OP_LIST

#define UN_OP_LIST(V) \
  V(Abs, std::abs)    \
  V(Neg, -)           \
  V(Sqrt, std::sqrt)  \
  V(Ceil, ceilf)      \
  V(Floor, floorf)    \
  V(Trunc, truncf)    \
  V(NearestInt, nearbyintf)

#define TEST_UN_OP(WasmName, COp)                                       \
  float16 WasmName##F16(float16 a) {                                    \
    return fp16_ieee_from_fp32_value(COp(fp16_ieee_to_fp32_value(a)));  \
  }                                                                     \
  WASM_EXEC_TEST(F16x8##WasmName) {                                     \
    i::v8_flags.experimental_wasm_fp16 = true;                          \
    RunF16x8UnOpTest(TestExecutionTier::kLiftoff, kExprF16x8##WasmName, \
                     WasmName##F16);                                    \
  }

UN_OP_LIST(TEST_UN_OP)

#undef TEST_UN_OP
#undef UN_OP_LIST

#define CMP_OP_LIST(V) \
  V(Eq, ==)            \
  V(Ne, !=)            \
  V(Gt, >)             \
  V(Ge, >=)            \
  V(Lt, <)             \
  V(Le, <=)

#define TEST_CMP_OP(WasmName, COp)                                             \
  int16_t WasmName(float16 a, float16 b) {                                     \
    return fp16_ieee_to_fp32_value(a) COp fp16_ieee_to_fp32_value(b) ? -1 : 0; \
  }                                                                            \
  WASM_EXEC_TEST(F16x8##WasmName) {                                            \
    i::v8_flags.experimental_wasm_fp16 = true;                                 \
    RunF16x8CompareOpTest(TestExecutionTier::kLiftoff, kExprF16x8##WasmName,   \
                          WasmName);                                           \
  }

CMP_OP_LIST(TEST_CMP_OP)

#undef TEST_CMP_OP
#undef UN_CMP_LIST

struct FMOperation {
  const float a;
  const float b;
  const float c;
  const float fused_result;
  const float unfused_result;
};

constexpr float large_n = 1e4;
constexpr float finf = std::numeric_limits<float>::infinity();
constexpr float qNan = std::numeric_limits<float>::quiet_NaN();

// Fused Multiply-Add performs a * b + c.
static FMOperation qfma_array[] = {
    {2.0f, 3.0f, 1.0f, 7.0f, 7.0f},
    // fused: a * b + c = (positive overflow) + -inf = -inf
    // unfused: a * b + c = inf + -inf = NaN
    {large_n, large_n, -finf, -finf, qNan},
    // fused: a * b + c = (negative overflow) + inf = inf
    // unfused: a * b + c = -inf + inf = NaN
    {-large_n, large_n, finf, finf, qNan},
    // NaN
    {2.0f, 3.0f, qNan, qNan, qNan},
    // -NaN
    {2.0f, 3.0f, -qNan, qNan, qNan}};

base::Vector<const FMOperation> qfma_vector() {
  return base::ArrayVector(qfma_array);
}

// Fused Multiply-Subtract performs -(a * b) + c.
static FMOperation qfms_array[]{
    {2.0f, 3.0f, 1.0f, -5.0f, -5.0f},
    // fused: -(a * b) + c = - (positive overflow) + inf = inf
    // unfused: -(a * b) + c = - inf + inf = NaN
    {large_n, large_n, finf, finf, qNan},
    // fused: -(a * b) + c = (negative overflow) + -inf = -inf
    // unfused: -(a * b) + c = -inf - -inf = NaN
    {-large_n, large_n, -finf, -finf, qNan},
    // NaN
    {2.0f, 3.0f, qNan, qNan, qNan},
    // -NaN
    {2.0f, 3.0f, -qNan, qNan, qNan}};

base::Vector<const FMOperation> qfms_vector() {
  return base::ArrayVector(qfms_array);
}

WASM_EXEC_TEST(F16x8Qfma) {
  i::v8_flags.experimental_wasm_fp16 = true;
  WasmRunner<int32_t, float, float, float> r(TestExecutionTier::kLiftoff);
  // Set up global to hold mask output.
  float16* g = r.builder().AddGlobal<float16>(kWasmS128);
  // Build fn to splat test values, perform compare op, and write the result.
  uint8_t value1 = 0, value2 = 1, value3 = 2;
  r.Build(
      {WASM_GLOBAL_SET(0, WASM_SIMD_F16x8_QFMA(
                              WASM_SIMD_F16x8_SPLAT(WASM_LOCAL_GET(value1)),
                              WASM_SIMD_F16x8_SPLAT(WASM_LOCAL_GET(value2)),
                              WASM_SIMD_F16x8_SPLAT(WASM_LOCAL_GET(value3)))),
       WASM_ONE});
  for (FMOperation x : qfma_vector()) {
    r.Call(x.a, x.b, x.c);
    float16 expected = fp16_ieee_from_fp32_value(x.fused_result);
    for (int i = 0; i < 8; i++) {
      float16 actual = LANE(g, i);
      CheckFloat16Result(x.a, x.b, expected, actual, true /* exact */);
    }
  }
}

WASM_EXEC_TEST(F16x8Qfms) {
  i::v8_flags.experimental_wasm_fp16 = true;
  WasmRunner<int32_t, float, float, float> r(TestExecutionTier::kLiftoff);
  // Set up global to hold mask output.
  float16* g = r.builder().AddGlobal<float16>(kWasmS128);
  // Build fn to splat test values, perform compare op, and write the result.
  uint8_t value1 = 0, value2 = 1, value3 = 2;
  r.Build(
      {WASM_GLOBAL_SET(0, WASM_SIMD_F16x8_QFMS(
                              WASM_SIMD_F16x8_SPLAT(WASM_LOCAL_GET(value1)),
                              WASM_SIMD_F16x8_SPLAT(WASM_LOCAL_GET(value2)),
                              WASM_SIMD_F16x8_SPLAT(WASM_LOCAL_GET(value3)))),
       WASM_ONE});

  for (FMOperation x : qfms_vector()) {
    r.Call(x.a, x.b, x.c);
    float16 expected = fp16_ieee_from_fp32_value(x.fused_result);
    for (int i = 0; i < 8; i++) {
      float16 actual = LANE(g, i);
      CheckFloat16Result(x.a, x.b, expected, actual, true /* exact */);
    }
  }
}

// Tests both signed and unsigned conversion.
WASM_EXEC_TEST(F16x8ConvertI16x8) {
  i::v8_flags.experimental_wasm_fp16 = true;
  WasmRunner<int32_t, int32_t> r(TestExecutionTier::kLiftoff);
  // Create two output vectors to hold signed and unsigned results.
  float16* g0 = r.builder().AddGlobal<float16>(kWasmS128);
  float16* g1 = r.builder().AddGlobal<float16>(kWasmS128);
  // Build fn to splat test value, perform conversions, and write the results.
  uint8_t value = 0;
  uint8_t temp1 = r.AllocateLocal(kWasmS128);
  r.Build({WASM_LOCAL_SET(temp1, WASM_SIMD_I16x8_SPLAT(WASM_LOCAL_GET(value))),
           WASM_GLOBAL_SET(0, WASM_SIMD_UNOP(kExprF16x8SConvertI16x8,
                                             WASM_LOCAL_GET(temp1))),
           WASM_GLOBAL_SET(1, WASM_SIMD_UNOP(kExprF16x8UConvertI16x8,
                                             WASM_LOCAL_GET(temp1))),
           WASM_ONE});

  FOR_INT16_INPUTS(x) {
    r.Call(x);
    float16 expected_signed = fp16_ieee_from_fp32_value(x);
    float16 expected_unsigned =
        fp16_ieee_from_fp32_value(static_cast<uint16_t>(x));
    for (int i = 0; i < 8; i++) {
      CHECK_EQ(expected_signed, LANE(g0, i));
      CHECK_EQ(expected_unsigned, LANE(g1, i));
    }
  }
}

int16_t ConvertToInt(float16 val, bool unsigned_integer) {
  float fVal = fp16_ieee_to_fp32_value(val);
  if (isnan(val)) return 0;
  if (std::isinf(fVal)) {
    if (unsigned_integer) {
      return static_cast<uint16_t>(std::signbit(fVal) ? 0 : kMaxUInt16);
    } else {
      return static_cast<int16_t>(std::signbit(fVal) ? kMinInt16 : kMaxInt16);
    }
  }
  int intVal = static_cast<int>(fVal);
  if (unsigned_integer) {
    if (intVal > kMaxUInt16) return static_cast<uint16_t>(kMaxUInt16);
    if (intVal < 0) return 0;
    return static_cast<uint16_t>(fVal);
  } else {
    if (intVal > kMaxInt16) return static_cast<int16_t>(kMaxInt16);
    if (intVal < kMinInt16) return static_cast<int16_t>(kMinInt16);
    return static_cast<int>(fVal);
  }
}

// Tests both signed and unsigned conversion.
WASM_EXEC_TEST(I16x8ConvertF16x8) {
  i::v8_flags.experimental_wasm_fp16 = true;
  WasmRunner<int32_t, float> r(TestExecutionTier::kLiftoff);
  // Create two output vectors to hold signed and unsigned results.
  int16_t* g0 = r.builder().AddGlobal<int16_t>(kWasmS128);
  int16_t* g1 = r.builder().AddGlobal<int16_t>(kWasmS128);
  // Build fn to splat test value, perform conversions, and write the results.
  uint8_t value = 0;
  uint8_t temp1 = r.AllocateLocal(kWasmS128);
  r.Build({WASM_LOCAL_SET(temp1, WASM_SIMD_F16x8_SPLAT(WASM_LOCAL_GET(value))),
           WASM_GLOBAL_SET(0, WASM_SIMD_UNOP(kExprI16x8SConvertF16x8,
                                             WASM_LOCAL_GET(temp1))),
           WASM_GLOBAL_SET(1, WASM_SIMD_UNOP(kExprI16x8UConvertF16x8,
                                             WASM_LOCAL_GET(temp1))),
           WASM_ONE});

  FOR_FLOAT32_INPUTS(x) {
    if (!PlatformCanRepresent(x)) continue;
    r.Call(x);
    int16_t expected_signed = ConvertToInt(fp16_ieee_from_fp32_value(x), false);
    int16_t expected_unsigned =
        ConvertToInt(fp16_ieee_from_fp32_value(x), true);
    for (int i = 0; i < 8; i++) {
      CHECK_EQ(expected_signed, LANE(g0, i));
      CHECK_EQ(expected_unsigned, LANE(g1, i));
    }
  }
}

inline float16 Float32ToFloat16(float x) {
  return fp16_ieee_from_fp32_value(x);
}

WASM_EXEC_TEST(F16x8DemoteF32x4Zero) {
  i::v8_flags.experimental_wasm_fp16 = true;
  WasmRunner<int32_t, float> r(TestExecutionTier::kLiftoff);
  float16* g = r.builder().AddGlobal<float16>(kWasmS128);
  r.Build({WASM_GLOBAL_SET(
               0, WASM_SIMD_UNOP(kExprF16x8DemoteF32x4Zero,
                                 WASM_SIMD_F32x4_SPLAT(WASM_LOCAL_GET(0)))),
           WASM_ONE});

  FOR_FLOAT32_INPUTS(x) {
    r.Call(x);
    float16 expected = Float32ToFloat16(x);
    for (int i = 0; i < 4; i++) {
      float16 actual = LANE(g, i);
      CheckFloat16Result(x, x, expected, actual, true);
    }
    for (int i = 4; i < 8; i++) {
      float16 actual = LANE(g, i);
      CheckFloat16Result(x, x, 0, actual, true);
    }
  }
}

WASM_EXEC_TEST(F32x4PromoteLowF16x8) {
  i::v8_flags.experimental_wasm_fp16 = true;
  WasmRunner<int32_t, float> r(TestExecutionTier::kLiftoff);
  float* g = r.builder().AddGlobal<float>(kWasmS128);
  r.Build({WASM_GLOBAL_SET(
               0, WASM_SIMD_UNOP(kExprF32x4PromoteLowF16x8,
                                 WASM_SIMD_F16x8_SPLAT(WASM_LOCAL_GET(0)))),
           WASM_ONE});

  FOR_FLOAT32_INPUTS(x) {
    r.Call(x);
    float expected = fp16_ieee_to_fp32_value(fp16_ieee_from_fp32_value(x));
    for (int i = 0; i < 4; i++) {
      float actual = LANE(g, i);
      CheckFloatResult(x, x, expected, actual, true);
    }
  }
}

}  // namespace test_run_wasm_f16
}  // namespace wasm
}  // namespace internal
}  // namespace v8
