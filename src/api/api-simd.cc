// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
#include <hwy/foreach_target.h>
#include <hwy/highway.h>

#include <cstdint>

#include "src/base/vector.h"

HWY_BEFORE_NAMESPACE();
namespace v8::simd {
namespace HWY_NAMESPACE {
namespace hn = hwy::HWY_NAMESPACE;

int GetOneByteUtf8StringLength(base::Vector<const uint8_t> input) {
  const uint8_t* data = input.data();
  int length = static_cast<int>(input.size());
  int utf8_length = length;
  int i = 0;

  // Define Highway operations
  const hn::ScalableTag<uint8_t> d8;
  const int N = hn::Lanes(d8);
  const hn::ScalableTag<int32_t> d32;

  // Process N bytes at a time
  auto sum = hn::Zero(d32);
  for (; i + N <= length; i += N) {
    auto chunk = hn::Load(d8, data + i);
    auto mask = hn::ShiftRight<7>(chunk);
    sum = hn::Add(sum,
                  hn::Set(d32, static_cast<int32_t>(hn::ReduceSum(d8, mask))));
  }
  utf8_length += hn::ReduceSum(d32, sum);

  // Process remaining bytes
  for (; i < length; i++) {
    utf8_length += data[i] >> 7;
  }

  return utf8_length;
}

}  // namespace HWY_NAMESPACE
}  // namespace v8::simd
HWY_AFTER_NAMESPACE();

#if HWY_ONCE
namespace v8::simd {

int GetOneByteUtf8StringLength(base::Vector<const uint8_t> input) {
  return HWY_STATIC_DISPATCH(GetOneByteUtf8StringLength)(input);
}

}  // namespace v8::simd
#endif  // HWY_ONCE
