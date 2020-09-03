// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CPPGC_WORKLIST_H_
#define V8_HEAP_CPPGC_WORKLIST_H_

#include <cstddef>
#include <utility>

#include "src/base/atomic-utils.h"
#include "src/base/logging.h"
#include "src/base/platform/mutex.h"
#include "testing/gtest/include/gtest/gtest_prod.h"  // nogncheck

namespace cppgc {
namespace internal {

enum class WorklistLocalDirectionality { kBiDirectional, kPopOnly, kPushOnly };

// A global marking worklist that is similar the existing Worklist
// but does not reserve space and keep track of the local segments.
// Eventually this will replace Worklist after all its current uses
// are migrated.
template <typename EntryType, int SegmentSize>
class Worklist {
  template <WorklistLocalDirectionality>
  class LocalImpl;

 public:
  static const int kSegmentSize = SegmentSize;

  class Segment;
  using Local = LocalImpl<WorklistLocalDirectionality::kBiDirectional>;
  using PushOnlyLocal = LocalImpl<WorklistLocalDirectionality::kPushOnly>;
  using PopOnlyLocal = LocalImpl<WorklistLocalDirectionality::kPopOnly>;

  Worklist() = default;
  ~Worklist() { CHECK(IsEmpty()); }

  void Push(Segment* segment);
  bool Pop(Segment** segment);

  // Returns true if the list of segments is empty.
  bool IsEmpty();
  // Returns the number of segments in the list.
  size_t Size();

  // Moves the segments of the given marking worklist into this
  // marking worklist.
  void Merge(Worklist<EntryType, SegmentSize>* other);

  // These functions are not thread-safe. They should be called only
  // if all local marking worklists that use the current worklist have
  // been published and are empty.
  void Clear();
  template <typename Callback>
  void Update(Callback callback);
  template <typename Callback>
  void Iterate(Callback callback);

 private:
  void set_top(Segment* segment) {
    v8::base::AsAtomicPtr(&top_)->store(segment, std::memory_order_relaxed);
  }

  v8::base::Mutex lock_;
  Segment* top_ = nullptr;
  std::atomic<size_t> size_{0};
};

template <typename EntryType, int SegmentSize>
void Worklist<EntryType, SegmentSize>::Push(Segment* segment) {
  v8::base::MutexGuard guard(&lock_);
  segment->set_next(top_);
  set_top(segment);
  size_.fetch_add(1, std::memory_order_relaxed);
}

template <typename EntryType, int SegmentSize>
bool Worklist<EntryType, SegmentSize>::Pop(Segment** segment) {
  v8::base::MutexGuard guard(&lock_);
  if (top_ != nullptr) {
    DCHECK_LT(0U, size_);
    size_.fetch_sub(1, std::memory_order_relaxed);
    *segment = top_;
    set_top(top_->next());
    return true;
  }
  return false;
}

template <typename EntryType, int SegmentSize>
bool Worklist<EntryType, SegmentSize>::IsEmpty() {
  return v8::base::AsAtomicPtr(&top_)->load(std::memory_order_relaxed) ==
         nullptr;
}

template <typename EntryType, int SegmentSize>
size_t Worklist<EntryType, SegmentSize>::Size() {
  // It is safe to read |size_| without a lock since this variable is
  // atomic, keeping in mind that threads may not immediately see the new
  // value when it is updated.
  return size_.load(std::memory_order_relaxed);
}

template <typename EntryType, int SegmentSize>
void Worklist<EntryType, SegmentSize>::Clear() {
  v8::base::MutexGuard guard(&lock_);
  size_.store(0, std::memory_order_relaxed);
  Segment* current = top_;
  while (current != nullptr) {
    Segment* tmp = current;
    current = current->next();
    delete tmp;
  }
  set_top(nullptr);
}

template <typename EntryType, int SegmentSize>
template <typename Callback>
void Worklist<EntryType, SegmentSize>::Update(Callback callback) {
  v8::base::MutexGuard guard(&lock_);
  Segment* prev = nullptr;
  Segment* current = top_;
  size_t num_deleted = 0;
  while (current != nullptr) {
    current->Update(callback);
    if (current->IsEmpty()) {
      DCHECK_LT(0U, size_);
      ++num_deleted;
      if (prev == nullptr) {
        top_ = current->next();
      } else {
        prev->set_next(current->next());
      }
      Segment* tmp = current;
      current = current->next();
      delete tmp;
    } else {
      prev = current;
      current = current->next();
    }
  }
  size_.fetch_sub(num_deleted, std::memory_order_relaxed);
}

template <typename EntryType, int SegmentSize>
template <typename Callback>
void Worklist<EntryType, SegmentSize>::Iterate(Callback callback) {
  v8::base::MutexGuard guard(&lock_);
  for (Segment* current = top_; current != nullptr; current = current->next()) {
    current->Iterate(callback);
  }
}

template <typename EntryType, int SegmentSize>
void Worklist<EntryType, SegmentSize>::Merge(
    Worklist<EntryType, SegmentSize>* other) {
  Segment* top = nullptr;
  size_t other_size = 0;
  {
    v8::base::MutexGuard guard(&other->lock_);
    if (!other->top_) return;
    top = other->top_;
    other_size = other->size_.load(std::memory_order_relaxed);
    other->size_.store(0, std::memory_order_relaxed);
    other->set_top(nullptr);
  }

  // It's safe to iterate through these segments because the top was
  // extracted from |other|.
  Segment* end = top;
  while (end->next()) end = end->next();

  {
    v8::base::MutexGuard guard(&lock_);
    size_.fetch_add(other_size, std::memory_order_relaxed);
    end->set_next(top_);
    set_top(top);
  }
}

template <typename EntryType, int SegmentSize>
class Worklist<EntryType, SegmentSize>::Segment {
 public:
  static const size_t kSize = SegmentSize;

