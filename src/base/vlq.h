// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BASE_VLQ_H_
#define V8_BASE_VLQ_H_

#include <vector>

#include "src/base/base-export.h"
#include "src/base/memory.h"

namespace v8 {
namespace base {

// Encodes value using variable-length encoding and stores it using the passed
// push_back function.
V8_BASE_EXPORT void VLQEncode(const std::function<void(byte)>& push_back,
                              int32_t value);

// Wrapper of VLQEncode for std::vector backed storage containers.
template <typename A>
void VLQEncode(std::vector<byte, A>* data, int32_t value) {
  VLQEncode([data](byte value) { data->push_back(value); }, value);
}

// Decodes a variable-length encoded value stored in contiguous memory starting
// at data_start + index, updating index to where the next encoded value starts.
V8_BASE_EXPORT int32_t VLQDecode(byte* data_start, byte* data_end, int* index);

// Wrapper of VLQDecode for internal array-like types.
template <typename Array>
int32_t VLQDecode(Array data, int* index) {
  return VLQDecode(data.GetDataStartAddress(), data.GetDataEndAddress(), index);
}

}  // namespace base
}  // namespace v8

#endif  // V8_BASE_VLQ_H_
