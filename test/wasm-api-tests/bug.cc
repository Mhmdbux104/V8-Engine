// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <inttypes.h>
#include <stdlib.h>

#include "src/wasm/c-api.h"
#include "testing/gtest/include/gtest/gtest.h"
#include "third_party/wasm-api/wasm.h"

#define own

namespace v8 {
namespace internal {
namespace wasm {

// (module
//   (func (export "addOne") (param i32) (result i32)
//       local.get 0
//       i32.const 1
//       i32.add
//   )
// )
// Enter the wat above into https://webassembly.github.io/wabt/demo/wat2wasm/,
// and then download the binary, then copy the output of `xxd -i test.wasm`
// here.
unsigned char add_one_wasm[] = {
    0x00, 0x61, 0x73, 0x6d, 0x01, 0x00, 0x00, 0x00, 0x01, 0x06, 0x01,
    0x60, 0x01, 0x7f, 0x01, 0x7f, 0x03, 0x02, 0x01, 0x00, 0x07, 0x0a,
    0x01, 0x06, 0x61, 0x64, 0x64, 0x4f, 0x6e, 0x65, 0x00, 0x00, 0x0a,
    0x09, 0x01, 0x07, 0x00, 0x20, 0x00, 0x41, 0x01, 0x6a, 0x0b, 0x00,
    0x0a, 0x04, 0x6e, 0x61, 0x6d, 0x65, 0x02, 0x03, 0x01, 0x00, 0x00};
unsigned int add_one_wasm_len = 55;

int32_t addOne(int32_t arg) {
  // Initialize.
  printf("Initializing...\n");
  wasm_engine_t* engine = wasm_engine_new();
  wasm_store_t* store = wasm_store_new(engine);

  // Load binary.
  wasm_byte_vec_t binary;
  wasm_byte_vec_new_uninitialized(&binary, add_one_wasm_len);
  for (size_t i = 0; i < add_one_wasm_len; i += 1) {
    binary.data[i] = add_one_wasm[i];
  }

  // Compile.
  printf("Compiling module...\n");
  own wasm_module_t* module = wasm_module_new(store, &binary);
  if (!module) {
    printf("> Error compiling module!\n");
    abort();
  }

  wasm_byte_vec_delete(&binary);

  // Instantiate.
  printf("Instantiating module...\n");
  own wasm_instance_t* instance = wasm_instance_new(store, module, NULL, NULL);
  if (!instance) {
    printf("> Error instantiating module!\n");
    abort();
  }

  // Extract export.
  printf("Extracting export...\n");
  own wasm_extern_vec_t exports;
  wasm_instance_exports(instance, &exports);
  if (exports.size == 0) {
    printf("> Error accessing exports!\n");
    abort();
  }
  const wasm_func_t* run_func = wasm_extern_as_func(exports.data[0]);
  if (run_func == NULL) {
    printf("> Error accessing export!\n");
    abort();
  }

  wasm_module_delete(module);
  wasm_instance_delete(instance);

  wasm_val_t args[1] = {
      {.kind = WASM_I32, .of = {.i32 = arg}},
  };
  wasm_val_t results[1];

  if (wasm_func_call(run_func, args, results)) {
    printf("> Error calling function!\n");
    abort();
  }
  int32_t result = results[0].of.i32;

  wasm_extern_vec_delete(&exports);

  // Shut down.
  printf("Shutting down...\n");
  wasm_store_delete(store);

  wasm_engine_delete(engine);

  // All done.
  printf("Done.\n");
  return result;
}

TEST(BugTest, DoesNotCrash) {
  auto result = addOne(1);
  EXPECT_EQ(result, 1 + 1);
}

}  // namespace wasm
}  // namespace internal
}  // namespace v8
