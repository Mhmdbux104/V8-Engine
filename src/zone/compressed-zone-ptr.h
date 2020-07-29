// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_ZONE_COMPRESSED_ZONE_PTR_H_
#define V8_ZONE_COMPRESSED_ZONE_PTR_H_

#include <type_traits>

#include "src/base/logging.h"
#include "src/common/globals.h"
#include "src/zone/zone-compression.h"

namespace v8 {
namespace internal {

//
// Compressed pointer to T using aligned-base-relative addressing compression.
//
// Note that the CompressedZonePtr<T> is implicitly convertible to T* and back.
// Such an approach provides the benefit of almost seamless migration of a code
// using full pointers to compressed pointers.
// However, it also has disadvantages. Sometimes, when using conditional
// operators the C++ compiler decides to create a temporary compressed pointer
// which is then decompressed to a T*. Since decompression logic restores
// the compressed base value using address of the pointer object itself the
// resulting T* value becomes corrupted. This leads to immediate segfault
// Such cases have to be solved by static casting of one of the conditional
// operator results either to T* or to CompressedZonePtr<T>.
//
// Since zone pointer compression may or may not be enabled, the
// NodeTypeTraits::Ptr type is defined is not supposed to The compressed
// pointers are suppo
template <typename T>
class CompressedZonePtr {
 public:
  CompressedZonePtr() = default;
  CompressedZonePtr(std::nullptr_t)  // NOLINT(runtime/explicit)
      : CompressedZonePtr() {}
  CompressedZonePtr(T* value) {  // NOLINT(runtime/explicit)
    compressed_value_ = ZoneCompression::Compress(value);
    // It would be nice to check here that the result of decompression is the
    // same as given value, but this check will fail for a valid case of
    // creating a temporary CompressedZonePtr object which will be shortly
    // used for creating CompressedZonePtr in a proper zone memory via the
    // move constructor.
  }
  // Move- and copy-constructors are necessary to make compressed pointers work
  // with containers without decompressing/compressing cycles.
  CompressedZonePtr(const CompressedZonePtr& other) V8_NOEXCEPT = default;
  CompressedZonePtr(CompressedZonePtr&&) V8_NOEXCEPT = default;

  CompressedZonePtr& operator=(const CompressedZonePtr& other)
      V8_NOEXCEPT = default;
  CompressedZonePtr& operator=(CompressedZonePtr&& other) V8_NOEXCEPT = default;

  CompressedZonePtr& operator=(T* value) {
    compressed_value_ = ZoneCompression::Compress(value);
    DCHECK_EQ(value, static_cast<T*>(*this));
    return *this;
  }

  bool operator==(std::nullptr_t) const { return compressed_value_ == 0; }
  bool operator!=(std::nullptr_t) const { return compressed_value_ != 0; }

  // The equality comparisons assume that both operands point to objects
  // allocated by the same allocator supporting pointer compression, therefore
  // it's enough to compare compare compressed values.
  bool operator==(const CompressedZonePtr& other) const {
    return compressed_value_ == other.compressed_value_;
  }
  bool operator!=(const CompressedZonePtr& other) const {
    return !(*this == other);
  }
  bool operator==(T* other) const {
    return compressed_value_ == ZoneCompression::Compress(other);
  }
  bool operator!=(T* other) const { return !(*this == other); }

  T& operator*() const { return *Decompress(); }
  T* operator->() const { return Decompress(); }

  operator T*() const { return Decompress(); }
  operator bool() const { return compressed_value_ != 0; }

 private:
  T* Decompress() const {
    return reinterpret_cast<T*>(
        ZoneCompression::Decompress(this, compressed_value_));
  }

  uint32_t compressed_value_ = 0;
};

// This requirement is necessary for being able to use memcopy in containers
// of zone pointers.
static_assert(std::is_trivially_copyable<CompressedZonePtr<int>>::value,
              "CompressedZonePtr must be trivially copyable");

}  // namespace internal
}  // namespace v8

#endif  // V8_ZONE_COMPRESSED_ZONE_PTR_H_
