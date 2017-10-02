// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "test/common/wasm/test-signatures.h"
#include "test/common/wasm/wasm-macro-gen.h"
#include "test/unittests/test-utils.h"
#include "testing/gmock/include/gmock/gmock.h"

#include "src/code-stubs.h"
#include "src/compiler/wasm-compiler.h"
#include "src/heap/spaces.h"
#include "src/isolate.h"
#include "src/objects-inl.h"
#include "src/wasm/module-decoder.h"
#include "src/wasm/wasm-heap.h"
#include "src/wasm/wasm-js.h"
#include "src/wasm/wasm-module-builder.h"

namespace v8 {
namespace internal {
namespace wasm {
namespace wasm_heap_unittest {

class DisjointAllocationPoolTest : public ::testing::Test {
 public:
  Address A(size_t n) { return reinterpret_cast<Address>(n); }
  void CheckLooksLike(const DisjointAllocationPool& mem,
                      std::vector<std::pair<size_t, size_t>> expectation);
  DisjointAllocationPool Make(std::vector<std::pair<size_t, size_t>> model);
};

void DisjointAllocationPoolTest::CheckLooksLike(
    const DisjointAllocationPool& mem,
    std::vector<std::pair<size_t, size_t>> expectation) {
  const auto& ranges = mem.ranges();
  CHECK_EQ(ranges.size(), expectation.size());
  auto iter = expectation.begin();
  for (auto it = ranges.begin(), e = ranges.end(); it != e; ++it, ++iter) {
    CHECK_EQ(it->first, A(iter->first));
    CHECK_EQ(it->second, A(iter->second));
  }
}

DisjointAllocationPool DisjointAllocationPoolTest::Make(
    std::vector<std::pair<size_t, size_t>> model) {
  DisjointAllocationPool ret;
  for (auto& pair : model) {
    ret.Merge(DisjointAllocationPool(A(pair.first), A(pair.second)));
  }
  return ret;
}

TEST_F(DisjointAllocationPoolTest, Construct) {
  DisjointAllocationPool a;
  CHECK(a.IsEmpty());
  CHECK_EQ(a.ranges().size(), 0);
  DisjointAllocationPool b = Make({{1, 5}});
  CHECK(!b.IsEmpty());
  CHECK_EQ(b.ranges().size(), 1);
  a.Merge(std::move(b));
  CheckLooksLike(a, {{1, 5}});
  DisjointAllocationPool c;
  a.Merge(std::move(c));
  CheckLooksLike(a, {{1, 5}});
  DisjointAllocationPool e, f;
  e.Merge(std::move(f));
  CHECK(e.IsEmpty());
}

TEST_F(DisjointAllocationPoolTest, SimpleExtract) {
  DisjointAllocationPool a = Make({{1, 5}});
  DisjointAllocationPool b = a.AllocatePool(2);
  CheckLooksLike(a, {{3, 5}});
  CheckLooksLike(b, {{1, 3}});
  a.Merge(std::move(b));
  CheckLooksLike(a, {{1, 5}});
  CHECK_EQ(a.ranges().size(), 1);
  CHECK_EQ(a.ranges().front().first, A(1));
  CHECK_EQ(a.ranges().front().second, A(5));
}

TEST_F(DisjointAllocationPoolTest, ExtractAll) {
  DisjointAllocationPool a(A(1), A(5));
  DisjointAllocationPool b = a.AllocatePool(4);
  CheckLooksLike(b, {{1, 5}});
  CHECK(a.IsEmpty());
  a.Merge(std::move(b));
  CheckLooksLike(a, {{1, 5}});
}

TEST_F(DisjointAllocationPoolTest, ExtractAccross) {
  DisjointAllocationPool a = Make({{1, 5}, {10, 20}});
  DisjointAllocationPool b = a.AllocatePool(5);
  CheckLooksLike(a, {{11, 20}});
  CheckLooksLike(b, {{1, 5}, {10, 11}});
  a.Merge(std::move(b));
  CheckLooksLike(a, {{1, 5}, {10, 20}});
}

TEST_F(DisjointAllocationPoolTest, ReassembleOutOfOrder) {
  DisjointAllocationPool a = Make({{1, 5}, {10, 15}});
  DisjointAllocationPool b = Make({{7, 8}, {20, 22}});
  a.Merge(std::move(b));
  CheckLooksLike(a, {{1, 5}, {7, 8}, {10, 15}, {20, 22}});

  DisjointAllocationPool c = Make({{1, 5}, {10, 15}});
  DisjointAllocationPool d = Make({{7, 8}, {20, 22}});
  d.Merge(std::move(c));
  CheckLooksLike(d, {{1, 5}, {7, 8}, {10, 15}, {20, 22}});
}

TEST_F(DisjointAllocationPoolTest, FailToExtract) {
  DisjointAllocationPool a = Make({{1, 5}});
  DisjointAllocationPool b = a.AllocatePool(5);
  CheckLooksLike(a, {{1, 5}});
  CHECK(b.IsEmpty());
}

TEST_F(DisjointAllocationPoolTest, FailToExtractExact) {
  DisjointAllocationPool a = Make({{1, 5}, {10, 14}});
  DisjointAllocationPool b = a.Allocate(5);
  CheckLooksLike(a, {{1, 5}, {10, 14}});
  CHECK(b.IsEmpty());
}

TEST_F(DisjointAllocationPoolTest, ExtractExact) {
  DisjointAllocationPool a = Make({{1, 5}, {10, 15}});
  DisjointAllocationPool b = a.Allocate(5);
  CheckLooksLike(a, {{1, 5}});
  CheckLooksLike(b, {{10, 15}});
}

TEST_F(DisjointAllocationPoolTest, Merging) {
  DisjointAllocationPool a = Make({{10, 15}, {20, 25}});
  a.Merge(Make({{15, 20}}));
  CheckLooksLike(a, {{10, 25}});
}

TEST_F(DisjointAllocationPoolTest, MergingMore) {
  DisjointAllocationPool a = Make({{10, 15}, {20, 25}, {30, 35}});
  a.Merge(Make({{15, 20}, {25, 30}}));
  CheckLooksLike(a, {{10, 35}});
}

TEST_F(DisjointAllocationPoolTest, MergingSkip) {
  DisjointAllocationPool a = Make({{10, 15}, {20, 25}, {30, 35}});
  a.Merge(Make({{25, 30}}));
  CheckLooksLike(a, {{10, 15}, {20, 35}});
}

TEST_F(DisjointAllocationPoolTest, MergingSkipLargerSrc) {
  DisjointAllocationPool a = Make({{10, 15}, {20, 25}, {30, 35}});
  a.Merge(Make({{25, 30}, {35, 40}}));
  CheckLooksLike(a, {{10, 15}, {20, 40}});
}

TEST_F(DisjointAllocationPoolTest, MergingSkipLargerSrcWithGap) {
  DisjointAllocationPool a = Make({{10, 15}, {20, 25}, {30, 35}});
  a.Merge(Make({{25, 30}, {36, 40}}));
  CheckLooksLike(a, {{10, 15}, {20, 35}, {36, 40}});
}

class WasmCodegenTest : public TestWithIsolateAndZone {
 public:
  WasmCodegenTest() : thrower_(isolate(), "WasmCodegenTest"), buffer_(zone()) {
    builder_ = new (zone()) WasmModuleBuilder(zone());
  }

