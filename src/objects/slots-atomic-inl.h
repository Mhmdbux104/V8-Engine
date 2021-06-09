// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_SLOTS_ATOMIC_INL_H_
#define V8_OBJECTS_SLOTS_ATOMIC_INL_H_

#include "src/base/atomic-utils.h"
#include "src/objects/compressed-slots.h"
#include "src/objects/slots.h"

namespace v8 {
namespace internal {

// This class is intended to be used as a wrapper for elements of an array
// that is passed in to STL functions such as std::sort. It ensures that
// elements accesses are atomic.
// Usage example:
//   FixedArray array;
//   AtomicSlot start(array->GetFirstElementAddress());
//   std::sort(start, start + given_length,
//             [](Tagged_t a, Tagged_t b) {
//               // Decompress a and b if necessary.
//               return my_comparison(a, b);
//             });
// Note how the comparator operates on Tagged_t values, representing the raw
// data found at the given heap location, so you probably want to construct
// an Object from it.
class AtomicSlot : public SlotBase<AtomicSlot, Tagged_t> {
 public:
  // This class is a stand-in for "Address&" that uses custom atomic
  // read/write operations for the actual memory accesses.
  class Reference {
   public:
    explicit Reference(Tagged_t* address) : address_(address) {}
    Reference(const Reference&) V8_NOEXCEPT = default;

    Reference& operator=(const Reference& other) V8_NOEXCEPT {
      AsAtomicTagged::Relaxed_Store(
          address_, AsAtomicTagged::Relaxed_Load(other.address_));
      return *this;
    }
    Reference& operator=(Tagged_t value) {
      AsAtomicTagged::Relaxed_Store(address_, value);
      return *this;
    }

    // Values of type AtomicSlot::reference must be implicitly convertible
    // to AtomicSlot::value_type.
    operator Tagged_t() const { return AsAtomicTagged::Relaxed_Load(address_); }

    void swap(Reference& other) {
      Tagged_t tmp = value();
      AsAtomicTagged::Relaxed_Store(address_, other.value());
      AsAtomicTagged::Relaxed_Store(other.address_, tmp);
    }

    bool operator<(const Reference& other) const {
      return value() < other.value();
    }

    bool operator==(const Reference& other) const {
      return value() == other.value();
    }

   private:
    Tagged_t value() const { return AsAtomicTagged::Relaxed_Load(address_); }

    Tagged_t* address_;
  };

  // The rest of this class follows C++'s "RandomAccessIterator" requirements.
  // Most of the heavy lifting is inherited from SlotBase.
  using difference_type = int;
  using value_type = Tagged_t;
  using reference = Reference;
  using pointer = void*;  // Must be present, but should not be used.
  using iterator_category = std::random_access_iterator_tag;

  AtomicSlot() : SlotBase(kNullAddress) {}
  explicit AtomicSlot(Address address) : SlotBase(address) {}
  explicit AtomicSlot(ObjectSlot slot) : SlotBase(slot.address()) {}
  explicit AtomicSlot(MaybeObjectSlot slot) : SlotBase(slot.address()) {}

  Reference operator*() const {
    return Reference(reinterpret_cast<Tagged_t*>(address()));
  }
  Reference operator[](difference_type i) const {
    return Reference(reinterpret_cast<Tagged_t*>(address() + i * kTaggedSize));
  }

  friend void swap(Reference lhs, Reference rhs) { lhs.swap(rhs); }

  friend difference_type operator-(AtomicSlot a, AtomicSlot b) {
    return static_cast<int>(a.address() - b.address()) / kTaggedSize;
  }
};

// A slot that should be accessed using (relaxed) atomic reads/writes, and that
// is only guaranteed to be four-byte-aligned (i.e. an element slot in a
// SharedArrayBuffer).
// Note that the JavaScript memory model allows for racy reads and writes to a
// SharedArrayBuffer's backing store. Using relaxed atomics is not strictly
// required for JavaScript, but will avoid undefined behaviour in C++.
template <typename T>
class UnalignedAtomicSlot : public SlotBase<UnalignedAtomicSlot<T>, T, 1> {
 public:
  // This class is a stand-in for "T&" that uses custom read/write operations
  // for the actual memory accesses.
  class Reference {
   public:
    explicit Reference(Address address) : address_(address) {}
    Reference(const Reference&) V8_NOEXCEPT = default;

    Reference& operator=(const Reference& other) V8_NOEXCEPT {
      return *this = other.value();
    }

