// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_RUST_MMTK_RUST_MMTK_H_
#define V8_RUST_MMTK_RUST_MMTK_H_

#include "mmtk.h"
#include "src/heap/heap.h"

namespace v8 {
namespace internal {

// Data structure required for Rust-MMTK
class BumpAllocator {
 public:
  Isolate* isolate;

  uintptr_t cursor;

  uintptr_t limit;

  void* space;
};

extern BumpAllocator* mmtk_mutator_;

// Address space in Rust is statically from 0x60000000 - 0xb0000000
inline AllocationResult mmtk_alloc(size_t size_in_bytes) {
  // API call to rust, currently unaligned
  Address result =
      reinterpret_cast<Address>(alloc(mmtk_mutator_, size_in_bytes, 0, 0, 0));
  // Verify that cursor is less than max heap size in Rust
  DCHECK_LE(mmtk_mutator_->cursor, 0xb0000000);
  return HeapObject::FromAddress(result);
}

inline AllocationResult code_alloc(size_t size_in_bytes) {
  // API call to rust, currently unaligned
  Address result =
      reinterpret_cast<Address>(alloc(mmtk_mutator_, size_in_bytes, 32, 0, 7));
  // Verify that cursor is less than max heap size in Rust
  DCHECK_LE(mmtk_mutator_->cursor, 0xb0000000);
  return HeapObject::FromAddress(result);
}

}  // namespace internal
}  // namespace v8
#endif
