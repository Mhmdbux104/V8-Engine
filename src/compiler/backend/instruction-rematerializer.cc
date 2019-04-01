// Copyright 2013 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/backend/instruction-rematerializer.h"

namespace v8 {
namespace internal {
namespace compiler {

bool InstructionRematerializer::CanRematerialize(Instruction* instr) {
  return ArchCanRematerialize(instr);
}

bool InstructionRematerializer::CanRematerializeWithInput(Instruction* instr,
                                                          Instruction* input) {
  return ArchCanRematerializeWithInput(instr, input);
}

bool InstructionRematerializer::CanRematerializeIfInputMissing(
    Instruction* instr) {
  return ArchCanRematerializeIfInputMissing(instr);
}

bool InstructionRematerializer::Eliminate(Instruction* instr) {
  return ArchEliminate(instr);
}

Instruction* InstructionRematerializer::Rematerialize(Instruction* instr,
                                                      InstructionOperand out) {
  Instruction* remat = ArchRematerialize(instr, out);
  DCHECK_NOT_NULL(remat);

  // Note: If there are inputs, they must all be constants or immediates.
  if (remat->InputCount() > 0) {
    for (size_t i = 0; i < remat->InputCount(); i++) {
      DCHECK(remat->InputAt(i)->IsConstant() ||
             remat->InputAt(i)->IsImmediate());
    }
  }

  // Must have one output (and it must be the specified output register) and
  // no temporaries.
  DCHECK_EQ(remat->TempCount(), 0);
  DCHECK_EQ(remat->OutputCount(), 1);
  DCHECK(remat->OutputAt(0)->Equals(out));

  return remat;
}

Instruction* InstructionRematerializer::Rematerialize(Instruction* instr,
                                                      InstructionOperand out,
                                                      InstructionOperand in) {
  Instruction* remat = ArchRematerialize(instr, out, in);
  DCHECK_NOT_NULL(remat);

  // Note: There should be at least 1 input. The first input must be the
  // specified input operaand, all others must be constants or immediates.
  DCHECK_GT(remat->InputCount(), 0);
  DCHECK(remat->InputAt(0)->IsRegister() ||
         (in.IsInvalid() && CanRematerializeIfInputMissing(instr)));
  DCHECK(remat->InputAt(0)->Equals(in) ||
         (in.IsInvalid() && CanRematerializeIfInputMissing(instr)));
  for (size_t i = 1; i < remat->InputCount(); i++) {
    DCHECK(remat->InputAt(i)->IsConstant() || remat->InputAt(i)->IsImmediate());
  }

  // Must have one output (and it must be the specified output register) and
  // no temporaries.
  DCHECK_EQ(remat->TempCount(), 0);
  DCHECK_EQ(remat->OutputCount(), 1);
  DCHECK(remat->OutputAt(0)->Equals(out));

  return remat;
}

Instruction* InstructionRematerializer::Emit(InstructionCode opcode) {
  return Emit(opcode, 0, nullptr, 0, nullptr);
}

Instruction* InstructionRematerializer::Emit(InstructionCode opcode,
                                             InstructionOperand output) {
  size_t output_count = output.IsInvalid() ? 0 : 1;
  return Emit(opcode, output_count, &output, 0, nullptr);
}

Instruction* InstructionRematerializer::Emit(InstructionCode opcode,
                                             size_t output_count,
                                             InstructionOperand* outputs,
                                             size_t input_count,
                                             InstructionOperand* inputs) {
  DCHECK_LT(output_count, Instruction::kMaxOutputCount);
  DCHECK_LT(input_count, Instruction::kMaxInputCount);

  return Instruction::New(sequence_->zone(), opcode, output_count, outputs,
                          input_count, inputs, 0, nullptr);
}

}  // namespace compiler
}  // namespace internal
}  // namespace v8
