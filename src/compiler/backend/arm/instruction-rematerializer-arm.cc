// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/backend/code-generator.h"

#include "src/assembler-inl.h"
#include "src/compiler/backend/code-generator-impl.h"
#include "src/compiler/backend/gap-resolver.h"
#include "src/compiler/backend/instruction-rematerializer.h"
#include "src/compiler/node-matchers.h"
#include "src/macro-assembler.h"

namespace v8 {
namespace internal {
namespace compiler {

static bool checkInputs(Instruction* i) {
  if (i->InputCount() < 2) return false;
  if (!i->InputAt(0)->IsRegister()) {
    if (i->InputAt(0)->IsUnallocated()) {
      UnallocatedOperand* op = UnallocatedOperand::cast(i->InputAt(0));
      if (!op->HasRegisterPolicy()) return false;
    } else {
      return false;
    }
  }
  for (size_t x = 1; x < i->InputCount(); x++) {
    if (!i->InputAt(x)->IsConstant() && !i->InputAt(x)->IsImmediate())
      return false;
  }
  return true;
}

bool InstructionRematerializer::ArchCanRematerialize(Instruction* instr) {
  InstructionCode opcode = instr->opcode();
  ArchOpcode arch_opcode = ArchOpcodeField::decode(opcode);

  if (FlagsModeField::decode(opcode) != kFlags_none) return false;
  if (FlagsConditionField::decode(opcode) != kEqual) return false;
  if (MiscField::decode(opcode) != 0) return false;

  switch (arch_opcode) {
    case kArchParentFramePointer:
    case kArchStackPointer:
    case kArchFramePointer:
      return true;

    case kArmLdr: {
      if (kind_ != Code::BYTECODE_HANDLER) return false;
      if (!checkInputs(instr)) return false;
      if (instr->InputCount() != 2) return false;
      if (!instr->InputAt(1)->IsImmediate()) return false;
      const ImmediateOperand* imm = ImmediateOperand::cast(instr->InputAt(1));
      int value = (imm->type() == ImmediateOperand::INLINE)
                      ? imm->inline_value()
                      : imm->indexed_value();

      // Don't allow rematerialization of anything further down on the stack
      // than the BytecodeArray value. Things above that should generally not
      // change while a bytecode handler is executing, things below it (the
      // register file, bytecode offset, etc) may well do.
      if (value < InterpreterFrameConstants::kBytecodeArrayFromFp) return false;
      return true;
    }

    case kArchParameter:
      if (kind_ == Code::BYTECODE_HANDLER) {
        int reg_code = -1;
        if (instr->OutputCount() == 1 && instr->OutputAt(0)->IsUnallocated()) {
          UnallocatedOperand* output =
              UnallocatedOperand::cast(instr->OutputAt(0));
          if (output->HasFixedRegisterPolicy())
            reg_code = output->fixed_register_index();
        } else if (instr->OutputAt(0)->IsRegister()) {
          LocationOperand* output = LocationOperand::cast(instr->OutputAt(0));
          reg_code = output->register_code();
        }
        if ((reg_code != -1) &&
            (reg_code == kInterpreterBytecodeArrayRegister.code())) {
          return true;
        }
      }
      return false;

    case kArmAdd:
    case kArmAnd:
    case kArmBic:
    case kArmOrr:
    case kArmEor:
    case kArmSub:
    case kArmRsb:
    case kArmBfc:
    case kArmUbfx:
    case kArmSbfx:
    case kArmSxtb:
    case kArmSxth:
    case kArmUxtb:
    case kArmUxth:
    case kArmMov:
    case kArmMvn:
    case kArmRbit:
    case kArmClz:
      return checkInputs(instr);

    default:
      return false;
  }
}

bool InstructionRematerializer::ArchCanRematerializeIfInputMissing(
    Instruction* instr) {
  InstructionCode opcode = instr->opcode();
  ArchOpcode arch_opcode = ArchOpcodeField::decode(opcode);

  switch (arch_opcode) {
    // We only allow kArmLdr instructions to be rematerialized if the input
    // is a kArchParentFramePointer. This means that we can rematerialize
    // the input operand if necessary (although if it's live, that's preferable)
    case kArmLdr:
      return true;

    // For everything else, there is either no input, or we require the input to
    // be live.
    default:
      return false;
  }
}

bool InstructionRematerializer::ArchCanRematerializeWithInput(
    Instruction* instr, Instruction* input) {
  InstructionCode opcode = instr->opcode();
  ArchOpcode arch_opcode = ArchOpcodeField::decode(opcode);

  switch (arch_opcode) {
    case kArchParentFramePointer:
    case kArchStackPointer:
    case kArchFramePointer:
    case kArchParameter:
      // These opcodes don't have inputs, this method shouldn't get called
      return false;

    case kArmLdr: {
      // Only rematerialize loads where the input is a kArchParentFramePointer
      // instruction
      if (input == nullptr) return false;
      InstructionCode input_opcode = input->opcode();
      ArchOpcode input_arch_opcode = ArchOpcodeField::decode(input_opcode);
      return (input_arch_opcode == kArchParentFramePointer);
    }

    case kArmAdd:
    case kArmAnd:
    case kArmBic:
    case kArmOrr:
    case kArmEor:
    case kArmSub:
    case kArmRsb:
    case kArmBfc:
    case kArmUbfx:
    case kArmSbfx:
    case kArmSxtb:
    case kArmSxth:
    case kArmUxtb:
    case kArmUxth:
    case kArmMov:
    case kArmMvn:
    case kArmRbit:
    case kArmClz:
      // For these opcodes, we don't care what the input instruction is
      return true;

    default:
      return false;
  }
}

Instruction* InstructionRematerializer::ArchRematerialize(
    Instruction* instr, InstructionOperand out) {
  InstructionCode opcode = instr->opcode();
  ArchOpcode arch_opcode = ArchOpcodeField::decode(opcode);

  switch (arch_opcode) {
    case kArchParentFramePointer:
    case kArchStackPointer:
    case kArchFramePointer:
      return Emit(opcode, out);

    case kArchParameter:
      if (kind_ == Code::BYTECODE_HANDLER) {
        int reg_code = -1;
        if (instr->OutputCount() == 1 && instr->OutputAt(0)->IsUnallocated()) {
          UnallocatedOperand* output =
              UnallocatedOperand::cast(instr->OutputAt(0));
          if (output->HasFixedRegisterPolicy())
            reg_code = output->fixed_register_index();
        } else if (instr->OutputAt(0)->IsRegister()) {
          LocationOperand* output = LocationOperand::cast(instr->OutputAt(0));
          reg_code = output->register_code();
        }
        if (reg_code == -1) UNREACHABLE();
        if (reg_code == kInterpreterBytecodeArrayRegister.code()) {
          return Emit(opcode | MiscField::encode(reg_code), out);
        } else {
          UNREACHABLE();
        }
      }
      UNREACHABLE();

    default:
      UNREACHABLE();
  }
}

Instruction* InstructionRematerializer::ArchRematerialize(
    Instruction* instr, InstructionOperand out, InstructionOperand in) {
  InstructionCode opcode = instr->opcode();
  ArchOpcode arch_opcode = ArchOpcodeField::decode(opcode);

  // Build the inputs array (note: ArchCanRematerialize checked that the
  // first one is a register and the others are constants/immediates)
  InstructionOperand inputs[8];
  DCHECK_LT(instr->InputCount(), 8);
  for (size_t x = 1; x < instr->InputCount(); x++)
    inputs[x] = *instr->InputAt(x);
  inputs[0] = in;

  switch (arch_opcode) {
    case kArmAdd:
    case kArmAnd:
    case kArmBic:
    case kArmOrr:
    case kArmEor:
    case kArmSub:
    case kArmRsb:
    case kArmBfc:
    case kArmUbfx:
    case kArmSbfx:
    case kArmSxtb:
    case kArmSxth:
    case kArmUxtb:
    case kArmUxth:
    case kArmMov:
    case kArmMvn:
    case kArmRbit:
    case kArmClz:
      return Emit(opcode, 1, &out, instr->InputCount(), inputs);

    case kArmLdr: {
      // If the input operand is invalid, temporarily use a constant value of
      // 0 as a marker to the code-generator that it needs to rematerialize
      // the ParentFramePointer
      if (inputs[0].IsInvalid())
        inputs[0] = ImmediateOperand(ImmediateOperand::INLINE, 0);
      return Emit(opcode, 1, &out, instr->InputCount(), inputs);
    }

    default:
      UNREACHABLE();
  }
}

bool InstructionRematerializer::ArchEliminate(Instruction* instr) {
  InstructionCode opcode = instr->opcode();
  ArchOpcode arch_opcode = ArchOpcodeField::decode(opcode);

  if (arch_opcode == kArchParameter) return false;

  instr->Eliminate();
  return true;
}

}  // namespace compiler
}  // namespace internal
}  // namespace v8
