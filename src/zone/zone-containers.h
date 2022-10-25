// Copyright 2014 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_ZONE_ZONE_CONTAINERS_H_
#define V8_ZONE_ZONE_CONTAINERS_H_

#include <deque>
#include <forward_list>
#include <initializer_list>
#include <iterator>
#include <list>
#include <map>
#include <queue>
#include <set>
#include <stack>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "src/base/functional.h"
#include "src/zone/zone-allocator.h"

namespace v8 {
namespace internal {

// A drop-in replacement for std::vector that uses a Zone for its allocations,
// and (contrary to a std::vector subclass with custom allocator) gives us
// precise control over its implementation and performance characteristics.
template <typename T>
class ZoneVector {
 public:
  using iterator = T*;
  using const_iterator = const T*;
  using reverse_iterator = std::reverse_iterator<T*>;
  using const_reverse_iterator = std::reverse_iterator<const T*>;
  using value_type = T;
  using reference = T&;
  using const_reference = const T&;
  using size_type = size_t;

  void Dump(const char* prefix) {
    /*PrintF("%s: %p (%ld*%ld) ", prefix, data_, size(), sizeof(T));
    size_t bytes = size() * sizeof(T);
    size_t to_dump = std::min(bytes, size_t{80});
    static constexpr char kHexChars[] = "0123456789ABCDEF";
    for (size_t i = 0; i < to_dump; i++) {
      uint8_t b = reinterpret_cast<uint8_t*>(data_)[i];
      PrintF("%c%c ", kHexChars[b >> 4], kHexChars[b & 0xF]);
    }
    if (to_dump < bytes) PrintF("...");
    PrintF("\n"); //*/
  }

  // Constructs an empty vector.
  explicit ZoneVector(Zone* zone) : zone_(zone) {}

  // Constructs a new vector and fills it with {size} elements, each
  // constructed via the default constructor.
  ZoneVector(size_t size, Zone* zone) : zone_(zone) {
    data_ = size > 0 ? zone->NewArray<T>(size) : nullptr;
    end_ = capacity_ = data_ + size;
    for (T* p = data_; p < end_; p++) emplace(p);
  }

  // Constructs a new vector and fills it with {size} elements, each
  // having the value {def}.
  ZoneVector(size_t size, T def, Zone* zone) : zone_(zone) {
    data_ = size > 0 ? zone->NewArray<T>(size) : nullptr;
    end_ = capacity_ = data_ + size;
    for (T* p = data_; p < end_; p++) emplace(p, def);
  }

  // Constructs a new vector and fills it with the contents of the given
  // initializer list.
  ZoneVector(std::initializer_list<T> list, Zone* zone) : zone_(zone) {
    size_t size = list.size();
    data_ = size > 0 ? zone->NewArray<T>(size) : nullptr;
    end_ = capacity_ = data_ + size;
    auto it = list.begin();
    for (T* p = data_; p < end_; p++) emplace(p, std::move(*it++));
  }

  // Constructs a new vector and fills it with the contents of the range
  // [first, last).
  template <class It,
            typename = typename std::iterator_traits<It>::iterator_category>
  ZoneVector(It first, It last, Zone* zone) : zone_(zone) {
    if constexpr (std::is_base_of_v<
                      std::random_access_iterator_tag,
                      typename std::iterator_traits<It>::iterator_category>) {
      size_t size = last - first;
      data_ = size > 0 ? zone->NewArray<T>(size) : nullptr;
      end_ = capacity_ = data_ + size;
      for (T* p = data_; p < end_; p++) emplace(p, *first++);
    } else {
      while (first != last) push_back(*first++);
    }
    DCHECK_EQ(first, last);
  }

  ZoneVector(const ZoneVector& other) V8_NOEXCEPT : zone_(other.zone_) {
    *this = other;
  }
  ZoneVector(ZoneVector&& other) V8_NOEXCEPT { *this = std::move(other); }

