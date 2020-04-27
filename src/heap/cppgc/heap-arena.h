// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CPPGC_HEAP_ARENA_H_
#define V8_HEAP_CPPGC_HEAP_ARENA_H_

#include <vector>

#include "src/base/logging.h"
#include "src/base/macros.h"
#include "src/heap/cppgc/free-list.h"

namespace cppgc {
namespace internal {

class RawHeap;
class BasePage;

// BaseArena is responsible for page management.
class V8_EXPORT_PRIVATE BaseArena {
 public:
  using Pages = std::vector<BasePage*>;

  using iterator = Pages::iterator;
  using const_iterator = Pages::const_iterator;

  BaseArena(const BaseArena&) = delete;
  BaseArena& operator=(const BaseArena&) = delete;

  iterator begin() { return pages_.begin(); }
  const_iterator begin() const { return pages_.begin(); }
  iterator end() { return pages_.end(); }
  const_iterator end() const { return pages_.end(); }

  size_t size() const { return pages_.size(); }

  bool IsLarge() const { return is_large_; }
  size_t Index() const { return index_; }

  RawHeap* GetRawHeap() { return heap_; }
  const RawHeap* GetRawHeap() const { return heap_; }

  // Page manipulation functions.
  void AddPage(BasePage*);
  void RemovePage(BasePage*);
  Pages ExtractPages();

 protected:
  explicit BaseArena(RawHeap* heap, size_t index, bool is_large);

  RawHeap* heap_;
  Pages pages_;
  const size_t index_;
  const bool is_large_;
};

class V8_EXPORT_PRIVATE NormalPageArena final : public BaseArena {
 public:
  class LinearAllocationBlock {
   public:
    void* Allocate(size_t alloc_size) {
      DCHECK_GE(size_, alloc_size);
      void* result = start_;
      start_ += alloc_size;
      size_ -= alloc_size;
      return result;
    }

    void Set(void* ptr, size_t size) {
      start_ = static_cast<uint8_t*>(ptr);
      size_ = size;
    }

    void* Start() const { return start_; }
    size_t Size() const { return size_; }

   private:
    uint8_t* start_ = nullptr;
    size_t size_ = 0;
  };

  NormalPageArena(RawHeap* heap, size_t index);

  void ResetLinearAllocation();

  LinearAllocationBlock& GetCurrentLAB() { return current_lab_; }
  const LinearAllocationBlock& GetCurrentLAB() const { return current_lab_; }

  FreeList& GetFreeList() { return free_list_; }
  const FreeList& GetFreeList() const { return free_list_; }

 private:
  LinearAllocationBlock current_lab_;
  FreeList free_list_;
};

class V8_EXPORT_PRIVATE LargePageArena final : public BaseArena {
 public:
  LargePageArena(RawHeap* heap, size_t index);
};

}  // namespace internal
}  // namespace cppgc

#endif  // V8_HEAP_CPPGC_HEAP_ARENA_H_
