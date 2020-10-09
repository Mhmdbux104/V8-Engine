// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <iostream>

#include "src/wasm/function-body-decoder.h"
#include "src/wasm/wasm-opcodes-inl.h"
#include "src/zone/zone.h"
#include "test/common/wasm/test-signatures.h"
#include "test/common/wasm/wasm-macro-gen.h"
#include "test/unittests/test-utils.h"
#include "testing/gmock-support.h"

namespace v8 {
namespace internal {
namespace wasm {

enum MemoryType { kMemory32, kMemory64 };

// A helper for tests that require a module environment for functions,
// globals, or memories.
class TestModuleBuilder {
 public:
  explicit TestModuleBuilder(ModuleOrigin origin = kWasmOrigin)
      : allocator(), mod(std::make_unique<Zone>(&allocator, ZONE_NAME)) {
    mod.origin = origin;
  }

  void InitializeMemory(MemoryType mem_type) {
    mod.has_memory = true;
    mod.is_memory64 = mem_type == kMemory64;
    mod.initial_pages = 1;
    mod.maximum_pages = 100;
  }

  WasmModule* module() { return &mod; }

 private:
  AccountingAllocator allocator;
  WasmModule mod;
};

class FunctionBodyDecoderMemory64Test : public TestWithZone {
 public:
  TestSignatures sigs;
  TestModuleBuilder builder;
  WasmModule* module = builder.module();

  Vector<const byte> PrepareBytecode(Vector<const byte> code) {
    constexpr size_t kLocalsSize = 1;
    constexpr size_t kEndSize = 1;
    size_t total_size = code.size() + kLocalsSize + kEndSize;
    Vector<byte> buffer{zone()->NewArray<byte>(total_size), total_size};
    byte* ptr = buffer.begin();
    *ptr = 0;  // locals
    ptr++;
    memcpy(ptr, code.begin(), code.size());  // code
    ptr += code.size();
    *ptr = kExprEnd;  // trailing "end" opcode
    ptr++;
    DCHECK_EQ(buffer.end(), ptr);

    return buffer;
  }

  // Prepends local variable declarations and renders nice error messages for
  // verification failures.
  void Validate(bool expected_success, const FunctionSig* sig,
                std::initializer_list<const uint8_t> raw_code,
                const char* message = nullptr) {
    Vector<const byte> code = PrepareBytecode(VectorOf(raw_code));

    // Validate the code.
    FunctionBody body(sig, 0, code.begin(), code.end());
    WasmFeatures unused_detected_features = WasmFeatures::None();
    DecodeResult result =
        VerifyWasmCode(zone()->allocator(), WasmFeatures::All(), module,
                       &unused_detected_features, body);

    std::ostringstream str;
    if (result.failed()) {
      str << "Verification failed: pc = +" << result.error().offset()
          << ", msg = " << result.error().message();
    } else {
      str << "Verification succeeded, expected failure";
    }
    EXPECT_EQ(result.ok(), expected_success) << str.str();
    if (result.failed() && message) {
      EXPECT_THAT(result.error().message(), ::testing::HasSubstr(message));
    }
  }

  template <typename Code = std::initializer_list<const byte>>
  void ExpectValidates(const FunctionSig* sig, Code&& raw_code,
                       const char* message = nullptr) {
    Validate(true, sig, std::forward<Code>(raw_code), message);
  }

  template <typename Code = std::initializer_list<const byte>>
  void ExpectFailure(const FunctionSig* sig, Code&& raw_code,
                     const char* message = nullptr) {
    Validate(false, sig, std::forward<Code>(raw_code), message);
  }
};

TEST_F(FunctionBodyDecoderMemory64Test, IndexTypesOn32BitMemory) {
  builder.InitializeMemory(kMemory32);
  ExpectValidates(sigs.i_v(),
                  {WASM_LOAD_MEM(MachineType::Int32(), WASM_I32V_1(0))});
  ExpectFailure(sigs.i_v(),
                {WASM_LOAD_MEM(MachineType::Int32(), WASM_I64V_1(0))});
  ExpectValidates(sigs.v_v(), {WASM_STORE_MEM(MachineType::Int32(),
                                              WASM_I32V_1(0), WASM_I32V_1(0))});
  ExpectFailure(sigs.v_v(), {WASM_STORE_MEM(MachineType::Int32(),
                                            WASM_I64V_1(0), WASM_I32V_1(0))});
}

TEST_F(FunctionBodyDecoderMemory64Test, IndexTypesOn64BitMemory) {
  builder.InitializeMemory(kMemory64);
  ExpectFailure(sigs.i_v(),
                {WASM_LOAD_MEM(MachineType::Int32(), WASM_I32V_1(0))});
  ExpectValidates(sigs.i_v(),
                  {WASM_LOAD_MEM(MachineType::Int32(), WASM_I64V_1(0))});
  ExpectFailure(sigs.v_v(), {WASM_STORE_MEM(MachineType::Int32(),
                                            WASM_I32V_1(0), WASM_I32V_1(0))});
  ExpectValidates(sigs.v_v(), {WASM_STORE_MEM(MachineType::Int32(),
                                              WASM_I64V_1(0), WASM_I32V_1(0))});
}

}  // namespace wasm
}  // namespace internal
}  // namespace v8
