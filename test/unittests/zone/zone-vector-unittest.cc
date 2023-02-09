// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/zone/zone-containers.h"
#include "test/unittests/test-utils.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace v8::internal {

// TODO(jkummerow): Drop this in favor of std::set::contains when we have C++20
// everywhere.
template <class T>
bool contains(const std::set<const T*>& set, const T* value) {
  return set.find(value) != set.end();
}

class Trivial {
 public:
  Trivial() : id_(0) {}
  explicit Trivial(int id) : id_(id) {}

  int id() const { return id_; }

  static std::set<const Trivial*>& live_set() { UNREACHABLE(); }

 private:
  int id_;
};

static_assert(std::is_trivially_copyable_v<Trivial>);

class CopyAssignable {
 public:
  CopyAssignable() : id_(0) {
    CHECK(!contains(static_live_set, this));
    static_live_set.insert(this);
  }
  explicit CopyAssignable(int id) : id_(id) {
    CHECK(!contains(static_live_set, this));
    static_live_set.insert(this);
  }
  CopyAssignable(const CopyAssignable& other) V8_NOEXCEPT : id_(other.id_) {
    CHECK(!contains(static_live_set, this));
    static_live_set.insert(this);
  }
  ~CopyAssignable() {
    CHECK(contains(static_live_set, this));
    static_live_set.erase(this);
  }
  CopyAssignable& operator=(const CopyAssignable& other) V8_NOEXCEPT = default;

  CopyAssignable(CopyAssignable&& other) = delete;
  CopyAssignable& operator=(CopyAssignable&& other) = delete;

  int id() const { return id_; }

  static std::set<const CopyAssignable*>& live_set() { return static_live_set; }

 private:
  static std::set<const CopyAssignable*> static_live_set;

  int id_;
};

std::set<const CopyAssignable*> CopyAssignable::static_live_set;

static_assert(!std::is_trivially_copyable_v<CopyAssignable>);
static_assert(std::is_copy_assignable_v<CopyAssignable>);
static_assert(!std::is_move_assignable_v<CopyAssignable>);

class MoveAssignable {
 public:
  MoveAssignable() : id_(0) {
    CHECK(!contains(static_live_set, this));
    static_live_set.insert(this);
  }
  explicit MoveAssignable(int id) : id_(id) {
    CHECK(!contains(static_live_set, this));
    static_live_set.insert(this);
  }
  MoveAssignable(const MoveAssignable& other) V8_NOEXCEPT : id_(other.id_) {
    CHECK(!contains(static_live_set, this));
    static_live_set.insert(this);
  }
  MoveAssignable(MoveAssignable&& other) V8_NOEXCEPT : id_(other.id_) {
    CHECK(!contains(static_live_set, this));
    static_live_set.insert(this);
  }
  MoveAssignable& operator=(const MoveAssignable& other) = delete;
  MoveAssignable& operator=(MoveAssignable&& other) V8_NOEXCEPT {
    id_ = other.id_;
    return *this;
  }
  ~MoveAssignable() {
    CHECK(contains(static_live_set, this));
    static_live_set.erase(this);
  }

  int id() const { return id_; }

  static std::set<const MoveAssignable*>& live_set() { return static_live_set; }

 private:
  static std::set<const MoveAssignable*> static_live_set;
  int id_;
};

std::set<const MoveAssignable*> MoveAssignable::static_live_set;

static_assert(!std::is_trivially_copyable_v<MoveAssignable>);
static_assert(std::is_move_assignable_v<MoveAssignable>);
static_assert(!std::is_copy_assignable_v<MoveAssignable>);

class NotAssignable {
 public:
  NotAssignable() : id_(0) {
    CHECK(!contains(static_live_set, this));
    static_live_set.insert(this);
  }
  explicit NotAssignable(int id) : id_(id) {
    CHECK(!contains(static_live_set, this));
    static_live_set.insert(this);
  }
  NotAssignable(const NotAssignable& other) V8_NOEXCEPT : id_(other.id_) {
    CHECK(!contains(static_live_set, this));
    static_live_set.insert(this);
  }
  NotAssignable& operator=(const NotAssignable& other) = delete;
  ~NotAssignable() {
    CHECK(contains(static_live_set, this));
    static_live_set.erase(this);
  }

