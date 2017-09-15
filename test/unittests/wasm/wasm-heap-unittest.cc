// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "test/unittests/test-utils.h"
#include "testing/gmock/include/gmock/gmock.h"

#include "src/wasm/wasm-heap.h"

namespace v8 {
namespace internal {
namespace wasm {

class DisjointMemoryTest : public testing::Test {
 public:
  Address A(size_t n) { return reinterpret_cast<Address>(n); }
  void CheckLooksLike(const DisjointMemory& mem,
                      std::vector<std::pair<size_t, size_t>> expectation);
  DisjointMemory Make(std::vector<std::pair<size_t, size_t>> model);
};

void DisjointMemoryTest::CheckLooksLike(
    const DisjointMemory& mem,
    std::vector<std::pair<size_t, size_t>> expectation) {
  const auto& ranges = mem.ranges();
  CHECK_EQ(ranges.size(), expectation.size());
  auto iter = expectation.begin();
  for (auto it = ranges.begin(), e = ranges.end(); it != e; ++it, ++iter) {
    CHECK_EQ(it->first, A(iter->first));
    CHECK_EQ(it->second, A(iter->second));
  }
}

DisjointMemory DisjointMemoryTest::Make(
    std::vector<std::pair<size_t, size_t>> model) {
  DisjointMemory ret;
  for (auto& pair : model) {
    ret.Merge(DisjointMemory(A(pair.first), A(pair.second)));
  }
  return ret;
}

TEST_F(DisjointMemoryTest, Construct) {
  DisjointMemory a;
  CHECK(a.IsEmpty());
  CHECK_EQ(a.ranges().size(), 0);
  DisjointMemory b = Make({{1, 5}});
  CHECK(!b.IsEmpty());
  CHECK_EQ(b.ranges().size(), 1);
  a.Merge(std::move(b));
  CheckLooksLike(a, {{1, 5}});
  DisjointMemory c;
  a.Merge(std::move(c));
  CheckLooksLike(a, {{1, 5}});
  DisjointMemory e, f;
  e.Merge(std::move(f));
  CHECK(e.IsEmpty());
}

TEST_F(DisjointMemoryTest, SimpleExtract) {
  DisjointMemory a = Make({{1, 5}});
  DisjointMemory b = a.Extract(2);
  CheckLooksLike(a, {{3, 5}});
  CheckLooksLike(b, {{1, 3}});
  a.Merge(std::move(b));
  CheckLooksLike(a, {{1, 5}});
  CHECK_EQ(a.ranges().size(), 1);
  CHECK_EQ(a.ranges().front().first, A(1));
  CHECK_EQ(a.ranges().front().second, A(5));
}

TEST_F(DisjointMemoryTest, ExtractAll) {
  DisjointMemory a(A(1), A(5));
  DisjointMemory b = a.Extract(4);
  CheckLooksLike(b, {{1, 5}});
  CheckLooksLike(a, {});
  a.Merge(std::move(b));
  CheckLooksLike(a, {{1, 5}});
}

TEST_F(DisjointMemoryTest, ExtractAccross) {
  DisjointMemory a = Make({{1, 5}, {10, 20}});
  DisjointMemory b = a.Extract(5);
  CheckLooksLike(a, {{11, 20}});
  CheckLooksLike(b, {{1, 5}, {10, 11}});
  a.Merge(std::move(b));
  CheckLooksLike(a, {{1, 5}, {10, 20}});
}

TEST_F(DisjointMemoryTest, ReassembleOutOfOrder) {
  DisjointMemory a = Make({{1, 5}, {10, 15}});
  DisjointMemory b = Make({{7, 8}, {20, 22}});
  a.Merge(std::move(b));
  CheckLooksLike(a, {{1, 5}, {7, 8}, {10, 15}, {20, 22}});

  DisjointMemory c = Make({{1, 5}, {10, 15}});
  DisjointMemory d = Make({{7, 8}, {20, 22}});
  d.Merge(std::move(c));
  CheckLooksLike(d, {{1, 5}, {7, 8}, {10, 15}, {20, 22}});
}

TEST_F(DisjointMemoryTest, FailToExtract) {
  DisjointMemory a = Make({{1, 5}});
  DisjointMemory b = a.Extract(5);
  CheckLooksLike(a, {{1, 5}});
  CHECK(b.IsEmpty());
}

TEST_F(DisjointMemoryTest, FailToExtractExact) {
  DisjointMemory a = Make({{1, 5}, {10, 14}});
  DisjointMemory b = a.Extract(5, DisjointMemory::kContiguous);
  CheckLooksLike(a, {{1, 5}, {10, 14}});
  CHECK(b.IsEmpty());
}

TEST_F(DisjointMemoryTest, ExtractExact) {
  DisjointMemory a = Make({{1, 5}, {10, 15}});
  DisjointMemory b = a.Extract(5, DisjointMemory::kContiguous);
  CheckLooksLike(a, {{1, 5}});
  CheckLooksLike(b, {{10, 15}});
}

}  // namespace wasm
}  // namespace internal
}  // namespace v8