  Segment() = default;
  bool Push(EntryType entry);
  bool Pop(EntryType* entry);

  size_t Size() const { return index_; }
  bool IsEmpty() const { return index_ == 0; }
  bool IsFull() const { return index_ == kSize; }
  void Clear() { index_ = 0; }

  template <typename Callback>
  void Update(Callback callback);
  template <typename Callback>
  void Iterate(Callback callback) const;

  Segment* next() const { return next_; }
  void set_next(Segment* segment) { next_ = segment; }

 private:
  Segment* next_ = nullptr;
  size_t index_ = 0;
  EntryType entries_[kSize];
};

template <typename EntryType, int SegmentSize>
bool Worklist<EntryType, SegmentSize>::Segment::Push(EntryType entry) {
  if (IsFull()) return false;
  entries_[index_++] = entry;
  return true;
}

template <typename EntryType, int SegmentSize>
bool Worklist<EntryType, SegmentSize>::Segment::Pop(EntryType* entry) {
  if (IsEmpty()) return false;
  *entry = entries_[--index_];
  return true;
}

template <typename EntryType, int SegmentSize>
template <typename Callback>
void Worklist<EntryType, SegmentSize>::Segment::Update(Callback callback) {
  size_t new_index = 0;
  for (size_t i = 0; i < index_; i++) {
    if (callback(entries_[i], &entries_[new_index])) {
      new_index++;
    }
  }
  index_ = new_index;
}

template <typename EntryType, int SegmentSize>
template <typename Callback>
void Worklist<EntryType, SegmentSize>::Segment::Iterate(
    Callback callback) const {
  for (size_t i = 0; i < index_; i++) {
    callback(entries_[i]);
  }
}

// A thread-local view of the marking worklist.
template <typename EntryType, int SegmentSize>
template <WorklistLocalDirectionality local_directionality>
class Worklist<EntryType, SegmentSize>::LocalImpl {
 public:
  using ItemType = EntryType;

  LocalImpl() = default;
  explicit LocalImpl(Worklist<EntryType, SegmentSize>* worklist);
  ~LocalImpl();

  LocalImpl(LocalImpl&&) V8_NOEXCEPT;
  LocalImpl& operator=(LocalImpl&&) V8_NOEXCEPT;

  // Disable copying since having multiple copies of the same
  // local marking worklist is unsafe.
  LocalImpl(const LocalImpl&) = delete;
  LocalImpl& operator=(const LocalImpl& other) = delete;

  template <WorklistLocalDirectionality ld = local_directionality>
  std::enable_if_t<ld != WorklistLocalDirectionality::kPopOnly, void> Push(
      EntryType entry);
  template <WorklistLocalDirectionality ld = local_directionality>
  std::enable_if_t<ld != WorklistLocalDirectionality::kPushOnly, bool> Pop(
      EntryType* entry);

  bool IsLocalAndGlobalEmpty() const;
  bool IsLocalEmpty() const;
  bool IsGlobalEmpty() const;

  void Publish();
  void Merge(
      Worklist<EntryType, SegmentSize>::LocalImpl<local_directionality>* other);

