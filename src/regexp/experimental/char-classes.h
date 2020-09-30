// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_REGEXP_EXPERIMENTAL_CHAR_CLASSES_H_
#define V8_REGEXP_EXPERIMENTAL_CHAR_CLASSES_H_

#include <bitset>
#include <limits>
#include <vector>

#include "src/common/globals.h"

namespace v8 {
namespace internal {

// Specialized for Character = uint8_t and Character = uc16 in .cc file.
template <class Character>
class CharClasses {
 public:
  CharClasses() = default;

  void AddBoundary(uc32 first_after_boundary);
  std::vector<Character> TabulateClasses();

 private:
  std::bitset<static_cast<size_t>(std::numeric_limits<Character>::max()) + 1>
      range_begin_table_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_REGEXP_EXPERIMENTAL_CHAR_CLASSES_H_
