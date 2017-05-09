// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <utility>
#include "src/v8.h"

#include "src/objects-inl.h"
#include "test/cctest/cctest.h"

using namespace v8::internal;

static Isolate* GetIsolateFrom(LocalContext* context) {
  return reinterpret_cast<Isolate*>((*context)->GetIsolate());
}

TEST(Insertion) {
  LocalContext context;
  Isolate* isolate = GetIsolateFrom(&context);
  Factory* factory = isolate->factory();
  HandleScope scope(isolate);

  Handle<SmallOrderedHashSet> set = factory->NewSmallOrderedHashSet();
  CHECK_EQ(2, set->NumberOfBuckets());
  CHECK_EQ(0, set->NumberOfElements());

  Handle<Smi> key1(Smi::FromInt(1), isolate);
  CHECK(!SmallOrderedHashSet::HasKey(set, key1));
  set = SmallOrderedHashSet::Add(set, key1);
  CHECK_EQ(2, set->NumberOfBuckets());
  CHECK_EQ(1, set->NumberOfElements());

  CHECK(SmallOrderedHashSet::HasKey(set, key1));

  Handle<Smi> key2(Smi::FromInt(2), isolate);
  CHECK(!SmallOrderedHashSet::HasKey(set, key2));
  set = SmallOrderedHashSet::Add(set, key2);
  CHECK_EQ(2, set->NumberOfBuckets());
  CHECK_EQ(2, set->NumberOfElements());

  CHECK(SmallOrderedHashSet::HasKey(set, key1));
  CHECK(SmallOrderedHashSet::HasKey(set, key2));

  Handle<Smi> key3(Smi::FromInt(3), isolate);
  CHECK(!SmallOrderedHashSet::HasKey(set, key3));
  set = SmallOrderedHashSet::Add(set, key3);
  CHECK_EQ(2, set->NumberOfBuckets());
  CHECK_EQ(3, set->NumberOfElements());

  CHECK(SmallOrderedHashSet::HasKey(set, key1));
  CHECK(SmallOrderedHashSet::HasKey(set, key2));
  CHECK(SmallOrderedHashSet::HasKey(set, key3));

  Handle<Smi> key4(Smi::FromInt(4), isolate);
  CHECK(!SmallOrderedHashSet::HasKey(set, key4));
  set = SmallOrderedHashSet::Add(set, key4);
  CHECK_EQ(2, set->NumberOfBuckets());
  CHECK_EQ(4, set->NumberOfElements());

  CHECK(SmallOrderedHashSet::HasKey(set, key1));
  CHECK(SmallOrderedHashSet::HasKey(set, key2));
  CHECK(SmallOrderedHashSet::HasKey(set, key3));
  CHECK(SmallOrderedHashSet::HasKey(set, key4));

  Handle<Smi> key5(Smi::FromInt(5), isolate);
  CHECK(!SmallOrderedHashSet::HasKey(set, key5));
  set = SmallOrderedHashSet::Add(set, key5);
  CHECK_EQ(4, set->NumberOfBuckets());
  CHECK_EQ(5, set->NumberOfElements());

  CHECK(SmallOrderedHashSet::HasKey(set, key1));
  CHECK(SmallOrderedHashSet::HasKey(set, key2));
  CHECK(SmallOrderedHashSet::HasKey(set, key3));
  CHECK(SmallOrderedHashSet::HasKey(set, key4));
  CHECK(SmallOrderedHashSet::HasKey(set, key5));
}
