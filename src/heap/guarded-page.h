// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_GUARDED_PAGE_H_
#define V8_HEAP_GUARDED_PAGE_H_

#include "src/heap/mutable-page.h"

namespace v8 {
namespace internal {

class GuardedPageMetadata : public MutablePageMetadata {
 public:
  static GuardedPageMetadata* cast(MutablePageMetadata* metadata) {
    DCHECK_IMPLIES(metadata, metadata->Chunk()->IsGuarded());
    return static_cast<GuardedPageMetadata*>(metadata);
  }

  GuardedPageMetadata(Heap* heap, BaseSpace* space, Address area_start,
                      Address area_end);

  MemoryChunk::MainThreadFlags InitialFlags() const;

  GuardedPageMetadata* next_page() {
    return GuardedPageMetadata::cast(list_node_.next());
  }
  const GuardedPageMetadata* next_page() const {
    return static_cast<const GuardedPageMetadata*>(list_node_.next());
  }
};

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_GUARDED_PAGE_H_
