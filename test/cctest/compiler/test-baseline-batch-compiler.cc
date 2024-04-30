// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <limits>

#include "include/v8-function.h"
#include "src/api/api-inl.h"
#include "src/baseline/baseline-batch-compiler.h"
#include "src/codegen/compiler.h"
#include "src/compiler/pipeline.h"
#include "src/debug/debug.h"
#include "src/handles/handles.h"
#include "src/logging/counters.h"
#include "src/objects/js-function.h"
#include "src/objects/shared-function-info.h"
#include "src/utils/utils-inl.h"
#include "src/zone/zone.h"
#include "test/cctest/cctest.h"
#include "test/common/flag-utils.h"

namespace v8 {
namespace internal {
namespace compiler {

enum class SfiState {
  Compiled,
  DebugInfo,
  PreparedForDebugExecution,
};

static void ExpectSharedFunctionInfoState(Isolate* isolate,
                                          Tagged<SharedFunctionInfo> sfi,
                                          SfiState expectedState) {
  Tagged<Object> function_data = sfi->GetData(isolate);
  Tagged<HeapObject> script = sfi->script(kAcquireLoad);
  switch (expectedState) {
    case SfiState::Compiled:
      CHECK(IsBytecodeArray(function_data) ||
            (IsCode(function_data) &&
             Code::cast(function_data)->kind() == CodeKind::BASELINE));
      CHECK(IsScript(script));
      break;
    case SfiState::DebugInfo: {
      CHECK(IsBytecodeArray(function_data) ||
            (IsCode(function_data) &&
             Code::cast(function_data)->kind() == CodeKind::BASELINE));
      CHECK(IsScript(script));
      Tagged<DebugInfo> debug_info = sfi->GetDebugInfo(isolate);
      CHECK(!debug_info->HasInstrumentedBytecodeArray());
      break;
    }
    case SfiState::PreparedForDebugExecution: {
      CHECK(IsBytecodeArray(function_data));
      CHECK(IsScript(script));
      Tagged<DebugInfo> debug_info = sfi->GetDebugInfo(isolate);
      CHECK(debug_info->HasInstrumentedBytecodeArray());
      break;
    }
  }
}

class BackgroundCompilationThread final : public v8::base::Thread {
 public:
  BackgroundCompilationThread(Isolate* isolate,
                              base::Semaphore* sema_execute_start,
                              base::Semaphore* sema_execute_complete,
                              OptimizedCompilationJob* job)
      : base::Thread(base::Thread::Options("BackgroundCompilationThread")),
        isolate_(isolate),
        sema_execute_start_(sema_execute_start),
        sema_execute_complete_(sema_execute_complete),
        job_(job) {}

  void Run() override {
    RuntimeCallStats stats(RuntimeCallStats::kWorkerThread);
    LocalIsolate local_isolate(isolate_, ThreadKind::kBackground);
    sema_execute_start_->Wait();
    const CompilationJob::Status status =
        job_->ExecuteJob(&stats, &local_isolate);
    CHECK_EQ(status, CompilationJob::SUCCEEDED);
    sema_execute_complete_->Signal();
  }

 private:
  Isolate* isolate_;
  base::Semaphore* sema_execute_start_;
  base::Semaphore* sema_execute_complete_;
  OptimizedCompilationJob* job_;
};

// Test attempts to stress a specific allocation failure during background
// compilation. Not crashing is the primary indicator of success.
UNINITIALIZED_TEST(TestConcurrentSparkPlugOOM) {
  FLAG_SCOPE(allow_natives_syntax);
  FLAG_SCOPE(concurrent_sparkplug);

  if (i::v8_flags.always_sparkplug) {
    // Skip test on always_sparkplug -- the FixedArray allocation will fail
    return;
  }

  // Need to disable this in order to ensure BaselineBatchCompiler::concurrent()
  // returns true.
  // ... I think?
  FLAG_VALUE_SCOPE(efficiency_mode_for_tiering_heuristics, false);

  v8::Isolate::CreateParams create_params;
  create_params.array_buffer_allocator = CcTest::array_buffer_allocator();
  create_params.constraints.set_max_old_generation_size_in_bytes(10 * i::MB);
  v8::Isolate* isolate = v8::Isolate::New(create_params);
  i::Isolate* i_isolate = reinterpret_cast<i::Isolate*>(isolate);
  {
    Zone zone(i_isolate->allocator(), ZONE_NAME);
    HandleScope handle_scope(i_isolate);
    v8::Isolate::Scope i_scope(isolate);
    LocalContext context(isolate);

    std::ostringstream script;
    script << "function test() {\n"
              "  const var0 = 6000;\n";
    // Attempt to create a fucntion with a >= ~1kb bytecode array size.
    for (int i = 0; i < 1000; ++i) {
      script << "  const var" << (i + 1) << " = " << (i + 1) << " + var0;\n";
    }
    script << "  return(var1000);\n"
              "}\n"
              "%PrepareFunctionForOptimization(test);\n"
              "test();\n";

    CompileRun(script.str().c_str());

    // Get function "test"
    auto test = GetGlobal<JSFunction>(i_isolate, "test");

    Handle<SharedFunctionInfo> test_sfi(test->shared(), i_isolate);
    DCHECK(test_sfi->HasBytecodeArray());
    IsCompiledScope compiled_scope_test(*test_sfi, i_isolate);
    JSFunction::EnsureFeedbackVector(i_isolate, test, &compiled_scope_test);

    i_isolate->baseline_batch_compiler()->EnqueueFunction(test);

    int length = 9.4 * i::MB / i::kTaggedSize;
    i_isolate->factory()->NewFixedArray(length, i::AllocationType::kOld);
    i_isolate->baseline_batch_compiler()->InstallBatch();

    ExpectSharedFunctionInfoState(i_isolate, *test_sfi, SfiState::Compiled);
  }
  isolate->Dispose();
}

}  // namespace compiler
}  // namespace internal
}  // namespace v8