  static void SetUpTestCase() {
    old_flag_ = i::FLAG_wasm_native_heap;
    i::FLAG_wasm_native_heap = true;
    TestWithIsolate::SetUpTestCase();
  }

  static void TearDownTestCase() {
    TestWithIsolate::TearDownTestCase();
    i::FLAG_wasm_native_heap = old_flag_;
  }
  WasmHeap* heap() const { return isolate()->wasm_heap(); }
  WasmModuleBuilder* builder() const { return builder_; }
  TestSignatures& sigs() { return sigs_; }
  ErrorThrower* thrower() { return &thrower_; }
  NativeModule* native_module() const { return native_module_.get(); }
  WasmModule* module() const { return module_.get(); }

  std::unique_ptr<WasmModule> ClearAndAquireWasmModule() {
    return std::move(module_);
  }
  std::unique_ptr<NativeModule> ClearAndAquireNativeModule() {
    buffer_.Truncate(0);
    builder_ = new (zone()) WasmModuleBuilder(zone());
    return std::move(native_module_);
  }

  void EmitCodeWithEnd(WasmFunctionBuilder* b, const byte* code,
                       uint32_t code_size) {
    b->EmitCode(code, code_size);
    b->Emit(kExprEnd);
  }

  void Finish() {
    builder()->WriteTo(buffer_);
    ModuleResult result = SyncDecodeWasmModule(
        isolate(), buffer_.begin(), buffer_.end(), false, kWasmOrigin);
    CHECK(result.ok());
    module_ = std::move(result.val);
    native_module_ = heap()->NewNativeModule(module_.get());
    compiler::ModuleEnv env = {
        module_.get(), {}, {}, {}, {}, BUILTIN_CODE(isolate(), Illegal), 0};
    wasm::ModuleWireBytes wire_bytes(buffer_.begin(), buffer_.end());
    for (size_t i = 0; i < module_->functions.size(); ++i) {
      const WasmFunction* func = &env.module->functions[i];
      wasm::WasmCode* code =
          compiler::WasmCompilationUnit::CompileWasmFunctionOnNativeHeap(
              native_module_.get(), thrower(), isolate(), wire_bytes, &env,
              func);
      CHECK_NOT_NULL(code);
    }
    native_module()->Link();
  }

