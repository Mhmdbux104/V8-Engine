// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/basic-block-calculator.h"

namespace v8::internal::wasm {

void BasicBlockCalculator::DumpCodeRanges() const {
  printf("Code ranges\n");
  for (size_t i = 0; i < basic_block_ranges_.size(); i++) {
    printf("%lld: [%d, %d]\n", i, basic_block_ranges_[i].start,
           basic_block_ranges_[i].end);
  }
}

void BasicBlockCalculator::EndCurrentBlock(FullDecoder* decoder,
                                           int final_instruction_length) {
  DCHECK_GE(current_basic_block_, 0);
  DCHECK_GE(decoder->position(), current_basic_block_start_pos_);
  basic_block_ranges_.emplace_back(
      current_basic_block_start_pos_,
      decoder->position() + final_instruction_length - 1);
  current_basic_block_++;
  current_basic_block_start_pos_ =
      decoder->position() + final_instruction_length;
}

void BasicBlockCalculator::StartNewBlock(FullDecoder* decoder) {
  if (decoder->position() == current_basic_block_start_pos_) return;

  DCHECK_GE(current_basic_block_, 0);
  DCHECK_GT(decoder->position(), current_basic_block_start_pos_);
  basic_block_ranges_.emplace_back(current_basic_block_start_pos_,
                                   decoder->position() - 1);
  current_basic_block_++;
  current_basic_block_start_pos_ = decoder->position();
}

void BasicBlockCalculator::NextInstruction(FullDecoder* decoder,
                                           WasmOpcode opcode) {
  // Basic block rules.
  // ------------------
  // Basic block start:
  // 1. The first basic block starts at function offset 0.
  // 2. The first instruction after the end of a block starts a new block.
  // 3. The 'end' instruction (for blocks different from a 'loop' block) starts
  //    a new block.
  // 4. The 'loop', 'else' and catch instructions start a new block.
  //
  // Basic block end:
  // 5. All branch, tail-call, 'unreachable', 'return', 'if' and throw
  //    instructions end the current block. For rule 2, these instructions can
  //    also start the block they terminate.
  // 6. The last basic block ends at the offset of the function final 'end'
  //    instruction.

  switch (opcode) {
    case kExprLoop:
    case kExprElse:
    case kExprCatch:
    case kExprCatchAll:
      StartNewBlock(decoder);
      break;
    case kExprEnd: {
      Control* c = decoder->control_at(decoder->control_depth() - 1);
      if (!c->is_loop() && !c->is_if_else() && !c->is_try_catch() &&
          !c->is_try_catchall()) {
        StartNewBlock(decoder);
      }
      break;
    }
    default:
      break;
  }

  switch (opcode) {
    case kExprUnreachable:
    case kExprThrow:
    case kExprThrowRef:
    case kExprIf:
    case kExprBr:
    case kExprBrIf:
    case kExprBrTable:
    case kExprReturn:
    case kExprDelegate:
    case kExprBrOnNull:
    case kExprBrOnNonNull:
    case kExprReturnCall:
    case kExprReturnCallIndirect:
    case kExprReturnCallRef:
    case kExprBrOnCast:
    case kExprBrOnCastFail:
    case kExprBrOnCastDesc:
    case kExprBrOnCastDescFail: {
      const uint8_t* pc = decoder->pc();
      int instr_len = decoder->OpcodeLength(decoder, pc);
      EndCurrentBlock(decoder, instr_len);
      break;
    }
    default:
      break;
  }
}

}  // namespace v8::internal::wasm
