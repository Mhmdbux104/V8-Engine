// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/base/bytes.h"

#include "src/base/optional.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace heap::base {

TEST(BytesAndDurationTest, MakeBytesAndDuration) {
  const auto bad =
      MakeBytesAndDuration(17, v8::base::TimeDelta::FromMilliseconds(35));
  EXPECT_EQ(bad.bytes, 17u);
  EXPECT_EQ(bad.duration.InMilliseconds(), 35);
}

TEST(BytesAndDurationTest, InitialAsAverage) {
  BytesAndDurationBuffer buffer;
  EXPECT_DOUBLE_EQ(
      100.0 / 2,
      AverageSpeed(
          buffer,
          MakeBytesAndDuration(100, v8::base::TimeDelta::FromMilliseconds(2)),
          v8::base::nullopt));
}

TEST(BytesAndDurationTest, SelectedDuration) {
  BytesAndDurationBuffer buffer;
  // The entry will be ignored because of the selected duration below filtering
  // for the last 2ms.
  buffer.Push(
      MakeBytesAndDuration(100, v8::base::TimeDelta::FromMilliseconds(8)));
  EXPECT_DOUBLE_EQ(
      100.0 / 2,
      AverageSpeed(
          buffer,
          MakeBytesAndDuration(100, v8::base::TimeDelta::FromMilliseconds(2)),
          v8::base::TimeDelta::FromMilliseconds(2)));
}

TEST(BytesAndDurationTest, Empty) {
  BytesAndDurationBuffer buffer;
  EXPECT_DOUBLE_EQ(
      0.0, AverageSpeed(buffer, kEmptyBytesAndDuration, v8::base::nullopt));
}

TEST(BytesAndDurationTest, Clear) {
  BytesAndDurationBuffer buffer;
  buffer.Push(
      MakeBytesAndDuration(100, v8::base::TimeDelta::FromMilliseconds(2)));
  EXPECT_DOUBLE_EQ(100.0 / 2, AverageSpeed(buffer, kEmptyBytesAndDuration,
                                           v8::base::nullopt));
  buffer.Clear();
  EXPECT_DOUBLE_EQ(
      0.0, AverageSpeed(buffer, kEmptyBytesAndDuration, v8::base::nullopt));
}

TEST(BytesAndDurationTest, MaxSpeed) {
  BytesAndDurationBuffer buffer;
  static constexpr size_t kMaxBytesPerMs = 1024;
  buffer.Push(MakeBytesAndDuration(
      kMaxBytesPerMs, v8::base::TimeDelta::FromMillisecondsD(0.5)));
  const double bounded_speed = AverageSpeed<0, kMaxBytesPerMs>(
      buffer, kEmptyBytesAndDuration, v8::base::nullopt);
  EXPECT_DOUBLE_EQ(double{kMaxBytesPerMs}, bounded_speed);
}

TEST(BytesAndDurationTest, MinSpeed) {
  BytesAndDurationBuffer buffer;
  static constexpr size_t kMinBytesPerMs = 1;
  buffer.Push(MakeBytesAndDuration(kMinBytesPerMs,
                                   v8::base::TimeDelta::FromMillisecondsD(2)));
  const double bounded_speed = AverageSpeed<kMinBytesPerMs, 1000000>(
      buffer, kEmptyBytesAndDuration, v8::base::nullopt);
  EXPECT_DOUBLE_EQ(double{kMinBytesPerMs}, bounded_speed);
}

TEST(BytesAndDurationTest, RingBufferAverage) {
  BytesAndDurationBuffer buffer;
  size_t sum = 0;
  for (size_t i = 0; i < BytesAndDurationBuffer::kSize; ++i) {
    sum += i + 1;
    buffer.Push(
        MakeBytesAndDuration(i + 1, v8::base::TimeDelta::FromMillisecondsD(1)));
    EXPECT_DOUBLE_EQ(
        static_cast<double>(sum) / (i + 1),
        AverageSpeed(buffer, kEmptyBytesAndDuration, v8::base::nullopt));
  }
  EXPECT_DOUBLE_EQ(
      static_cast<double>(sum) / BytesAndDurationBuffer::kSize,
      AverageSpeed(buffer, kEmptyBytesAndDuration, v8::base::nullopt));
  // Overflow the ring buffer.
  buffer.Push(
      MakeBytesAndDuration(100, v8::base::TimeDelta::FromMilliseconds(1)));
  EXPECT_DOUBLE_EQ(
      static_cast<double>(sum + 100 - 1) / BytesAndDurationBuffer::kSize,
      AverageSpeed(buffer, kEmptyBytesAndDuration, v8::base::nullopt));
}

}  // namespace heap::base
