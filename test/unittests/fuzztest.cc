// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "test/unittests/fuzztest.h"

#include <iostream>
#include <string>
#include <vector>

namespace v8::internal {

[[maybe_unused]]  static void ManyConditions(std::vector<int> input) {
  int i = 0;
  if (input.size() > 0 && input[0] >= 3 && input[0] <= 20) {
    i++;
  }
  if (input.size() > 1 && input[1] >= 150 && input[1] <= 200) {
    i++;
  }
  if (input.size() > 2 && input[2] >= 200 && input[2] <= 250) {
    i++;
  }
  if (input.size() > 3 && input[3] >= 250 && input[3] <= 1000) {
    i++;
  }
  if (input.size() > 4 && input[4] >= 1000 && input[4] <= 2000) {
    i++;
  }

  if (i >= 4) {
    // Trigger the bug if 4/5 conditions above execute.
    int* adr = new int(3);
    std::cout << *(adr + 3);
  }
}

V8_FUZZ_TEST(SmokeTest, ManyConditions)
    .WithDomains(fuzztest::VectorOf(fuzztest::InRange(1, 2000)));

[[maybe_unused]] static void SingleString(std::string input) {
  if (input == "V8") {
    int* adr = new int(3);
    std::cout << *(adr + 3);
  }
}

V8_FUZZ_TEST(SmokeTest, SingleString);

}  // namespace v8::internal
