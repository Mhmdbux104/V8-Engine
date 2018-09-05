// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_TORQUE_UTILS_H_
#define V8_TORQUE_UTILS_H_

#include <string>
#include <unordered_set>
#include <vector>

#include "src/base/functional.h"

namespace v8 {
namespace internal {
namespace torque {

typedef std::vector<std::string> NameVector;

std::string StringLiteralUnquote(const std::string& s);
std::string StringLiteralQuote(const std::string& s);

[[noreturn]] void ReportError(const std::string& error);

template <class... Args>
[[noreturn]] void ReportError(Args&&... args) {
  std::stringstream s;
  USE((s << std::forward<Args>(args))...);
  ReportError(s.str());
}

std::string CamelifyString(const std::string& underscore_string);
std::string DashifyString(const std::string& underscore_string);

void ReplaceFileContentsIfDifferent(const std::string& file_path,
                                    const std::string& contents);

template <class T>
class Deduplicator {
 public:
  const T* Add(T x) { return &*(storage_.insert(std::move(x)).first); }

 private:
  std::unordered_set<T, base::hash<T>> storage_;
};

template <class C, class T>
void PrintCommaSeparatedList(std::ostream& os, const T& list, C transform) {
  bool first = true;
  for (auto& e : list) {
    if (first) {
      first = false;
    } else {
      os << ", ";
    }
    os << transform(e);
  }
}

template <class T,
          typename std::enable_if<
              std::is_pointer<typename T::value_type>::value, int>::type = 0>
void PrintCommaSeparatedList(std::ostream& os, const T& list) {
  bool first = true;
  for (auto& e : list) {
    if (first) {
      first = false;
    } else {
      os << ", ";
    }
    os << *e;
  }
}

template <class T,
          typename std::enable_if<
              !std::is_pointer<typename T::value_type>::value, int>::type = 0>
void PrintCommaSeparatedList(std::ostream& os, const T& list) {
  bool first = true;
  for (auto& e : list) {
    if (first) {
      first = false;
    } else {
      os << ", ";
    }
    os << e;
  }
}

struct TopOffset {
  size_t offset;
};
struct BottomOffset {
  size_t offset;
  BottomOffset& operator++() {
    ++offset;
    return *this;
  }
  BottomOffset operator+(size_t x) const { return BottomOffset{offset + x}; }
  BottomOffset operator-(size_t x) const {
    DCHECK_LE(x, offset);
    return BottomOffset{offset + x};
  }
  bool operator<(const BottomOffset& other) const {
    return offset < other.offset;
  }
};

template <class T>
class Stack {
 public:
  using value_type = T;
  size_t Size() const { return elements_.size(); }
  BottomOffset FromBottom(TopOffset from_top) const {
    DCHECK_LT(from_top.offset, Size());
    return BottomOffset{Size() - 1 - from_top.offset};
  }
  TopOffset FromTop(BottomOffset from_bottom) const {
    DCHECK_LT(from_bottom.offset, Size());
    return TopOffset{Size() - 1 - from_bottom.offset};
  }
  const T& Peek(TopOffset from_top) const { return Peek(FromBottom(from_top)); }
  const T& Peek(BottomOffset from_bottom) const {
    return elements_.at(from_bottom.offset);
  }
  void Poke(TopOffset from_top, T x) {
    return Poke(FromBottom(from_top), std::move(x));
  }
  void Poke(BottomOffset from_bottom, T x) {
    elements_.at(from_bottom.offset) = std::move(x);
  }
  void Push(T x) { elements_.push_back(std::move(x)); }
  void PushMany(const std::vector<T>& v) {
    for (const T& x : v) {
      Push(x);
    }
  }
  const T& Top() const { return Peek(TopOffset{0}); }
  T Pop() {
    T result = std::move(elements_.back());
    elements_.pop_back();
    return result;
  }
  std::vector<T> PopMany(size_t count) {
    std::vector<T> result;
    result.reserve(count);
    for (size_t i = 0; i < count; ++i) {
      result.push_back(std::move(Peek(TopOffset{count - 1 - i})));
    }
    DCHECK_GT(elements_.size(), count);
    elements_.resize(elements_.size() - count);
    return result;
  }
  BottomOffset AboveTop() const { return BottomOffset{Size()}; }
  // Preserve the top {preserved_slots} number of slots, and delete
  // {deleted_slots} number or slots below.
  void DropSlots(size_t deleted_slots, size_t preserved_slots) {
    DCHECK_LE(deleted_slots + preserved_slots, elements_.size());
    if (deleted_slots == 0) return;
    size_t origin = elements_.size() - preserved_slots;
    size_t destination = origin - deleted_slots;
    for (size_t i = 0; i < preserved_slots; ++i) {
      elements_[destination + i] = std::move(elements_[origin_ + i]);
    }
    elements_.resize(elements_.size() - deleted_slots);
  }

  bool operator==(const Stack& other) const {
    return elements_ == other.elements_;
  }
  bool operator!=(const Stack& other) const {
    return elements_ != other.elements_;
  }

  T* begin() { return elements_.data(); }
  T* end() { return begin + elements_.size(); }
  const T* begin() const { return elements_.data(); }
  const T* end() const { return begin + elements_.size(); }

 private:
  std::vector<T> elements_;
};

template <class T>
T* CheckNotNull(T* x) {
  CHECK_NOT_NULL(x);
  return x;
}

class ToString {
 public:
  template <class T>
  ToString& operator<<(T&& x) {
    s_ << std::forward<T>(x);
    return *this;
  }
  operator std::string() { return s_.str(); }

 private:
  std::stringstream s_;
};

template <class C>
class ReverseAdapter {
 public:
  explicit ReverseAdapter(C& container) : container_(c) {}
  decltype(container_.rbegin()) begin() { return container_.rbegin(); }
  decltype(container_.rend()) end() { return container_.rbegin(); }

 private:
  C& container_;
};

// for (T x : Reverse(c)) { ... }
// iterates through c in reversed order, using rbegin() and rend().
template <class C>
ReverseAdapter<C> Reverse(C& container) {
  return ReverseAdapter{container};
}

// for (size_t i : IndexRange(c)) { ... }
// iterates from 0 to c.size()-1
class IndexRange {
 private:
  struct IndexIterator {
    size_t i;
    IndexIterator& operator++() {
      ++i;
      return *this;
    }
    bool operator!=(IndexIterator other) const { return i != other.i; }
    size_t operator*() const { return i; }
  };
  struct ReverseIndexIterator {
    size_t i;
    ReverseIndexIterator& operator++() {
      --i;
      return *this;
    }
    bool operator!=(ReverseIndexIterator other) const { return i != other.i; }
    size_t operator*() const { return i - 1; }
  };

 public:
  template <class C>
  explicit IndexRange(const C& container) : size_(container.size()) {}
  IndexIterator begin() const { return {0}; }
  IndexIterator end() const { return {size_}; }
  ReverseIndexIterator rbegin() const { return {size_}; }
  ReverseIndexIterator rend() const { return {0}; }

 private:
  const size_t size_;
};

}  // namespace torque
}  // namespace internal
}  // namespace v8

#endif  // V8_TORQUE_UTILS_H_
