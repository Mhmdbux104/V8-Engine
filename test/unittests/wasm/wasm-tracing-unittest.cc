// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/wasm-tracing.h"

#include <sstream>

#include "src/execution/frames.h"
#include "src/flags/flags.h"
#include "src/objects/contexts.h"
#include "src/wasm/module-compiler.h"
#include "src/wasm/module-decoder.h"
#include "src/wasm/wasm-engine.h"
#include "src/wasm/wasm-module-builder.h"
#include "test/common/wasm/test-signatures.h"
#include "test/common/wasm/wasm-module-runner.h"
#include "test/unittests/test-utils.h"

namespace v8::internal::wasm {
struct WasmTracingTestResult {
  uint32_t memory_trace_mismatches;
  uint32_t global_trace_mismatches;
  std::string memory_trace_string;
  std::string global_trace_string;
};

class WasmTracingTest : public TestWithContextAndZone {
 public:
  WasmTracingTestResult RunTracingDiffTest(const uint8_t* code_a,
                                           uint32_t code_a_size,
                                           const uint8_t* code_b,
                                           uint32_t code_b_size) {
    v8_flags.trace_wasm_memory = true;
    v8_flags.trace_wasm_globals = true;

    WasmTracesForTesting* traces = GetWasmTracesForTesting();
    traces->should_store_trace = true;

    NativeModule* native_module;
    CompileAndRun(sigs_.i_v(), code_a, code_a_size, &native_module);

    MemoryTrace memory_trace_a = traces->memory_trace;
    GlobalTrace global_trace_a = traces->global_trace;
    traces->memory_trace.clear();
    traces->global_trace.clear();

    CompileAndRun(sigs_.i_v(), code_b, code_b_size, 0);

    MemoryTrace memory_trace_b = traces->memory_trace;
    GlobalTrace global_trace_b = traces->global_trace;

    WasmTracingTestResult result = {};
    std::ostringstream memory_ss;
    std::ostringstream global_ss;
    result.memory_trace_mismatches = CompareAndPrintMemoryTraces(
        memory_trace_a, memory_trace_b, native_module, memory_ss);
    result.global_trace_mismatches = CompareAndPrintGlobalTraces(
        global_trace_a, global_trace_b, native_module, global_ss);
    result.memory_trace_string = memory_ss.str();
    result.global_trace_string = global_ss.str();

    return result;
  }

 private:
  int32_t CompileAndRun(FunctionSig* sig, const uint8_t* code,
                        uint32_t code_size, NativeModule** native_module) {
    WasmModuleBuilder builder(zone());

    builder.AddMemory(1);
    ValueType i32 = ValueType::Primitive(kI32);
    builder.AddGlobal(i32, true, WasmInitExpr::DefaultValue(i32));
    WasmFunctionBuilder* f = builder.AddFunction(sig);
    f->builder()->AddExport(base::CStrVector("main"), f);

    f->EmitCode(code, code_size);

    ZoneBuffer buffer(zone());
    builder.WriteTo(&buffer);

    v8::Isolate* iso = isolate();
    Isolate* i_iso = reinterpret_cast<Isolate*>(iso);

    HandleScope scope(i_iso);
    ErrorThrower thrower(i_iso, "CompileAndRunWasmModule");
    DirectHandle<WasmModuleObject> module =
        testing::CompileForTesting(
            i_iso, &thrower, base::VectorOf(buffer.begin(), buffer.size()))
            .ToHandleChecked();
    CHECK(!module.is_null());
    if (native_module) {
      *native_module = module->native_module();
    }

    DirectHandle<WasmInstanceObject> instance =
        GetWasmEngine()
            ->SyncInstantiate(i_iso, &thrower, module, {}, {})
            .ToHandleChecked();
    CHECK(!instance.is_null());

    return testing::CallWasmFunctionForTesting(i_iso, instance, "main", {});
  }

