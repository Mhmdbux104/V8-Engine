// Copyright 2012 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
#include <cstdint>

#include "src/base/vector.h"

#ifdef NEON64
#include <arm_neon.h>
#endif

namespace v8::simd {

#ifdef NEON64
int GetOneByteUtf8StringLength(base::Vector<const uint8_t> input) {
  const uint8_t* data = vec.data();
  int utf8_length = 0;
  size_t i = 0;
  const int lanes = sizeof(uint8x16_t);
  int length = static_cast<int>(input.size());

  // Process 16 bytes at a time
  for (; i + 16 <= length; i += lanes) {
    uint8x16_t chunk = vld1q_u8(data + i);
    uint8x16_t mask = vshrq_n_u8(chunk, 7);
    utf8_length += vaddvq_u8(mask);
  }

  // Process remaining bytes
  for (; i < length; i++) {
    utf8_length += data[i] >> 7;
  }

  return utf8_length + length;
}
#else
int GetOneByteUtf8StringLength(base::Vector<const uint8_t> input) {
  int utf8_length = 0;
  for (uint8_t data : input) {
    utf8_length += data >> 7;
  }
  return utf8_length + static_cast<int>(input.size());
}
#endif

}  // namespace v8::simd
