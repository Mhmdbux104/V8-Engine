// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "src/assembler-inl.h"
#include "src/base/platform/elapsed-timer.h"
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
  enum Config { kCompiled, kInterpreted, kLiftoff };
  static constexpr Config kConfigs[] = {kCompiled, kInterpreted, kLiftoff};
  static constexpr const char* kConfigNames[] = {"compiled", "interpreted",
                                                 "liftoff"};
  enum Benchmark { kSimpleLoop, kSmallIntAdditions, kBigIntAdditions };
  static constexpr Benchmark kBenchmarks[] = {kSimpleLoop,         // -
                                              kSmallIntAdditions,  // -
                                              kBigIntAdditions};   // -
  static constexpr const char* kBenchmarkNames[] = {
      "simple_loop", "small_int_additions", "big_int_additions"};

  using clock = std::chrono::high_resolution_clock;

  for (Benchmark b : kBenchmarks) {
    printf("\n===============================\nBenchmark: %s\n\n",
           kBenchmarkNames[b]);

    std::ostringstream csv;
    csv << "size,compile";
    for (Config c : kConfigs) csv << "," << kConfigNames[c];
    csv << "\n";
    csv << std::setiosflags(std::ios::fixed) << std::setprecision(3);

    int num_compilations = 10000;

    for (uint32_t size = 1; size < 1u << 21; size *= 2) {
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
            constexpr int32_t kInitialValue = 1000;
            constexpr int32_t kIncrementValue = 800;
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
              if (b == kSmallIntAdditions) {
                int8_t value = rand() & 0x7f;
                code.insert(code.end(), {WASM_I32V_1(value)});
              } else {
                int32_t value = rand();
                code.insert(code.end(), {WASM_I32V_5(value)});
              }
              code.insert(code.end(), {kExprI32Add});
            }
            code.insert(code.end(), {kExprReturn});
          } break;
        }
        r.Build(code.data(), code.data() + code.size());
        if (c == kCompiled) {
          double avg_compile_us = 0.;
          double total_compile_us = 0.;
          for (int i = num_compilations; i; --i) {
            WasmRunner<int32_t> r(c == kInterpreted ? kExecuteInterpreted
                                                    : kExecuteCompiled);
            r.AllocateLocal(kWasmI32);  // iteration count
            r.AllocateLocal(kWasmI32);  // result
            r.Build(code.data(), code.data() + code.size(), &avg_compile_us);
            total_compile_us += avg_compile_us;
          }
          printf(
              "Compilation took %.f milliseconds for %d runs (avg %.3f us)\n",
              1e-3 * total_compile_us, num_compilations,
              total_compile_us / num_compilations);
          csv << "," << total_compile_us / num_compilations;
          if (total_compile_us > 1e6) {
            num_compilations = std::max(
                1, num_compilations / static_cast<int>(total_compile_us / 1e6));
          }
        }

        if (c == kLiftoff) {
          r.InitLiftoff();
        } else if (c == kCompiled) {
          r.InitCompiledCode();
        }

        auto time_start = clock::now();
        std::chrono::milliseconds millis_till_start;
        size_t runs = 2;
        size_t total_runs = 0;
        for (;;) {
          for (size_t remaining = runs; remaining; --remaining) {
            if (c == kLiftoff) {
              r.CallLiftoff();
            } else {
              r.Call();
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
