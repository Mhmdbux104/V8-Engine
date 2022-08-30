// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BASE_CONTAINER_UTILS_H_
#define V8_BASE_CONTAINER_UTILS_H_

#include <algorithm>

#include "src/base/logging.h"

namespace v8::base {

// Returns true iff the {element} is found in the {container}.
template <typename C, typename T>
bool contains(const C& container, const T& element) {
  return std::find(begin(container), end(container), element) != end(container);
}

// Returns the first index of {element} in {container}. Returns std::nullopt if
// {container} does not contain {element}.
template <typename C, typename T>
std::optional<size_t> index_of(const C& container, const T& element) {
  if (auto it = std::find(begin(container), end(container), element);
      it != end(container)) {
    return {std::distance(begin(container), it)};
  }
  return std::nullopt;
}

// Returns the index of the first element in {container} that satisfies
// {predicate}. Returns std::nullopt if no element satisfies {predicate}.
template <typename C, typename P>
std::optional<size_t> index_of_if(const C& container, const P& predicate) {
  if (auto it = std::find_if(begin(container), end(container), predicate);
      it != end(container)) {
    return {std::distance(begin(container), it)};
  }
  return std::nullopt;
}

// Removes {count} elements from {container} starting at {index}. If {count} is
// larger than the number of elements after {index}, all elements after {index}
// are removed. Returns the number of removed elements.
template <typename C>
inline size_t erase_at(C& container, size_t index, size_t count = 1) {
  // TODO(C++20): Replace with std::erase.
  if (size(container) <= index) return 0;
  auto start = begin(container) + index;
  count = std::min<size_t>(count, std::distance(start, end(container)));
  container.erase(start, start + count);
  return count;
}

// Removes all elements from {container} that satisfy {predicate}. Returns the
// number of removed elements.
// TODO(C++20): Replace with std::erase_if.
template <typename C, typename P>
inline size_t erase_if(C& container, const P& predicate) {
  size_t count = 0;
  for (auto it = begin(container); it != end(container);) {
    it = std::find_if(it, end(container), predicate);
    if (it == end(container)) break;
    it = container.erase(it);
    ++count;
  }
  return count;
}

// Helper for std::count_if.
template <typename C, typename P>
inline size_t count_if(const C& container, const P& predicate) {
  return std::count_if(begin(container), end(container), predicate);
}

// Returns true iff all elements of {container} compare equal using operator==.
template <typename C>
inline bool all_equal(const C& container) {
  if (size(container) <= 1) return true;
  return std::all_of(begin(container), end(container),
                     [&](const auto& v) { return v == *begin(container); });
}

}  // namespace v8::base

#endif  // V8_BASE_CONTAINER_UTILS_H_
