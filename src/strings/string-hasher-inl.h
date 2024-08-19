// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_STRINGS_STRING_HASHER_INL_H_
#define V8_STRINGS_STRING_HASHER_INL_H_

#include "src/strings/string-hasher.h"

#ifdef __SSE2__
#include <emmintrin.h>
#elif defined(__ARM_NEON__)
#include <arm_neon.h>
#endif

// Comment inserted to prevent header reordering.
#include <type_traits>

#include "src/objects/name-inl.h"
#include "src/objects/string-inl.h"
#include "src/strings/char-predicates-inl.h"
#include "src/utils/utils-inl.h"
#include "third_party/rapidhash-v8/rapidhash.h"

namespace v8 {
namespace internal {

// static
uint64_t ConvertTo8BitHashReader::Read64(const uint8_t* ptr) {
  const uint16_t* p = reinterpret_cast<const uint16_t*>(ptr);
  DCHECK_LE(p[0], 0xff);
  DCHECK_LE(p[1], 0xff);
  DCHECK_LE(p[2], 0xff);
  DCHECK_LE(p[3], 0xff);
  DCHECK_LE(p[4], 0xff);
  DCHECK_LE(p[5], 0xff);
  DCHECK_LE(p[6], 0xff);
  DCHECK_LE(p[7], 0xff);
#ifdef __SSE2__
  __m128i x = _mm_loadu_si128(reinterpret_cast<const __m128i*>(p));
  return _mm_cvtsi128_si64(_mm_packus_epi16(x, x));
#elif defined(__ARM_NEON__)
  int16x8_t x;
  memcpy(&x, p, sizeof(x));
  return vget_lane_u64(vreinterpret_u64_u8(vmovn_u16(x)), 0);
#else
  return (uint64_t{p[0]}) | (uint64_t{p[1]} << 8) | (uint64_t{p[2]} << 16) |
         (uint64_t{p[3]} << 24) | (uint64_t{p[4]} << 32) |
         (uint64_t{p[5]} << 40) | (uint64_t{p[6]} << 48) |
         (uint64_t{p[7]} << 56);
#endif
}

// static
uint64_t ConvertTo8BitHashReader::Read32(const uint8_t* ptr) {
  const uint16_t* p = reinterpret_cast<const uint16_t*>(ptr);
  DCHECK_LE(p[0], 0xff);
  DCHECK_LE(p[1], 0xff);
  DCHECK_LE(p[2], 0xff);
  DCHECK_LE(p[3], 0xff);
#ifdef __SSE2__
  __m128i x = _mm_loadu_si64(reinterpret_cast<const __m128i*>(p));
  return _mm_cvtsi128_si64(_mm_packus_epi16(x, x));
#elif defined(__ARM_NEON__)
  int8x8_t x;
  memcpy(&x, p, sizeof(x));
  int16x8_t x_wide = vcombine_u64(x, x);
  return vget_lane_u32(vreinterpret_u32_u8(vmovn_u16(x_wide)), 0);
#else
  return (uint64_t{p[0]}) | (uint64_t{p[1]} << 8) | (uint64_t{p[2]} << 16) |
         (uint64_t{p[3]} << 24);
#endif
}
// static
uint64_t ConvertTo8BitHashReader::ReadSmall(const uint8_t* ptr, size_t k) {
  const uint16_t* p = reinterpret_cast<const uint16_t*>(ptr);
  DCHECK_LE(p[0], 0xff);
  DCHECK_LE(p[k >> 1], 0xff);
  DCHECK_LE(p[k - 1], 0xff);
  return (uint64_t{p[0]} << 56) | (uint64_t{p[k >> 1]} << 32) | p[k - 1];
}

V8_INLINE static bool IsOnly8Bit(const uint16_t* chars, unsigned len) {
  for (unsigned i = 0; i < len; ++i) {
    if (chars[i] > 255) {
      return false;
    }
  }
  return true;
}

void RunningStringHasher::AddCharacter(uint16_t c) {
  running_hash_ += c;
  running_hash_ += (running_hash_ << 10);
  running_hash_ ^= (running_hash_ >> 6);
}

uint32_t RunningStringHasher::Finalize() {
  running_hash_ += (running_hash_ << 3);
  running_hash_ ^= (running_hash_ >> 11);
  running_hash_ += (running_hash_ << 15);
  return running_hash_;
}

// static
template <typename T>
uint32_t StringHasher::ConvertRawHashToUsableHash(T raw_hash) {
  // Limit to the supported bits.
  const int32_t hash = static_cast<int32_t>(raw_hash & String::HashBits::kMax);
  // Ensure that the hash is kZeroHash, if the computed value is 0. The sign bit
  // will only be one if the value is 0 as the hash doesn't support the full
  // in32t range.
  const int32_t mask = (hash - 1) >> 31;
  return static_cast<uint32_t>(hash | (kZeroHash & mask));
}

uint32_t StringHasher::GetTrivialHash(int length) {
  DCHECK_GT(length, String::kMaxHashCalcLength);
  // The hash of a large string is simply computed from the length.
  // Ensure that the max length is small enough to be encoded without losing
  // information.
  static_assert(String::kMaxLength <= String::HashBits::kMax);
  uint32_t hash = static_cast<uint32_t>(length);
  return String::CreateHashFieldValue(hash, String::HashFieldType::kHash);
}

template <typename char_t>
uint32_t StringHasher::HashSequentialString(const char_t* chars_raw, int length,
                                            uint64_t seed) {
  static_assert(std::is_integral<char_t>::value);
  static_assert(sizeof(char_t) <= 2);
  using uchar = typename std::make_unsigned<char_t>::type;
  const uchar* chars = reinterpret_cast<const uchar*>(chars_raw);
  DCHECK_LE(0, length);
  DCHECK_IMPLIES(0 < length, chars != nullptr);
  if (length >= 1) {
    if (IsDecimalDigit(chars[0]) && (length == 1 || chars[0] != '0')) {
      if (length <= String::kMaxArrayIndexSize) {
        // Possible array index; try to compute the array index hash.
        uint32_t index = chars[0] - '0';
        int i = 1;
        do {
          if (i == length) {
            return MakeArrayIndexHash(index, length);
          }
        } while (TryAddArrayIndexChar(&index, chars[i++]));
      }
      // The following block wouldn't do anything on 32-bit platforms,
      // because kMaxArrayIndexSize == kMaxIntegerIndexSize there, and
      // if we wanted to compile it everywhere, then {index_big} would
      // have to be a {size_t}, which the Mac compiler doesn't like to
      // implicitly cast to uint64_t for the {TryAddIndexChar} call.
#if V8_HOST_ARCH_64_BIT
      // No "else" here: if the block above was entered and fell through,
      // we'll have to take this branch.
      if (length <= String::kMaxIntegerIndexSize) {
        // Not an array index, but it could still be an integer index.
        // Perform a regular hash computation, and additionally check
        // if there are non-digit characters.
        String::HashFieldType type = String::HashFieldType::kIntegerIndex;
        RunningStringHasher running_hash(static_cast<uint32_t>(seed));
        uint64_t index_big = 0;
        const uchar* end = &chars[length];
        while (chars != end) {
          if (type == String::HashFieldType::kIntegerIndex &&
              !TryAddIntegerIndexChar(&index_big, *chars)) {
            type = String::HashFieldType::kHash;
          }
          running_hash.AddCharacter(*chars++);
        }
        uint32_t hash = String::CreateHashFieldValue(
            ConvertRawHashToUsableHash(running_hash.Finalize()), type);
        if (Name::ContainsCachedArrayIndex(hash)) {
          // The hash accidentally looks like a cached index. Fix that by
          // setting a bit that looks like a longer-than-cacheable string
          // length.
          hash |= (String::kMaxCachedArrayIndexLength + 1)
                  << String::ArrayIndexLengthBits::kShift;
        }
        DCHECK(!Name::ContainsCachedArrayIndex(hash));
        return hash;
      }
#endif
    }
    // No "else" here: if the first character was a decimal digit, we might
    // still have to take this branch.
    if (length > String::kMaxHashCalcLength) {
      return GetTrivialHash(length);
    }
  }

  uint64_t raw_hash;
  if constexpr (sizeof(char_t) == 1) {
    raw_hash = rapidhash(reinterpret_cast<const uint8_t*>(chars), length, seed);
  } else {
    // For 2-byte strings we need to preserve the same hash for strings in just
    // the latin-1 range.
    bool is_only_8_bit = IsOnly8Bit(chars, length);
    if (is_only_8_bit) {
      raw_hash =
          rapidhash(reinterpret_cast<const uint8_t*>(chars), 2 * length, seed);
      // raw_hash = rapidhash<ConvertTo8BitHashReader>(
      //     reinterpret_cast<const uint8_t*>(chars), length, seed);
      raw_hash ^= is_only_8_bit;
    } else {
      raw_hash =
          rapidhash(reinterpret_cast<const uint8_t*>(chars), 2 * length, seed);
    }
  }
  return String::CreateHashFieldValue(ConvertRawHashToUsableHash(raw_hash),
                                      String::HashFieldType::kHash);
}

std::size_t SeededStringHasher::operator()(const char* name) const {
  return StringHasher::HashSequentialString(
      name, static_cast<int>(strlen(name)), hashseed_);
}

}  // namespace internal
}  // namespace v8

#endif  // V8_STRINGS_STRING_HASHER_INL_H_
