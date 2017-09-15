// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/wasm-heap.h"

#include "src/globals.h"

namespace v8 {
namespace internal {
namespace wasm {

DisjointMemory::DisjointMemory(Address start, Address end) {
  ranges_.push_back({start, end});
}

void DisjointMemory::Merge(DisjointMemory&& other) {
  auto dest_it = ranges_.begin();
  auto dest_end = ranges_.end();

  for (auto src_it = other.ranges_.begin(), end = other.ranges_.end();
       src_it != end;) {
    if (dest_it == dest_end) {
      ranges_.push_back({src_it->first, src_it->second});
      ++src_it;
    } else {
      if (dest_it->second == src_it->first ||
          dest_it->first == src_it->second) {
        dest_it->first = std::min(dest_it->first, src_it->first);
        dest_it->second = std::max(dest_it->second, src_it->second);
        ++src_it;
      }
      if (dest_it->first > src_it->second) {
        ranges_.insert(dest_it, {src_it->first, src_it->second});
        ++src_it;
      } else {
        ++dest_it;
      }
    }
  }
}

DisjointMemory DisjointMemory::Extract(size_t size, ExtractionMode mode) {
  DisjointMemory ret;
  for (auto it = ranges_.begin(), end = ranges_.end(); it != end;) {
    auto current = it;
    ++it;
    DCHECK_GT(current->second, current->first);
    size_t current_size = reinterpret_cast<size_t>(current->second) -
                          reinterpret_cast<size_t>(current->first);
    if (size == current_size) {
      ret.ranges_.push_back(*current);
      ranges_.erase(current);
      return ret;
    }
    if (size < current_size) {
      ret.ranges_.push_back({current->first, current->first + size});
      current->first += size;
      DCHECK(current->first < current->second);
      return ret;
    }
    if (mode != kContiguous) {
      size -= current_size;
      ret.ranges_.push_back(*current);
      ranges_.erase(current);
    }
  }
  if (size > 0) {
    Merge(std::move(ret));
    return {};
  }
  return ret;
}

}  // namespace wasm
}  // namespace internal
}  // namespace v8