    Reference& operator=(T value) {
      if (IsAligned(reinterpret_cast<uintptr_t>(address_),
                    alignof(std::atomic<T>))) {
        // Use a single relaxed atomic store.
        STATIC_ASSERT(sizeof(std::atomic<T>) == sizeof(T));
        reinterpret_cast<std::atomic<T>*>(address_)->store(
            value, std::memory_order_relaxed);
        return *this;
      }

      // Some static CHECKs (are optimized out if succeeding) to ensure that
      // {data_ptr} is at least four byte aligned, and {std::atomic<uint32_t>}
      // has size and alignment of four bytes, such that we can cast the
      // {data_ptr} to it.
      CHECK_LE(kInt32Size, alignof(T));
      CHECK_EQ(kInt32Size, alignof(std::atomic<uint32_t>));
      CHECK_EQ(kInt32Size, sizeof(std::atomic<uint32_t>));
      // And dynamically check that we indeed have at least four byte alignment.
      DCHECK(IsAligned(reinterpret_cast<uintptr_t>(address_), kInt32Size));
      // Store as multiple 32-bit words. Make {kNumWords} >= 1 to avoid compiler
      // warnings for the empty array or memcpy to an empty object.
      constexpr size_t kNumWords = std::max(size_t{1}, sizeof(T) / kInt32Size);
      uint32_t words[kNumWords];
      CHECK_EQ(sizeof(words), sizeof(value));
      memcpy(words, &value, sizeof(value));
      for (size_t word = 0; word < kNumWords; ++word) {
        STATIC_ASSERT(sizeof(std::atomic<uint32_t>) == sizeof(uint32_t));
        reinterpret_cast<std::atomic<uint32_t>*>(address_)[word].store(
            words[word], std::memory_order_relaxed);
      }
      return *this;
    }

    // Values of type UnalignedSlot::reference must be implicitly convertible
    // to UnalignedSlot::value_type.
    operator T() const { return value(); }

    void swap(Reference& other) {
      T tmp = value();
      *this = other;
      other = tmp;
    }

    bool operator<(const Reference& other) const {
      return value() < other.value();
    }

    bool operator==(const Reference& other) const {
      return value() == other.value();
    }

   private:
    T value() const {
      if (IsAligned(reinterpret_cast<uintptr_t>(address_),
                    alignof(std::atomic<T>))) {
        // Use a single relaxed atomic load.
        STATIC_ASSERT(sizeof(std::atomic<T>) == sizeof(T));
        // Note: acquire semantics are not needed here, but clang seems to merge
        // this atomic load with the non-atomic load above if we use relaxed
        // semantics. This will result in TSan failures.
        return reinterpret_cast<std::atomic<T>*>(address_)->load(
            std::memory_order_acquire);
      }

      // Some static CHECKs (are optimized out if succeeding) to ensure that
      // {data_ptr} is at least four byte aligned, and {std::atomic<uint32_t>}
      // has size and alignment of four bytes, such that we can cast the
      // {data_ptr} to it.
      CHECK_LE(kInt32Size, alignof(T));
      CHECK_EQ(kInt32Size, alignof(std::atomic<uint32_t>));
      CHECK_EQ(kInt32Size, sizeof(std::atomic<uint32_t>));
      // And dynamically check that we indeed have at least four byte alignment.
      DCHECK(IsAligned(reinterpret_cast<uintptr_t>(address_), kInt32Size));
      // Load in multiple 32-bit words. Make {kNumWords} >= 1 to avoid compiler
      // warnings for the empty array or memcpy to an empty object.
      constexpr size_t kNumWords = std::max(size_t{1}, sizeof(T) / kInt32Size);
      uint32_t words[kNumWords];
      for (size_t word = 0; word < kNumWords; ++word) {
        STATIC_ASSERT(sizeof(std::atomic<uint32_t>) == sizeof(uint32_t));
        words[word] =
            reinterpret_cast<std::atomic<uint32_t>*>(address_)[word].load(
                std::memory_order_relaxed);
      }
      T result;
      CHECK_EQ(sizeof(words), sizeof(result));
      memcpy(&result, words, sizeof(result));
      return result;
    }

    Address address_;
  };

  // The rest of this class follows C++'s "RandomAccessIterator" requirements.
  // Most of the heavy lifting is inherited from SlotBase.
  using difference_type = int;
  using value_type = T;
  using reference = Reference;
  using pointer = T*;
  using iterator_category = std::random_access_iterator_tag;

  UnalignedAtomicSlot()
      : SlotBase<UnalignedAtomicSlot<T>, T, 1>(kNullAddress) {}
  explicit UnalignedAtomicSlot(Address address)
      : SlotBase<UnalignedAtomicSlot<T>, T, 1>(address) {}
  explicit UnalignedAtomicSlot(T* address)
      : SlotBase<UnalignedAtomicSlot<T>, T, 1>(
            reinterpret_cast<Address>(address)) {}

  Reference operator*() const { return Reference(this->address()); }
  Reference operator[](difference_type i) const {
    return Reference(this->address() + i * sizeof(T));
  }

  friend void swap(Reference lhs, Reference rhs) { lhs.swap(rhs); }

  friend difference_type operator-(const UnalignedAtomicSlot a,
                                   const UnalignedAtomicSlot b) {
    return static_cast<difference_type>((a.address() - b.address()) /
                                        sizeof(T));
  }
};

}  // namespace internal
}  // namespace v8

#endif  // V8_OBJECTS_SLOTS_ATOMIC_INL_H_
