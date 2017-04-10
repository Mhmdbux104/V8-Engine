// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "test/unittests/test-utils.h"

#include "src/objects-inl.h"

#include "src/wasm/module-decoder.h"
#include "src/wasm/wasm-macro-gen.h"
#include "src/wasm/wasm-module.h"

#include "src/objects/descriptor-array.h"
#include "src/objects/dictionary.h"

namespace v8 {
namespace internal {
namespace wasm {

class WasmStreamingCompilationTest : public virtual TestWithIsolate {};

TEST_F(WasmStreamingCompilationTest, EmptyStream) {
  StreamingCompilation stream(i_isolate());
  EXPECT_TRUE(stream.FinishForTesting());
}

TEST_F(WasmStreamingCompilationTest, MagicAndVersion) {
  const byte data[] = {U32_LE(kWasmMagic), U32_LE(kWasmVersion)};
  for (uint32_t split = 1; split < arraysize(data); ++split) {
    StreamingCompilation stream(i_isolate());
    stream.OnBytesReceived(data, split);
    stream.OnBytesReceived(data + split, arraysize(data) - split);
    EXPECT_TRUE(stream.FinishForTesting());
  }
}

// TEST_F(WasmStreamingCompilationTest, BadMagicAndVersion) {
//   const byte data[] = {U32_LE(kWasmMagic), U32_LE(kWasmVersion)};
//   for (uint32_t split = 1; split < arraysize(data); ++split) {
//     StreamingCompilation stream(nullptr);
//     stream.OnBytesReceived(data, split);
//     stream.OnBytesReceived(data + split, arraysize(data) - split);
//     EXPECT_TRUE(stream.FinishForTesting());
//   }
// }
}  // namespace wasm
}  // namespace internal
}  // namespace v8
