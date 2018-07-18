// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/factory.h"
#include "src/objects-inl.h"
#include "src/objects/fixed-array-inl.h"
#include "test/cctest/cctest.h"

namespace v8 {
namespace internal {

void* untag(BackingStore* backing_store) {
  intptr_t raw_ptr = reinterpret_cast<intptr_t>(backing_store);
  return reinterpret_cast<void*>(raw_ptr - 1);
}

TEST(HasCorrectLength) {
  CcTest::InitializeVM();
  Isolate* isolate = CcTest::i_isolate();
  Factory* factory = isolate->factory();

  const int length = 10;

  BackingStore* backing_store = factory->NewBackingStore(length);
  CHECK_EQ(length, backing_store->length());

  isolate->array_buffer_allocator()->Free(untag(backing_store),
                                          BackingStore::SizeFor(length));
}

TEST(ZeroLength) {
  CcTest::InitializeVM();
  Isolate* isolate = CcTest::i_isolate();
  Factory* factory = isolate->factory();

  const int length = 0;

  BackingStore* backing_store = factory->NewBackingStore(length);
  CHECK_EQ(length, backing_store->length());

  isolate->array_buffer_allocator()->Free(untag(backing_store),
                                          BackingStore::SizeFor(length));
}

TEST(HasOffHeapMap) {
  CcTest::InitializeVM();
  Isolate* isolate = CcTest::i_isolate();
  Factory* factory = isolate->factory();

  const int length = 0;

  BackingStore* backing_store = factory->NewBackingStore(length);
  CHECK_EQ(*factory->off_heap_backing_store_map(), backing_store->map());

  isolate->array_buffer_allocator()->Free(untag(backing_store),
                                          BackingStore::SizeFor(length));
}

}  // namespace internal
}  // namespace v8