  TestSignatures sigs_;
};

TEST_F(WasmTracingTest, TestTracingNoDiff) {
  uint8_t code[] = {
      kExprI32Const, 0, kExprI32Const,  3, kExprI32StoreMem, 0, 0,
      kExprI32Const, 7, kExprGlobalSet, 0, kExprI32Const,    0, kExprEnd,
  };

  WasmTracingTestResult result =
      RunTracingDiffTest(code, sizeof(code), code, sizeof(code));
  EXPECT_EQ(result.memory_trace_mismatches, 0);
  EXPECT_EQ(result.global_trace_mismatches, 0);
  EXPECT_EQ(result.memory_trace_string.find("Mismatch"), std::string::npos);
  EXPECT_EQ(result.global_trace_string.find("Mismatch"), std::string::npos);
}

TEST_F(WasmTracingTest, TestTracingMemoryValueDiff) {
  uint8_t code_a[] = {
      kExprI32Const, 0, kExprI32Const, 3, kExprI32StoreMem, 0, 0,
      kExprI32Const, 0, kExprEnd,
  };

  uint8_t code_b[] = {
      kExprI32Const, 0, kExprI32Const, 4, kExprI32StoreMem, 0, 0,
      kExprI32Const, 0, kExprEnd,
  };

  WasmTracingTestResult result =
      RunTracingDiffTest(code_a, sizeof(code_a), code_b, sizeof(code_b));
  EXPECT_EQ(result.memory_trace_mismatches, 1);
  EXPECT_EQ(result.global_trace_mismatches, 0);
  EXPECT_NE(result.memory_trace_string.find("val:  i32:3"), std::string::npos);
  EXPECT_NE(result.memory_trace_string.find("val:  i32:4"), std::string::npos);
  EXPECT_EQ(result.global_trace_string.find("Mismatch"), std::string::npos);
}

TEST_F(WasmTracingTest, TestTracingMemoryAddressDiff) {
  uint8_t code_a[] = {
      kExprI32Const, 2, kExprI32Const, 3, kExprI32StoreMem, 0, 0,
      kExprI32Const, 0, kExprEnd,
  };

  uint8_t code_b[] = {
      kExprI32Const, 4, kExprI32Const, 3, kExprI32StoreMem, 0, 0,
      kExprI32Const, 0, kExprEnd,
  };

  WasmTracingTestResult result =
      RunTracingDiffTest(code_a, sizeof(code_a), code_b, sizeof(code_b));
  EXPECT_EQ(result.memory_trace_mismatches, 1);
  EXPECT_EQ(result.global_trace_mismatches, 0);
  EXPECT_NE(
      result.memory_trace_string.find("i32.store    to   0000000000000002"),
      std::string::npos);
  EXPECT_NE(
      result.memory_trace_string.find("i32.store    to   0000000000000004"),
      std::string::npos);
  EXPECT_EQ(result.global_trace_string.find("Mismatch"), std::string::npos);
}

TEST_F(WasmTracingTest, TestTracingGlobalValueDiff) {
  uint8_t code_a[] = {
      kExprI32Const, 7, kExprGlobalSet, 0, kExprI32Const, 0, kExprEnd,
  };

  uint8_t code_b[] = {
      kExprI32Const, 8, kExprGlobalSet, 0, kExprI32Const, 0, kExprEnd,
  };

  WasmTracingTestResult result =
      RunTracingDiffTest(code_a, sizeof(code_a), code_b, sizeof(code_b));
  EXPECT_EQ(result.memory_trace_mismatches, 0);
  EXPECT_EQ(result.global_trace_mismatches, 1);
  EXPECT_EQ(result.memory_trace_string.find("Mismatch"), std::string::npos);
  EXPECT_NE(result.global_trace_string.find("val: i32:7"), std::string::npos);
  EXPECT_NE(result.global_trace_string.find("val: i32:8"), std::string::npos);
}
}  // namespace v8::internal::wasm
