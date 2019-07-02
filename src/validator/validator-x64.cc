// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/validator/validator.h"

#include "src/base/small-vector.h"
#include "src/diagnostics/disassembler.h"
#include "src/utils/ostreams.h"

namespace v8 {
namespace internal {

#define TRACE(...)       \
  if (false) {           \
    printf(__VA_ARGS__); \
  }

// It seems to help to place some V8_UNLIKELY on checks that are no expected to
// fail.
#define INVALID_IF(cond)                   \
  do {                                     \
    if (V8_UNLIKELY(cond)) return nullptr; \
  } while (false)

namespace {
struct ValidationContext {
  bool reachable = true;
  bool validating = false;
  base::SmallVector<const uint8_t*, 64> inner_jump_targets;
};

struct Prefixes {
  bool rex_w = false;         // REX.W (0x4?)
  bool operand_size = false;  // operand override (0x66)
};
static_assert(sizeof(Prefixes) <= kSystemPointerSize,
              "Prefix must be small since it is passed by value");

using validate_fn = const uint8_t* (*)(const uint8_t*, Prefixes,
                                       ValidationContext*);

template <int kInstrLen>
const uint8_t* ValidateFixedWidthInstruction(const uint8_t* pc, Prefixes rex,
                                             ValidationContext*) {
  static_assert(kInstrLen > 0, "there are no 0-length instructions");
  return pc + kInstrLen;
}

struct ModRM {
  uint8_t mod;
  uint8_t reg;
  uint8_t rm;
};

ModRM DecodeModRM(uint8_t modrm_byte) {
  using RMField = BitField<uint8_t, 0, 3, uint8_t>;
  using RegField = BitField<uint8_t, 3, 3, uint8_t>;
  using ModField = BitField<uint8_t, 6, 2, uint8_t>;
  return {ModField::decode(modrm_byte), RegField::decode(modrm_byte),
          RMField::decode(modrm_byte)};
}

V8_INLINE uint8_t ComputeModRMSize(uint8_t modrm_byte) {
  uint8_t len = 1;
  ModRM modrm = DecodeModRM(modrm_byte);
  if (modrm.mod != 0b11 && modrm.rm == 0b100) ++len;     // SIB byte follows.
  if (modrm.mod == 0b01) ++len;                          // for disp8
  if (modrm.mod == 0b10) len += 4;                       // for disp32
  if (modrm.mod == 0b00 && modrm.rm == 0b101) len += 4;  // for disp32(rip)
  return len;
}

std::array<uint8_t, 256> kModRMSizes = base::make_array<256>(ComputeModRMSize);

int32_t ReadImm8(const uint8_t* pc) { return static_cast<int8_t>(pc[0]); }

int32_t ReadImm32(const uint8_t* pc) {
  uint32_t u32 = uint32_t{pc[0]} | (uint32_t{pc[1]} << 8) |
                 (uint32_t{pc[2]} << 16) | (uint32_t{pc[3]} << 24);
  return static_cast<int32_t>(u32);
}

template <int imm_size>
const uint8_t* ValidateModRMInstr(const uint8_t* pc, Prefixes,
                                  ValidationContext*) {
  return pc + 1 + kModRMSizes[pc[1]] + imm_size;
}

const uint8_t* ValidateMovImm(const uint8_t* pc, Prefixes prefixes,
                              ValidationContext*) {
  // Branch-free implementation:
  constexpr int8_t kInstrLen[4] = {
      5,  // 0: no prefix -> imm32
      3,  // 1: operand size prefix -> imm16
      9,  // 2: rex_w prefix -> imm64
      9   // 3: both prefixes -> imm64
  };
  uint8_t key = (prefixes.operand_size ? 1 : 0) | (prefixes.rex_w ? 2 : 0);
  return pc + kInstrLen[key];
}

template <int kInstrLen>
const uint8_t* ValidateCall(const uint8_t* pc, Prefixes,
                            ValidationContext* context) {
  static_assert(kInstrLen > 0, "there are no 0-length instructions");
  context->reachable = false;
  return pc + kInstrLen;
}

V8_NOINLINE const uint8_t* RecordJumpTarget(const uint8_t* continuation,
                                            const uint8_t* target,
                                            ValidationContext* context) {
  if (!context->validating) {
    TRACE("recording jump target %p\n", target);
    context->inner_jump_targets.emplace_back(target);
  }
  return continuation;
}

const uint8_t* ValidateCondShortJump(const uint8_t* pc, Prefixes,
                                     ValidationContext* context) {
  DCHECK_EQ(0x70, *pc & ~0xF);
  return RecordJumpTarget(pc + 2, pc + 2 + ReadImm8(pc + 1), context);
}

const uint8_t* ValidateNearJump(const uint8_t* pc, Prefixes,
                                ValidationContext* context) {
  DCHECK_EQ(0xE9, *pc);
  context->reachable = false;
  return RecordJumpTarget(pc + 5, pc + 5 + ReadImm32(pc + 1), context);
}

const uint8_t* ValidateShortJump(const uint8_t* pc, Prefixes,
                                 ValidationContext* context) {
  DCHECK_EQ(0xEB, *pc);
  context->reachable = false;
  return RecordJumpTarget(pc + 2, pc + 2 + ReadImm8(pc + 1), context);
}

const uint8_t* ValidateF3Instr(const uint8_t* pc, Prefixes,
                               ValidationContext*) {
  DCHECK_EQ(0xF3, *pc);
  // F3 0F B8 /r: popcnt
  INVALID_IF(pc[1] != 0x0F || pc[2] != 0xB8);
  return pc + 3 + kModRMSizes[pc[3]];
}

template <bool is_imm8>
const uint8_t* ValidateF6F7Instr(const uint8_t* pc, Prefixes prefixes,
                                 ValidationContext*) {
  DCHECK_EQ(is_imm8 ? 0xF6 : 0xF7, *pc);
  // Semantics determined by <reg> field in following modrm byte:
  //   /0: test; /2: not; /3: neg; /4: mul; /5: imul; /6: div; /7: idiv
  uint8_t reg = DecodeModRM(pc[1]).reg;
  INVALID_IF(reg == 1);
  // extension 0 (test) has an immediate.
  bool has_imm = reg == 0;
  int imm_size = is_imm8 ? 1 : prefixes.operand_size && !prefixes.rex_w ? 2 : 4;
  return pc + 1 + kModRMSizes[pc[1]] + (has_imm ? imm_size : 0);
}

const uint8_t* ValidateFFInstr(const uint8_t* pc, Prefixes,
                               ValidationContext* context) {
  DCHECK_EQ(0xFF, *pc);
  // Semantics determined by <reg> field in following modrm byte:
  // 0: INC
  // 1: DEC
  // 2: CALL (indirect)
  // 4: JMP (indirect)
  // 6: PUSH
  // TODO(clemensh): Validate call targets.
  uint8_t reg = DecodeModRM(pc[1]).reg;  // 3 bits, so within [0, 7].
  constexpr uint8_t kAllowedRegs = 0b01010111;
  constexpr uint8_t kUnconditionalJumpRegs = 0b00010100;  // CALL and JMP
  INVALID_IF((kAllowedRegs & (1 << reg)) == 0);
  if ((kUnconditionalJumpRegs) & (1 << reg)) context->reachable = false;
  return pc + 1 + kModRMSizes[pc[1]];
}

template <size_t imm_size>
const uint8_t* ValidateRet(const uint8_t* pc, Prefixes,
                           ValidationContext* context) {
  STATIC_ASSERT(imm_size == 0 || imm_size == 2);
  DCHECK_EQ(imm_size == 2 ? 0xC2 : 0xC3, *pc);
  context->reachable = false;
  return pc + 1 + imm_size;
}

const uint8_t* ValidateImm16_32(const uint8_t* pc, Prefixes prefixes,
                                ValidationContext* context) {
  int imm_size = prefixes.operand_size && !prefixes.rex_w ? 2 : 4;
  return pc + 1 + imm_size;
}

const uint8_t* ValidateModRMImm16_32(const uint8_t* pc, Prefixes prefixes,
                                     ValidationContext* context) {
  int imm_size = prefixes.operand_size && !prefixes.rex_w ? 2 : 4;
  return pc + 1 + kModRMSizes[pc[1]] + imm_size;
}

const uint8_t* Validate0FInstr(const uint8_t* pc, Prefixes,
                               ValidationContext* context) {
  DCHECK_EQ(0x0F, *pc);
  if ((pc[1] & 0xF0) == 0x80) {
    // conditional near jump: 0F 8? <imm32>
    return RecordJumpTarget(pc + 6, pc + 6 + ReadImm32(pc + 2), context);
  }
  // 0F xx modrm
  if (pc[1] == 0xAF                 // imul reg r/m
      || pc[1] == 0xB6              // movzx reg r/m8
      || pc[1] == 0xB7              // movzx reg r/m16
      || pc[1] == 0xBC              // bsf
      || pc[1] == 0xBD              // bsr
      || pc[1] == 0xBE              // movsx reg r/m8
      || pc[1] == 0xBF              // movsx reg r/m16/32
      || (pc[1] & ~0xF) == 0x90) {  // SETcc
    return pc + 2 + kModRMSizes[pc[2]];
  }
  // 0F BA modrm imm8: bt, btc, btr, bts
  if (pc[1] == 0xBA) return pc + 2 + kModRMSizes[pc[2]] + 1;
  // Match these nop sequences:
  // Length   Assembly                                Byte Sequence
  // 3 bytes  NOP DWORD ptr [EAX]                     0F 1F 00H
  // 4 bytes  NOP DWORD ptr [EAX + 00H]               0F 1F 40 00H
  // 5 bytes  NOP DWORD ptr [EAX + EAX*1 + 00H]       0F 1F 44 00 00H
  // 7 bytes  NOP DWORD ptr [EAX + 00000000H]         0F 1F 80 00 00 00 00H
  // 8 bytes  NOP DWORD ptr [EAX + EAX*1 + 00000000H] 0F 1F 84 00 00 00 00 00H
  INVALID_IF(pc[1] != 0x1F);                   // common to {3, 4, 5, 7, 8}
  if (pc[2] == 0x00) return pc + 3;            // 3 byte nop
  INVALID_IF(pc[3] != 0x00);                   // common to {4, 5, 7, 8}
  if (pc[2] == 0x40) return pc + 4;            // 4 byte nop
  INVALID_IF(pc[4] != 0x00);                   // common to {5, 7, 8}
  if (pc[2] == 0x44) return pc + 5;            // 5 byte nop
  INVALID_IF(pc[5] != 0x00 || pc[6] != 0x00);  // common to {7, 8}
  if (pc[2] == 0x80) return pc + 7;            // 7 byte nop
  INVALID_IF(pc[2] != 0x84 || pc[7] != 0x00);  // common to {8}
  return pc + 8;                               // 8 byte nop
}

enum class VexPrefix : uint8_t { kNone = 0, k66 = 1, kF3 = 2, kF2 = 3 };
enum class VexLeadingOpcode : uint8_t { k0F = 1, k0F38 = 2, k0F3A = 3 };
enum class VexContinuation { kModRM, kModRMPlusImm8 };

#define VEX_INSTRUCTIONS(V)                                 \
  V(66, 0F3A, 0A, ModRMPlusImm8) /* roundss */              \
  V(66, 0F3A, 0B, ModRMPlusImm8) /* roundsd */              \
  V(F2, 0F, 10, ModRM)           /* movsd m->r */           \
  V(F3, 0F, 10, ModRM)           /* movss m->r */           \
  V(F2, 0F, 11, ModRM)           /* movsd r->m */           \
  V(F3, 0F, 11, ModRM)           /* movss r->m */           \
  V(F2, 0F, 2A, ModRM)           /* si2sd */                \
  V(F3, 0F, 2A, ModRM)           /* si2ss */                \
  V(F3, 0F, 2C, ModRM)           /* tss2si */               \
  V(F2, 0F, 2C, ModRM)           /* tsd2si */               \
  V(F3, 0F, 2D, ModRM)           /* ss2si */                \
  V(None, 0F, 2E, ModRM)         /* ucomiss */              \
  V(66, 0F, 2E, ModRM)           /* ucomisd */              \
  V(None, 0F, 50, ModRM)         /* movmskps */             \
  V(66, 0F, 50, ModRM)           /* movmskpd */             \
  V(F3, 0F, 51, ModRM)           /* sqrtss */               \
  V(F2, 0F, 51, ModRM)           /* sqrtsd */               \
  V(None, 0F, 54, ModRM)         /* andps */                \
  V(66, 0F, 54, ModRM)           /* andpd */                \
  V(None, 0F, 57, ModRM)         /* xorps */                \
  V(66, 0F, 57, ModRM)           /* xorpd */                \
  V(F2, 0F, 58, ModRM)           /* addsd */                \
  V(F3, 0F, 58, ModRM)           /* addss */                \
  V(F2, 0F, 59, ModRM)           /* mulsd */                \
  V(F3, 0F, 59, ModRM)           /* mulss */                \
  V(F2, 0F, 5A, ModRM)           /* sd2ss */                \
  V(F3, 0F, 5A, ModRM)           /* ss2sd */                \
  V(F2, 0F, 5C, ModRM)           /* subsd */                \
  V(F3, 0F, 5C, ModRM)           /* subss */                \
  V(F2, 0F, 5E, ModRM)           /* divsd */                \
  V(F3, 0F, 5E, ModRM)           /* divss */                \
  V(66, 0F, 6E, ModRM)           /* movd r->m */            \
  V(66, 0F, 72, ModRMPlusImm8)   /* pslld, psrad, psrld */  \
  V(66, 0F, 73, ModRMPlusImm8)   /* psllq, psrldq, psrlq */ \
  V(66, 0F, 76, ModRM)           /* pcmpeqd */              \
  V(66, 0F, 7E, ModRM)           /* movd m->r */

using validate_vex_fn = const uint8_t* (*)(const uint8_t* continuation,
                                           uint8_t prefix,
                                           uint8_t leading_opcode);

template <VexPrefix kPrefix, VexLeadingOpcode kLeadingOpcode,
          VexContinuation kContinuation>
struct VexCandidate {
  static const uint8_t* Match(const uint8_t* continuation, uint8_t prefix,
                              uint8_t leading_opcode) {
    INVALID_IF(prefix != static_cast<uint8_t>(kPrefix));
    INVALID_IF(leading_opcode != static_cast<uint8_t>(kLeadingOpcode));
    switch (kContinuation) {
      case VexContinuation::kModRM:
        return continuation + 1 + kModRMSizes[continuation[1]];
      case VexContinuation::kModRMPlusImm8:
        return continuation + 1 + kModRMSizes[continuation[1]] + 1;
    }
  }
};

template <uint8_t kVexOpcode, VexPrefix kPrefix,
          VexLeadingOpcode kLeadingOpcode, VexContinuation kContinuation>
struct VexCandidateWithOpcode {
  static constexpr uint8_t opcode = kVexOpcode;
  using candidate = VexCandidate<kPrefix, kLeadingOpcode, kContinuation>;
};

template <typename... Candidates>
struct VexCandidates {
  template <bool condition, typename NewCandidate>
  using AddCandidateIf =
      typename std::conditional<condition,
                                VexCandidates<NewCandidate, Candidates...>,
                                VexCandidates<Candidates...>>::type;
};

template <uint8_t kVexOpcode, typename... CandidatesWithOpcodes>
struct FilterVexCandidatesForOpcode {
  static_assert(sizeof...(CandidatesWithOpcodes) == 0, "this is the base case");
  using candidates = VexCandidates<>;
};

template <uint8_t kVexOpcode, typename FirstCandidateWithOpcode,
          typename... MoreCandidatesWithOpcodes>
struct FilterVexCandidatesForOpcode<kVexOpcode, FirstCandidateWithOpcode,
                                    MoreCandidatesWithOpcodes...> {
  using more_candidates = typename FilterVexCandidatesForOpcode<
      kVexOpcode, MoreCandidatesWithOpcodes...>::candidates;
  using candidates = typename more_candidates::template AddCandidateIf<
      kVexOpcode == FirstCandidateWithOpcode::opcode,
      typename FirstCandidateWithOpcode::candidate>;
};

template <typename... Candidates>
struct ValidateVexInstruction {
  static_assert(sizeof...(Candidates) == 0, "this is the base case");
  static const uint8_t* Validate(const uint8_t* continuation, uint8_t prefix,
                                 uint8_t leading_opcode) {
    return nullptr;
  }
};

template <typename FirstCandidate, typename... MoreCandidates>
struct ValidateVexInstruction<FirstCandidate, MoreCandidates...> {
  static const uint8_t* Validate(const uint8_t* continuation, uint8_t prefix,
                                 uint8_t leading_opcode) {
    if (auto* cont =
            FirstCandidate::Match(continuation, prefix, leading_opcode)) {
      return cont;
    }
    return ValidateVexInstruction<MoreCandidates...>::Validate(
        continuation, prefix, leading_opcode);
  }
};

template <size_t vex_opcode>
struct GetValidateVexFunction {
  template <typename... Candidates>
  static constexpr validate_vex_fn GetFunctionForCandidates(
      VexCandidates<Candidates...>) {
    return &ValidateVexInstruction<Candidates...>::Validate;
  }

