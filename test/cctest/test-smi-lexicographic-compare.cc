// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <set>

#include "src/v8.h"
#include "test/cctest/cctest.h"

namespace v8 {
namespace internal {

namespace {

void AddSigned(std::set<Smi*>& smis, int64_t x) {
  if (!Smi::IsValid(x)) return;

  smis.insert(Smi::FromInt(static_cast<int>(x)));
  smis.insert(Smi::FromInt(static_cast<int>(-x)));
}

bool Test(Smi* a, Smi* b) {
  bool actual_is_less = SmiLexicographicCompare(a, b)->value() < 0;

  std::string str_a = std::to_string(a->value());
  std::string str_b = std::to_string(b->value());
  bool expected_is_less = std::lexicographical_compare(
      str_a.begin(), str_a.end(), str_b.begin(), str_b.end());

  return actual_is_less == expected_is_less;
}

}  // namespace

TEST(TestSmiLexicographicCompare) {
  v8::HandleScope scope(CcTest::isolate());

  std::set<Smi*> smis;

  constexpr int64_t kBiggerThanAnySmi = 10 * 1000 * 1000 * 1000l;
  for (int64_t xb = 1; xb <= kBiggerThanAnySmi; xb *= 10) {
    for (int64_t xf = 0; xf <= 9; ++xf) {
      for (int64_t xo = -1; xo <= 1; ++xo) {
        AddSigned(smis, xb * xf + xo);
      }
    }
  }

  for (int64_t yb = 1; yb <= kBiggerThanAnySmi; yb *= 2) {
    for (int64_t yo = -2; yo <= 2; ++yo) {
      AddSigned(smis, yb + yo);
    }
  }

  for (Smi* a : smis) {
    for (Smi* b : smis) {
      CHECK(Test(a, b));
    }
  }
}

}  // namespace internal
}  // namespace v8
