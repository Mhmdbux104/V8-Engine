// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/basic-block-calculator.h"

namespace v8::internal::wasm {

void BasicBlockCalculator::StartNewBlock(FullDecoder* decoder) {
  if (decoder->position() == current_basic_block_start_pos_) return;

  current_basic_block_++;
  current_basic_block_start_pos_ = decoder->position();
  at_block_end_ = false;
}

void BasicBlockCalculator::EndCurrentBlock(FullDecoder* decoder) {
  DCHECK_GE(current_basic_block_, 0);
  DCHECK_GE(decoder->position(), current_basic_block_start_pos_);

  const uint8_t* pc = decoder->pc();
  int final_instruction_length = decoder->OpcodeLength(decoder, pc);
  basic_block_ranges_.emplace_back(
      current_basic_block_start_pos_,
      decoder->position() + final_instruction_length - 1);
  at_block_end_ = true;
}

void BasicBlockCalculator::NextInstruction(FullDecoder* decoder,
                                           WasmOpcode opcode) {
  // Basic block rules.
  // ------------------
  // 1. The first basic block starts at function offset 0.
  // 2. The 'loop' instruction and the 'end' instruction (for blocks different
  // from a 'loop' block) ends the current block.
  // 3. All branch, tail-call, 'unreachable', 'return', 'if' and throw
  // instructions end the current block.
  // 4. The first instruction after the end of a block starts a new block. There
  // can be unreachable instructions in between, which are not part of any
  // block.
  // 5. The 'else' instructions end the current block and start a new block.
  // 6. The last basic block ends at the offset of the final function 'end'
  // instruction.

  if (at_block_end_) {
    StartNewBlock(decoder);
  } else {
    switch (opcode) {
      case kExprElse:
        DCHECK_GE(current_basic_block_, 0);
        DCHECK_GT(decoder->position(), current_basic_block_start_pos_);
        basic_block_ranges_.emplace_back(current_basic_block_start_pos_,
                                         decoder->position() - 1);
        StartNewBlock(decoder);
        break;

      default:
        break;
    }
  }

  switch (opcode) {
    case kExprEnd: {
      Control* c = decoder->control_at(decoder->control_depth() - 1);
      if (!c->is_loop()) {  // && !c->is_try_catch()
                            // && !c->is_try_catchall() ?
        EndCurrentBlock(decoder);
      }
      break;
    }

    case kExprLoop:
      EndCurrentBlock(decoder);
      break;

    case kExprUnreachable:
    case kExprThrow:
    case kExprThrowRef:
    case kExprCatch:
    case kExprCatchAll:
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
    case kExprBrOnCastDescFail:
      EndCurrentBlock(decoder);
      break;

    default:
      break;
  }
}

}  // namespace v8::internal::wasm
