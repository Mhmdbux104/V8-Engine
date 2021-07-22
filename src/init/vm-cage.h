// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_INIT_VM_CAGE_H_
#define V8_INIT_VM_CAGE_H_

#include "include/v8-internal.h"
#include "src/common/globals.h"

namespace v8 {

class PageAllocator;

namespace internal {

#ifdef V8_VIRTUAL_MEMORY_CAGE

/**
 * V8 Virtual Memory Cage.
 *
 * When the virtual memory cage is enabled, v8 will place most of its objects
 * inside a dedicated region of virtual address space. In particular, all v8
 * heaps, inside which objects reference themselves using compressed (32-bit)
 * pointers, are located at the start of the virtual memory cage (the "pointer
 * cage") and pure memory buffers like ArrayBuffer backing stores, which
 * themselves do not contain any pointers, are located in the remaining part of
 * the cage (the "data cage"). These buffers will eventually be referenced from
 * inside the v8 heap using offsets rather than pointers. It should then be
 * assumed that an attacker is able to corrupt data arbitrarily and concurrently
 * inside the virtual memory cage.
 *
 * As the embedder is responsible for providing ArrayBuffer allocators, v8
 * exposes a page allocator for the data cage to the embedder.
 *
 * TODO(chromium:1218005) Maybe don't call the sub-regions "cages" as well to
 * avoid confusion? In any case, the names should probably be identical to the
 * internal names for these virtual memory regions (where they are currently
 * called cages).
 */

class ProcessWideVirtualMemoryCage : public AllStatic {
 public:
  // +-  ~~~  -+----------------+-----------------------  ~~~  -+-  ~~~  -+
  // |  32 GB  |      4 GB      |                               |  32 GB  |
  // +-  ~~~  -+----------------+-----------------------  ~~~  -+-  ~~~  -+
  // ^         ^                ^                               ^
  // Guard     Pointer Cage     Data Cage                       Guard
  // Region    (contains all    (contains all ArrayBuffer and   Region
  // (front)   V8 heaps)        WASM memory backing stores)     (back)
  //
  // | < base ------------------------- size ---------------------------> |
  //           | < usable base -------- usable size ----------> |

  static bool IsInitialized() { return initialized_; }
  static bool IsDisabled() { return disabled_; }
  static bool IsEnabled() { return !disabled_; }

  static bool Initialize();
  static void Disable() {
    CHECK(!initialized_);
    disabled_ = true;
  }

  static void TearDown();

  static Address base() { return base_; }
  static size_t size() { return size_; }

  static Address PointerCageBase() {
    return base_ + kVirtualMemoryCageGuardRegionSize;
  }
  static size_t PointerCageSize() { return kVirtualMemoryCagePointerCageSize; }

  static Address DataCageBase() {
    return PointerCageBase() + PointerCageSize();
  }
  static size_t DataCageSize() {
    return size_ - 2 * kVirtualMemoryCageGuardRegionSize - PointerCageSize();
  }

  static bool Contains(Address addr) {
    return addr >= base_ && addr < base_ + size_;
  }

  static bool Contains(void* ptr) {
    return Contains(reinterpret_cast<Address>(ptr));
  }

  static v8::PageAllocator* GetDataCagePageAllocator() {
    return data_cage_page_allocator_;
  }

 private:
  static Address base_;
  static size_t size_;
  static bool initialized_;
  static bool disabled_;
  static v8::PageAllocator* data_cage_page_allocator_;
};

#endif  // V8_VIRTUAL_MEMORY_CAGE

}  // namespace internal
}  // namespace v8

#endif  // V8_INIT_VM_CAGE_H_