  template <WorklistLocalDirectionality ld = local_directionality>
  std::enable_if_t<ld != WorklistLocalDirectionality::kPopOnly, size_t>
  PushSegmentSize() const {
    DCHECK(push_segment_);
    return push_segment_->Size();
  }

 private:
  void PublishPushSegment();
  void PublishPopSegment();
  bool StealPopSegment();
  Segment* NewSegment() const {
    // Bottleneck for filtering in crash dumps.
    return new Segment();
  }

  Worklist<EntryType, SegmentSize>* worklist_ = nullptr;
  Segment* push_segment_ = nullptr;
  Segment* pop_segment_ = nullptr;
};

template <typename EntryType, int SegmentSize>
template <WorklistLocalDirectionality local_directionality>
Worklist<EntryType, SegmentSize>::LocalImpl<local_directionality>::LocalImpl(
    Worklist<EntryType, SegmentSize>* worklist)
    : worklist_(worklist),
      push_segment_(
          (local_directionality != WorklistLocalDirectionality::kPopOnly)
              ? NewSegment()
              : nullptr),
      pop_segment_(
          (local_directionality != WorklistLocalDirectionality::kPushOnly)
              ? NewSegment()
              : nullptr) {
  DCHECK_IMPLIES(local_directionality == WorklistLocalDirectionality::kPopOnly,
                 !push_segment_);
  DCHECK_IMPLIES(local_directionality == WorklistLocalDirectionality::kPushOnly,
                 !pop_segment_);
}

template <typename EntryType, int SegmentSize>
template <WorklistLocalDirectionality local_directionality>
Worklist<EntryType,
         SegmentSize>::LocalImpl<local_directionality>::~LocalImpl() {
  if (local_directionality != WorklistLocalDirectionality::kPopOnly) {
    CHECK_IMPLIES(push_segment_, push_segment_->IsEmpty());
    delete push_segment_;
  }
  if (local_directionality != WorklistLocalDirectionality::kPushOnly) {
    CHECK_IMPLIES(pop_segment_, pop_segment_->IsEmpty());
    delete pop_segment_;
  }
}

template <typename EntryType, int SegmentSize>
template <WorklistLocalDirectionality local_directionality>
Worklist<EntryType, SegmentSize>::LocalImpl<local_directionality>::LocalImpl(
    Worklist<EntryType, SegmentSize>::LocalImpl<local_directionality>&& other)
    V8_NOEXCEPT {
  worklist_ = other.worklist_;
  other.worklist_ = nullptr;
  if (local_directionality != WorklistLocalDirectionality::kPopOnly) {
    push_segment_ = other.push_segment_;
    other.push_segment_ = nullptr;
  }
  if (local_directionality != WorklistLocalDirectionality::kPushOnly) {
    pop_segment_ = other.pop_segment_;
    other.pop_segment_ = nullptr;
  }
}

template <typename EntryType, int SegmentSize>
template <WorklistLocalDirectionality local_directionality>
typename Worklist<EntryType,
                  SegmentSize>::template LocalImpl<local_directionality>&
Worklist<EntryType, SegmentSize>::LocalImpl<local_directionality>::operator=(
    Worklist<EntryType, SegmentSize>::LocalImpl<local_directionality>&& other)
    V8_NOEXCEPT {
  if (this != &other) {
    DCHECK_NULL(worklist_);
    worklist_ = other.worklist_;
    other.worklist_ = nullptr;
    if (local_directionality != WorklistLocalDirectionality::kPopOnly) {
      DCHECK_NULL(push_segment_);
      push_segment_ = other.push_segment_;
      other.push_segment_ = nullptr;
    }
    if (local_directionality != WorklistLocalDirectionality::kPushOnly) {
      DCHECK_NULL(pop_segment_);
      pop_segment_ = other.pop_segment_;
      other.pop_segment_ = nullptr;
    }
  }
  return *this;
}

template <typename EntryType, int SegmentSize>
template <WorklistLocalDirectionality local_directionality>
template <WorklistLocalDirectionality ld>
std::enable_if_t<ld != WorklistLocalDirectionality::kPopOnly, void>
Worklist<EntryType, SegmentSize>::LocalImpl<local_directionality>::Push(
    EntryType entry) {
  DCHECK(push_segment_);
  if (V8_UNLIKELY(!push_segment_->Push(entry))) {
    PublishPushSegment();
    bool success = push_segment_->Push(entry);
    USE(success);
    DCHECK(success);
  }
}

template <typename EntryType, int SegmentSize>
template <WorklistLocalDirectionality local_directionality>
template <WorklistLocalDirectionality ld>
std::enable_if_t<ld != WorklistLocalDirectionality::kPushOnly, bool>
Worklist<EntryType, SegmentSize>::LocalImpl<local_directionality>::Pop(
    EntryType* entry) {
  DCHECK(pop_segment_);
  if (!pop_segment_->Pop(entry)) {
    if ((local_directionality == WorklistLocalDirectionality::kBiDirectional) &&
        !push_segment_->IsEmpty()) {
      DCHECK(push_segment_);
      std::swap(push_segment_, pop_segment_);
    } else if (!StealPopSegment()) {
      return false;
    }
    bool success = pop_segment_->Pop(entry);
    USE(success);
    DCHECK(success);
  }
  return true;
}

template <typename EntryType, int SegmentSize>
template <WorklistLocalDirectionality local_directionality>
bool Worklist<EntryType, SegmentSize>::LocalImpl<
    local_directionality>::IsLocalAndGlobalEmpty() const {
  return IsLocalEmpty() && IsGlobalEmpty();
}

template <typename EntryType, int SegmentSize>
template <WorklistLocalDirectionality local_directionality>
bool Worklist<EntryType, SegmentSize>::LocalImpl<
    local_directionality>::IsLocalEmpty() const {
  DCHECK_IMPLIES(local_directionality != WorklistLocalDirectionality::kPopOnly,
                 push_segment_);
  DCHECK_IMPLIES(local_directionality != WorklistLocalDirectionality::kPushOnly,
                 pop_segment_);
  return ((local_directionality != WorklistLocalDirectionality::kPopOnly)
              ? push_segment_->IsEmpty()
              : true) &&
         ((local_directionality != WorklistLocalDirectionality::kPushOnly)
              ? pop_segment_->IsEmpty()
              : true);
}

template <typename EntryType, int SegmentSize>
template <WorklistLocalDirectionality local_directionality>
bool Worklist<EntryType, SegmentSize>::LocalImpl<
    local_directionality>::IsGlobalEmpty() const {
  return worklist_->IsEmpty();
}

template <typename EntryType, int SegmentSize>
template <WorklistLocalDirectionality local_directionality>
void Worklist<EntryType,
              SegmentSize>::LocalImpl<local_directionality>::Publish() {
  if (local_directionality != WorklistLocalDirectionality::kPopOnly) {
    DCHECK(push_segment_);
    if (!push_segment_->IsEmpty()) {
      PublishPushSegment();
    }
  }
  if (local_directionality != WorklistLocalDirectionality::kPushOnly) {
    DCHECK(pop_segment_);
    if (!pop_segment_->IsEmpty()) {
      PublishPopSegment();
    }
  }
}

template <typename EntryType, int SegmentSize>
template <WorklistLocalDirectionality local_directionality>
void Worklist<EntryType, SegmentSize>::LocalImpl<local_directionality>::Merge(
    Worklist<EntryType, SegmentSize>::LocalImpl<local_directionality>* other) {
  other->Publish();
  worklist_->Merge(other->worklist_);
}

template <typename EntryType, int SegmentSize>
template <WorklistLocalDirectionality local_directionality>
void Worklist<EntryType, SegmentSize>::LocalImpl<
    local_directionality>::PublishPushSegment() {
  if (local_directionality == WorklistLocalDirectionality::kPopOnly)
    UNREACHABLE();
  worklist_->Push(push_segment_);
  push_segment_ = NewSegment();
}

template <typename EntryType, int SegmentSize>
template <WorklistLocalDirectionality local_directionality>
void Worklist<EntryType, SegmentSize>::LocalImpl<
    local_directionality>::PublishPopSegment() {
  if (local_directionality == WorklistLocalDirectionality::kPushOnly)
    UNREACHABLE();
  worklist_->Push(pop_segment_);
  pop_segment_ = NewSegment();
}

template <typename EntryType, int SegmentSize>
template <WorklistLocalDirectionality local_directionality>
bool Worklist<EntryType,
              SegmentSize>::LocalImpl<local_directionality>::StealPopSegment() {
  if (local_directionality == WorklistLocalDirectionality::kPushOnly)
    UNREACHABLE();
  if (worklist_->IsEmpty()) return false;
  Segment* new_segment = nullptr;
  if (worklist_->Pop(&new_segment)) {
    delete pop_segment_;
    pop_segment_ = new_segment;
    return true;
  }
  return false;
}

}  // namespace internal
}  // namespace cppgc

#endif  // V8_HEAP_CPPGC_WORKLIST_H_
