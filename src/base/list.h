// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BASE_LIST_H_
#define V8_BASE_LIST_H_

#include <atomic>

#include "src/base/logging.h"

// TODO(hpayer): Remove as soon LargePage was ported to use List.
namespace v8 {
namespace internal {
class LargePage;
}
}  // namespace v8

namespace v8 {
namespace base {

template <class T>
class List {
 public:
  List() : head_(nullptr), tail_(nullptr) {}

  void InsertAtTail(T* element) {
    if (tail_) {
      DCHECK(head_);
      InsertAfter(element, tail_);
      tail_ = element;
    } else {
      AddFirstElement(element);
    }
  }

  void InsertAtHead(T* element) {
    if (head_) {
      DCHECK(tail_);
      InsertBefore(element, head_);
      head_ = element;
    } else {
      AddFirstElement(element);
    }
  }

  void Remove(T* element) {
    DCHECK(Contains(element));
    if (tail_ == element) {
      tail_ = element->list_node().prev();
    }
    if (head_ == element) {
      head_ = element->list_node().next();
    }
    Unlink(element);
  }

  void Clear() {
    head_ = nullptr;
    tail_ = nullptr;
  }

  bool Empty() { return !head_ && !tail_; }

  T* head() { return head_; }
  T* tail() { return tail_; }

 private:
  void AddFirstElement(T* element) {
    DCHECK(!tail_);
    DCHECK(!head_);
    element->list_node().set_prev(nullptr);
    element->list_node().set_next(nullptr);
    head_ = element;
    tail_ = element;
  }

  bool Contains(T* element) {
    T* it = head_;
    while (it) {
      if (it == element) return true;
      it = it->list_node().next();
    }
    return false;
  }

  static void InsertAfter(T* element, T* other) {
    T* other_next = other->list_node().next();
    element->list_node().set_next(other_next);
    element->list_node().set_prev(other);
    if (other_next) other_next->list_node().set_prev(element);
    other->list_node().set_next(element);
  }

  static void InsertBefore(T* element, T* other) {
    T* other_prev = other->list_node().prev();
    element->list_node().set_next(other);
    element->list_node().set_prev(other_prev);
    if (other_prev) other_prev->list_node().set_next(element);
    other->list_node().set_prev(element);
  }

  static void Unlink(T* element) {
    T* next = element->list_node().next();
    T* prev = element->list_node().prev();
    if (next) next->list_node().set_prev(prev);
    if (prev) prev->list_node().set_next(next);
    element->list_node().set_prev(nullptr);
    element->list_node().set_next(nullptr);
  }

  T* head_;
  T* tail_;
};

template <class T>
class AtomicListNode {
 public:
  AtomicListNode() {
    next_ = nullptr;
    prev_ = nullptr;
  }

  T* next() { return next_; }
  T* prev() { return prev_; }

 private:
  void set_next(T* next) { next_ = next; }
  void set_prev(T* prev) { prev_ = prev; }

  std::atomic<T*> next_;
  std::atomic<T*> prev_;

  friend class List<T>;
  // TODO(hpayer): Remove as soon LargePage was ported to use List.
  friend class v8::internal::LargePage;
};
}  // namespace base
}  // namespace v8

#endif  // V8_BASE_LIST_H_
