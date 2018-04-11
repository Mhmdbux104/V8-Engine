// Copyright 2011 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_V8MEMORY_H_
#define V8_V8MEMORY_H_

#include <cstdint>

#include "src/globals.h"

namespace v8 {
namespace internal {

// Memory provides an interface to 'raw' memory. It encapsulates the casts
// that typically are needed when incompatible pointer types are used.
// TODO(clemensh): Remove this, use Address directly.
class Memory {
 public:
  static uint8_t& uint8_at(byte* addr) { return uint8_at(Address(addr)); }
  static uint8_t& uint8_at(Address addr) { return *addr.as_ptr<uint8_t>(); }

  static uint16_t& uint16_at(byte* addr) { return uint16_at(Address(addr)); }
  static uint16_t& uint16_at(Address addr) { return *addr.as_ptr<uint16_t>(); }

  static uint32_t& uint32_at(byte* addr) { return uint32_at(Address(addr)); }
  static uint32_t& uint32_at(Address addr) { return *addr.as_ptr<uint32_t>(); }

  static int32_t& int32_at(byte* addr) { return int32_at(Address(addr)); }
  static int32_t& int32_at(Address addr) { return *addr.as_ptr<int32_t>(); }

  static uint64_t& uint64_at(byte* addr) { return uint64_at(Address(addr)); }
  static uint64_t& uint64_at(Address addr) { return *addr.as_ptr<uint64_t>(); }

  static int& int_at(byte* addr) { return int_at(Address(addr)); }
  static int& int_at(Address addr) { return *addr.as_ptr<int>(); }

  static unsigned& unsigned_at(byte* addr) {
    return unsigned_at(Address(addr));
  }
  static unsigned& unsigned_at(Address addr) {
    return *addr.as_ptr<unsigned>();
  }

  static intptr_t& intptr_at(byte* addr) { return intptr_at(Address(addr)); }
  static intptr_t& intptr_at(Address addr) { return *addr.as_ptr<intptr_t>(); }

  static uintptr_t& uintptr_at(byte* addr) { return uintptr_at(Address(addr)); }
  static uintptr_t& uintptr_at(Address addr) {
    return *addr.as_ptr<uintptr_t>();
  }

  static double& double_at(byte* addr) { return double_at(Address(addr)); }
  static double& double_at(Address addr) { return *addr.as_ptr<double>(); }

  static Address& Address_at(byte* addr) { return Address_at(Address(addr)); }
  static Address& Address_at(Address addr) { return *addr.as_ptr<Address>(); }

  static Object*& Object_at(byte* addr) { return Object_at(Address(addr)); }
  static Object*& Object_at(Address addr) { return *addr.as_ptr<Object*>(); }

  static Handle<Object>& Object_Handle_at(byte* addr) {
    return Object_Handle_at(Address(addr));
  }
  static Handle<Object>& Object_Handle_at(Address addr) {
    return *addr.as_ptr<Handle<Object>>();
  }

  static bool IsAddressInRange(Address base, Address address, uint32_t size) {
    uintptr_t numeric_base = base.as_uintptr();
    uintptr_t numeric_address = address.as_uintptr();
    return numeric_base <= numeric_address &&
           numeric_address - numeric_base < size;
  }
};

}  // namespace internal
}  // namespace v8

#endif  // V8_V8MEMORY_H_
