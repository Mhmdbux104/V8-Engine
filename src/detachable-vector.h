// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_DETACHABLE_VECTOR_H_
#define V8_DETACHABLE_VECTOR_H_

#include <stddef.h>

#include <algorithm>

#include "src/base/logging.h"

namespace v8 {
namespace internal {

// This class wraps an array and provides a few of the common member
// functions for accessing the data. Two extra methods are also provided: free()
// and detach(), which allow for manual control of the backing store. This is
// currently required for use in the HandleScopeImplementer. Any other class
// should just use a std::vector.
template <typename T>
class DetachableVector {
 public:
  DetachableVector() = default;
  ~DetachableVector() { delete[] data_; }

  void push_back(const T& value) {
    if (size_ == capacity_) {
      size_t new_capacity = std::max(kMinimumCapacity, 2 * capacity_);
      Resize(new_capacity);
    }

    data_[size_] = value;
    ++size_;
  }

  // Free the backing store and clear our reference to it.
  void free() {
    delete[] data_;
    data_ = nullptr;
    capacity_ = 0;
    size_ = 0;
  }

  // Clear our reference to the backing store. Does not delete it!
  void detach() {
    data_ = nullptr;
    capacity_ = 0;
    size_ = 0;
  }

  T& at(size_t i) const { return data_[i]; }
  T& back() const { return data_[size_ - 1]; }
  T& front() const { return data_[0]; }
  void pop_back() { --size_; }
  size_t size() const { return size_; }
  bool empty() const { return size_ == 0; }
  void shrink_to_fit() {
    size_t new_capacity = std::max(size_, kMinimumCapacity);
    if (new_capacity < capacity_ / 2) {
      Resize(new_capacity);
    }
  }

  static const size_t kMinimumCapacity = 8;
  static const size_t kDataOffset;
  static const size_t kCapacityOffset;
  static const size_t kSizeOffset;

 private:
  void Resize(size_t new_capacity) {
    DCHECK_LE(size_, new_capacity);
    T* new_data_ = new T[new_capacity];
    std::copy(data_, data_ + size_, new_data_);
    delete[] data_;

    data_ = new_data_;
    capacity_ = new_capacity;
  }

  T* data_ = nullptr;

  size_t capacity_ = 0;
  size_t size_ = 0;
};

template <typename T>
const size_t DetachableVector<T>::kDataOffset = offsetof(DetachableVector<T>,
                                                         data_);
template <typename T>
const size_t DetachableVector<T>::kCapacityOffset =
    offsetof(DetachableVector<T>, capacity_);
template <typename T>
const size_t DetachableVector<T>::kSizeOffset = offsetof(DetachableVector<T>,
                                                         size_);

}  // namespace internal
}  // namespace v8

#endif  // V8_DETACHABLE_VECTOR_H_
