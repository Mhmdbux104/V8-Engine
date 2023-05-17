// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/turboshaft/union-find.h"

#include "test/unittests/test-utils.h"

namespace v8::internal::compiler::turboshaft {

class UnionFindTest : public TestWithPlatform {};

TEST_F(UnionFindTest, BasicTest) {
  AccountingAllocator allocator;
  Zone zone(&allocator, ZONE_NAME);

  using Set = UnionFind<>::Set;

  UnionFind<> graph(&zone);

  // We create two sets `a` and `b` and merge them.
  Set* a = graph.MakeSet();
  Set* b = graph.MakeSet();
  graph.Union(a, b);
  EXPECT_EQ(graph.Find(a), graph.Find(b));

  // We add an item `c`, which we merge with `a`, which means that it should now
  // be in the same Set as both `a` and `b`.
  Set* c = graph.MakeSet();
  graph.Union(a, c);
  EXPECT_EQ(graph.Find(a), graph.Find(b));
  EXPECT_EQ(graph.Find(a), graph.Find(c));

  // We create two new sets that we merge, and which shouldn't be the set as
  // `a`, `b` and `c`.
  Set* d = graph.MakeSet();
  Set* e = graph.MakeSet();
  graph.Union(d, e);
  EXPECT_EQ(graph.Find(d), graph.Find(e));
  EXPECT_NE(graph.Find(d), graph.Find(a));
}

TEST_F(UnionFindTest, DataTest) {
  AccountingAllocator allocator;
  Zone zone(&allocator, ZONE_NAME);

  using Set = UnionFind<int>::Set;

  UnionFind<int> graph(&zone);

  // We'll create two sets: one contains items with data=0 (`a`, `b` and `d`),
  // and the other one contains items with data=1 (`d`, `e`).
  Set* a = graph.MakeSet(0);
  Set* b = graph.MakeSet(0);
  Set* c = graph.MakeSet(0);
  Set* d = graph.MakeSet(1);
  Set* e = graph.MakeSet(2);
  graph.Union(a, b);
  graph.Union(b, c);
  graph.Union(d, e);
  // Checking that the graph has the right shape.
  EXPECT_EQ(graph.Find(a), graph.Find(b));
  EXPECT_EQ(graph.Find(a), graph.Find(c));
  EXPECT_EQ(graph.Find(d), graph.Find(e));
  EXPECT_NE(graph.Find(a), graph.Find(d));
  // Checking that the data are correct.
  EXPECT_EQ(graph.Find(a)->data, 0);
  EXPECT_EQ(graph.Find(b)->data, 0);
  EXPECT_EQ(graph.Find(c)->data, 0);
  EXPECT_EQ(graph.Find(d)->data, 1);
  EXPECT_EQ(graph.Find(e)->data, 1);
}

TEST_F(UnionFindTest, MergeTest) {
  AccountingAllocator allocator;
  Zone zone(&allocator, ZONE_NAME);

  auto merge = [](int a, int b) { return std::max(a, b); };

  using Set = UnionFind<int, decltype(merge)>::Set;

  UnionFind<int, decltype(merge)> graph(&zone, merge);

  // We'll create two sets: one contains `a`, `b`, `c` and `d` (max = 42), and
  // the other one contains `e` and `f` (max = 14);
  Set* a = graph.MakeSet(5);
  Set* b = graph.MakeSet(42);
  Set* c = graph.MakeSet(17);
  Set* d = graph.MakeSet(17);
  Set* e = graph.MakeSet(9);
  Set* f = graph.MakeSet(14);
  graph.Union(a, b);
  graph.Union(b, c);
  graph.Union(a, d);
  graph.Union(e, f);
  // Checking that the graph has the right shape.
  EXPECT_EQ(graph.Find(a), graph.Find(b));
  EXPECT_EQ(graph.Find(a), graph.Find(c));
  EXPECT_EQ(graph.Find(a), graph.Find(d));
  EXPECT_EQ(graph.Find(e), graph.Find(f));
  EXPECT_NE(graph.Find(a), graph.Find(e));
  // Checking that the data are correct.
  EXPECT_EQ(graph.Find(a)->data, 42);
  EXPECT_EQ(graph.Find(b)->data, 42);
  EXPECT_EQ(graph.Find(c)->data, 42);
  EXPECT_EQ(graph.Find(d)->data, 42);
  EXPECT_EQ(graph.Find(e)->data, 14);
  EXPECT_EQ(graph.Find(f)->data, 14);
}

}  // namespace v8::internal::compiler::turboshaft