  static constexpr validate_vex_fn get() {
    STATIC_ASSERT(vex_opcode < 256);
#define MAKE_CANDIDATES_WITH_OPCODES(prefix, leading, opcode, continuation) \
  , VexCandidateWithOpcode<0x##opcode, VexPrefix::k##prefix,                \
                           VexLeadingOpcode::k##leading,                    \
                           VexContinuation::k##continuation>
    using Candidates =
        typename FilterVexCandidatesForOpcode<vex_opcode VEX_INSTRUCTIONS(
            MAKE_CANDIDATES_WITH_OPCODES)>::candidates;
#undef MAKE_CANDIDATES_WITH_OPCODES
    return GetFunctionForCandidates(Candidates{});
  }
};

constexpr std::array<validate_vex_fn, 256> kValidateVexFunctions =
    base::make_array<256, GetValidateVexFunction>();

const uint8_t* ValidateVex2Instruction(const uint8_t* pc, Prefixes prefixes,
                                       ValidationContext*) {
  DCHECK_EQ(0xC5, *pc);
  // Prefixes are encoded into the vex prefix. Other prefixes are disallowed.
  INVALID_IF(prefixes.rex_w || prefixes.operand_size);
  uint8_t opcode = pc[2];
  uint8_t prefix = pc[1] & 3;
  uint8_t leading_opcode = static_cast<uint8_t>(VexLeadingOpcode::k0F);
  validate_vex_fn validate_fn = kValidateVexFunctions[opcode];
  return validate_fn(pc + 2, prefix, leading_opcode);
}

const uint8_t* ValidateVex3Instruction(const uint8_t* pc, Prefixes prefixes,
                                       ValidationContext* context) {
  DCHECK_EQ(0xC4, *pc);
  // Prefixes are encoded into the vex prefix. Other prefixes are disallowed.
  INVALID_IF(prefixes.rex_w || prefixes.operand_size);
  uint8_t opcode = pc[3];
  uint8_t prefix = pc[2] & 3;
  uint8_t leading_opcode = pc[1] & 0x1F;
  validate_vex_fn validate_fn = kValidateVexFunctions[opcode];
  return validate_fn(pc + 3, prefix, leading_opcode);
}

const uint8_t* ValidateUnknownInstruction(const uint8_t* pc, Prefixes,
                                          ValidationContext*) {
  TRACE("Invalid opcode at %p: %02x (next: %02x %02x)\n", pc, pc[0], pc[1],
        pc[2]);
  return nullptr;
}

const uint8_t* ValidateRexPrefix(const uint8_t*, Prefixes, ValidationContext*);

const uint8_t* ValidateOperandSizePrefix(const uint8_t*, Prefixes,
                                         ValidationContext*);

constexpr validate_fn GetValidateFunction(uint8_t byte) {
  // clang-format off
  return
         // escape opcode 0x0F
         byte == 0x0F          ? Validate0FInstr
         // <arith> reg r/m
       : byte == 0x03          ? ValidateModRMInstr<0> // add
       : byte == 0x0B          ? ValidateModRMInstr<0> // or
       : byte == 0x23          ? ValidateModRMInstr<0> // and
       : byte == 0x2B          ? ValidateModRMInstr<0> // sub
       : byte == 0x33          ? ValidateModRMInstr<0> // xor
       : byte == 0x3B          ? ValidateModRMInstr<0> // cmp
         // <arith> eax imm8
       : byte == 0x04          ? ValidateFixedWidthInstruction<2> // add
         // <arith> eax imm16/32
       : byte == 0x05          ? ValidateImm16_32 // add
       : byte == 0x0D          ? ValidateImm16_32 // or
       : byte == 0x25          ? ValidateImm16_32 // and
       : byte == 0x35          ? ValidateImm16_32 // xor
         // push <reg> (0x50) / pop <reg> (0x58): single byte
       : (byte & ~0xF) == 0x50 ? ValidateFixedWidthInstruction<1>
         // movsxd r64 r/m32
       : byte == 0x63          ? ValidateModRMInstr<0>
         // push imm32: opcode + 4 byte
       : byte == 0x68          ? ValidateFixedWidthInstruction<5>
         // push imm8: opcode + 1 byte
       : byte == 0x6A          ? ValidateFixedWidthInstruction<2>
         // j cond (short): 0x70-0x7F
       : (byte & ~0xF) == 0x70 ? ValidateCondShortJump
         // arithmetic op (with r/m and imm32)
       : byte == 0x81          ? ValidateModRMInstr<4>
         // arithmetic op (with r/m and imm8)
       : byte == 0x83          ? ValidateModRMInstr<1>
         // test r/m reg: opcode + modrm
       : byte == 0x85          ? ValidateModRMInstr<0>
         // mov r/m reg: opcode + modrm (0x88, 0x89, 0x8A, 0x8B)
       : (byte & ~3) == 0x88   ? ValidateModRMInstr<0>
         // lea r,m: 0x8D + modrm
       : byte == 0x8D          ? ValidateModRMInstr<0>
         // xchg eax reg: 0x90+reg
       : (byte & ~7) == 0x90   ? ValidateFixedWidthInstruction<1>
         // cwd/cdq (sign extension)
       : byte == 0x99          ? ValidateFixedWidthInstruction<1>
         // mov reg imm16/32/64
       : (byte & ~7) == 0xB8   ? ValidateMovImm
         // ret imm16
       : byte == 0xC2          ? ValidateRet<2>
         // ret
       : byte == 0xC3          ? ValidateRet<0>
         // mov r/m imm8
       : byte == 0xC6          ? ValidateModRMInstr<1>
         // mov r/m imm16/32
       : byte == 0xC7          ? ValidateModRMImm16_32
         // int
       : byte == 0xCC          ? ValidateFixedWidthInstruction<1>
         // 3-byte VEX prefix
       : byte == 0xC4          ? ValidateVex3Instruction
         // 2-byte VEX prefix
       : byte == 0xC5          ? ValidateVex2Instruction
         // shifts / rotations (depending on <reg> in modrm byte)
       : byte == 0xD3          ? ValidateModRMInstr<0>
         // shifts / rotations with modrm + imm8
       : byte == 0xC1          ? ValidateModRMInstr<1>
         // shifts / rotations with modrm
       : byte == 0xD1          ? ValidateModRMInstr<0>
         // call
         // TODO(clemensh): Validate call targets.
       : byte == 0xE8          ? ValidateCall<5>
         // near jump
       : byte == 0xE9          ? ValidateNearJump
         // short jump
       : byte == 0xEB          ? ValidateShortJump
         // 0xF3: prefix for several instructions
       : byte == 0xF3          ? ValidateF3Instr
         // 0xF6, 0xF7: different operations, depending on <reg> in modrm byte
       : byte == 0xF6          ? ValidateF6F7Instr<true>
       : byte == 0xF7          ? ValidateF6F7Instr<false>
         // several opcodes, depending on <reg> in modrm byte
       : byte == 0xFF          ? ValidateFFInstr
         // rex prefix (0x4?)
       : (byte & ~0xF) == 0x40 ? ValidateRexPrefix
         // operand size prefix
       : byte == 0x66          ? ValidateOperandSizePrefix
         // everything else is invalid
       : ValidateUnknownInstruction;
  // clang-format on
}

constexpr std::array<validate_fn, 256> kValidateFunctions =
    base::make_array<256>(GetValidateFunction);

const uint8_t* ValidateRexPrefix(const uint8_t* pc, Prefixes prefixes,
                                 ValidationContext* context) {
  DCHECK_EQ(0x40, pc[0] & ~0xF);
  prefixes.rex_w = (pc[0] & 0x08) != 0;
  validate_fn fn = kValidateFunctions[pc[1]];
  return fn(pc + 1, prefixes, context);
}

const uint8_t* ValidateOperandSizePrefix(const uint8_t* pc, Prefixes prefixes,
                                         ValidationContext* context) {
  prefixes.operand_size = true;
  validate_fn fn = kValidateFunctions[pc[1]];
  return fn(pc + 1, prefixes, context);
}

}  // namespace

bool AssemblyValidator::Validate() {
  // Make a copy of the bytes, and add 16 bytes of padding, filled with 0xCC.
  // This ensures that within the normal instructions we can read out-of-bounds
  // by 16 bytes.
  OwnedVector<uint8_t> bytes = OwnedVector<uint8_t>::New(bytes_.size() + 16);
  memcpy(bytes.begin(), bytes_.begin(), bytes_.size());
  memset(bytes.begin() + bytes_.size(), 0xCC, 16);

  const uint8_t* pc = bytes.begin();
  const uint8_t* end = pc + bytes_.size();
  TRACE("validating %p,+%zu\n", pc, end - pc);
  ValidationContext context;
  do {
    TRACE("%p%s\n", pc, context.reachable ? "" : " *");
    validate_fn fn = kValidateFunctions[*pc];
    pc = fn(pc, Prefixes{}, &context);
  } while (pc != nullptr && pc < end);
  if (pc != end) {
    TRACE("Didn't hit end of instruction stream (%p != %p)\n", pc, end);
    return false;
  }
  if (context.reachable) {
    TRACE("Fall-through detected.\n");
    return false;
  }

  if (context.inner_jump_targets.empty()) return true;
  std::sort(context.inner_jump_targets.begin(),
            context.inner_jump_targets.end());
  context.inner_jump_targets.emplace_back(nullptr);
  auto jump_target_it = context.inner_jump_targets.begin();

  context.reachable = true;
  context.validating = true;
  pc = bytes.begin();
  do {
    TRACE("%p%s\n", pc, context.reachable ? "" : " *");
    DCHECK_LE(pc, end);
    while (V8_UNLIKELY(*jump_target_it == pc)) {
      context.reachable = true;
      TRACE("validated jump target %p\n", pc);
      ++jump_target_it;
      DCHECK_GT(context.inner_jump_targets.end(), jump_target_it);
    }
    validate_fn fn = kValidateFunctions[*pc];
    pc = fn(pc, Prefixes{}, &context);
  } while (pc < end);
  if (jump_target_it != context.inner_jump_targets.end() - 1) {
    TRACE("%zu jump targets not validated.\n",
          context.inner_jump_targets.end() - 1 - jump_target_it);
    return false;
  }
  if (context.reachable) {
    TRACE("fall-through detected.\n");
    return false;
  }
  return true;
}

#undef TRACE
#undef INVALID_IF
#undef VEX_INSTRUCTIONS

}  // namespace internal
}  // namespace v8
