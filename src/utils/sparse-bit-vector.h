// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_UTILS_SPARSE_BIT_VECTOR_H_
#define V8_UTILS_SPARSE_BIT_VECTOR_H_

#include "src/base/bits.h"
#include "src/base/bounds.h"
#include "src/base/iterator.h"
#include "src/utils/allocation.h"
#include "src/zone/zone.h"

namespace v8 {
namespace internal {

// A sparse bit vector implementation optimized for small sizes.
// For up to {Element::kNumBitsPerElement} bits, no additional storage is
// needed, and accesses should be nearly as fast as {BitVector}.
class SparseBitVector : public ZoneObject {
  // 6 elements plus {offset} plus {next} will be 8 machine words per {Element}.
  // Most bit vectors are expected to fit in that single {Element}.
  static constexpr int kNumWordsPerElement = 6;
  static constexpr int kBitsPerWord = kBitsPerByte * kSystemPointerSize;
  static constexpr int kNumBitsPerElement = kBitsPerWord * kNumWordsPerElement;

  struct Element {
    int offset = 0;
    uintptr_t words[kNumWordsPerElement] = {0};
    Element* next = nullptr;
  };

  // Check that {Element}s are nicely aligned, for (hopefully) better cache line
  // alignment.
  STATIC_ASSERT(sizeof(Element) == 8 * kSystemPointerSize);

 public:
  // An iterator to iterate all set bits.
  class Iterator : public base::iterator<std::forward_iterator_tag, int> {
   public:
    struct EndTag {};

    explicit Iterator(EndTag) {}
    explicit Iterator(const Element* element) {
      do {
        for (int word = 0; word < kNumWordsPerElement; ++word) {
          if (element->words[word] == 0) continue;
          int bit_in_word =
              base::bits::CountTrailingZeros(element->words[word]);
          element_ = element;
          bit_in_element_ = word * kBitsPerWord + bit_in_word;
          return;
        }
        element = element->next;
      } while (element != nullptr);
      DCHECK_IMPLIES(!element_, *this == Iterator{EndTag{}});
      DCHECK_IMPLIES(element_,
                     contains(element_, element_->offset + bit_in_element_));
    }

    int operator*() const {
      DCHECK_NOT_NULL(element_);
      int offset = element_->offset + bit_in_element_;
      DCHECK(contains(element_, offset));
      return offset;
    }

    bool operator==(const Iterator& other) const {
      return element_ == other.element_ &&
             bit_in_element_ == other.bit_in_element_;
    }

    bool operator!=(const Iterator& other) const {
      return element_ != other.element_ ||
             bit_in_element_ != other.bit_in_element_;
    }

    void operator++() {
      int word = bit_in_element_ / kBitsPerWord;
      int bit_in_word = bit_in_element_ % kBitsPerWord;
      if (bit_in_word < kBitsPerWord - 1) {
        uintptr_t remaining_bits =
            element_->words[word] &
            (std::numeric_limits<uintptr_t>::max() << (1 + bit_in_word));
        if (remaining_bits) {
          int next_bit_in_word = base::bits::CountTrailingZeros(remaining_bits);
          DCHECK_LT(bit_in_word, next_bit_in_word);
          bit_in_element_ = word * kBitsPerWord + next_bit_in_word;
          return;
        }
      }
      // No remaining bits in the current word. Search in succeeding words and
      // elements.
      ++word;
      do {
        for (; word < kNumWordsPerElement; ++word) {
          if (element_->words[word] == 0) continue;
          bit_in_word = base::bits::CountTrailingZeros(element_->words[word]);
          bit_in_element_ = word * kBitsPerWord + bit_in_word;
          return;
        }
        element_ = element_->next;
        word = 0;
      } while (element_);
      // If we reach here, there are no more bits.
      bit_in_element_ = 0;
      DCHECK_EQ(*this, Iterator{EndTag{}});
    }

   private:
    const Element* element_ = nullptr;
    int bit_in_element_ = 0;
  };

  MOVE_ONLY_NO_DEFAULT_CONSTRUCTOR(SparseBitVector);

  explicit SparseBitVector(Zone* zone) : zone_(zone) {}

  V8_INLINE bool Contains(int i) const {
    DCHECK_LE(0, i);
    const Element* elem = &first_element_;
    // Explicit fast path for the first element which always starts at offset 0.
    if (V8_UNLIKELY(i >= kNumBitsPerElement)) {
      do {
        elem = elem->next;
        if (!elem) return false;
      } while (elem->offset <= i - kNumBitsPerElement);
      if (elem->offset > i) return false;
    }
    return contains(elem, i);
  }

