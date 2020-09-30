// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/regexp/experimental/char-classes.h"

namespace v8 {
namespace internal {

template <class Character>
void CharClasses<Character>::AddBoundary(uc32 first_after_boundary) {
  if (first_after_boundary != 0 &&
      first_after_boundary <= std::numeric_limits<Character>::max()) {
    range_begin_table_.set(first_after_boundary);
  }
}

template <class Character>
std::vector<Character> CharClasses<Character>::TabulateClasses() {
  std::vector<Character> class_table(range_begin_table_.size(), 0);

  Character class_num = 0;
  for (unsigned int i = 0; i != range_begin_table_.size(); ++i) {
    if (range_begin_table_.test(i)) ++class_num;
    class_table[i] = class_num;
  }

  return class_table;
}

template class CharClasses<uint8_t>;
template class CharClasses<uc16>;

}  // namespace internal
}  // namespace v8
