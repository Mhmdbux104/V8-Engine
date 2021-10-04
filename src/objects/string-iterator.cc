// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/string-iterator.h"

#include "src/objects/string-inl.h"

namespace v8 {
namespace internal {

void StringIterator::State::Init(
    String string, const SharedStringAccessGuardIfNeeded& access_guard) {
  ConsString cons_string = String::VisitFlat(this, string, 0, access_guard);
  iter_.Reset(cons_string);
  if (!cons_string.is_null()) {
    int offset;
    string = iter_.Next(&offset);
    String::VisitFlat(this, string, offset, access_guard);
  }
}

void StringIterator::State::Advance(
    int advance_by, const SharedStringAccessGuardIfNeeded& access_guard) {
  DCHECK(advance_by <= length_);
  // Still in buffer.
  if (length_ != advance_by) {
    if (is_one_byte_) {
      buffer8_ += advance_by;
    } else {
      buffer16_ += advance_by;
    }
    length_ -= advance_by;
    return;
  }
  // Advance state.
  int offset;
  String next = iter_.Next(&offset);
  DCHECK_EQ(0, offset);
  DCHECK(!next.is_null());
  String::VisitFlat(this, next, 0, access_guard);
}

}  // namespace internal
}  // namespace v8
