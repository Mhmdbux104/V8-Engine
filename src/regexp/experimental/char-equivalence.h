// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_REGEXP_EXPERIMENTAL_CHAR_EQUIVALENCE_H_
#define V8_REGEXP_EXPERIMENTAL_CHAR_EQUIVALENCE_H_

#include <set>
#include <vector>

#include "src/regexp/regexp-ast.h"

namespace v8 {
namespace internal {

class CharacterEquivalence {
 public:
  CharacterEquivalence() = default;

  void AddDistinguishedRange(CharacterRange r);
  std::vector<uint8_t> TabulateBytes();

 private:
  std::multiset<CharacterRange> distinguished_ranges_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_REGEXP_EXPERIMENTAL_CHAR_EQUIVALENCE_H_
