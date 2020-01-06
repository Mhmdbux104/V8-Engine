// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/factory.h"
#include "test/unittests/test-utils.h"

namespace v8 {
namespace internal {

using WeakArrayListTest = TestWithIsolate;

TEST_F(WeakArrayListTest, InPlaceCompact) {
  Handle<WeakArrayList> list = isolate()->factory()->NewWeakArrayList(10);
  EXPECT_EQ(list->length(), 0);
  EXPECT_EQ(list->capacity(), 10);

  MaybeObject some_object =
      MaybeObject::FromObject(*isolate()->factory()->empty_fixed_array());
  MaybeObject weak_ref = MaybeObject::MakeWeak(some_object);
  MaybeObject smi = MaybeObject::FromSmi(Smi::FromInt(0));
  list->Set(0, weak_ref);
  list->Set(1, smi);
  list->Set(6, weak_ref);
  list->Set(8, weak_ref);
  list->set_length(9);

  list->InPlaceCompact(isolate());
  EXPECT_EQ(list->length(), 3);
}

TEST_F(WeakArrayListTest, Compact) {
  Handle<WeakArrayList> list = isolate()->factory()->NewWeakArrayList(20);
  EXPECT_EQ(list->length(), 0);
  EXPECT_EQ(list->capacity(), 20);

  MaybeObject some_object =
      MaybeObject::FromObject(*isolate()->factory()->empty_fixed_array());
  MaybeObject weak_ref = MaybeObject::MakeWeak(some_object);
  MaybeObject smi = MaybeObject::FromSmi(Smi::FromInt(0));
  list->Set(0, weak_ref);
  list->Set(1, smi);
  list->Set(13, weak_ref);
  list->Set(16, smi);
  list->Set(18, weak_ref);
  list->set_length(19);

  Handle<WeakArrayList> compacted = WeakArrayList::Compact(isolate(), list, 3);
  EXPECT_EQ(list->length(), 19);
  EXPECT_EQ(compacted->length(), 3);
  EXPECT_LT(compacted->capacity(), list->capacity());
  EXPECT_EQ(compacted->capacity(), WeakArrayList::CapacityForLength(3));
}

}  // namespace internal
}  // namespace v8
