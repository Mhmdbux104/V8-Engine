// Copyright 2014 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/codegen/code-stub-assembler.h"
#include "src/diagnostics/basic-block-profiler.h"
#include "src/heap/heap-inl.h"
#include "src/objects/objects-inl.h"
#include "test/cctest/cctest.h"
#include "test/cctest/compiler/code-assembler-tester.h"
#include "test/cctest/compiler/codegen-tester.h"
#include "test/cctest/compiler/function-tester.h"
#include "test/cctest/setup-isolate-for-tests.h"

namespace v8 {
namespace internal {
namespace compiler {

namespace {

enum class ProfileMode {
  kCppObject,
  kJSHeapObject,
};

void Expect(size_t size, uint32_t* expected,
            const BasicBlockProfiler::Data* data) {
  CHECK_EQ(static_cast<int>(size), static_cast<int>(data->n_blocks()));
  const uint32_t* counts = data->counts();
  for (size_t i = 0; i < size; ++i) {
    CHECK_EQ(static_cast<int>(expected[i]), static_cast<int>(counts[i]));
  }
}

void Expect(Isolate* isolate, ProfileMode mode, size_t size,
            uint32_t* expected) {
  if (mode == ProfileMode::kJSHeapObject) {
    Handle<ArrayList> list(isolate->heap()->basic_block_profiling_data(),
                           isolate);
    CHECK_NE(0, static_cast<int>(list->Length()));
    Handle<Object> entry(list->Get(list->Length() - 1), isolate);
    CHECK(entry->IsBasicBlockProfilingData());
    BasicBlockProfiler::Data data(Handle<BasicBlockProfilingData>::cast(entry),
                                  isolate);
    Expect(size, expected, &data);
  } else {
    const BasicBlockProfiler::DataList* l =
        BasicBlockProfiler::Get()->data_list();
    CHECK_NE(0, static_cast<int>(l->size()));
    const BasicBlockProfiler::Data* data = l->back().get();
    Expect(size, expected, data);
  }
}

// Generate code without any reordering or optimizations that could remove
// blocks.
Handle<Code> Generate(Isolate* isolate, RawMachineAssembler* m) {
  Zone zone(isolate->allocator(), ZONE_NAME);
  Schedule* schedule = m->ExportForTest();
  auto call_descriptor = m->call_descriptor();
  Graph* graph = m->graph();
  OptimizedCompilationInfo info(ArrayVector("testing"), &zone, Code::BUILTIN);
  MaybeHandle<Code> code = Pipeline::GenerateCodeForTesting(
      &info, isolate, call_descriptor, graph,
      SetupIsolateDelegate::BuiltinAssemblerOptions(isolate, 0), schedule);
  return code.ToHandleChecked();
}

std::pair<std::unique_ptr<CodeAssemblerTester>, Handle<Code>> CreateDiamond() {
  // Use CodeAssemblerTester rather than RawMachineAssemblerTester because it
  // sets up JS linkage.
  auto tester = std::make_unique<CodeAssemblerTester>(CcTest::i_isolate(),
                                                      /*parameter_count=*/1);
  RawMachineAssembler& m = *tester->raw_assembler_for_testing();

  // Untag the input
  Node* condition = m.IntPtrDiv(m.Parameter(0), m.IntPtrConstant(IntToSmi(1)));
  RawMachineLabel blocka, blockb, end;
  m.Branch(condition, &blocka, &blockb);
  m.Bind(&blocka);
  m.Goto(&end);
  m.Bind(&blockb);
  m.Goto(&end);
  m.Bind(&end);
  m.Return(m.Int32Constant(0));

  FLAG_turbo_profiling = true;
  Handle<Code> code = Generate(CcTest::i_isolate(), &m);
  auto result = std::make_pair(std::move(tester), code);
  FLAG_turbo_profiling = false;

  return result;
}

void ProfileDiamond(
    Isolate* isolate, ProfileMode mode,
    const std::pair<std::unique_ptr<CodeAssemblerTester>, Handle<Code>>& pair) {
  // Wrap up the Code in a JSFunction so that the root register gets initialized
  // correctly.
  v8::Isolate::Scope isolate_scope(reinterpret_cast<v8::Isolate*>(isolate));
  FunctionTester ft(pair.second, /*param_count=*/1);

  {
    uint32_t expected[] = {0, 0, 0, 0, 0, 0};
    Expect(isolate, mode, arraysize(expected), expected);
  }

  ft.Call(ft.Val(0.0));
  {
    uint32_t expected[] = {1, 1, 1, 0, 0, 1};
    Expect(isolate, mode, arraysize(expected), expected);
  }

  BasicBlockProfiler::Get()->ResetCounts(isolate);

  ft.Call(ft.Val(1.0));
  {
    uint32_t expected[] = {1, 0, 0, 1, 1, 1};
    Expect(isolate, mode, arraysize(expected), expected);
  }

  ft.Call(ft.Val(0.0));
  {
    uint32_t expected[] = {2, 1, 1, 1, 1, 2};
    Expect(isolate, mode, arraysize(expected), expected);
  }
}

}  // namespace

TEST(ProfileDiamondInCppObject) {
  CcTest::InitializeVM();
  auto pair = CreateDiamond();
  ProfileDiamond(CcTest::i_isolate(), ProfileMode::kCppObject, pair);
}
UNINITIALIZED_TEST(ProfileDiamondOnJSHeap) {
  std::unique_ptr<CcTest::CustomIsolateScope> custom_isolate_scope;
  std::pair<std::unique_ptr<CodeAssemblerTester>, Handle<Code>> pair;

  // Compile the test case while the builtins constants table is still
  // available.
  TestSerializer::NewIsolateInitialized([&](Isolate* isolate) {
    custom_isolate_scope = std::make_unique<CcTest::CustomIsolateScope>(
        reinterpret_cast<v8::Isolate*>(isolate));
    CcTest::InitializeVM();
    pair = CreateDiamond();
  });

  // Now that Isolate initialization has finished, run the code and check its
  // output.
  ProfileDiamond(CcTest::i_isolate(), ProfileMode::kJSHeapObject, pair);
}

namespace {

std::pair<std::unique_ptr<CodeAssemblerTester>, Handle<Code>> CreateLoop() {
  // Use CodeAssemblerTester rather than RawMachineAssemblerTester because it
  // sets up JS linkage.
  auto tester = std::make_unique<CodeAssemblerTester>(CcTest::i_isolate(),
                                                      /*parameter_count=*/1);
  RawMachineAssembler& m = *tester->raw_assembler_for_testing();

  RawMachineLabel header, body, end;
  Node* one = m.Int32Constant(1);
  // Untag the input
  Node* counter = m.IntPtrDiv(m.Parameter(0), m.IntPtrConstant(IntToSmi(1)));
  m.Goto(&header);

  m.Bind(&header);
  Node* count = m.Phi(MachineRepresentation::kWord32, counter, one);
  m.Branch(count, &body, &end);

  m.Bind(&body);
  count->ReplaceInput(1, m.Int32Sub(count, one));
  m.Goto(&header);

  m.Bind(&end);
  m.Return(m.Int32Constant(0));

  FLAG_turbo_profiling = true;
  Handle<Code> code = Generate(CcTest::i_isolate(), &m);
  auto result = std::make_pair(std::move(tester), code);
  FLAG_turbo_profiling = false;

  return result;
}

void ProfileLoop(
    Isolate* isolate, ProfileMode mode,
    const std::pair<std::unique_ptr<CodeAssemblerTester>, Handle<Code>>& pair) {
  // Wrap up the Code in a JSFunction so that the root register gets initialized
  // correctly.
  v8::Isolate::Scope isolate_scope(reinterpret_cast<v8::Isolate*>(isolate));
  FunctionTester ft(pair.second, /*param_count=*/1);

  {
    uint32_t expected[] = {0, 0, 0, 0, 0, 0};
    Expect(isolate, mode, arraysize(expected), expected);
  }

  uint32_t runs[] = {0, 1, 500, 10000};
  for (size_t i = 0; i < arraysize(runs); i++) {
    BasicBlockProfiler::Get()->ResetCounts(isolate);
    ft.Call(ft.Val(runs[i]));
    uint32_t expected[] = {1, runs[i] + 1, runs[i], runs[i], 1, 1};
    Expect(isolate, mode, arraysize(expected), expected);
  }
}

}  // namespace

TEST(ProfileLoopInCppObject) {
  CcTest::InitializeVM();
  auto pair = CreateLoop();
  ProfileLoop(CcTest::i_isolate(), ProfileMode::kCppObject, pair);
}
UNINITIALIZED_TEST(ProfileLoopOnJSHeap) {
  std::unique_ptr<CcTest::CustomIsolateScope> custom_isolate_scope;
  std::pair<std::unique_ptr<CodeAssemblerTester>, Handle<Code>> pair;

  // Compile the test case while the builtins constants table is still
  // available.
  TestSerializer::NewIsolateInitialized([&](Isolate* isolate) {
    custom_isolate_scope = std::make_unique<CcTest::CustomIsolateScope>(
        reinterpret_cast<v8::Isolate*>(isolate));
    CcTest::InitializeVM();
    pair = CreateLoop();
  });

  // Now that Isolate initialization has finished, run the code and check its
  // output.
  ProfileLoop(CcTest::i_isolate(), ProfileMode::kJSHeapObject, pair);
}

}  // namespace compiler
}  // namespace internal
}  // namespace v8
