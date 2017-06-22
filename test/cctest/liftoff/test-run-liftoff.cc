// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "src/assembler-inl.h"
#include "src/base/platform/elapsed-timer.h"
#include "src/compiler/wasm-baseline.h"
#include "src/utils.h"
#include "test/cctest/cctest.h"
#include "test/cctest/compiler/value-helper.h"
#include "test/cctest/wasm/wasm-run-utils.h"
#include "test/common/wasm/test-signatures.h"
#include "test/common/wasm/wasm-macro-gen.h"

#include <chrono>
#include <iomanip>

using namespace v8::base;
using namespace v8::internal;
using namespace v8::internal::compiler;
using namespace v8::internal::wasm;

TEST(Int32ConstAdd) {
  WasmRunner<int32_t> r(kExecuteCompiled);
  constexpr int32_t kValueA = 0x11223344;
  constexpr int32_t kValueB = 0x41516171;
  constexpr int32_t kExpectedResult = kValueA + kValueB;
  BUILD(r, WASM_I32_ADD(WASM_I32V_5(kValueA), WASM_I32V_5(kValueB)),
        kExprReturn);
  CHECK_EQ(kExpectedResult, r.Call());
  r.InitLiftoff();
  CHECK_EQ(0, r.CallLiftoff());
}

TEST(GetAndSetLocal) {
  WasmRunner<int32_t> r(kExecuteCompiled);
  r.AllocateLocal(kWasmI32);
  r.AllocateLocal(kWasmI32);
  constexpr int32_t kValueA = 0x11223344;
  constexpr int32_t kValueB = 0x41516171;
  constexpr int32_t kExpectedResult = kValueA + kValueB;
  BUILD(r, WASM_SET_LOCAL(0, WASM_I32V_5(kValueA)),
        WASM_SET_LOCAL(1, WASM_I32V_5(kValueB)),
        WASM_I32_ADD(WASM_GET_LOCAL(1), WASM_GET_LOCAL(0)), kExprReturn);
  CHECK_EQ(kExpectedResult, r.Call());
  r.InitLiftoff();
  CHECK_EQ(0, r.CallLiftoff());
}

TEST(CountDownLoop) {
  WasmRunner<int32_t> r(kExecuteCompiled);
  r.AllocateLocal(kWasmI32);  // iteration count
  r.AllocateLocal(kWasmI32);  // result
  constexpr int32_t kNumIterations = 7;
  constexpr int32_t kInitialValue = 1000;
  constexpr int32_t kIncrementValue = 800;
  constexpr int32_t kExpectedResult =
      kInitialValue + kNumIterations * kIncrementValue;
  BUILD(r,
        // Store initial values into local variables.
        WASM_SET_LOCAL(0, WASM_I32V_5(kNumIterations)),
        WASM_SET_LOCAL(1, WASM_I32V_5(kInitialValue)),
        WASM_LOOP(
            // Increment local 1 by {kIncrementValue}.
            WASM_SET_LOCAL(1, WASM_I32_ADD(WASM_GET_LOCAL(1),
                                           WASM_I32V_2(kIncrementValue))),
            // Decrement local 0 by 1.
            WASM_SET_LOCAL(0, WASM_I32_SUB(WASM_GET_LOCAL(0), WASM_ONE)),
            // Continue if local 0 is not 0.
            WASM_BR_IF(0, WASM_GET_LOCAL(0))),
        // Return local 1.
        WASM_RETURN1(WASM_GET_LOCAL(1)));
  CHECK_EQ(kExpectedResult, r.Call());
  r.InitLiftoff();
  CHECK_EQ(0, r.CallLiftoff());
}

