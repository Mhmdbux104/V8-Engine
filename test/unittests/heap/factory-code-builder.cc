// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/factory.h"
#include "test/unittests/test-utils.h"

namespace v8 {
namespace internal {

using FactoryCodeBuilder = TestWithIsolate;

TEST_F(FactoryCodeBuilder, BuildOOM) {
  HandleScope scope(i_isolate());
  CodeDesc desc;
  desc.instr_size =
      static_cast<int>(i_isolate()->heap()->MaxOldGenerationSize() + 1);
  ASSERT_DEATH_IF_SUPPORTED(
      {
        USE(Factory::CodeBuilder(i_isolate(), desc, Code::WASM_FUNCTION)
                .Build());
      },
      "Fatal javascript OOM in CALL_AND_RETRY_LAST");
}

TEST_F(FactoryCodeBuilder, TryBuildOOM) {
  HandleScope scope(i_isolate());
  CodeDesc desc;
  desc.instr_size =
      static_cast<int>(i_isolate()->heap()->MaxOldGenerationSize() + 1);
  const MaybeHandle<Code> code =
      Factory::CodeBuilder(i_isolate(), desc, Code::WASM_FUNCTION).TryBuild();
  EXPECT_TRUE(code.is_null());
}

}  // namespace internal
}  // namespace v8
