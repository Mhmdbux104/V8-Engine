// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_BASIC_MEMORY_CHUNK_INL_H_
#define V8_HEAP_BASIC_MEMORY_CHUNK_INL_H_

#include "src/heap/basic-memory-chunk.h"

namespace v8 {
namespace internal {

void BasicMemoryChunk::WriteJSAsanTag(Address address) {
  if (!ENABLE_JSASAN_BOOL) return;
  byte tag = static_cast<byte>(address >> kJSAsanTagShift);
  Address untagged_address = address & ~kJSAsanTagMask;
  uint32_t index = static_cast<uint32_t>(untagged_address - this->address()) >>
                   kTaggedSizeLog2;
  jsasan_tagmap_[index] = tag;
}

Address BasicMemoryChunk::ReadJSAsanTag(Address address) const {
  if (!ENABLE_JSASAN_BOOL) return address;
  DCHECK_EQ(0, static_cast<byte>(address >> kJSAsanTagShift));
  uint32_t index =
      static_cast<uint32_t>(address - this->address()) >> kTaggedSizeLog2;
  byte tag = jsasan_tagmap_[index];
  return reinterpret_cast<Address>(address |
                                   (uint64_t{tag} << kJSAsanTagShift));
}

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_BASIC_MEMORY_CHUNK_INL_H_
