// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/v8.h"

#include "src/utils.h"
#include "testing/gtest-support.h"

namespace v8 {
namespace internal {

struct ThreadedListTestNode {
  ThreadedListTestNode() : next_(nullptr) {}

  ThreadedListTestNode** next() { return &next_; }

  ThreadedListTestNode* next_;
};

struct ThreadedListTest : public ::testing::Test {
  static const size_t INIT_NODES = 5;
  ThreadedListTest() {}

  void SetUp() override {
    for (size_t i = 0; i < INIT_NODES; i++) {
      nodes[i] = ThreadedListTestNode();
    }

    for (size_t i = 0; i < INIT_NODES; i++) {
      list.Add(&nodes[i]);
    }

    // Verify if setup worked
    list.VerifyTailForTest();
    CHECK_EQ(list.LengthForTest(), INIT_NODES);

    extra_test_node_0 = ThreadedListTestNode();
    extra_test_node_1 = ThreadedListTestNode();
    extra_test_node_2 = ThreadedListTestNode();

    extra_test_list.Add(&extra_test_node_0);
    extra_test_list.Add(&extra_test_node_1);
    extra_test_list.Add(&extra_test_node_2);
    extra_test_list.VerifyTailForTest();
  }

  void TearDown() override {
    list.Clear();
    extra_test_list.Clear();
  }

  ThreadedListTestNode nodes[INIT_NODES];
  ThreadedList<ThreadedListTestNode> list;

  ThreadedList<ThreadedListTestNode> extra_test_list;
  ThreadedListTestNode extra_test_node_0;
  ThreadedListTestNode extra_test_node_1;
  ThreadedListTestNode extra_test_node_2;
};

TEST_F(ThreadedListTest, Add) {
  size_t added_nodes = 0;

  ThreadedListTestNode new_node;
  // Add to existing list
  list.Add(&new_node);
  added_nodes++;
  list.VerifyTailForTest();
  CHECK_EQ(list.LengthForTest(), INIT_NODES + added_nodes);

  list.Clear();

  new_node = ThreadedListTestNode();
  // Add to empty list
  list.Add(&new_node);
  list.VerifyTailForTest();
  CHECK_EQ(list.LengthForTest(), 1);
}

TEST_F(ThreadedListTest, AddFront) {
  size_t added_nodes = 0;

  ThreadedListTestNode new_node;
  // AddFront to existing list
  list.AddFront(&new_node);
  added_nodes++;
  list.VerifyTailForTest();
  CHECK_EQ(list.LengthForTest(), INIT_NODES + added_nodes);
  CHECK_EQ(list.first(), &new_node);

  list.Clear();

  new_node = ThreadedListTestNode();
  // AddFront to empty list
  list.AddFront(&new_node);
  list.VerifyTailForTest();
  CHECK_EQ(list.LengthForTest(), 1);
  CHECK_EQ(list.first(), &new_node);
}

TEST_F(ThreadedListTest, ReInitHead) {
  list.ReInitHead(&extra_test_node_0);
  list.VerifyTailForTest();
  DCHECK_EQ(extra_test_list.first(), list.first());
  DCHECK_EQ(extra_test_list.end(), list.end());
}

TEST_F(ThreadedListTest, DropHead) {
  list.DropHead();
  list.VerifyTailForTest();
  CHECK_EQ(list.LengthForTest(), INIT_NODES - 1);

  list.Clear();
}

TEST_F(ThreadedListTest, Append) {
  auto initial_extra_list_end = extra_test_list.end();

  list.Append(std::move(extra_test_list));
  list.VerifyTailForTest();
  extra_test_list.VerifyTailForTest();
  CHECK(extra_test_list.is_empty());
  CHECK_EQ(list.end(), initial_extra_list_end);
}

TEST_F(ThreadedListTest, AppendFront) {
  list.AppendFront(std::move(extra_test_list));
  list.VerifyTailForTest();
  extra_test_list.VerifyTailForTest();
  CHECK(extra_test_list.is_empty());
  CHECK_EQ(list.first(), &extra_test_node_0);
}

TEST_F(ThreadedListTest, Clear) {
  list.Clear();
  DCHECK_EQ(list.LengthForTest(), 0);
  DCHECK_EQ(list.first(), nullptr);
}

TEST_F(ThreadedListTest, MoveAssign) {
  ThreadedList<ThreadedListTestNode> m_list;
  m_list = std::move(extra_test_list);

  m_list.VerifyTailForTest();
  DCHECK_EQ(m_list.first(), &extra_test_node_0);

  // move assign from empty list
  extra_test_list.Clear();
  m_list = std::move(extra_test_list);

  m_list.VerifyTailForTest();
  DCHECK_EQ(m_list.first(), nullptr);
}

TEST_F(ThreadedListTest, MoveCtor) {
  ThreadedList<ThreadedListTestNode> m_list(std::move(extra_test_list));

  m_list.VerifyTailForTest();
  DCHECK_EQ(m_list.first(), &extra_test_node_0);

  // move construct from empty list
  extra_test_list.Clear();
  ThreadedList<ThreadedListTestNode> m_list2(std::move(extra_test_list));

  m_list2.VerifyTailForTest();
  DCHECK_EQ(m_list2.first(), nullptr);
}

TEST_F(ThreadedListTest, Remove) {
  size_t removed_nodes = 0;

  // Remove first
  list.remove(&nodes[0]);
  removed_nodes++;
  list.VerifyTailForTest();
  CHECK_EQ(list.LengthForTest(), INIT_NODES - removed_nodes);

  // Remove middle
  list.remove(&nodes[2]);
  removed_nodes++;
  list.VerifyTailForTest();
  CHECK_EQ(list.LengthForTest(), INIT_NODES - removed_nodes);

  // Remove last
  list.remove(&nodes[4]);
  removed_nodes++;
  list.VerifyTailForTest();
  CHECK_EQ(list.LengthForTest(), INIT_NODES - removed_nodes);

  // Remove rest
  list.remove(&nodes[1]);
  removed_nodes++;
  list.remove(&nodes[3]);
  removed_nodes++;
  list.VerifyTailForTest();
  CHECK_EQ(list.LengthForTest(), INIT_NODES - removed_nodes);

  // Remove not found
  list.remove(&nodes[4]);
  list.VerifyTailForTest();
  CHECK_EQ(list.LengthForTest(), INIT_NODES - removed_nodes);
}

}  // namespace internal
}  // namespace v8