  ~ZoneVector() {
    for (T* p = data_; p < end_; p++) p->~T();
    if (data_) zone_->DeleteArray(data_, capacity());
  }

  // Assignment operators.
  ZoneVector& operator=(const ZoneVector& other) V8_NOEXCEPT {
    T* src = other.data_;
    if (capacity() >= other.size() && zone_ == other.zone_) {
      T* dst = data_;
      if (std::is_trivially_copyable_v<T> &&
          std::is_trivially_destructible_v<T>) {
        size_t size = other.size();
        memcpy(dst, src, size * sizeof(T));
        end_ = dst + size;
      } else if (std::is_copy_assignable_v<T>) {
        while (dst < end_ && src < other.end_) *dst++ = *src++;
        while (src < other.end_) emplace(dst++, *src++);
        T* old_end = end_;
        end_ = dst;
        for (T* p = end_; p < old_end; p++) p->~T();
      } else {
        for (T* p = data_; p < end_; p++) p->~T();
        while (src < other.end_) emplace(dst++, *src++);
        end_ = dst;
      }
    } else {
      for (T* p = data_; p < end_; p++) p->~T();
      if (data_) zone_->DeleteArray(data_, capacity());
      size_t new_cap = other.capacity();
      data_ = new_cap > 0 ? zone_->NewArray<T>(new_cap) : nullptr;
      capacity_ = data_ + new_cap;
      T* dst = data_;
      if (std::is_trivially_copyable_v<T> &&
          std::is_trivially_destructible_v<T>) {
        size_t size = other.size();
        memcpy(dst, src, size * sizeof(T));
        end_ = dst + size;
      } else {
        while (src < other.end_) emplace(dst++, *src++);
        end_ = dst;
      }
    }
    return *this;
  }
  ZoneVector& operator=(ZoneVector&& other) V8_NOEXCEPT {
    for (T* p = data_; p < end_; p++) p->~T();
    if (data_) zone_->DeleteArray(data_, capacity());
    zone_ = other.zone_;
    data_ = other.data_;
    end_ = other.end_;
    capacity_ = other.capacity_;
    // {other.zone_} may stay.
    other.data_ = other.end_ = other.capacity_ = nullptr;
    return *this;
  }
  ZoneVector& operator=(std::initializer_list<T> ilist) {
    clear();
    EnsureCapacity(ilist.size());
    T* dst = data_;
    auto it = ilist.begin();
    while (it != ilist.end()) emplace(dst++, std::move(*it++));
    end_ = dst;
    return *this;
  }

  void swap(ZoneVector<T>& other) noexcept {
    DCHECK_EQ(zone_, other.zone_);
    std::swap(data_, other.data_);
    std::swap(end_, other.end_);
    std::swap(capacity_, other.capacity_);
  }

  void resize(size_t new_size) {
    EnsureCapacity(new_size);
    T* new_end = data_ + new_size;
    for (T* p = end_; p < new_end; p++) emplace(p);
    for (T* p = new_end; p < end_; p++) p->~T();
    end_ = new_end;
  }
  void resize(size_t new_size, const T& value) {
    EnsureCapacity(new_size);
    T* new_end = data_ + new_size;
    for (T* p = end_; p < new_end; p++) emplace(p, value);
    for (T* p = new_end; p < end_; p++) p->~T();
    end_ = new_end;
  }

  void assign(size_t new_size, const T& value) {
    if (std::is_copy_assignable_v<T> && capacity() >= new_size) {
      T* assignable = data_ + std::min(size(), new_size);
      T* new_end = data_ + new_size;
      for (T* p = data_; p < assignable; p++) *p = value;
      for (T* p = assignable; p < new_end; p++) emplace(p, value);
      for (T* p = new_end; p < end_; p++) p->~T();
      end_ = new_end;
    } else {
      clear();
      EnsureCapacity(new_size);
      T* new_end = data_ + new_size;
      for (T* p = data_; p < new_end; p++) emplace(p, value);
      end_ = new_end;
    }
  }

