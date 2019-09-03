// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/v8.h"
#include "src/api/api-inl.h"
#include "src/codegen/code-desc.h"
#include "src/execution/isolate.h"
#include "src/handles/handles-inl.h"
#include "src/heap/factory.h"
#include "src/heap/spaces.h"
#include "test/cctest/cctest.h"

namespace v8 {
namespace internal {
namespace test_code_pages {

#if V8_TARGET_ARCH_32_BIT && !V8_TARGET_ARCH_PPC

static const char* foo_source = R"(
  function foo%d(a, b) {
    let x = a * b;
    let y = x ^ b;
    let z = y / a;
    return x + y - z;
  };
  %%PrepareFunctionForOptimization(foo%d);
  foo%d(1, 2);
  foo%d(1, 2);
  %%OptimizeFunctionOnNextCall(foo%d);
  foo%d(1, 2);
)";

std::string getFooCode(int n) {
  constexpr size_t kMaxSize = 512;
  char foo_replaced[kMaxSize];
  CHECK_LE(n, 999999);
  snprintf(foo_replaced, kMaxSize, foo_source, n, n, n, n, n, n);

  return std::string(foo_replaced);
}

TEST(OptimizedCode) {
  // We don't want incremental marking to start which could cause the code to
  // not be collected on the CollectGarbage() call.
  ManualGCScope manual_gc_scope;
  FLAG_allow_natives_syntax = true;
  LocalContext env;
  v8::Isolate* isolate = env->GetIsolate();
  Isolate* i_isolate = reinterpret_cast<Isolate*>(isolate);

  Address created_page = 0;
  int num_foos_created = 0;
  std::bitset<v8::Isolate::kCodePagesBitsetSize> bitset_copy;

  {
    HandleScope scope(i_isolate);

    size_t num_code_pages = 0;
    size_t initial_num_code_pages = 0;

    // Keep generating new code until a new code page is added to the list.
    for (int n = 0; n < 999999; n++) {
      // Compile and optimize the code and get a reference to it.
      std::string foo_str = getFooCode(n);
      char foo_name[10];
      snprintf(foo_name, sizeof(foo_name), "foo%d", n);
      CompileRun(foo_str.c_str());
      v8::Local<v8::Function> local_foo =
          v8::Local<v8::Function>::Cast(env.local()
                                            ->Global()
                                            ->Get(env.local(), v8_str(foo_name))
                                            .ToLocalChecked());
      Handle<JSFunction> foo =
          Handle<JSFunction>::cast(v8::Utils::OpenHandle(*local_foo));

      AbstractCode abstract_code = foo->abstract_code();
      // We don't produce optimized code when run with --no-opt.
      if (!abstract_code.IsCode() && FLAG_opt == false) return;
      CHECK(abstract_code.IsCode());
      Code foo_code = abstract_code.GetCode();

      CHECK(i_isolate->heap()->InSpace(foo_code, CODE_SPACE));

      std::bitset<v8::Isolate::kCodePagesBitsetSize>* bitset =
          i_isolate->get_code_pages_bitset();

      // Wait until after we have created the first function to take the initial
      // number of pages so that this test isn't brittle to irrelevant
      // implementation details.
      if (n == 0) {
        initial_num_code_pages = bitset->count();
      }
      num_code_pages = bitset->count();

      // Check that the generated code ended up in the bitset
      Address found_page = 0;
      for (size_t i = 0; i < v8::Isolate::kCodePagesBitsetSize; i++) {
        if (bitset->test(i)) {
          Address page_start = i << kPageSizeBits;
          if (foo_code.address() >= page_start &&
              foo_code.address() < page_start + (1 << kPageSizeBits)) {
            found_page = page_start;

            // Check that the copy has the bit set too.
            isolate->CopyCodePagesBitset(&bitset_copy);
            CHECK(bitset_copy.test(i));
            break;
          }
        }
      }
      CHECK_NE(found_page, 0);

      // Store the page that was created just for our functions - we expect it
      // to be removed later.
      if (num_code_pages > initial_num_code_pages) {
        created_page = found_page;
        num_foos_created = n + 1;
        break;
      }
    }
    CHECK_NE(created_page, 0);
  }

  // Now delete all our foos and force a GC and check that the page is removed
  // from the list.
  {
    HandleScope scope(i_isolate);
    for (int n = 0; n < num_foos_created; n++) {
      char foo_name[10];
      snprintf(foo_name, sizeof(foo_name), "foo%d", n);
      env.local()
          ->Global()
          ->Set(env.local(), v8_str(foo_name), Undefined(isolate))
          .Check();
    }
  }

  CcTest::CollectGarbage(CODE_SPACE);

  std::bitset<v8::Isolate::kCodePagesBitsetSize>* bitset =
      i_isolate->get_code_pages_bitset();
  CHECK(!bitset->test(created_page >> kPageSizeBits));

  // Check that it was unset in the copy.
  isolate->CopyCodePagesBitset(&bitset_copy);
  CHECK(!bitset_copy.test(created_page >> kPageSizeBits));
  CHECK_EQ(bitset_copy.count(), bitset->count());
}

TEST(LargeCodeObject) {
  // We don't want incremental marking to start which could cause the code to
  // not be collected on the CollectGarbage() call.
  ManualGCScope manual_gc_scope;

  LocalContext env;
  v8::Isolate* isolate = env->GetIsolate();
  Isolate* i_isolate = reinterpret_cast<Isolate*>(isolate);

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

  Address stale_code_address;
  std::bitset<v8::Isolate::kCodePagesBitsetSize> bitset_copy;

  {
    HandleScope scope(i_isolate);
    Handle<Code> foo_code =
        Factory::CodeBuilder(i_isolate, desc, Code::WASM_FUNCTION).Build();

    CHECK(i_isolate->heap()->InSpace(*foo_code, CODE_LO_SPACE));

    std::bitset<v8::Isolate::kCodePagesBitsetSize>* bitset =
        i_isolate->get_code_pages_bitset();
    CHECK(bitset->test(foo_code->address() >> kPageSizeBits));

    // Check that the copy has the bit set too.
    isolate->CopyCodePagesBitset(&bitset_copy);
    CHECK(bitset_copy.test(foo_code->address() >> kPageSizeBits));

    stale_code_address = foo_code->address();
  }

  // Delete the large code object.
  CcTest::CollectGarbage(CODE_LO_SPACE);
  CHECK(!i_isolate->heap()->InSpaceSlow(stale_code_address, CODE_LO_SPACE));

  // Check that it was removed from the bitset.
  std::bitset<v8::Isolate::kCodePagesBitsetSize>* bitset =
      i_isolate->get_code_pages_bitset();
  CHECK(!bitset->test(stale_code_address >> kPageSizeBits));

  CHECK(bitset_copy.test(stale_code_address >> kPageSizeBits));
  // Check that it was unset in the copy.
  isolate->CopyCodePagesBitset(&bitset_copy);
  CHECK(!bitset_copy.test(stale_code_address >> kPageSizeBits));
}

#endif  // V8_TARGET_ARCH_32_BIT

}  // namespace test_code_pages
}  // namespace internal
}  // namespace v8
