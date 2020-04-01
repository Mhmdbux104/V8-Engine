// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/cppgc/source-location.h"

#include "src/base/macros.h"

#include "testing/gtest/include/gtest/gtest.h"

namespace cppgc {
namespace internal {

namespace {
constexpr char kFileName[] = "source-location_unittests.cc";

bool Contains(const std::string& base_string, const std::string& substring) {
  return base_string.find(substring) != std::string::npos;
}

}  // namespace

TEST(SourceLocationTest, DefaultCtor) {
  constexpr SourceLocation loc;
  EXPECT_EQ(nullptr, loc.Function());
  EXPECT_EQ(nullptr, loc.FileName());
  EXPECT_EQ(0u, loc.Line());
}

void TestSourceLocationCurrent() {
  static constexpr char kFunctionName[] = "TestSourceLocationCurrent";
  static constexpr size_t kNextLine = __LINE__ + 1;
  constexpr auto loc = SourceLocation::Current();
#if !CPPGC_SUPPORTS_LOCATION_BUILTINS
  EXPECT_EQ(nullptr, loc.Function());
  EXPECT_EQ(nullptr, loc.FileName());
  EXPECT_EQ(0u, loc.Line());
  USE(kNextLine);
  return;
#endif
  EXPECT_EQ(kNextLine, loc.Line());
  EXPECT_TRUE(Contains(loc.FileName(), kFileName));
  EXPECT_TRUE(Contains(loc.Function(), kFunctionName));
}

TEST(SourceLocationTest, Current) { TestSourceLocationCurrent(); }

void TestSourceLocationFromHere() {
  static constexpr char kFunctionName[] = "TestSourceLocationFromHere";
  static constexpr size_t kNextLine = __LINE__ + 1;
  constexpr SourceLocation loc = CPPGC_FROM_HERE;
  EXPECT_EQ(kNextLine, loc.Line());
  EXPECT_TRUE(Contains(loc.FileName(), kFileName));
  EXPECT_TRUE(Contains(loc.Function(), kFunctionName));
}

TEST(SourceLocationTest, FromHere) { TestSourceLocationFromHere(); }

void TestToString() {
  static constexpr char kFunctionName[] = "TestToString";
  static constexpr size_t kNextLine = __LINE__ + 3;
  static const std::string kDescriptor =
      std::string(__func__) + "@" + __FILE__ + ":" + std::to_string(kNextLine);
  constexpr SourceLocation loc = CPPGC_FROM_HERE;
  const auto string = loc.ToString();
  EXPECT_EQ(kDescriptor, string);
  EXPECT_TRUE(Contains(string, kFileName));
  EXPECT_TRUE(Contains(string, kFunctionName));
  EXPECT_TRUE(Contains(string, std::to_string(kNextLine)));
}

TEST(SourceLocationTest, ToString) { TestToString(); }

}  // namespace internal
}  // namespace cppgc