TEST(Benchmarks) {
  enum Config { kCompiled, kInterpreted, kLiftoff, kBaseline };
  static constexpr Config kConfigs[] = {kCompiled, kInterpreted, kLiftoff,
                                        kBaseline};
  static constexpr const char* kConfigNames[] = {"compiled", "interpreted",
                                                 "liftoff", "baseline"};
  enum Benchmark { kSimpleLoop, kSmallIntAdditions, kBigIntAdditions };
  static constexpr Benchmark kBenchmarks[] = {kSimpleLoop,         // -
                                              kSmallIntAdditions,  // -
                                              kBigIntAdditions};   // -
  static constexpr const char* kBenchmarkNames[] = {
      "simple_loop", "small_int_additions", "big_int_additions"};

  constexpr int32_t kInitialValue = 1000;
  constexpr int32_t kIncrementValue = 800;

  constexpr bool print_code = true;

  using clock = std::chrono::high_resolution_clock;

  Isolate* isolate = CcTest::InitIsolateOnce();

  auto MakeBaselineCode = [&](Benchmark b, uint32_t size) {
    CodeDesc desc;
    WasmBaselineCompiler comp(isolate);
    switch (b) {
      case kBigIntAdditions:
      case kSmallIntAdditions: {
        comp.StartFunction({}, 8);
        comp.I32Const(0);
        for (uint32_t i = 0; i < size; ++i) {
          int32_t value = rand();
          if (b == kSmallIntAdditions) {
            value = (value & 0x7f) - 0x40;
          }
          comp.I32Const(value);
          comp.I32Add();
        }
        comp.Return(kWasmI32);
      } break;
      case kSimpleLoop:
        ValueType locals[] = {kWasmI32, kWasmI32};
        comp.StartFunction(ArrayVector(locals), 8);
        comp.I32Const(size);
        comp.SetLocal(0);
        comp.I32Const(kInitialValue);
        comp.SetLocal(1);
        comp.StartBlock(true, {nullptr, 0});
        // Increase local 1 by kIncrementValue.
        comp.GetLocal(1);
        comp.I32Const(kIncrementValue);
        comp.I32Add();
        comp.SetLocal(1);
        // Decrement local 0 by 1.
        comp.GetLocal(0);
        comp.I32Const(1);
        comp.I32Sub();
        comp.SetLocal(0);
        // Continue if local 0 is not 0.
        comp.GetLocal(0);
        comp.BrIf(0);
        comp.EndBlock();
        comp.GetLocal(1);
        comp.Return(kWasmI32);
    }
    comp.EndFunction();
    comp.GetCode(isolate, &desc);
    Handle<Code> code;
    code = isolate->factory()->NewCode(
        desc, Code::ComputeFlags(Code::WASM_FUNCTION), code);
    return code;
  };

  for (Benchmark b : kBenchmarks) {
    printf("\n===============================\nBenchmark: %s\n\n",
           kBenchmarkNames[b]);

    std::ostringstream csv;
    csv << "size";
    for (Config c : kConfigs) {
      if (c == kCompiled) csv << ",compile_tf,size_tf";
      if (c == kBaseline) csv << ",compile_baseline,size_baseline";
      csv << "," << kConfigNames[c];
    }
    csv << "\n";
    csv << std::setiosflags(std::ios::fixed) << std::setprecision(3);

    int num_compilations = 10000;
    int num_baseline_compilations = 10000;

    for (uint32_t size = 1; size < 1u << 21; size *= 2) {
      HandleScope size_scope(isolate);
      printf("--- Size: %u\n", size);
      csv << size;
      for (Config c : kConfigs) {
        WasmRunner<int32_t> r(c == kInterpreted ? kExecuteInterpreted
                                                : kExecuteCompiled);
        std::vector<uint8_t> code;
        switch (b) {
          case kSimpleLoop: {
            r.AllocateLocal(kWasmI32);  // iteration count
            r.AllocateLocal(kWasmI32);  // result
            code.insert(code.end(),
                        {// Store initial values into local variables.
                         WASM_SET_LOCAL(0, WASM_I32V_5(size)),
                         WASM_SET_LOCAL(1, WASM_I32V_5(kInitialValue)),
                         WASM_LOOP(
                             // Increment local 1 by {kIncrementValue}.
                             WASM_SET_LOCAL(
                                 1, WASM_I32_ADD(WASM_GET_LOCAL(1),
                                                 WASM_I32V_2(kIncrementValue))),
                             // Decrement local 0 by 1.
                             WASM_SET_LOCAL(
                                 0, WASM_I32_SUB(WASM_GET_LOCAL(0), WASM_ONE)),
                             // Continue if local 0 is not 0.
                             WASM_BR_IF(0, WASM_GET_LOCAL(0))),
                         // Return local 1.
                         WASM_RETURN1(WASM_GET_LOCAL(1))});
          } break;
          case kSmallIntAdditions:
          case kBigIntAdditions: {
            code.insert(code.end(), {WASM_ZERO});
            for (uint32_t i = 0; i < size; ++i) {
              static_assert(RAND_MAX >= 1 << 30, "Use better RNG");
              int32_t value = rand();
              if (b == kSmallIntAdditions) {
                value = (value & 0x7f) - 0x40;
                code.insert(code.end(), {WASM_I32V_1(value)});
              } else {
                code.insert(code.end(), {WASM_I32V_5(value)});
              }
              code.insert(code.end(), {kExprI32Add});
            }
            code.insert(code.end(), {kExprReturn});
          } break;
        }
        r.Build(code.data(), code.data() + code.size());
        if (c == kCompiled) {
          if (print_code) r.module().GetFunctionCode(0)->Print();
          double avg_compile_us = 0.;
          double total_compile_us = 0.;
          uint64_t total_code_size = 0;
          for (int i = num_compilations; i; --i) {
            HandleScope inner_scope(isolate);
            WasmRunner<int32_t> r(kExecuteCompiled);
            r.AllocateLocal(kWasmI32);  // iteration count
            r.AllocateLocal(kWasmI32);  // result
            r.Build(code.data(), code.data() + code.size(), &avg_compile_us);
            total_compile_us += avg_compile_us;
            total_code_size +=
                r.module().GetFunctionCode(0)->instruction_size();
          }
          printf(
              "Compilation took %.f milliseconds for %d runs (avg %.3f us); "
              "avg code size: %" PRIu64 " bytes\n",
              1e-3 * total_compile_us, num_compilations,
              total_compile_us / num_compilations,
              total_code_size / num_compilations);
          csv << "," << total_compile_us / num_compilations << ","
              << total_code_size / num_compilations;
          if (total_compile_us > 1e6) {
            num_compilations = std::max(
                1, num_compilations / static_cast<int>(total_compile_us / 1e6));
          }
        }

        if (c == kLiftoff) {
          r.InitLiftoff();
        } else if (c == kCompiled) {
          r.InitCompiledCode();
        } else if (c == kBaseline) {
          double total_compile_us = 0.;
          uint64_t total_code_size = 0;
          for (int i = num_baseline_compilations; i; --i) {
            HandleScope inner_scope(isolate);
            auto time_start = clock::now();
            Handle<Code> code = MakeBaselineCode(b, size);
            auto micros_till_start =
                std::chrono::duration_cast<std::chrono::microseconds>(
                    clock::now() - time_start);
            total_compile_us += micros_till_start.count();
            total_code_size += code->instruction_size();
          }
          printf(
              "Baseline compilation took %.f milliseconds for %d runs (avg "
              "%.3f us); avg code size: %" PRIu64 " bytes\n",
              1e-3 * total_compile_us, num_baseline_compilations,
              total_compile_us / num_baseline_compilations,
              total_code_size / num_baseline_compilations);
          csv << "," << total_compile_us / num_baseline_compilations << ","
              << total_code_size / num_baseline_compilations;
          if (total_compile_us > 1e6) {
            num_baseline_compilations =
                std::max(1, num_baseline_compilations /
                                static_cast<int>(total_compile_us / 1e6));
          }
          Handle<Code> code = MakeBaselineCode(b, size);
          if (print_code) code->Print();
          r.InitBaselineCompiledCode(code);
        }

        auto time_start = clock::now();
        std::chrono::milliseconds millis_till_start;
        size_t runs = 2;
        size_t total_runs = 0;
        int32_t result = 0;
        for (;;) {
          for (size_t remaining = runs; remaining; --remaining) {
            if (c == kLiftoff) {
              result = r.CallLiftoff();
            } else {
              result = r.Call();
            }
          }
          total_runs += runs;
          runs += runs / 2;
          CHECK_GE(size_t{1} << 60, runs);
          auto time_end = clock::now();
          millis_till_start =
              std::chrono::duration_cast<std::chrono::milliseconds>(time_end -
                                                                    time_start);
          if (millis_till_start.count() > 1000) break;
        }
        printf("result: %d\n", result);
        printf("[%s] %zu runs in %" PRIi64 " milliseconds (avg %.3f us)\n",
               kConfigNames[c], total_runs, millis_till_start.count(),
               1e3 * millis_till_start.count() / total_runs);
        csv << "," << 1e3 * millis_till_start.count() / total_runs;
      }
      csv << "\n";
      printf("CSV:\n%s\n", csv.str().c_str());
    }
  }
}
