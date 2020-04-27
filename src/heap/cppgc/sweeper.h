// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CPPGC_SWEEPER_H_
#define V8_HEAP_CPPGC_SWEEPER_H_

#include "src/base/macros.h"
#include "src/heap/cppgc/heap-arena.h"

namespace cppgc {
namespace internal {

class RawHeap;

class V8_EXPORT_PRIVATE Sweeper final {
 public:
  Sweeper();

  Sweeper(const Sweeper&) = delete;
  Sweeper& operator=(const Sweeper&) = delete;

  void Prepare(RawHeap*);

  void Complete(RawHeap*);
  void Complete(BaseArena*);

 private:
  class PrepareForSweepVisitor;
  class MutatorSweepVisitor;
  class ConcurrentSweepVisitor;

  struct ArenaState {
    BaseArena::Pages unswept_pages;
    BaseArena::Pages swept_unfinalized_pages;
    BaseArena::Pages swept_unfinalized_empty_pages;
  };
  using ArenaStates = std::vector<ArenaState>;

  ArenaStates arena_states_;
  bool is_in_progress = false;
};

}  // namespace internal
}  // namespace cppgc

#endif  // V8_HEAP_CPPGC_SWEEPER_H_
