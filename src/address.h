// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_ADDRESS_H_
#define V8_ADDRESS_H_

#include <cstdint>
#include <functional>
#include <type_traits>

#include "src/base/functional.h"
#include "src/base/macros.h"

namespace v8 {
namespace internal {

class Address {
 public:
  constexpr Address() = default;
  Address(const Address&) = default;

  template <typename T>
  explicit Address(T* ptr) : addr_(reinterpret_cast<intptr_t>(ptr)) {}

  Address(std::nullptr_t) : addr_(0) {}  // NOLINT(runtime/explicit)

  template <typename T>
  Address& operator=(T* ptr) {
    addr_ = reinterpret_cast<intptr_t>(ptr);
    return *this;
  }

  Address& operator=(std::nullptr_t) {
    addr_ = 0;
    return *this;
  }

  template <typename T>
  T* as_ptr() const {
    static_assert(!std::is_function<T>::value,
                  "use as_func_ptr for function pointers");
    return reinterpret_cast<T*>(addr_);
  }

  template <typename T>
  T* as_func_ptr() const {
    static_assert(std::is_function<T>::value, "T is not a function");
    return reinterpret_cast<T*>(addr_);
  }

  uintptr_t as_uintptr() const { return addr_; }
  intptr_t as_intptr() const { return addr_; }

#define DECL_ADDRESS_CMP(operator, op)                 \
  template <typename T>                                \
  constexpr bool operator(const T* ptr) const {        \
    return addr_ op reinterpret_cast<intptr_t>(ptr);   \
  }                                                    \
  constexpr bool operator(const Address other) const { \
    return addr_ op other.addr_;                       \
  }

  DECL_ADDRESS_CMP(operator==, ==)
  DECL_ADDRESS_CMP(operator!=, !=)
  DECL_ADDRESS_CMP(operator<, <)
  DECL_ADDRESS_CMP(operator<=, <=)
  DECL_ADDRESS_CMP(operator>, >)
  DECL_ADDRESS_CMP(operator>=, >=)
#undef DECL_ADDRESS_CMP

  constexpr bool operator==(std::nullptr_t) const { return addr_ == 0; }
  constexpr bool operator!=(std::nullptr_t) const { return addr_ != 0; }
  // constexpr operator bool() const { return addr_ != 0; }
  constexpr ptrdiff_t operator-(Address other) const {
    return ptrdiff_t{addr_} - ptrdiff_t{other.addr_};
  }
  constexpr Address operator+(ptrdiff_t offset) const {
    return Address::from_intptr(addr_ + offset);
  }
  constexpr Address operator-(ptrdiff_t offset) const {
    return Address::from_intptr(addr_ - offset);
  }
  Address& operator+=(ptrdiff_t offset) {
    addr_ += offset;
    return *this;
  }
  Address& operator-=(ptrdiff_t offset) {
    addr_ -= offset;
    return *this;
  }

  constexpr bool is_aligned(intptr_t alignment) const {
    // Check for power of two.
    DCHECK(alignment > 0 && (alignment & (alignment - 1)) == 0);
    return (addr_ & (alignment - 1)) == 0;
  }

  WARN_UNUSED_RESULT constexpr Address align_to(intptr_t alignment) const {
    // Check for power of two.
    DCHECK(alignment > 0 && (alignment & (alignment - 1)) == 0);
    return Address(addr_ & ~(alignment - 1));
  }

  static constexpr Address from_intptr(intptr_t addr) { return Address(addr); }

 private:
  intptr_t addr_ = 0;

  constexpr explicit Address(intptr_t addr) : addr_(addr) {}
};

inline std::ostream& operator<<(std::ostream& out, Address addr) {
  return out << addr.as_ptr<void>();
}

size_t hash_value(Address addr) { return base::hash_value(addr.as_intptr()); }

}  // namespace internal
}  // namespace v8

template <>
struct std::hash<v8::internal::Address> {
  size_t operator()(v8::internal::Address addr) const {
    return std::hash<intptr_t>{}(addr.as_intptr());
  }
};

#endif  // V8_ADDRESS_H_