  Address GetInsidePtr(size_t function_index) const {
    WasmCode* code =
        native_module()
            ->declared_code()[function_index - module_->num_imported_functions];
    const auto& instructions = code->instructions();
    return instructions.start() +
           (instructions.end() - instructions.start()) / 2;
  }

 private:
  static bool old_flag_;
  WasmModuleBuilder* builder_ = nullptr;
  TestSignatures sigs_;
  ErrorThrower thrower_;
  ZoneBuffer buffer_;
  std::unique_ptr<WasmModule> module_;
  std::unique_ptr<NativeModule> native_module_;
};

bool WasmCodegenTest::old_flag_ = false;

TEST_F(WasmCodegenTest, CompileOneFunction) {
  WasmFunctionBuilder* f1 = builder()->AddFunction(sigs().i_ii());
  uint16_t param1 = 0;
  uint16_t param2 = 1;
  byte code1[] = {WASM_I32_ADD(WASM_GET_LOCAL(param1), WASM_GET_LOCAL(param2))};
  EmitCodeWithEnd(f1, code1, sizeof(code1));

  builder()->AddExport(CStrVector("main"), f1);
  Finish();
  CHECK_EQ(native_module()->declared_code().size(), 1);
  CHECK_NOT_NULL(native_module()->declared_code()[0]);
}

TEST_F(WasmCodegenTest, LookupOneNativeModule) {
  WasmFunctionBuilder* f1 = builder()->AddFunction(sigs().i_ii());
  uint16_t param1 = 0;
  uint16_t param2 = 1;
  byte code1[] = {WASM_I32_ADD(WASM_GET_LOCAL(param1), WASM_GET_LOCAL(param2))};
  EmitCodeWithEnd(f1, code1, sizeof(code1));
  WasmFunctionBuilder* f2 = builder()->AddFunction(sigs().i_ii());
  EmitCodeWithEnd(f2, code1, sizeof(code1));
  Finish();
  CHECK_NOT_NULL(native_module()->declared_code()[0]);
  CHECK_NOT_NULL(native_module()->declared_code()[1]);

  Address inside1 = GetInsidePtr(0);
  Address inside2 = GetInsidePtr(1);

  WasmCode* find1 = heap()->LookupCode(inside1);
  CHECK_EQ(find1, native_module()->declared_code()[0]);
  WasmCode* find2 = heap()->LookupCode(inside2);
  CHECK_EQ(find2, native_module()->declared_code()[1]);
}

TEST_F(WasmCodegenTest, LookupTwoNativeModules) {
  WasmFunctionBuilder* f1 = builder()->AddFunction(sigs().i_ii());
  uint16_t param1 = 0;
  uint16_t param2 = 1;
  byte code1[] = {WASM_I32_ADD(WASM_GET_LOCAL(param1), WASM_GET_LOCAL(param2))};
  EmitCodeWithEnd(f1, code1, sizeof(code1));
  WasmFunctionBuilder* f2 = builder()->AddFunction(sigs().i_ii());
  EmitCodeWithEnd(f2, code1, sizeof(code1));
  Finish();

  Address inside1_1 = GetInsidePtr(0);
  Address inside1_2 = GetInsidePtr(1);

  std::unique_ptr<NativeModule> native_module_1 = ClearAndAquireNativeModule();
  std::unique_ptr<WasmModule> wasm_module_1 = ClearAndAquireWasmModule();
  CHECK_NOT_NULL(native_module_1->declared_code()[0]);
  CHECK_NOT_NULL(native_module_1->declared_code()[1]);

  f1 = builder()->AddFunction(sigs().i_ii());
  EmitCodeWithEnd(f1, code1, sizeof(code1));
  Finish();

  Address inside2_1 = GetInsidePtr(0);

  WasmCode* find1_1 = heap()->LookupCode(inside1_1);
  CHECK_EQ(find1_1, native_module_1->declared_code()[0]);
  WasmCode* find1_2 = heap()->LookupCode(inside1_2);
  CHECK_EQ(find1_2, native_module_1->declared_code()[1]);
  WasmCode* find2_1 = heap()->LookupCode(inside2_1);
  CHECK_EQ(find2_1, native_module()->declared_code()[0]);
  native_module_1.reset();
  CHECK_NULL(heap()->LookupCode(inside1_1));
  CHECK_NULL(heap()->LookupCode(inside1_2));
  CHECK_NOT_NULL(heap()->LookupCode(inside2_1));
}

TEST_F(WasmCodegenTest, DirectCalls) {
  WasmFunctionBuilder* f0 = builder()->AddFunction(sigs().i_i());
  uint16_t param1 = 0;
  byte code0[] = {WASM_CALL_FUNCTION(1, WASM_GET_LOCAL(param1))};
  EmitCodeWithEnd(f0, code0, sizeof(code0));
  WasmFunctionBuilder* f1 = builder()->AddFunction(sigs().i_i());
  byte code1[] = {WASM_GET_LOCAL(param1)};
  EmitCodeWithEnd(f1, code1, sizeof(code1));
  Finish();
  {
    v8::Isolate* v8_isolate = reinterpret_cast<v8::Isolate*>(isolate());
    v8::HandleScope handle_scope(v8_isolate);
    v8::Context::New(v8_isolate)->Enter();
    Address start = native_module()->GetAddress(0);
    Handle<Code> call_f0 = compiler::CompileJSToWasmWrapper(isolate(), module(),
                                                            start, 0, nullptr);
    Handle<Object> undefined = isolate()->factory()->undefined_value();
    Handle<String> name =
        isolate()
            ->factory()
            ->NewStringFromOneByte({reinterpret_cast<const uint8_t*>("a"), 1})
            .ToHandleChecked();
    Handle<SharedFunctionInfo> shared =
        isolate()->factory()->NewSharedFunctionInfo(name, call_f0, false);
    shared->set_length(1);
    shared->set_internal_formal_parameter_count(1);
    Handle<JSFunction> js_function = isolate()->factory()->NewFunction(
        isolate()->sloppy_function_map(), name, call_f0);

    js_function->set_shared(*shared);
    // Call the JS function.
    Handle<Object> params[1] = {Handle<Object>(Smi::FromInt(1), isolate())};
    MaybeHandle<Object> maybe_retval =
        Execution::Call(isolate(), js_function, undefined, 1, params);
    Handle<Object> retval;
    CHECK(maybe_retval.ToHandle(&retval));
    CHECK(retval->IsSmi());
    CHECK_EQ(Smi::cast(*retval)->value(), 1);
  }
}

}  // namespace wasm_heap_unittest
}  // namespace wasm
}  // namespace internal
}  // namespace v8