  void clear() {
    for (T* p = data_; p < end_; p++) p->~T();
    end_ = data_;
  }

  size_t size() const { return end_ - data_; }
  bool empty() const { return end_ == data_; }
  size_t capacity() const { return capacity_ - data_; }
  void reserve(size_t new_cap) { EnsureCapacity(new_cap); }
  T* data() { return data_; }
  const T* data() const { return data_; }
  Zone* zone() const { return zone_; }

  T& at(size_t pos) {
    DCHECK_LE(pos, size());
    return data_[pos];
  }
  const T& at(size_t pos) const {
    DCHECK_LE(pos, size());
    return data_[pos];
  }

  T& operator[](size_t pos) { return at(pos); }
  const T& operator[](size_t pos) const { return at(pos); }

  T& front() {
    DCHECK_GT(end_, data_);
    return *data_;
  }
  const T& front() const {
    DCHECK_GT(end_, data_);
    return *data_;
  }

  T& back() {
    DCHECK_GT(end_, data_);
    return *(end_ - 1);
  }
  const T& back() const {
    DCHECK_GT(end_, data_);
    return *(end_ - 1);
  }

  T* begin() V8_NOEXCEPT { return data_; }
  const T* begin() const V8_NOEXCEPT { return data_; }
  const T* cbegin() const V8_NOEXCEPT { return data_; }

  T* end() V8_NOEXCEPT { return end_; }
  const T* end() const V8_NOEXCEPT { return end_; }
  const T* cend() const V8_NOEXCEPT { return end_; }

  reverse_iterator rbegin() V8_NOEXCEPT {
    return std::make_reverse_iterator(end());
  }
  const_reverse_iterator rbegin() const V8_NOEXCEPT {
    return std::make_reverse_iterator(end());
  }
  const_reverse_iterator crbegin() const V8_NOEXCEPT {
    return std::make_reverse_iterator(cend());
  }
  reverse_iterator rend() V8_NOEXCEPT {
    return std::make_reverse_iterator(begin());
  }
  const_reverse_iterator rend() const V8_NOEXCEPT {
    return std::make_reverse_iterator(begin());
  }
  const_reverse_iterator crend() const V8_NOEXCEPT {
    return std::make_reverse_iterator(cbegin());
  }

  void push_back(const T& value) {
    EnsureOneMoreCapacity();
    emplace(end_++, value);
  }
  void push_back(T&& value) { emplace_back(std::move(value)); }

  void pop_back() {
    DCHECK_GT(end_, data_);
    (--end_)->~T();
  }

  template <typename... Args>
  T& emplace_back(Args&&... args) {
    EnsureOneMoreCapacity();
    T* ptr = end_++;
    new (ptr) T(std::forward<Args>(args)...);
    return *ptr;
  }

  template <class It,
            typename = typename std::iterator_traits<It>::iterator_category>
  T* insert(const T* pos, It first, It last) {
    T* position;
    if constexpr (std::is_base_of_v<
                      std::random_access_iterator_tag,
                      typename std::iterator_traits<It>::iterator_category>) {
      DCHECK_LE(0, last - first);
      size_t count = last - first;
      size_t assignable;
      position = PrepareForInsertion(pos, count, &assignable);
      T* dst = position;
      T* stop = dst + assignable;
      while (dst < stop) {
        if constexpr (std::is_trivially_copyable_v<T>) {
          *dst++ = *first++;
        } else {
          dst->~T();
          emplace(dst++, *first++);
        }
      }
      while (first != last) emplace(dst++, *first++);
      DCHECK_EQ(dst, position + count);
      Dump("after insert1");
    } else if (pos == end()) {
      position = end_;
      while (first != last) {
        EnsureOneMoreCapacity();
        emplace(end_++, *first++);
      }
      Dump("after insert2");
    } else {
      UNIMPLEMENTED();
      // We currently have no users of this case.
      // It could be implemented inefficiently as a combination of the two
      // cases above: while (first != last) { PrepareForInsertion(_, 1, _); }.
      // A more efficient approach would be to accumulate the input iterator's
      // results into a temporary vector first, then grow {this} only once
      // (by calling PrepareForInsertion(_, count, _)), then copy over the
      // accumulated elements.
    }
    DCHECK_EQ(first, last);
    return position;
  }
  T* insert(const T* pos, size_t count, const T& value) {
    size_t assignable;
    T* position = PrepareForInsertion(pos, count, &assignable);
    T* dst = position;
    T* stop = dst + assignable;
    while (dst < stop) {
      if constexpr (std::is_trivially_copyable_v<T>) {
        *dst++ = value;
      } else {
        dst->~T();
        emplace(dst++, value);
      }
    }
    stop = position + count;
    while (dst < stop) emplace(dst++, value);
    Dump("after insert3");
    return position;
  }