  V8_INLINE void Add(int i) {
    DCHECK_LE(0, i);
    Element* last = nullptr;
    Element* elem = &first_element_;
    // Explicit fast path for the first element which always starts at offset 0.
    if (V8_UNLIKELY(i >= kNumBitsPerElement)) {
      do {
        last = elem;
        elem = elem->next;
        if (V8_UNLIKELY(!elem)) return InsertBitAfter(last, i);
      } while (elem->offset <= i - kNumBitsPerElement);
      if (V8_UNLIKELY(elem->offset > i)) return InsertBitAfter(last, i);
    }
    set(elem, i);
  }

  V8_INLINE void Remove(int i) {
    DCHECK_LE(0, i);
    Element* elem = &first_element_;
    // Explicit fast path for the first element which always starts at offset 0.
    if (V8_UNLIKELY(i >= kNumBitsPerElement)) {
      do {
        elem = elem->next;
        if (V8_UNLIKELY(!elem)) return;
      } while (elem->offset <= i - kNumBitsPerElement);
      if (V8_UNLIKELY(elem->offset > i)) return;
    }
    unset(elem, i);
  }

  void Union(const SparseBitVector& other) {
    Element* last = nullptr;
    Element* elem = &first_element_;
    for (const Element* other_elem = &other.first_element_; other_elem;
         other_elem = other_elem->next) {
      while (elem && elem->offset < other_elem->offset) {
        last = elem;
        elem = elem->next;
      }
      if (elem && elem->offset == other_elem->offset) {
        std::transform(std::begin(elem->words), std::end(elem->words),
                       std::begin(other_elem->words), std::begin(elem->words),
                       std::bit_or<uintptr_t>{});
      } else {
        DCHECK_LT(last->offset, other_elem->offset);
        Element* new_elem = zone_->New<Element>();
        new_elem->offset = other_elem->offset;
        std::copy(std::begin(other_elem->words), std::end(other_elem->words),
                  std::begin(new_elem->words));
        InsertElementAfter(last, new_elem);
        last = new_elem;
      }
    }
  }

  Iterator begin() const { return Iterator{&first_element_}; }
  Iterator end() const { return Iterator{Iterator::EndTag{}}; }

 private:
  V8_NOINLINE void InsertBitAfter(Element* elem, int i) {
    Element* new_elem = zone_->New<Element>();
    new_elem->offset = i / kNumBitsPerElement * kNumBitsPerElement;
    set(new_elem, i);
    InsertElementAfter(elem, new_elem);
    DCHECK(Contains(i));
  }

  V8_NOINLINE void InsertElementAfter(Element* elem, Element* new_elem) {
    if (elem) {
      DCHECK_LT(elem->offset, new_elem->offset);
      insert_after(elem, new_elem);
      DCHECK(CheckConsistency(elem));
    } else {
      DCHECK_LT(new_elem->offset, first_element_.offset);
      // Insert before {first_element_}. We make {new_elem} a copy of
      // {first_element_} and insert it after {first_element_}.
      // {first_element_} is then reset to hold the new bit.
      std::swap(*new_elem, first_element_);
      std::swap(new_elem->next, first_element_.next);
      insert_after(&first_element_, new_elem);
      DCHECK(CheckConsistency(&first_element_));
    }
    DCHECK(CheckConsistency(new_elem));
  }

  static bool contains(const Element* elem, int i) {
    DCHECK_LE(elem->offset, i);
    DCHECK_GT(elem->offset + kNumBitsPerElement, i);
    int word = (i - elem->offset) / kBitsPerWord;
    int bit = (i - elem->offset) % kBitsPerWord;
    return (elem->words[word] >> bit) & 1;
  }

  static bool set(Element* elem, int i) {
    DCHECK_LE(elem->offset, i);
    DCHECK_GT(elem->offset + kNumBitsPerElement, i);
    int word = (i - elem->offset) / kBitsPerWord;
    int bit = (i - elem->offset) % kBitsPerWord;
    return elem->words[word] |= uintptr_t{1} << bit;
  }

  static bool unset(Element* elem, int i) {
    DCHECK_LE(elem->offset, i);
    DCHECK_GT(elem->offset + kNumBitsPerElement, i);
    int word = (i - elem->offset) / kBitsPerWord;
    int bit = (i - elem->offset) % kBitsPerWord;
    return elem->words[word] &= ~(uintptr_t{1} << bit);
  }

  static void insert_after(Element* elem, Element* new_next) {
    DCHECK_NULL(new_next->next);
    DCHECK_LT(elem->offset, new_next->offset);
    new_next->next = elem->next;
    elem->next = new_next;
  }

  V8_WARN_UNUSED_RESULT bool CheckConsistency(const Element* elem) {
    if ((elem->offset % kNumBitsPerElement) != 0) return false;
    if (elem->next && elem->next->offset <= elem->offset) return false;
    return true;
  }

  Element first_element_;
  Zone* zone_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_UTILS_SPARSE_BIT_VECTOR_H_
