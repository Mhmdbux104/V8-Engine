// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_REGEXP_EXPERIMENTAL_DFA_INTERPRETER_H_
#define V8_REGEXP_EXPERIMENTAL_DFA_INTERPRETER_H_

#include "src/regexp/experimental/experimental-bytecode.h"
#include "src/utils/vector.h"

namespace v8 {
namespace internal {

enum class MatchPreference {
  SHORTEST,
  LONGEST,
  PRIORITY,
};

class RegExpDfaInterpreter final : public AllStatic {
 public:
  static base::Optional<int> FindMatchEndOneByte(
      Vector<const RegExpInstruction> bytecode,
      RegExpOrientation search_direction, MatchPreference match_preference,
      Vector<const uint8_t> input, int begin_index, int end_index);
  static bool CanHandle(Vector<const RegExpInstruction> bytecode);
};

}  // namespace internal
}  // namespace v8

#endif  // V8_REGEXP_EXPERIMENTAL_DFA_INTERPRETER_H_
