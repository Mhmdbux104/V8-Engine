// Copyright 2014 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <memory>
#include <random>

#include "include/cppgc/platform.h"
#include "include/libplatform/libplatform.h"
#include "include/v8-initialization.h"
#include "src/base/compiler-specific.h"
#include "src/base/page-allocator.h"
#include "testing/gmock/include/gmock/gmock.h"

#ifdef V8_ENABLE_FUZZTEST
#include "absl/flags/parse.h"
#include "third_party/fuzztest/src/fuzztest/init_fuzztest.h"
#endif  // V8_ENABLE_FUZZTEST

#ifdef V8_USE_PERFETTO
#include "src/tracing/trace-event.h"
#endif  // V8_USE_PERFETTO

namespace {

class CppGCEnvironment final : public ::testing::Environment {
 public:
  void SetUp() override {
    // Initialize the process for cppgc with an arbitrary page allocator. This
    // has to survive as long as the process, so it's ok to leak the allocator
    // here.
    cppgc::InitializeProcess(new v8::base::PageAllocator());

#ifdef V8_USE_PERFETTO
    // Set up the in-process perfetto backend.
    perfetto::TracingInitArgs init_args;
    init_args.backends = perfetto::BackendType::kInProcessBackend;
    perfetto::Tracing::Initialize(init_args);
#endif  // V8_USE_PERFETTO
  }

  void TearDown() override { cppgc::ShutdownProcess(); }
};

}  // namespace

#ifdef V8_ENABLE_FUZZTEST
using u32 = uint_least32_t;
using engine = std::mt19937;
#endif  // V8_ENABLE_FUZZTEST

int main(int argc, char** argv) {
  // Don't catch SEH exceptions and continue as the following tests might hang
  // in an broken environment on windows.
  testing::GTEST_FLAG(catch_exceptions) = false;

  // Most V8 unit-tests are multi-threaded, so enable thread-safe death-tests.
  testing::FLAGS_gtest_death_test_style = "threadsafe";

  testing::InitGoogleMock(&argc, argv);
  testing::AddGlobalTestEnvironment(new CppGCEnvironment);
  v8::V8::SetFlagsFromCommandLine(&argc, argv, true);
  v8::V8::InitializeExternalStartupData(argv[0]);
  v8::V8::InitializeICUDefaultLocation(argv[0]);

#ifdef V8_ENABLE_FUZZTEST
#ifdef V8_USE_CENTIPEDE
  int argc_new = argc + 1;
  char* array[argc_new];
  for (int i = 0; i < argc; i++) {
    array[i] = argv[i];
  }
  std::random_device os_seed;
  const u32 seed = os_seed();
  engine generator(seed);

  const std::vector<std::string> full_names = fuzztest::ListRegisteredTests();
  std::uniform_int_distribution<u32> distribute(0, full_names.size() - 1);
  const u32 index = distribute(generator);
  std::string chosen_one = "--fuzz=" + full_names[index];

  std::cout << "******** " << index << " " << full_names.size() << " "
            << chosen_one << std::endl;

  array[argc] = const_cast<char*>(chosen_one.c_str());
  std::cout << "[*] Chosen test: " << array[argc] << '\n';
  char** arrayp = reinterpret_cast<char**>(array);
  std::cout << array[argc] << std::endl;
  absl::ParseCommandLine(argc_new, arrayp);
  fuzztest::InitFuzzTest(&argc_new, &arrayp);
#else
  fuzztest::InitFuzzTest(&argc, &argv);
#endif  // V8_ENABLE_FUZZTEST
#endif  // V8_ENABLE_FUZZTEST

  return RUN_ALL_TESTS();
}
