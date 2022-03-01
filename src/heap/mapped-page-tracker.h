// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_MAPPED_PAGE_TRACKER_H_
#define V8_HEAP_MAPPED_PAGE_TRACKER_H_

#include <inttypes.h>

#include "src/base/macros.h"
#include "src/common/globals.h"

namespace v8 {
namespace internal {

class MemoryChunk;

class ActiveSystemPages {
 public:
  size_t Add(size_t start, size_t end);
  size_t Reduce(ActiveSystemPages updated_value);
  size_t Clear();

  static constexpr size_t kMinPageSizeBits = 12;
  static constexpr size_t kMinPageSize = 1 << kMinPageSizeBits;

  static constexpr size_t kMaxPages = 64;

 private:
  using bitset = std::bitset<kMaxPages>;

  bitset value_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_MAPPED_PAGE_TRACKER_H_
