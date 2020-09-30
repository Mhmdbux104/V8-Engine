// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_REGEXP_EXPERIMENTAL_EXPERIMENTAL_INTERPRETER_H_
#define V8_REGEXP_EXPERIMENTAL_EXPERIMENTAL_INTERPRETER_H_

#include "src/regexp/experimental/experimental-bytecode.h"

namespace v8 {
namespace internal {

// Specialized for uint8_t and uc16 in .cc file.
template <class Character>
class ExperimentalInterpreter {
 public:
  static int FindMatchesDfa(Vector<const RegExpInstruction> forward_bytecode,
                            Vector<const RegExpInstruction> backward_bytecode,
                            Vector<const Character> input, int start_index,
                            int32_t* output_registers,
                            int output_register_count);
  static int FindMatchesNfa(Vector<const RegExpInstruction> bytecode,
                            int capture_count, Vector<const Character> input,
                            int start_index, int32_t* output_registers,
                            int output_register_count, Zone* zone);
};

}  // namespace internal
}  // namespace v8

#endif  // V8_REGEXP_EXPERIMENTAL_EXPERIMENTAL_INTERPRETER_H_