  NotAssignable(NotAssignable&& other) = delete;
  NotAssignable& operator=(NotAssignable&& other) = delete;

  int id() const { return id_; }

  static std::set<const NotAssignable*>& live_set() { return static_live_set; }

 private:
  static std::set<const NotAssignable*> static_live_set;
  int id_;
};

std::set<const NotAssignable*> NotAssignable::static_live_set;

static_assert(!std::is_trivially_copyable_v<NotAssignable>);
static_assert(!std::is_copy_assignable_v<NotAssignable>);
static_assert(!std::is_move_assignable_v<NotAssignable>);

class ZoneVectorTest : public TestWithPlatform {
 public:
  ZoneVectorTest() : zone_(&allocator_, ZONE_NAME) {}

  Zone* zone() { return &zone_; }

  template <class T>
  void CheckConsistency(ZoneVector<T>& vector, std::initializer_list<int> ids) {
    const std::set<const T*>& live = T::live_set();
    CHECK_EQ(vector.size(), live.size());
    for (const T* m = vector.begin(); m != vector.end(); m++) {
      CHECK(live.contains(m));
    }
    CheckIds(vector, ids);
  }
  template <>
  void CheckConsistency(ZoneVector<Trivial>& vector,
                        std::initializer_list<int> ids) {
    CheckIds(vector, ids);
  }

  template <class T>
  void CheckIds(ZoneVector<T>& vector, std::initializer_list<int> ids) {
    CHECK_EQ(vector.size(), ids.size());
    auto it = ids.begin();
    for (size_t i = 0; i < ids.size(); i++) {
      CHECK_EQ(*it++, vector[i].id());
    }
  }

  template <class T>
  void CheckNoneLive() {
    CHECK_EQ(0, T::live_set().size());
  }

  template <>
  void CheckNoneLive<Trivial>() {
    // No way to check, it also doesn't matter (by definition).
  }

  template <class T>
  void Basic() {
    {
      // Constructor with definition.
      ZoneVector<T> v(1, T(1), zone());
      CheckConsistency(v, {1});
    }
    CheckNoneLive<T>();

    {
      // Constructor with initializer list.
      ZoneVector<T> v({T(1), T(2), T(3)}, zone());
      CheckConsistency(v, {1, 2, 3});
    }
    CheckNoneLive<T>();

    {
      std::optional<ZoneVector<T>> v1;
      v1.emplace({T(1), T(2), T(3)}, zone());
      CheckConsistency(v1.value(), {1, 2, 3});
      {
        // Copy assignment with growth.
        ZoneVector<T> v2 = v1.value();
        v1.reset();
        CheckConsistency(v2, {1, 2, 3});
      }
      v1.emplace({T(1), T(2), T(3)}, zone());
      CheckConsistency(v1.value(), {1, 2, 3});

      // Copy assignment without growth.
      ZoneVector<T> v3({T(4), T(5), T(6)}, zone());
      v3 = v1.value();
      v1.reset();
      CheckConsistency(v3, {1, 2, 3});

      // Move assignment.
      ZoneVector<T> v4(std::move(v3));
      CheckConsistency(v4, {1, 2, 3});
    }
    CheckNoneLive<T>();
  }

  template <class T>
  void Assign() {
    {
      // Assign with sufficient capacity.
      ZoneVector<T> v({T(1), T(2), T(3)}, zone());
      v.assign(2, T(4));
      CheckConsistency(v, {4, 4});
      // This time, capacity > size.
      v.assign(3, T(5));
      CheckConsistency(v, {5, 5, 5});
    }

    {
      // Assign with capacity growth.
      ZoneVector<T> v({T(1)}, zone());
      v.assign(2, T(4));
      CheckConsistency(v, {4, 4});
    }

    CheckNoneLive<T>();
  }

