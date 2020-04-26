// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CPPGC_RAW_HEAP_H_
#define V8_HEAP_CPPGC_RAW_HEAP_H_

#include <memory>
#include <vector>

#include "include/cppgc/heap.h"
#include "src/base/logging.h"
#include "src/base/macros.h"

namespace cppgc {
namespace internal {

class Heap;
class BaseArena;

// RawHeap is responsible for page/arena management.
class V8_EXPORT_PRIVATE RawHeap final {
 public:
  using ArenaType = cppgc::Heap::ArenaType;
  using Arenas = std::vector<std::unique_ptr<BaseArena>>;

  using iterator = Arenas::iterator;
  using const_iterator = Arenas::const_iterator;

  explicit RawHeap(Heap* heap);
  ~RawHeap();

  // Arena iteration support.
  iterator begin() { return arenas_.begin(); }
  const_iterator begin() const { return arenas_.begin(); }
  iterator end() { return arenas_.end(); }
  const_iterator end() const { return arenas_.end(); }

  size_t size() const { return arenas_.size(); }

  BaseArena* Arena(ArenaType type) {
    const size_t index = static_cast<size_t>(type);
    DCHECK_GT(arenas_.size(), index);
    BaseArena* arena = arenas_[index].get();
    DCHECK(arena);
    return arena;
  }
  const BaseArena* Arena(ArenaType arena) const {
    return const_cast<RawHeap&>(*this).Arena(arena);
  }

  void AddArena(size_t index);

  Heap* GetHeap() { return main_heap_; }
  const Heap* GetHeap() const { return main_heap_; }

 private:
  Heap* main_heap_;
  Arenas arenas_;
};

}  // namespace internal
}  // namespace cppgc

#endif  // V8_HEAP_CPPGC_RAW_HEAP_H_
