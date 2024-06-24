// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-string-tsa.h"

#include "src/builtins/builtins-utils-gen.h"
#include "src/compiler/turboshaft/define-assembler-macros.inc"

namespace v8::internal {

using namespace compiler::turboshaft;  // NOLINT(build/namespaces)

// #ifdef V8_ENABLE_EXPERIMENTAL_TSA_BUILTINS

TS_BUILTIN(StringFromCodePointAt, StringBuiltinsAssemblerTS) {
  auto receiver = __ Parameter<String>(Descriptor::kReceiver);
  auto position = __ Parameter<WordPtr>(Descriptor::kPosition);

  // Load the character code at the {position} from the {receiver}.
  V<Word32> codepoint =
      LoadSurrogatePairAt(receiver, {}, position, UnicodeEncoding::UTF16);
  // Create a String from the UTF16 encoded code point
  V<String> result =
      StringFromSingleCodePoint(codepoint, UnicodeEncoding::UTF16);
  Return(result);
}

// #endif  // V8_ENABLE_EXPERIMENTAL_TSA_BUILTINS

}  // namespace v8::internal

#include "src/compiler/turboshaft/undef-assembler-macros.inc"
