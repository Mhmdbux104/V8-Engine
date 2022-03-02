// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_BASE_ACTIVE_SYSTEM_PAGES_H_
#define V8_HEAP_BASE_ACTIVE_SYSTEM_PAGES_H_

#include <cstdint>

#include "src/base/macros.h"

namespace v8 {
namespace internal {

class MemoryChunk;

class ActiveSystemPages {
 public:
  size_t Add(size_t start, size_t end, size_t page_size_bits);
  size_t Reduce(ActiveSystemPages updated_value);
  size_t Clear();

  size_t Size(size_t page_size);

  static constexpr size_t kMinPageSizeBits = 12;
  static constexpr size_t kMinPageSize = 1 << kMinPageSizeBits;

  static constexpr size_t kMaxPages = 64;

 private:
  using bitset = std::bitset<kMaxPages>;

  bitset value_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_BASE_ACTIVE_SYSTEM_PAGES_H_
