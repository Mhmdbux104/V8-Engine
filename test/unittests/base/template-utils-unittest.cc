// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/base/template-utils.h"

#include "test/unittests/test-utils.h"

namespace v8 {
namespace base {

namespace {
template <typename T, size_t Size>
void CheckArrayEquals(const std::array<T, Size>& arr1,
                      const std::array<T, Size>& arr2) {
  for (size_t i = 0; i < Size; ++i) {
    CHECK_EQ(arr1[i], arr2[i]);
  }
}
}  // namespace

TEST(TemplateUtilsTest, MakeArraySimple) {
  auto computed_array = base::make_array<3>([](int i) { return 1 + (i * 3); });
  std::array<int, 3> expected{{1, 4, 7}};
  CheckArrayEquals(computed_array, expected);
}

namespace {
constexpr int doubleIntValue(int i) { return i * 2; }
};  // namespace

TEST(TemplateUtilsTest, MakeArrayConstexpr) {
  constexpr auto computed_array = base::make_array<3>(doubleIntValue);
  constexpr std::array<int, 3> expected{{0, 2, 4}};
  CheckArrayEquals(computed_array, expected);
}

TEST(TemplateUtilsTest, MakeArrayExplicitIndexes) {
  constexpr auto computed_array =
      base::make_array<>(doubleIntValue, base::index_sequence<4, 1, 2>{});
  constexpr std::array<int, 3> expected{{8, 2, 4}};
  CheckArrayEquals(computed_array, expected);
}

// Check the base::make_index_sequence statically:
static_assert(std::is_base_of<base::index_sequence<>,
                              base::make_index_sequence<0>>::value,
              "empty index sequence");
static_assert(std::is_base_of<base::index_sequence<0>,
                              base::make_index_sequence<1>>::value,
              "index sequence of size 1");
static_assert(std::is_base_of<base::index_sequence<0, 1, 2, 3, 4>,
                              base::make_index_sequence<5>>::value,
              "index sequence of size 5");
static_assert(std::is_base_of<base::index_sequence<0, 1, 2, 3, 4, 5>,
                              base::make_index_sequence<6>>::value,
              "index sequence of size 6");

}  // namespace base
}  // namespace v8
