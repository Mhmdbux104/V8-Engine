// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_ZONE_INTRUSIVE_SET_H_
#define V8_ZONE_INTRUSIVE_SET_H_

#include <iterator>
#include <limits>
#include <type_traits>

#include "src/zone/zone-containers.h"

namespace v8 {
namespace internal {

class IntrusiveSetIndex {
 private:
  template <class T, class GetIntrusiveSetIndex>
  friend class IntrusiveSet;
  static constexpr size_t kNotInSet = std::numeric_limits<size_t>::max();

  size_t value = kNotInSet;
};

template <class T, class GetIntrusiveSetIndex>
class IntrusiveSet final {
 public:
  explicit IntrusiveSet(Zone* zone, GetIntrusiveSetIndex index_functor = {})
      : elements_(zone), index_functor_(index_functor) {
    static_assert(std::is_same_v<decltype(index_functor(std::declval<T>())),
                                 IntrusiveSetIndex&>);
  }

  bool Contains(const T& x) {
    return index_functor_(x).value != IntrusiveSetIndex::kNotInSet;
  }
  void Add(T x) {
    DCHECK(!Contains(x));
    index_functor_(x).value = elements_.size();
    elements_.push_back(std::move(x));
  }
  void Remove(const T& x) {
    DCHECK(Contains(x));
    size_t index = index_functor_(x).value;
    DCHECK_EQ(x, elements_[index]);
    index_functor_(elements_.back()).value = index;
    elements_[index] = std::move(elements_.back());
    index = IntrusiveSetIndex::kNotInSet;
    elements_.pop_back();
  }

  auto begin() const { return elements_.begin(); }
  auto end() const { return elements_.end(); }

 private:
  ZoneVector<T> elements_;
  GetIntrusiveSetIndex index_functor_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_ZONE_INTRUSIVE_SET_H_
