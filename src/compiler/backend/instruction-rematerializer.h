// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_BACKEND_INSTRUCTION_REMATERIALIZER_H_
#define V8_COMPILER_BACKEND_INSTRUCTION_REMATERIALIZER_H_

#include "src/base/optional.h"
#include "src/compiler/backend/gap-resolver.h"
#include "src/compiler/backend/instruction.h"
#include "src/macro-assembler.h"
#include "src/safepoint-table.h"
#include "src/source-position-table.h"

namespace v8 {
namespace internal {
namespace compiler {

// Determines whether instructions can be trivially rematerialized
class InstructionRematerializer final {
 public:
  explicit InstructionRematerializer(InstructionSequence* sequence,
                                     Code::Kind kind, CallDescriptor* descr)
      : sequence_(sequence), kind_(kind), descriptor_(descr) {}

  // Check that it's potentially possible to rematerialize this instruction
  bool CanRematerialize(Instruction* instr);

  // Check that it's possible to rematerialize this instruction given the
  // input value here (this is the input value to the original instruction).
  // This is only called for rematerializations with an input operand.
  bool CanRematerializeWithInput(Instruction* instr, Instruction* input);

  // Check whether it's possible to rematerialize an instruction that requires
  // an input, if the input vreg isn't live (e.g. the rematerialization system
  // can automatically rematerialize the input as well, as in the case of
  // ParentFramePointer).
  bool CanRematerializeIfInputMissing(Instruction* instr);

  // Rematerialize the instruction (no input operand)
  Instruction* Rematerialize(Instruction* instr, InstructionOperand output);

  // Rematerialize the instruction with the specified input operand
  Instruction* Rematerialize(Instruction* instr, InstructionOperand output,
                             InstructionOperand input);

  // Eliminate the base instruction if it was rematerialized everywhere required
  // and there are no uses in the initial range.
  bool Eliminate(Instruction* instr);

 protected:
  Instruction* Emit(InstructionCode opcode);
  Instruction* Emit(InstructionCode opcode, InstructionOperand output);
  Instruction* Emit(InstructionCode opcode, size_t output_count,
                    InstructionOperand* outputs, size_t input_count,
                    InstructionOperand* inputs);

 private:
  // ===========================================================================
  // ======================= Architecture-specific methods. ====================
  // ===========================================================================

  bool ArchCanRematerialize(Instruction* instr);
  bool ArchCanRematerializeWithInput(Instruction* instr, Instruction* input);
  bool ArchCanRematerializeIfInputMissing(Instruction* instr);
  bool ArchEliminate(Instruction* instr);

  // Rematerialize the specified instruction, generating the specified output.
  // The returned instruction should have one output, in the specified output
  // register. It may have inputs - the first may be a register or a constant
  // or immediate. All other inputs must be constants or immediates. It must
  // not use any temporaries.
  Instruction* ArchRematerialize(Instruction* instr, InstructionOperand output);
  Instruction* ArchRematerialize(Instruction* instr, InstructionOperand output,
                                 InstructionOperand input);

  InstructionSequence* sequence_;
  Code::Kind kind_;
  CallDescriptor* descriptor_;
};

}  // namespace compiler
}  // namespace internal
}  // namespace v8
#endif  // V8_COMPILER_BACKEND_INSTRUCTION_REMATERIALIZER_H_