  T* erase(const T* pos) {
    DCHECK(data_ <= pos && pos <= end());
    if (pos == end()) return const_cast<T*>(pos);
    return erase(pos, 1);
  }
  T* erase(const T* first, const T* last) {
    DCHECK(data_ <= first && first <= last && last <= end());
    if (first == last) return const_cast<T*>(first);
    return erase(first, last - first);
  }

 private:
  static constexpr size_t kMinCapacity = 2;
  size_t NewCapacity(size_t minimum) {
    // We can ignore possible overflow here: on 32-bit platforms, if the
    // multiplication overflows, there's no better way to handle it than
    // relying on the "new_capacity < minimum" check; in particular, a
    // saturating multiplication would make no sense. On 64-bit platforms,
    // overflow is effectively impossible anyway.
    size_t new_capacity = data_ == capacity_ ? kMinCapacity : capacity() * 2;
    return new_capacity < minimum ? minimum : new_capacity;
  }

  void EnsureOneMoreCapacity() {
    if (end_ < capacity_) return;
    Grow(capacity() + 1);
  }
  void EnsureCapacity(size_t minimum) {
    if (minimum <= capacity()) return;
    Grow(minimum);
  }
  void Grow(size_t minimum) {
    T* old_data = data_;
    T* old_end = end_;
    size_t old_size = size();
    size_t new_capacity = NewCapacity(minimum);
    data_ = zone_->NewArray<T>(new_capacity);
    if constexpr (std::is_trivially_copyable_v<T> &&
                  std::is_trivially_destructible_v<T>) {
      memcpy(data_, old_data, old_size * sizeof(T));
    } else {
      for (T *dst = data_, *src = old_data; src < old_end; dst++, src++) {
        emplace(dst, std::move(*src));
        src->~T();
      }
    }
    end_ = data_ + old_size;
    if (old_data) zone_->DeleteArray(old_data, capacity_ - old_data);
    capacity_ = data_ + new_capacity;
  }

