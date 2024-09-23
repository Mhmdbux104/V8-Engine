// Copyright 2012 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
#include <hwy/highway.h>

#include <cstdint>

#include "src/base/vector.h"

HWY_BEFORE_NAMESPACE();
namespace v8::simd {
namespace HWY_NAMESPACE {
namespace hn = hwy::HWY_NAMESPACE;

int GetOneByteUtf8StringLength(base::Vector<const uint8_t> input) {
  const uint8_t* data = input.data();
  int utf8_length = 0;
  int i = 0;
  int length = static_cast<int>(input.size());

  // Define Highway operations
  const hn::ScalableTag<uint8_t> d;
  const int N = hn::Lanes(d);

  // Process N bytes at a time
  for (; i + N <= length; i += N) {
    auto chunk = hn::Load(d, data + i);
    auto mask = hn::ShiftRight<7>(chunk);
    utf8_length += hn::ReduceSum(d, mask);
  }

  // Process remaining bytes
  for (; i < length; i++) {
    utf8_length += data[i] >> 7;
  }

  return utf8_length + length;
}

}  // namespace HWY_NAMESPACE
}  // namespace v8::simd
HWY_AFTER_NAMESPACE();

namespace v8::simd {

HWY_EXPORT(GetOneByteUtf8StringLength);
int GetOneByteUtf8StringLength(base::Vector<const uint8_t> input) {
  return HWY_DYNAMIC_DISPATCH(GetOneByteUtf8StringLength)(input);
}

}  // namespace v8::simd
