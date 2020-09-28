// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/regexp/experimental/char-equivalence.h"

namespace v8 {
namespace internal {

namespace {

CharacterRange Intersection(CharacterRange r1, CharacterRange r2) {
  uc32 min = std::max(r1.from(), r2.from());
  uc32 max = std::min(r1.to(), r2.to());
  return CharacterRange::Range(min, max);
}

CharacterRange LowerDifference(CharacterRange r1, CharacterRange r2) {
  DCHECK(Intersection(r1, r2).is_valid());

  uc32 min = std::min(r1.from(), r2.from());
  uc32 end = std::max(r1.from(), r2.from());
  if (end == 0) return CharacterRange::Range(1, 0);  // Emtpy.
  return CharacterRange::Range(min, end - 1);
}

CharacterRange UpperDifference(CharacterRange r1, CharacterRange r2) {
  DCHECK(Intersection(r1, r2).is_valid());

  uc32 min = std::min(r1.to(), r2.to()) + 1;
  uc32 max = std::max(r1.to(), r2.to());
  return CharacterRange::Range(min, max);
}

}  // namespace

bool operator<(CharacterRange r1, CharacterRange r2) {
  if (!r2.is_valid()) return false;
  if (!r1.is_valid()) return r2.is_valid();
  return r1.to() < r2.from();
}

void CharacterEquivalence::AddDistinguishedRange(CharacterRange r) {
  std::multiset<CharacterRange>::iterator begin, end;
  std::tie(begin, end) = distinguished_ranges_.equal_range(r);

  for (auto it = begin; it != end;) {
    CharacterRange existing = *it;
    it = distinguished_ranges_.erase(it);

    CharacterRange lower = LowerDifference(r, existing);
    if (lower.is_valid())
      it = std::next(distinguished_ranges_.insert(it, lower));

    CharacterRange mid = Intersection(r, existing);
    if (mid.is_valid()) it = std::next(distinguished_ranges_.insert(it, mid));

    r = UpperDifference(r, existing);
  }

  if (r.is_valid()) distinguished_ranges_.insert(r);
}

std::vector<uint8_t> CharacterEquivalence::TabulateBytes() {
  std::vector<uint8_t> table(256, 0);

  unsigned int class_num = 0;
  for (CharacterRange r : distinguished_ranges_) {
    if (r.from() > std::numeric_limits<uint8_t>::max()) {
      break;
    }
    ++class_num;
  }

  // An "invalid" class is only possible if not every byte is its own
  // singleton range.
  auto invalid_class = [&]() {
    DCHECK_LT(class_num, std::numeric_limits<uint8_t>::max());
    return static_cast<uint8_t>(class_num) + 1;
  };

  uint8_t current_class = 0;
  unsigned int current_byte = 0;
  for (CharacterRange r : distinguished_ranges_) {
    if (r.from() > std::numeric_limits<uint8_t>::max()) {
      break;
    }

    DCHECK_LT(current_class, class_num);

    for (; current_byte != r.from(); ++current_byte) {
      DCHECK_LT(class_num, std::numeric_limits<uint8_t>::max());
      table[current_byte] = invalid_class();
    }

    unsigned int r_max = std::min((uc32)255, r.to());
    for (; current_byte <= r_max; ++current_byte) {
      table[current_byte] = current_class;
    }

    // Might overflow on the last iteration, but then it doesn't matter
    // anymore.
    ++current_class;
  }

  for (; current_byte != 256; ++current_byte) {
    table[current_byte] = invalid_class();
  }

  return table;
}

}  // namespace internal
}  // namespace v8