  T* PrepareForInsertion(const T* pos, size_t count, size_t* assignable) {
    DCHECK(data_ <= pos && pos <= end_);
    CHECK(std::numeric_limits<size_t>::max() - size() >= count);
    size_t index = pos - data_;
    size_t to_shift = end() - pos;
    DCHECK_EQ(index + to_shift, size());
    if (capacity() < size() + count) {
      *assignable = 0;  // Fresh memory is not assignable (must be constructed).
      T* old_data = data_;
      T* old_end = end_;
      size_t old_size = size();
      size_t new_capacity = NewCapacity(old_size + count);
      data_ = zone_->NewArray<T>(new_capacity);
      if constexpr (std::is_trivially_copyable_v<T> &&
                    std::is_trivially_destructible_v<T>) {
        memcpy(data_, old_data, index * sizeof(T));
        memcpy(data_ + index + count, old_data + index,
               (old_size - index) * sizeof(T));
      } else {
        T* dst = data_;
        T* src = old_data;
        while (src < pos) {
          emplace(dst++, std::move(*src));
          (src++)->~T();
        }
        dst += count;
        while (src < old_end) {
          emplace(dst++, std::move(*src));
          (src++)->~T();
        }
      }
      end_ = data_ + old_size + count;
      if (old_data) zone_->DeleteArray(old_data, capacity_ - old_data);
      capacity_ = data_ + new_capacity;
    } else {
      // There are two interesting cases: we're inserting more elements
      // than we're shifting (top), or the other way round (bottom).
      //
      // Old: [ABCDEFGHIJ___________]
      //       <--used--><--empty-->
      //
      // Case 1: index=7, count=8, to_shift=3
      // New: [ABCDEFGaaacccccHIJ___]
      //              <-><------>
      //               ↑    ↑ to be in-place constructed
      //               ↑
      //               assignable_slots
      //
      // Case 2: index=3, count=3, to_shift=7
      // New: [ABCaaaDEFGHIJ________]
      //          <-----><->
      //             ↑    ↑ to be in-place constructed
      //             ↑
      //             This range can be assigned. We report the first 3
      //             as {assignable_slots} to the caller, and use the other 4
      //             in the loop below.
      // Observe that the number of old elements that are moved to the
      // new end by in-place construction always equals {assignable_slots}.
      size_t assignable_slots = std::min(to_shift, count);
      *assignable = assignable_slots;
      // Construct elements in previously-unused area ("HIJ" in the example
      // above). This frees up assignable slots.
      T* dst = end_ + count;
      T* stop = dst - assignable_slots;
      T* src = end_;
      while (dst > stop) emplace(--dst, std::move(*(--src)));
      // Move (by assignment) elements into previously used area. This is
      // "DEFG" in "case 2" in the example above.
      DCHECK_EQ(src > pos, to_shift > count);
      DCHECK_IMPLIES(src > pos, dst == end_);
      if constexpr (std::is_trivially_copyable_v<T>) {
        if (to_shift > count) {
          size_t to_assign = to_shift - count;
          memmove(const_cast<T*>(pos + count), pos, to_assign * sizeof(T));
        }
      } else if constexpr (std::is_move_assignable_v<T>) {
        while (src > pos) *(--dst) = std::move(*(--src));
      } else {
        while (src > pos) {
          (--dst)->~T();
          emplace(dst, std::move(*(--src)));
        }
      }
      end_ += count;
    }
    return data_ + index;
  }

  T* erase(const T* first, size_t count) {
    DCHECK(data_ <= first && first <= end());
    DCHECK_LE(count, end() - first);
    T* position = const_cast<T*>(first);
    T* dst = position;
    T* src = position + count;
    if constexpr (std::is_trivially_copyable_v<T>) {
      size_t to_shift = end() - first - count;
      memmove(dst, src, to_shift * sizeof(T));
      dst += to_shift;
    } else if constexpr (std::is_move_assignable_v<T>) {
      while (src < end_) *(dst++) = std::move(*src++);
    } else {
      while (src < end_) {
        dst->~T();
        emplace(dst++, std::move(*src++));
      }
    }
    for (T* p = dst; p < end_; p++) p->~T();
    end_ = dst;
    Dump("after erase");
    return position;
  }

  template <typename... Args>
  void emplace(T* target, Args&&... args) {
    new (target) T(std::forward<Args>(args)...);
  }

