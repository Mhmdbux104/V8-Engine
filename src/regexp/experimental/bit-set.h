// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_REGEXP_EXPERIMENTAL_BIT_SET_H_
#define V8_REGEXP_EXPERIMENTAL_BIT_SET_H_

#include <algorithm>
#include <bitset>
#include <limits>
#include <memory>

#include "src/base/logging.h"

class DynamicBitSet {
 public:
  explicit DynamicBitSet(uint32_t num)
      : begin_(new uint32_t[num]), end_(begin_.get() + num) {
    complete_reset();
  }

  DynamicBitSet(DynamicBitSet&&) = default;

  DynamicBitSet& operator=(DynamicBitSet&&) = default;

  bool test(uint32_t i) const {
    DCHECK_LT(i, end_ - begin_.get());
    return begin_[i] == in_set_value_;
  }

  void set(uint32_t i) {
    DCHECK_LT(i, end_ - begin_.get());
    begin_[i] = in_set_value_;
  }

  void complete_reset() {
    std::fill(begin_.get(), end_, 0);
    in_set_value_ = 1;
  }

  uint32_t cheap_resets_left() {
    return std::numeric_limits<uint32_t>::max() - in_set_value_;
  }

  void unchecked_cheap_reset() {
    DCHECK_GT(cheap_resets_left(), 0);
    ++in_set_value_;
  }

  void reset() {
    if (cheap_resets_left() == 0) {
      complete_reset();
    } else {
      unchecked_cheap_reset();
    }
  }

 private:
  std::unique_ptr<uint32_t[]> begin_;
  uint32_t* end_;
  uint32_t in_set_value_;
};

template <uint32_t Num>
class StaticBitSet : public std::bitset<Num> {
 public:
  explicit StaticBitSet(uint32_t num) { DCHECK_LE(num, Num); }
  using std::bitset<Num>::bitset;

  void complete_reset() { this->reset(); }

  uint32_t cheap_resets_left() { std::numeric_limits<uint32_t>::max(); }

  void unchecked_cheap_reset() { this->reset(); }
};

class X : public StaticBitSet<5> {};

#endif  // V8_REGEXP_EXPERIMENTAL_BIT_SET_H_
