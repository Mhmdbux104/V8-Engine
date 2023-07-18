// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_BASE_BYTES_H_
#define V8_HEAP_BASE_BYTES_H_

#include <algorithm>
#include <cstddef>

#include "src/base/optional.h"
#include "src/base/platform/time.h"
#include "src/base/ring-buffer.h"

namespace heap::base {

struct BytesAndDuration final {
  size_t bytes;
  v8::base::TimeDelta duration;
};

constexpr BytesAndDuration MakeBytesAndDuration(uint64_t bytes,
                                                v8::base::TimeDelta duration) {
  return {bytes, duration};
}

static constexpr BytesAndDuration kEmptyBytesAndDuration =
    MakeBytesAndDuration(0, v8::base::TimeDelta());

using BytesAndDurationBuffer = v8::base::RingBuffer<BytesAndDuration>;

// Returns the average speed of events recorded in `buffer` including an
// `initial` event in Bytes/ms. If provided, `selected_duration` will bound the
// events considered (which uses the order of events in
// `BytesAndDurationBuffer`).
inline double AverageSpeed(
    const BytesAndDurationBuffer& buffer, const BytesAndDuration& initial,
    v8::base::Optional<v8::base::TimeDelta> selected_duration) {
  const BytesAndDuration sum = buffer.Reduce(
      [selected_duration](BytesAndDuration a, BytesAndDuration b) {
        if (selected_duration.has_value() &&
            a.duration >= selected_duration.value()) {
          return a;
        }
        return MakeBytesAndDuration(a.bytes + b.bytes, a.duration + b.duration);
      },
      initial);
  const auto duration = sum.duration;
  if (duration.IsZero()) {
    return 0.0;
  }
  return static_cast<double>(sum.bytes) / duration.InMillisecondsF();
}

// Returns the average speed of events recorded in `buffer` including an
// `initial` event in Bytes/ms. If provided, `selected_duration` will bound the
// events considered (which uses the order of events in
// `BytesAndDurationBuffer`).
template <size_t MIN_AVG_SPEED, size_t MAX_AVG_SPEED>
inline double AverageSpeed(
    const BytesAndDurationBuffer& buffer, const BytesAndDuration& initial,
    v8::base::Optional<v8::base::TimeDelta> selected_duration) {
  const double unbounded_average =
      AverageSpeed(buffer, initial, selected_duration);
  return std::max(std::min(unbounded_average, double{MAX_AVG_SPEED}),
                  double{MIN_AVG_SPEED});
}

}  // namespace heap::base

#endif  // V8_HEAP_BASE_BYTES_H_
