// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/base/vlq.h"

#include <limits>

namespace v8 {
namespace base {

static constexpr uint32_t kContinueShift = 7;
static constexpr uint32_t kContinueMask = 1 << kContinueShift;
static constexpr uint32_t kDataMask = kContinueMask - 1;

void VLQEncode(const std::function<void(byte)>& push_back, int32_t value) {
  // This wouldn't handle kMinInt correctly if it ever encountered it.
  DCHECK_NE(value, std::numeric_limits<int32_t>::min());
  bool has_next;
  bool is_negative = value < 0;
  // Encode sign in least significant bit.
  uint32_t bits = static_cast<uint32_t>((is_negative ? -value : value) << 1) |
                  static_cast<uint32_t>(is_negative);
  do {
    byte cur_byte = bits & kDataMask;
    bits >>= kContinueShift;
    has_next = bits != 0;
    // The most significant bit is set when we are not done with the value yet.
    cur_byte |= static_cast<uint32_t>(has_next) << kContinueShift;
    push_back(cur_byte);
  } while (has_next);
}

int32_t VLQDecode(byte* data_start, byte* data_end, int* index) {
  byte cur_byte = 0;
  uint32_t bits = 0;
  size_t shift = 0;
  do {
    DCHECK_LT(data_start + *index, data_end);
    cur_byte = data_start[(*index)++];
    bits += (cur_byte & kDataMask) << shift;
    shift += kContinueShift;
  } while (cur_byte & kContinueMask);
  // Sign is encoded in least significant bit.
  bool is_negative = (bits & 1) == 1;
  int32_t result = bits >> 1;
  return is_negative ? -result : result;
}

}  // namespace base
}  // namespace v8
