// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_INTERPRETER_INTERPRETER_GENERATOR_TSA_H_
#define V8_INTERPRETER_INTERPRETER_GENERATOR_TSA_H_

#include "src/compiler/turboshaft/phase.h"
#include "src/interpreter/bytecodes.h"

namespace v8::internal::interpreter {

struct BytecodeHandlerData
    : public compiler::turboshaft::CustomPipelineDataComponent {
  BytecodeHandlerData(Bytecode bytecode, OperandScale operand_scale)
      : CustomPipelineDataComponent("BytecodeHandlerData"),
        bytecode(bytecode),
        operand_scale(operand_scale) {}

  Bytecode bytecode;
  OperandScale operand_scale;
  ImplicitRegisterUse implicit_register_use = ImplicitRegisterUse::kNone;
  bool made_call = false;
  bool reloaded_frame_ptr = false;
  bool bytecode_array_valid = true;
};

}  // namespace v8::internal::interpreter

#endif  // V8_INTERPRETER_INTERPRETER_GENERATOR_TSA_H_
