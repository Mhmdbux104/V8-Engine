// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/code-desc.h"
#include "src/handles-inl.h"
#include "src/heap/factory.h"
#include "src/heap/spaces.h"
#include "src/isolate.h"
#include "test/cctest/cctest.h"

namespace v8 {
namespace internal {
namespace test_code_pages {

TEST(CodePagesAddPage) {
  LocalContext env;
  v8::Isolate* isolate = env->GetIsolate();
  Isolate* i_isolate = reinterpret_cast<Isolate*>(isolate);

  std::vector<void*>* pages = i_isolate->GetCodePages();

  for (void* p : *pages) printf("%p\n", p);
  CHECK_EQ(1, pages->size()); // todo remove
}

TEST(LargeObject) {
  LocalContext env;
  v8::Isolate* isolate = env->GetIsolate();
  Isolate* i_isolate = reinterpret_cast<Isolate*>(isolate);
  HandleScope scope(i_isolate);

  // Create a big function that ends up in CODE_LO_SPACE.
  const int instruction_size = Page::kPageSize + 1;
  STATIC_ASSERT(instruction_size > kMaxRegularHeapObjectSize);
  std::unique_ptr<byte[]> instructions(new byte[instruction_size]);

  CodeDesc desc;
  desc.buffer = instructions.get();
  desc.buffer_size = instruction_size;
  desc.instr_size = instruction_size;
  desc.reloc_size = 0;
  desc.constant_pool_size = 0;
  desc.unwinding_info = nullptr;
  desc.unwinding_info_size = 0;
  desc.origin = nullptr;
  Handle<Object> self_ref;
  Handle<Code> foo_code =
      i_isolate->factory()->NewCode(desc, Code::WASM_FUNCTION, self_ref);

  CHECK(i_isolate->heap()->InSpace(*foo_code, CODE_LO_SPACE));
  // byte* start = reinterpret_cast<byte*>(foo_code->InstructionStart());

  std::vector<void*>* pages = i_isolate->GetCodePages();
  for (void* p : *pages) printf("%p\n", p);
  CHECK_NE(std::find(pages->begin(), pages->end(),
                     reinterpret_cast<void*>(foo_code->address())),
           pages->end());
  CHECK_EQ(2, pages->size());
}

}  // namespace test_code_pages
}  // namespace internal
}  // namespace v8
