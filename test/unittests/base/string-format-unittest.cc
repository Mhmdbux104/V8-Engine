// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/base/string-format.h"

#include <cstdio>

#include "testing/gmock/include/gmock/gmock.h"
#include "testing/gtest-support.h"

namespace v8::base {

// Some hard-coded assumptions.
constexpr int kMaxPrintedIntLen = 11;
constexpr int kMaxPrintedSizetLen = sizeof(size_t) == 4 ? 10 : 20;

TEST(FormattedStringTest, Empty) {
  auto empty = FormattedString{};
  EXPECT_EQ("", decltype(empty)::kFormat);
  EXPECT_EQ(1, decltype(empty)::kMaxLen);
  EXPECT_EQ('\0', empty.PrintToArray()[0]);
}

TEST(FormattedStringTest, SingleString) {
  auto message = FormattedString{} << "foo";
  EXPECT_EQ("%s", decltype(message)::kFormat);

  constexpr std::array<char, 4> kExpectedOutput{'f', 'o', 'o', '\0'};
  EXPECT_EQ(kExpectedOutput, message.PrintToArray());
}

TEST(FormattedStringTest, Int) {
  auto message = FormattedString{} << 42;
  EXPECT_EQ("%d", decltype(message)::kFormat);
  // +1 for null-termination.
  EXPECT_EQ(kMaxPrintedIntLen + 1, decltype(message)::kMaxLen);

  EXPECT_THAT(message.PrintToArray().data(), ::testing::StrEq("42"));
}

TEST(FormattedStringTest, MaxInt) {
  auto message = FormattedString{} << std::numeric_limits<int>::max();
  auto result_arr = message.PrintToArray();
  // We *nearly* used the full reserved array size (the minimum integer is still
  // one character longer)..
  EXPECT_EQ(size_t{decltype(message)::kMaxLen}, result_arr.size());
  EXPECT_THAT(result_arr.data(), ::testing::StrEq("2147483647"));
}

TEST(FormattedStringTest, MinInt) {
  auto message = FormattedString{} << std::numeric_limits<int>::min();
  auto result_arr = message.PrintToArray();
  // We used the full reserved array size.
  EXPECT_EQ(size_t{decltype(message)::kMaxLen}, result_arr.size());
  EXPECT_THAT(result_arr.data(), ::testing::StrEq("-2147483648"));
}

TEST(FormattedStringTest, SizeT) {
  auto message = FormattedString{} << size_t{42};
  EXPECT_EQ("%zu", decltype(message)::kFormat);
  // +1 for null-termination.
  EXPECT_EQ(kMaxPrintedSizetLen + 1, decltype(message)::kMaxLen);

  EXPECT_THAT(message.PrintToArray().data(), ::testing::StrEq("42"));
}

TEST(FormattedStringTest, MaxSizeT) {
  auto message = FormattedString{} << std::numeric_limits<size_t>::max();
  auto result_arr = message.PrintToArray();
  // We used the full reserved array size.
  EXPECT_EQ(size_t{decltype(message)::kMaxLen}, result_arr.size());
  constexpr const char* kMaxSizeTStr =
      sizeof(size_t) == 4 ? "4294967295" : "18446744073709551615";
  EXPECT_THAT(result_arr.data(), ::testing::StrEq(kMaxSizeTStr));
}

TEST(FormattedStringTest, Combination) {
  auto message = FormattedString{} << "Expected " << 11 << " got " << size_t{42}
                                   << "!";
  EXPECT_EQ("%s%d%s%zu%s", decltype(message)::kFormat);
  size_t expected_array_len =
      strlen("Expected  got !") + kMaxPrintedIntLen + kMaxPrintedSizetLen + 1;
  EXPECT_EQ(expected_array_len, size_t{decltype(message)::kMaxLen});

  EXPECT_THAT(message.PrintToArray().data(),
              ::testing::StrEq("Expected 11 got 42!"));
}

inline std::string in_parens(int i) {
  char buffer[16];
  std::snprintf(buffer, 16, "(%d)", i);
  return std::string(buffer);
}

TEST(JoinStringTest, IntsToString) {
  auto ints = {4, 7};
  std::string s = join_string(ints.begin(), ints.end(), ", ");
  EXPECT_EQ(s, "4, 7");
}

TEST(JoinStringTest, IntsToStringWithTransformer) {
  auto ints = {4, 7};
  std::string s = join_string(ints.begin(), ints.end(), ", ",
                              [](int i) { return in_parens(i); });
  EXPECT_EQ(s, "(4), (7)");
}

TEST(JoinStringTest, IntsToStream) {
  auto ints = {4, 7};
  std::stringstream stream;
  stream << join_string(ints.begin(), ints.end(), ", ");
  EXPECT_EQ(stream.str(), "4, 7");
}

TEST(JoinStringTest, IntsToStreamWithTransformer) {
  auto ints = {4, 7};
  std::stringstream stream;
  stream << join_string(ints.begin(), ints.end(), ", ",
                        [](int i) { return in_parens(i); });
  EXPECT_EQ(stream.str(), "(4), (7)");
}

struct OnlyConvertible {
  int i;
  explicit operator std::string() const { return std::to_string(i * 10); }
};

TEST(JoinStringTest, OnlyConvertibleToString) {
  auto objs = {OnlyConvertible{4}, OnlyConvertible{7}};
  std::string s = join_string(objs.begin(), objs.end(), ", ");
  EXPECT_EQ(s, "40, 70");
}

TEST(JoinStringTest, OnlyConvertibleToStringWithTransformer) {
  auto objs = {OnlyConvertible{4}, OnlyConvertible{7}};
  std::string s = join_string(objs.begin(), objs.end(), ", ",
                              [](const auto& obj) { return in_parens(obj.i); });
  EXPECT_EQ(s, "(4), (7)");
}

TEST(JoinStringTest, OnlyConvertibleToStream) {
  auto objs = {OnlyConvertible{4}, OnlyConvertible{7}};
  std::stringstream stream;
  stream << join_string(objs.begin(), objs.end(), ", ");
  EXPECT_EQ(stream.str(), "40, 70");
}

TEST(JoinStringTest, OnlyConvertibleToStreamWithTransformer) {
  auto objs = {OnlyConvertible{4}, OnlyConvertible{7}};
  std::stringstream stream;
  stream << join_string(objs.begin(), objs.end(), ", ",
                        [](const auto& obj) { return in_parens(obj.i); });
  EXPECT_EQ(stream.str(), "(4), (7)");
}

struct OnlyStreamable {
  int i;
};
std::ostream& operator<<(std::ostream& stream, const OnlyStreamable& obj) {
  return stream << obj.i << obj.i;
}

TEST(JoinStringTest, OnlyStreamableToString) {
  auto objs = {OnlyStreamable{4}, OnlyStreamable{7}};
  std::string s = join_string(objs.begin(), objs.end(), ", ");
  EXPECT_EQ(s, "44, 77");
}

TEST(JoinStringTest, OnlyStreamableToStringWithTransformer) {
  auto objs = {OnlyStreamable{4}, OnlyStreamable{7}};
  std::string s = join_string(objs.begin(), objs.end(), ", ",
                              [](const auto& obj) { return in_parens(obj.i); });
  EXPECT_EQ(s, "(4), (7)");
}

TEST(JoinStringTest, OnlyStreamableToStream) {
  auto objs = {OnlyStreamable{4}, OnlyStreamable{7}};
  std::stringstream stream;
  stream << join_string(objs.begin(), objs.end(), ", ");
  EXPECT_EQ(stream.str(), "44, 77");
}

TEST(JoinStringTest, OnlyStreamableToStreamWithTransformer) {
  auto objs = {OnlyStreamable{4}, OnlyStreamable{7}};
  std::stringstream stream;
  stream << join_string(objs.begin(), objs.end(), ", ",
                        [](const auto& obj) { return in_parens(obj.i); });
  EXPECT_EQ(stream.str(), "(4), (7)");
}

struct ConvertibleAndStreamable {
  int i;
  explicit operator std::string() const { return std::to_string(i * 10); }
};
std::ostream& operator<<(std::ostream& stream,
                         const ConvertibleAndStreamable& obj) {
  return stream << obj.i << obj.i;
}

TEST(JoinStringTest, ConvertibleAndStreamableToString) {
  auto objs = {ConvertibleAndStreamable{4}, ConvertibleAndStreamable{7}};
  // Prioritizes string conversion.
  std::string s = join_string(objs.begin(), objs.end(), ", ");
  EXPECT_EQ(s, "40, 70");
}

TEST(JoinStringTest, ConvertibleAndStreamableToStringWithTransformer) {
  auto objs = {ConvertibleAndStreamable{4}, ConvertibleAndStreamable{7}};
  std::string s = join_string(objs.begin(), objs.end(), ", ",
                              [](const auto& obj) { return in_parens(obj.i); });
  EXPECT_EQ(s, "(4), (7)");
}

TEST(JoinStringTest, ConvertibleAndStreamableToStream) {
  auto objs = {ConvertibleAndStreamable{4}, ConvertibleAndStreamable{7}};
  std::stringstream stream;
  // Prioritizes streaming.
  stream << join_string(objs.begin(), objs.end(), ", ");
  EXPECT_EQ(stream.str(), "44, 77");
}
TEST(JoinStringTest, ConvertibleAndStreamableToStreamWithTransformer) {
  auto objs = {ConvertibleAndStreamable{4}, ConvertibleAndStreamable{7}};
  std::stringstream stream;
  stream << join_string(objs.begin(), objs.end(), ", ",
                        [](const auto& obj) { return in_parens(obj.i); });
  EXPECT_EQ(stream.str(), "(4), (7)");
}

}  // namespace v8::base
