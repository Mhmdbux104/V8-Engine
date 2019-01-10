// Copyright 2014 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// This also contains public domain code from MurmurHash. From the
// MurmurHash header:
//
// MurmurHash3 was written by Austin Appleby, and is placed in the public
// domain. The author hereby disclaims copyright to this source code.

#include "src/base/functional.h"

#include <limits>

#if V8_HOST_ARCH_ARM64

#include "src/cpu-features.h"
// arm_acle.h is in usr/lib/gcc/arm-linux-gnueabihf/6/include/arm_acle.h
// TODO(Sirish Pande): Current build system does not get to that header.
// So, instead of using builtin intrinsics: v = __crc32w(hash, v);
// I am using inline-asm.
#endif

#include "src/base/bits.h"

namespace v8 {
namespace base {

namespace {

#if V8_HOST_ARCH_ARM64
template <typename T>
__attribute__((target("crc"))) size_t crc32_hash_32_32(T v) {
  __asm("crc32w %w[v],wzr,%w[v]" : [v] "+r"(v) :);
  return static_cast<size_t>(v);
}

template <typename T>
__attribute__((target("crc"))) size_t crc32_hash_64_32(T v) {
  __asm("crc32x %w[v],wzr,%w[v]" : [v] "+r"(v) :);
  return static_cast<size_t>(v);
}

template <typename T>
__attribute__((target("crc"))) size_t crc32_hash_64_64(T v) {
  uint64_t upper32 = 0;
  __asm(
      "lsr      %x[upper32], %x[v],#32       \n\t"
      "crc32w   %w[v],wzr,%w[v]              \n\t"
      "crc32w   %w[upper32],wzr,%w[upper32]  \n\t"
      "bfi      %x[v],%x[upper32],#32,#32    \n\t"
      : [upper32] "+r"(upper32), [v] "+r"(v)
      :);
  return static_cast<size_t>(v);
}
#endif

// Thomas Wang, Integer Hash Functions.
// https://gist.github.com/badboy/6267743
template <typename T>
V8_INLINE size_t hash_value_unsigned(T v) {
  switch (sizeof(T)) {
    case 4: {
#if V8_HOST_ARCH_ARM64
      if (v8::internal::CpuFeatures::IsSupported(v8::internal::CRC32)) {
        return static_cast<size_t>(crc32_hash_32_32(v));
      } else {
        // "32 bit Mix Functions"
        v = ~v + (v << 15);  // v = (v << 15) - v - 1;
        v = v ^ (v >> 12);
        v = v + (v << 2);
        v = v ^ (v >> 4);
        v = v * 2057;  // v = (v + (v << 3)) + (v << 11);
        v = v ^ (v >> 16);
      }
#else
      // "32 bit Mix Functions"
      v = ~v + (v << 15);  // v = (v << 15) - v - 1;
      v = v ^ (v >> 12);
      v = v + (v << 2);
      v = v ^ (v >> 4);
      v = v * 2057;  // v = (v + (v << 3)) + (v << 11);
      v = v ^ (v >> 16);
#endif
      return static_cast<size_t>(v);
    }
    case 8: {
      switch (sizeof(size_t)) {
        case 4: {
#if V8_HOST_ARCH_ARM64
          if (v8::internal::CpuFeatures::IsSupported(v8::internal::CRC32)) {
            v = crc32_hash_64_32(v);
          } else {
            // "64 bit to 32 bit Hash Functions"
            v = ~v + (v << 18);  // v = (v << 18) - v - 1;
            v = v ^ (v >> 31);
            v = v * 21;  // v = (v + (v << 2)) + (v << 4);
            v = v ^ (v >> 11);
            v = v + (v << 6);
            v = v ^ (v >> 22);
          }
#else
          // "64 bit to 32 bit Hash Functions"
          v = ~v + (v << 18);  // v = (v << 18) - v - 1;
          v = v ^ (v >> 31);
          v = v * 21;  // v = (v + (v << 2)) + (v << 4);
          v = v ^ (v >> 11);
          v = v + (v << 6);
          v = v ^ (v >> 22);
#endif
          return static_cast<size_t>(v);
        }
        case 8: {
#if V8_HOST_ARCH_ARM64
          if (v8::internal::CpuFeatures::IsSupported(v8::internal::CRC32)) {
            v = crc32_hash_64_64(v);
          } else {
            // "64 bit Mix Functions"
            v = ~v + (v << 21);  // v = (v << 21) - v - 1;
            v = v ^ (v >> 24);
            v = (v + (v << 3)) + (v << 8);  // v * 265
            v = v ^ (v >> 14);
            v = (v + (v << 2)) + (v << 4);  // v * 21
            v = v ^ (v >> 28);
            v = v + (v << 31);
          }
#else
          // "64 bit Mix Functions"
          v = ~v + (v << 21);  // v = (v << 21) - v - 1;
          v = v ^ (v >> 24);
          v = (v + (v << 3)) + (v << 8);  // v * 265
          v = v ^ (v >> 14);
          v = (v + (v << 2)) + (v << 4);  // v * 21
          v = v ^ (v >> 28);
          v = v + (v << 31);
#endif
          return static_cast<size_t>(v);
        }
      }
    }
  }
  UNREACHABLE();
}

}  // namespace


// This code was taken from MurmurHash.
size_t hash_combine(size_t seed, size_t value) {
#if V8_HOST_ARCH_32_BIT
  const uint32_t c1 = 0xCC9E2D51;
  const uint32_t c2 = 0x1B873593;

  value *= c1;
  value = bits::RotateRight32(value, 15);
  value *= c2;

  seed ^= value;
  seed = bits::RotateRight32(seed, 13);
  seed = seed * 5 + 0xE6546B64;
#else
  const uint64_t m = uint64_t{0xC6A4A7935BD1E995};
  const uint32_t r = 47;

  value *= m;
  value ^= value >> r;
  value *= m;

  seed ^= value;
  seed *= m;
#endif  // V8_HOST_ARCH_32_BIT
  return seed;
}


size_t hash_value(unsigned int v) { return hash_value_unsigned(v); }


size_t hash_value(unsigned long v) {  // NOLINT(runtime/int)
  return hash_value_unsigned(v);
}


size_t hash_value(unsigned long long v) {  // NOLINT(runtime/int)
  return hash_value_unsigned(v);
}

}  // namespace base
}  // namespace v8
