// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/deoptimizer/translation-opcode.h"

#include "src/base/logging.h"

namespace v8 {
namespace internal {

int TranslationOpcodeOperandCount(TranslationOpcode o) {
  switch (o) {
    case TranslationOpcode::ARGUMENTS_LENGTH:
      return 0;
    case TranslationOpcode::ARGUMENTS_ELEMENTS:
    case TranslationOpcode::BOOL_REGISTER:
    case TranslationOpcode::BOOL_STACK_SLOT:
    case TranslationOpcode::CAPTURED_OBJECT:
    case TranslationOpcode::DOUBLE_REGISTER:
    case TranslationOpcode::DOUBLE_STACK_SLOT:
    case TranslationOpcode::DUPLICATED_OBJECT:
    case TranslationOpcode::FLOAT_REGISTER:
    case TranslationOpcode::FLOAT_STACK_SLOT:
    case TranslationOpcode::INT32_REGISTER:
    case TranslationOpcode::INT32_STACK_SLOT:
    case TranslationOpcode::INT64_REGISTER:
    case TranslationOpcode::INT64_STACK_SLOT:
    case TranslationOpcode::LITERAL:
    case TranslationOpcode::REGISTER:
    case TranslationOpcode::STACK_SLOT:
    case TranslationOpcode::UINT32_REGISTER:
    case TranslationOpcode::UINT32_STACK_SLOT:
      return 1;
    case TranslationOpcode::ARGUMENTS_ADAPTOR_FRAME:
    case TranslationOpcode::UPDATE_FEEDBACK:
      return 2;
    case TranslationOpcode::BEGIN:
    case TranslationOpcode::BUILTIN_CONTINUATION_FRAME:
    case TranslationOpcode::CONSTRUCT_STUB_FRAME:
    case TranslationOpcode::JAVA_SCRIPT_BUILTIN_CONTINUATION_FRAME:
    case TranslationOpcode::JAVA_SCRIPT_BUILTIN_CONTINUATION_WITH_CATCH_FRAME:
      return 3;
    case TranslationOpcode::JS_TO_WASM_BUILTIN_CONTINUATION_FRAME:
      return 4;
    case TranslationOpcode::INTERPRETED_FRAME:
      return 5;
  }
  UNREACHABLE();
}

const char* TranslationOpcodeToString(TranslationOpcode o) {
#define TRANSLATION_OPCODE_CASE(item) #item,
  static const char* names[] = {
      TRANSLATION_OPCODE_LIST(TRANSLATION_OPCODE_CASE)};
#undef TRANSLATION_OPCODE_CASE
  return names[static_cast<int>(o)];
}

}  // namespace internal
}  // namespace v8
