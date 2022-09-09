// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_UTILS_CFI_BENCHMARK_H_
#define V8_UTILS_CFI_BENCHMARK_H_

#include <stddef.h>

constexpr int dummy_hash_reps = 100;

void DummyVerify(const unsigned char* data, size_t sz);

#endif  // V8_UTILS_CFI_BENCHMARK_H_