  template <class T>
  void Insert() {
    // Check that we can insert (by iterator) in the right positions.
    {
      ZoneVector<T> v({T(2), T(4)}, zone());
      {
        T src1[] = {T(1)};
        T src3[] = {T(3)};
        T src5[] = {T(5)};
        v.insert(&v.at(0), src1, std::end(src1));
        v.insert(&v.at(2), src3, std::end(src3));
        v.insert(&v.at(4), src5, std::end(src5));
      }
      CheckConsistency(v, {1, 2, 3, 4, 5});
    }

    // Check that we can insert (by count) in the right positions.
    {
      ZoneVector<T> v({T(2), T(4)}, zone());
      v.insert(&v.at(0), 1, T(1));
      v.insert(&v.at(2), 1, T(3));
      v.insert(&v.at(4), 1, T(5));
      CheckConsistency(v, {1, 2, 3, 4, 5});
    }

    // Test the "insufficient capacity" case in PrepareForInsertion.
    {
      ZoneVector<T> v(zone());
      CHECK_EQ(0, v.capacity());
      v.insert(v.begin(), 1, T(5));
      CheckConsistency(v, {5});
      {
        T src[] = {T(1), T(2), T(3), T(4)};
        v.insert(v.begin(), src, std::end(src));
      }
      CheckConsistency(v, {1, 2, 3, 4, 5});
    }

    // Test "case 1" of sufficient capacity in PrepareForInsertion.
    {
      ZoneVector<T> v({T(1), T(2), T(3), T(4), T(5)}, zone());
      v.reserve(10);
      CHECK_EQ(10, v.capacity());
      CheckConsistency(v, {1, 2, 3, 4, 5});
      {
        T src[] = {T(11), T(12), T(13), T(14)};
        v.insert(&v.at(3), src, std::end(src));
      }
      CheckConsistency(v, {1, 2, 3, 11, 12, 13, 14, 4, 5});
    }

    // Test "case 2" of sufficient capacity in PrepareForInsertion.
    {
      ZoneVector<T> v({T(1), T(2), T(3), T(4), T(5)}, zone());
      v.reserve(10);
      {
        T src[] = {T(11), T(12)};
        v.insert(&v.at(2), src, std::end(src));
      }
      CheckConsistency(v, {1, 2, 11, 12, 3, 4, 5});
    }
    CheckNoneLive<T>();

    // For good measure, test the edge case where we're inserting exactly
    // as many elements as we're moving.
    {
      ZoneVector<T> v({T(1), T(2), T(3), T(4)}, zone());
      v.reserve(10);
      {
        T src[] = {T(11), T(12)};
        v.insert(&v.at(2), src, std::end(src));
      }
    }
  }

  template <class T>
  void Erase() {
    // Erase one element.
    {
      ZoneVector<T> v({T(1), T(2), T(3)}, zone());
      v.erase(&v.at(1));
      CheckConsistency(v, {1, 3});
    }
    // Erase a range.
    {
      ZoneVector<T> v({T(1), T(2), T(3), T(4)}, zone());
      v.erase(&v.at(1), &v.at(3));
      CheckConsistency(v, {1, 4});
    }
    // Erase first element.
    {
      ZoneVector<T> v({T(1), T(2), T(3)}, zone());
      v.erase(v.begin());
      CheckConsistency(v, {2, 3});
    }
    // Erase last element.
    {
      ZoneVector<T> v({T(1), T(2), T(3)}, zone());
      v.erase(&v.at(2));
      CheckConsistency(v, {1, 2});
    }
    // Erase nothing (empty range).
    {
      ZoneVector<T> v({T(1), T(2), T(3)}, zone());
      v.erase(v.begin(), v.begin());
      CheckConsistency(v, {1, 2, 3});
      v.erase(&v.at(1), &v.at(1));
      CheckConsistency(v, {1, 2, 3});
      v.erase(v.end(), v.end());
      CheckConsistency(v, {1, 2, 3});
    }
    CheckNoneLive<T>();
  }

 private:
  AccountingAllocator allocator_;
  Zone zone_;
};

TEST_F(ZoneVectorTest, Basic) {
  Basic<Trivial>();
  Basic<CopyAssignable>();
  Basic<MoveAssignable>();
  Basic<NotAssignable>();
}

TEST_F(ZoneVectorTest, Assign) {
  Assign<Trivial>();
  Assign<CopyAssignable>();
  Assign<MoveAssignable>();
  Assign<NotAssignable>();
}

TEST_F(ZoneVectorTest, Insert) {
  Insert<Trivial>();
  Insert<CopyAssignable>();
  Insert<MoveAssignable>();
  Insert<NotAssignable>();
}

TEST_F(ZoneVectorTest, Erase) {
  Erase<Trivial>();
  Erase<CopyAssignable>();
  Erase<MoveAssignable>();
  Erase<NotAssignable>();
}

}  // namespace v8::internal
