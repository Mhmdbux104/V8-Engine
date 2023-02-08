// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_OBJECT_LOCK_H_
#define V8_HEAP_OBJECT_LOCK_H_

#include "src/heap/memory-chunk.h"
#include "src/objects/heap-object.h"

namespace v8::internal {

class ObjectLock final {
 public:
  static void Lock(HeapObject heap_object) {
    // TODO(mlippautz): Fast implementation :)
    MemoryChunk::FromHeapObject(heap_object)->mutex()->Lock();
  }
  static void Unlock(HeapObject heap_object) {
    // TODO(mlippautz): Fast implementation :)
    MemoryChunk::FromHeapObject(heap_object)->mutex()->Unlock();
  }
};

class ObjectLockGuard final {
 public:
  explicit ObjectLockGuard(HeapObject object) : raw_object_(object) {
    ObjectLock::Lock(object);
  }
  ~ObjectLockGuard() { ObjectLock::Unlock(raw_object_); }

 private:
  HeapObject raw_object_;
};

}  // namespace v8::internal

#endif  // V8_HEAP_OBJECT_LOCK_H_
