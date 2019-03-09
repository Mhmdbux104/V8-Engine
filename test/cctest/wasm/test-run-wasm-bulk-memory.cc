// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "test/cctest/cctest.h"
#include "test/cctest/wasm/wasm-run-utils.h"
#include "test/common/wasm/wasm-macro-gen.h"

namespace v8 {
namespace internal {
namespace wasm {

namespace {
void CheckMemoryEqualsFollowedByZeroes(TestingModuleBuilder& builder,
                                       const std::vector<byte>& expected) {
  const byte* start = builder.raw_mem_start<byte>();
  const byte* end = builder.raw_mem_end<byte>();
  size_t size = end - start;
  CHECK_LT(expected.size(), size);
  for (size_t i = 0; i < expected.size(); ++i) {
    CHECK_EQ(expected[i], start[i]);
  }
  for (size_t i = expected.size(); i < size; ++i) {
    CHECK_EQ(0, start[i]);
  }
}
}  // namespace

WASM_EXEC_TEST(MemoryFill) {
  EXPERIMENTAL_FLAG_SCOPE(bulk_memory);
  WasmRunner<int32_t, int32_t, int32_t, int32_t> r(execution_tier);
  r.builder().AddMemory(kWasmPageSize);
  BUILD(
      r,
      WASM_MEMORY_FILL(WASM_GET_LOCAL(0), WASM_GET_LOCAL(1), WASM_GET_LOCAL(2)),
      kExprI32Const, 0);
  r.Call(1, 33, 5);
  CheckMemoryEqualsFollowedByZeroes(r.builder(), {0, 33, 33, 33, 33, 33});

  r.Call(4, 66, 4);
  CheckMemoryEqualsFollowedByZeroes(r.builder(),
                                    {0, 33, 33, 33, 66, 66, 66, 66});

  // Fill 0 bytes does nothing.
  r.Call(4, 66, 0);
  CheckMemoryEqualsFollowedByZeroes(r.builder(),
                                    {0, 33, 33, 33, 66, 66, 66, 66});

  // Fill 0 at end of memory region is OK.
  r.Call(kWasmPageSize, 66, 0);
}

WASM_EXEC_TEST(MemoryFillValueWrapsToByte) {
  EXPERIMENTAL_FLAG_SCOPE(bulk_memory);
  WasmRunner<int32_t, int32_t, int32_t, int32_t> r(execution_tier);
  r.builder().AddMemory(kWasmPageSize);
  BUILD(
      r,
      WASM_MEMORY_FILL(WASM_GET_LOCAL(0), WASM_GET_LOCAL(1), WASM_GET_LOCAL(2)),
      kExprI32Const, 0);
  r.Call(0, 1000, 3);
  const byte expected = 1000 & 255;
  CheckMemoryEqualsFollowedByZeroes(r.builder(),
                                    {expected, expected, expected});
}

WASM_EXEC_TEST(MemoryFillOutOfBoundsData) {
  EXPERIMENTAL_FLAG_SCOPE(bulk_memory);
  WasmRunner<int32_t, int32_t, int32_t, int32_t> r(execution_tier);
  r.builder().AddMemory(kWasmPageSize);
  BUILD(
      r,
      WASM_MEMORY_FILL(WASM_GET_LOCAL(0), WASM_GET_LOCAL(1), WASM_GET_LOCAL(2)),
      kExprI32Const, 0);
  const byte v = 123;
  CHECK_EQ(0xDEADBEEF, r.Call(kWasmPageSize - 5, v, 999));
  const byte* last_6_bytes =
      r.builder().raw_mem_start<byte>() + kWasmPageSize - 6;
  CHECK_EQ(0, last_6_bytes[0]);
  CHECK_EQ(v, last_6_bytes[1]);
  CHECK_EQ(v, last_6_bytes[2]);
  CHECK_EQ(v, last_6_bytes[3]);
  CHECK_EQ(v, last_6_bytes[4]);
  CHECK_EQ(v, last_6_bytes[5]);
}

WASM_EXEC_TEST(MemoryFillOutOfBounds) {
  EXPERIMENTAL_FLAG_SCOPE(bulk_memory);
  WasmRunner<int32_t, int32_t, int32_t, int32_t> r(execution_tier);
  r.builder().AddMemory(kWasmPageSize);
  BUILD(
      r,
      WASM_MEMORY_FILL(WASM_GET_LOCAL(0), WASM_GET_LOCAL(1), WASM_GET_LOCAL(2)),
      kExprI32Const, 0);

  const byte v = 123;

  // Destination range must not be out of bounds.
  CHECK_EQ(0xDEADBEEF, r.Call(1, v, kWasmPageSize));
  CHECK_EQ(0xDEADBEEF, r.Call(1000, v, kWasmPageSize));
  CHECK_EQ(0xDEADBEEF, r.Call(kWasmPageSize, v, 1));

  // Fill 0 out-of-bounds fails.
  CHECK_EQ(0xDEADBEEF, r.Call(kWasmPageSize + 1, v, 0));

  // Make sure bounds aren't checked with 32-bit wrapping.
  CHECK_EQ(0xDEADBEEF, r.Call(1, v, 0xffffffff));
}

}  // namespace wasm
}  // namespace internal
}  // namespace v8