  Zone* zone_;
  T* data_{nullptr};
  T* end_{nullptr};
  T* capacity_{nullptr};
};

template <class T>
bool operator==(const ZoneVector<T>& lhs, const ZoneVector<T>& rhs) {
  return std::equal(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
}

template <class T>
bool operator!=(const ZoneVector<T>& lhs, const ZoneVector<T>& rhs) {
  return !(lhs == rhs);
}

template <class T>
bool operator<(const ZoneVector<T>& lhs, const ZoneVector<T>& rhs) {
  return std::lexicographical_compare(lhs.begin(), lhs.end(), rhs.begin(),
                                      rhs.end());
}

// Specialized to use only one bit for each entry.
// The feature set is determined by current usages. Feel free to add
// additional methods (following the std::vector interface) if you need them.
template <>
class ZoneVector<bool> {
 public:
  explicit ZoneVector(Zone* zone)
      : zone_(zone), size_(0), capacity_(0), data_(nullptr) {}

  ZoneVector(size_t size, Zone* zone) : ZoneVector(size, false, zone) {}

  ZoneVector(size_t size, bool value, Zone* zone)
      : zone_(zone), size_(size), capacity_(0), data_(nullptr) {
    assign(size, value);
  }

  ZoneVector(const ZoneVector& other) = delete;
  ZoneVector& operator=(const ZoneVector& other) = delete;
  ZoneVector(ZoneVector&& other) = delete;
  ZoneVector& operator=(ZoneVector&& other) = delete;

  class reference {
   public:
    operator bool() const { return vector_.get(index_); }
    void operator=(bool value) { vector_.set(index_, value); }
    reference& operator=(const reference& src) {
      vector_.set(index_, src.vector_.get(src.index_));
      return *this;
    }

   private:
    friend class ZoneVector<bool>;
    reference(ZoneVector<bool>& vector, size_t index)
        : vector_(vector), index_(index) {}

    ZoneVector<bool>& vector_;
    size_t index_;
  };

  reference at(size_t pos) { return reference(*this, pos); }
  bool at(size_t pos) const { return get(pos); }

  reference operator[](size_t pos) { return at(pos); }
  bool operator[](size_t pos) const { return at(pos); }

  void resize(size_t new_size, bool value) {
    if (new_size > size_) {
      EnsureCapacity(new_size);
      size_t to_initialize = 0;
      if (size_ > 0) {
        // There may be a chunk that's partially filled with existing bits
        // and partially needs to be initialized.
        size_t max_old_index = size_ - 1;
        size_t mixed_chunk = max_old_index >> kChunkBitsShift;
        size_t old_bits_in_mixed_chunk = (max_old_index & kChunkBitsMask) + 1;
        if (old_bits_in_mixed_chunk < kChunkBits) {
          chunk_t chunk = data_[mixed_chunk];
          chunk &= (chunk_t{1} << old_bits_in_mixed_chunk) - 1;
          if (value) {
            chunk |= (~chunk_t{0}) << old_bits_in_mixed_chunk;
          }
          data_[mixed_chunk] = chunk;
        }
        to_initialize = mixed_chunk + 1;
      }
      // Initializing any additional chunks is straightforward.
      for (size_t i = to_initialize; i < capacity_; i++) {
        memset(data_ + i, value ? 0xFF : 0, sizeof(chunk_t));
      }
    }
    size_ = new_size;
  }
  void resize(size_t new_size) { resize(new_size, false); }

  void assign(size_t size, bool value) {
    size_ = 0;  // Avoid useless work in EnsureCapacity().
    EnsureCapacity(size);
    size_t bytes = (size + kBitsPerByte - 1) >> kBitsPerByteLog2;
    DCHECK_LE(bytes, capacity_ * sizeof(chunk_t));
    memset(data_, value ? 0xFF : 0, bytes);
    size_ = size;
  }

  size_t size() const { return size_; }
  bool empty() const { return size_ == 0; }
  void clear() { size_ = 0; }
  size_t capacity() const { return capacity_ * kChunkBits; }
  void reserve(size_t new_cap) { EnsureCapacity(new_cap); }
  Zone* zone() const { return zone_; }

 private:
  using chunk_t = uintptr_t;
  static constexpr size_t kChunkBits = sizeof(chunk_t) * kBitsPerByte;
  static constexpr size_t kChunkBitsShift = sizeof(chunk_t) == 4 ? 5 : 6;
  static constexpr size_t kChunkBitsMask = (size_t{1} << kChunkBitsShift) - 1;
  static_assert(1 << kChunkBitsShift == kChunkBits);

  bool get(size_t pos) const {
    DCHECK_LT(pos, size_);
    size_t chunk_index = pos >> kChunkBitsShift;
    size_t bit_index = pos & kChunkBitsMask;
    chunk_t bit_mask = chunk_t{1} << bit_index;
    return (data_[chunk_index] & bit_mask) != 0;
  }

  void set(size_t pos, bool value) {
    DCHECK_LT(pos, size_);
    size_t chunk_index = pos >> kChunkBitsShift;
    size_t bit_index = pos & kChunkBitsMask;
    chunk_t bit_mask = chunk_t{1} << bit_index;
    chunk_t current_value = data_[chunk_index];
    if (value) {
      current_value |= bit_mask;
    } else {
      current_value &= ~bit_mask;
    }
    data_[chunk_index] = current_value;
  }

  void EnsureCapacity(size_t min_size) {
    size_t min_capacity = ((min_size + kChunkBits - 1) >> kChunkBitsShift);
    if (min_capacity < capacity_) return;
    size_t new_capacity = capacity_ == 0 ? 1 : capacity_ * 2;
    if (new_capacity < min_capacity) new_capacity = min_capacity;
    chunk_t* old_data = data_;
    data_ = zone_->NewArray<chunk_t>(new_capacity);
    size_t to_copy = ((size_ + kChunkBits - 1) >> kChunkBitsShift);
    if (to_copy > 0) memcpy(data_, old_data, to_copy * sizeof(chunk_t));
    if (old_data) zone_->DeleteArray(old_data, capacity_);
    capacity_ = new_capacity;
  }

  Zone* zone_;
  size_t size_;
  size_t capacity_;
  chunk_t* data_;
};

// A wrapper subclass for std::deque to make it easy to construct one
// that uses a zone allocator.
template <typename T>
class ZoneDeque : public std::deque<T, RecyclingZoneAllocator<T>> {
 public:
  // Constructs an empty deque.
  explicit ZoneDeque(Zone* zone)
      : std::deque<T, RecyclingZoneAllocator<T>>(
            RecyclingZoneAllocator<T>(zone)) {}
};

// A wrapper subclass for std::list to make it easy to construct one
// that uses a zone allocator.
// TODO(all): This should be renamed to ZoneList once we got rid of our own
// home-grown ZoneList that actually is a ZoneVector.
template <typename T>
class ZoneLinkedList : public std::list<T, ZoneAllocator<T>> {
 public:
  // Constructs an empty list.
  explicit ZoneLinkedList(Zone* zone)
      : std::list<T, ZoneAllocator<T>>(ZoneAllocator<T>(zone)) {}
};

// A wrapper subclass for std::forward_list to make it easy to construct one
// that uses a zone allocator.
template <typename T>
class ZoneForwardList : public std::forward_list<T, ZoneAllocator<T>> {
 public:
  // Constructs an empty list.
  explicit ZoneForwardList(Zone* zone)
      : std::forward_list<T, ZoneAllocator<T>>(ZoneAllocator<T>(zone)) {}
};

// A wrapper subclass for std::priority_queue to make it easy to construct one
// that uses a zone allocator.
template <typename T, typename Compare = std::less<T>>
class ZonePriorityQueue
    : public std::priority_queue<T, ZoneVector<T>, Compare> {
 public:
  // Constructs an empty list.
  explicit ZonePriorityQueue(Zone* zone)
      : std::priority_queue<T, ZoneVector<T>, Compare>(Compare(),
                                                       ZoneVector<T>(zone)) {}
};

// A wrapper subclass for std::queue to make it easy to construct one
// that uses a zone allocator.
template <typename T>
class ZoneQueue : public std::queue<T, ZoneDeque<T>> {
 public:
  // Constructs an empty queue.
  explicit ZoneQueue(Zone* zone)
      : std::queue<T, ZoneDeque<T>>(ZoneDeque<T>(zone)) {}
};

// A wrapper subclass for std::stack to make it easy to construct one that uses
// a zone allocator.
template <typename T>
class ZoneStack : public std::stack<T, ZoneDeque<T>> {
 public:
  // Constructs an empty stack.
  explicit ZoneStack(Zone* zone)
      : std::stack<T, ZoneDeque<T>>(ZoneDeque<T>(zone)) {}
};

// A wrapper subclass for std::set to make it easy to construct one that uses
// a zone allocator.
template <typename K, typename Compare = std::less<K>>
class ZoneSet : public std::set<K, Compare, ZoneAllocator<K>> {
 public:
  // Constructs an empty set.
  explicit ZoneSet(Zone* zone)
      : std::set<K, Compare, ZoneAllocator<K>>(Compare(),
                                               ZoneAllocator<K>(zone)) {}
};

// A wrapper subclass for std::multiset to make it easy to construct one that
// uses a zone allocator.
template <typename K, typename Compare = std::less<K>>
class ZoneMultiset : public std::multiset<K, Compare, ZoneAllocator<K>> {
 public:
  // Constructs an empty set.
  explicit ZoneMultiset(Zone* zone)
      : std::multiset<K, Compare, ZoneAllocator<K>>(Compare(),
                                                    ZoneAllocator<K>(zone)) {}
};

// A wrapper subclass for std::map to make it easy to construct one that uses
// a zone allocator.
template <typename K, typename V, typename Compare = std::less<K>>
class ZoneMap
    : public std::map<K, V, Compare, ZoneAllocator<std::pair<const K, V>>> {
 public:
  // Constructs an empty map.
  explicit ZoneMap(Zone* zone)
      : std::map<K, V, Compare, ZoneAllocator<std::pair<const K, V>>>(
            Compare(), ZoneAllocator<std::pair<const K, V>>(zone)) {}
};

// A wrapper subclass for std::unordered_map to make it easy to construct one
// that uses a zone allocator.
template <typename K, typename V, typename Hash = base::hash<K>,
          typename KeyEqual = std::equal_to<K>>
class ZoneUnorderedMap
    : public std::unordered_map<K, V, Hash, KeyEqual,
                                ZoneAllocator<std::pair<const K, V>>> {
 public:
  // Constructs an empty map.
  explicit ZoneUnorderedMap(Zone* zone, size_t bucket_count = 100)
      : std::unordered_map<K, V, Hash, KeyEqual,
                           ZoneAllocator<std::pair<const K, V>>>(
            bucket_count, Hash(), KeyEqual(),
            ZoneAllocator<std::pair<const K, V>>(zone)) {}
};

// A wrapper subclass for std::unordered_set to make it easy to construct one
// that uses a zone allocator.
template <typename K, typename Hash = base::hash<K>,
          typename KeyEqual = std::equal_to<K>>
class ZoneUnorderedSet
    : public std::unordered_set<K, Hash, KeyEqual, ZoneAllocator<K>> {
 public:
  // Constructs an empty map.
  explicit ZoneUnorderedSet(Zone* zone, size_t bucket_count = 100)
      : std::unordered_set<K, Hash, KeyEqual, ZoneAllocator<K>>(
            bucket_count, Hash(), KeyEqual(), ZoneAllocator<K>(zone)) {}
};

// A wrapper subclass for std::multimap to make it easy to construct one that
// uses a zone allocator.
template <typename K, typename V, typename Compare = std::less<K>>
class ZoneMultimap
    : public std::multimap<K, V, Compare,
                           ZoneAllocator<std::pair<const K, V>>> {
 public:
  // Constructs an empty multimap.
  explicit ZoneMultimap(Zone* zone)
      : std::multimap<K, V, Compare, ZoneAllocator<std::pair<const K, V>>>(
            Compare(), ZoneAllocator<std::pair<const K, V>>(zone)) {}
};

// Typedefs to shorten commonly used vectors.
using BoolVector = ZoneVector<bool>;
using IntVector = ZoneVector<int>;

}  // namespace internal
}  // namespace v8

#endif  // V8_ZONE_ZONE_CONTAINERS_H_
