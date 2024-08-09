// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/common/segmented-table-inl.h"
#include "test/unittests/test-utils.h"

namespace v8 {
namespace internal {
namespace {

template <typename FunctionType>
class BackgroundThread final : public v8::base::Thread {
 public:
  explicit BackgroundThread(FunctionType function)
      : v8::base::Thread(base::Thread::Options("BackgroundThread")),
        function_(function),
        should_stop_(false) {}

  void Stop() {
    should_stop_.store(true);
    Join();
  }

  void Run() override {
    while (!should_stop_.load()) {
      function_();
    }
  }

 private:
  FunctionType function_;
  std::atomic<bool> should_stop_;
};

template <typename FunctionType>
BackgroundThread(FunctionType) -> BackgroundThread<FunctionType>;

}  // anonymous namespace

class SegmentedTableTest;

constexpr size_t kTableSize = 10 * 1024 * 1024;

class TableEntry {
 public:
  static constexpr bool IsWriteProtected = false;
  using Handle = SegmentedTable<TableEntry, kTableSize>::Handle;

  void MakeFreelistEntry(Handle next_entry_index) {
    entry_.store(next_entry_index);
  }
  Handle GetNextFreelistEntryIndex() { return entry_.load(); }

 private:
  std::atomic<Handle> entry_;
};

class TestTable : public SegmentedTable<TableEntry, kTableSize> {
 public:
  using Base = SegmentedTable<TableEntry, kTableSize>;
  using Handle = Base::Handle;

  void Initialize() {
    Base::Initialize();
    Base::InitializeSpace(&space_);
  }

  void TearDown() {
    Base::TearDownSpace(&space_);
    Base::TearDown();
  }

  Handle AllocateEntry() { return Base::AllocateEntry(&space_); }
  void FreeEntry(Handle handle) {
    Base::FreeEntry(&space_.freelist_head_, handle);
  }

  friend class SegmentedTableTest;

 private:
  struct Space : public Base::Space {
    friend class TestTable;
  };
  Space space_;
};

class SegmentedTableTest : public TestWithPlatform {
 public:
  SegmentedTableTest() = default;

 protected:
  void SetUp() override { table_.Initialize(); }
  void TearDown() override { table_.TearDown(); }

  void AllocAndFree() {
    std::vector<TestTable::Handle> handles;

    for (size_t i = 0; i < 3 * TestTable::kEntriesPerSegment + 1337; i++) {
      handles.push_back(table_.AllocateEntry());
    }

    for (size_t i = 0; i < 3 * TestTable::kEntriesPerSegment; i++) {
      table_.FreeEntry(table_.AllocateEntry());
    }

    for (size_t i = 0; i < 3 * TestTable::kEntriesPerSegment + 1337; i++) {
      handles.push_back(table_.AllocateEntry());
    }

    for (size_t i = 0; i < 3 * TestTable::kEntriesPerSegment; i++) {
      table_.FreeEntry(table_.AllocateEntry());
    }

    for (size_t i = 0; i < 3 * TestTable::kEntriesPerSegment + 1337; i++) {
      handles.push_back(table_.AllocateEntry());
    }

    for (auto handle : handles) {
      table_.FreeEntry(handle);
    }
  }

  TestTable table_;
};

TEST_F(SegmentedTableTest, ConcurrentAllocFree) {
  BackgroundThread sweep_thread1([this]() { AllocAndFree(); });
  BackgroundThread sweep_thread2([this]() { AllocAndFree(); });

  sweep_thread1.StartSynchronously();
  sweep_thread2.StartSynchronously();
  AllocAndFree();
  sweep_thread1.Stop();
  sweep_thread2.Stop();
}

}  // namespace internal
}  // namespace v8
