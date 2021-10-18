// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/utils/hex-format.h"

#include <stddef.h>
#include <stdint.h>

namespace v8 {
namespace internal {

inline char ValueToHexChar(uint8_t value) {
  DCHECK_LT(value, 16);

  if (value < 10) {
    return '0' + value;
  }

  return 'a' + (value - 10);
}

void FormatBytesToHex(char* formatted, size_t size_of_formatted,
                      const uint8_t* val, size_t size_of_val) {
  // Prevent overflow by ensuring that the value can't exceed
  // 0x20000000 in length, which would be 0x40000000 when formatted
  CHECK_LT(size_of_val, 0x20000000);
  CHECK(size_of_formatted >= (size_of_val * 2));

  for (size_t index = 0; index < size_of_val; index++) {
    size_t dest_index = index << 1;
    uint8_t current = val[index];
    uint8_t upper_bits = (current & 0xf0) >> 4;
    uint8_t lower_bits = current & 0x0f;
    char upper_char = ValueToHexChar(upper_bits);
    formatted[dest_index] = upper_char;
    char lower_char = ValueToHexChar(lower_bits);
    formatted[dest_index + 1] = lower_char;
  }
}

}  // namespace internal
}  // namespace v8
