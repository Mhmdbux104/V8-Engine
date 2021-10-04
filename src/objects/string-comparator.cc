// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/string-comparator.h"

#include "src/objects/string-inl.h"
#include "src/objects/string-iterator.h"

namespace v8 {
namespace internal {

namespace {

bool SegmentEquals(const StringIterator::Segment& a,
                   const StringIterator::Segment& b, int to_check) {
  DCHECK_GE(a.length, to_check);
  DCHECK_GE(b.length, to_check);

  if (a.is_one_byte) {
    if (b.is_one_byte) {
      if (!CompareCharsEqual(a.buffer8, b.buffer8, to_check)) return false;
    } else {
      if (!CompareCharsEqual(a.buffer8, b.buffer16, to_check)) return false;
    }
  } else {
    if (b.is_one_byte) {
      if (!CompareCharsEqual(a.buffer16, b.buffer8, to_check)) return false;
    } else {
      if (!CompareCharsEqual(a.buffer16, b.buffer16, to_check)) return false;
    }
  }
  return true;
}

}  // namespace

// static
bool StringComparator::Equals(
    String string_1, String string_2,
    const SharedStringAccessGuardIfNeeded& access_guard) {
  int length = string_1.length();
  if (string_2.length() != length) return false;

  StringIterator it1(string_1, access_guard);
  StringIterator it2(string_2, access_guard);
  StringIterator::Segment seg1 = it1.NextSegment();
  StringIterator::Segment seg2 = it2.NextSegment();

  while (true) {
    int to_check = std::min(seg1.length, seg2.length);
    DCHECK(to_check > 0 && to_check <= length);

    if (!SegmentEquals(seg1, seg2, to_check)) return false;

    length -= to_check;            // Looping done.
    if (length == 0) return true;  // Exit condition. Strings are equal.

    seg1 = it1.Advance(to_check, access_guard).NextSegment();
    seg2 = it2.Advance(to_check, access_guard).NextSegment();
  }
}

}  // namespace internal
}  // namespace v8
