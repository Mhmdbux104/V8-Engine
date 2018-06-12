// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_WASM_ASSEMBLER_H_
#define V8_WASM_WASM_ASSEMBLER_H_

#include "src/macro-assembler.h"
#include "src/wasm/wasm-code-manager.h"

namespace v8 {
namespace internal {
namespace wasm {

class WasmAssembler : public TurboAssembler {
  // {WasmAssembler} is never used during snapshot generation, and it's code
  // must be independent of the code range of any isolate anyway. So just use
  // this default {IsolateData} for each {WasmAssembler}.
  static constexpr IsolateData GetDefaultIsolateData() {
#if V8_TARGET_ARCH_X64 || V8_TARGET_ARCH_ARM64
    return IsolateData(kSerializerDisabled, kNullAddress);
#else
    return IsolateData(kSerializerDisabled);
#endif
  }

 public:
  WasmAssembler() : WasmAssembler(kNullAddress, 0) {}

  // Instantiate a WasmAssembler for patching.
  explicit WasmAssembler(Address slot_addr, int size = 256)
      : TurboAssembler(GetDefaultIsolateData(),
                       reinterpret_cast<void*>(slot_addr), size) {}

  // Emit a trampoline to a possibly far away code target.
  inline void EmitJumpTrampoline(Address target) {
#if V8_TARGET_ARCH_X64
    movq(kScratchRegister, static_cast<uint64_t>(target));
    jmp(kScratchRegister);
#elif V8_TARGET_ARCH_IA32
    jmp(target, RelocInfo::NONE);
#elif V8_TARGET_ARCH_ARM64
    UseScratchRegisterScope temps(this);
    Register scratch = temps.AcquireX();
    Mov(scratch, static_cast<uint64_t>(target));
    Br(scratch);
#elif V8_TARGET_ARCH_S390X
    mov(ip, Operand(bit_cast<intptr_t, Address>(target)));
    b(ip);
#else
    UNIMPLEMENTED();
#endif
  }

// The implementation is compact enough to implement it inline here. If it gets
// much bigger, we might want to split it in a separate file per architecture.
#if V8_TARGET_ARCH_X64
  static constexpr int kJumpTableSlotSize = 18;

  void EmitLazyCompileJumpSlot(uint32_t func_index,
                               Address lazy_compile_target) {
    // TODO(clemensh): Try more efficient sequences.
    // Alternative 1:
    // [header]:  mov r10, [lazy_compile_target]
    //            jmp r10
    // [slot 0]:  push [0]
    //            jmp [header]  // pc-relative --> slot size: 10 bytes
    //
    // Alternative 2:
    // [header]:  lea r10, [rip - [header]]
    //            shr r10, 3  // compute index from offset
    //            push r10
    //            mov r10, [lazy_compile_target]
    //            jmp r10
    // [slot 0]:  call [header]
    //            ret   // -> slot size: 5 bytes
    pushq(Immediate(func_index));                           // max 5 bytes
    movq(kScratchRegister, uint64_t{lazy_compile_target});  // max 10 bytes
    jmp(kScratchRegister);                                  // 3 bytes
  }

  inline void EmitJumpSlot(Address target) {
    movq(kScratchRegister, static_cast<uint64_t>(target));
    jmp(kScratchRegister);
  }

  void NopBytes(int bytes) {
    DCHECK_LE(0, bytes);
    Nop(bytes);
  }

#elif V8_TARGET_ARCH_IA32
  static constexpr int kJumpTableSlotSize = 10;

  void EmitLazyCompileJumpSlot(uint32_t func_index,
                               Address lazy_compile_target) {
    push(Immediate(func_index));                // max 5 bytes
    jmp(lazy_compile_target, RelocInfo::NONE);  // 5 bytes
  }

  inline void EmitJumpSlot(Address target) { jmp(target, RelocInfo::NONE); }

  void NopBytes(int bytes) {
    DCHECK_LE(0, bytes);
    Nop(bytes);
  }

#elif V8_TARGET_ARCH_ARM
  static constexpr int kJumpTableSlotSize = 4 * kInstrSize;

  void EmitLazyCompileJumpSlot(uint32_t func_index,
                               Address lazy_compile_target) {
    // Load function index to r4.
    // This generates <= 3 instructions: ldr, const pool start, constant
    Move32BitImmediate(r4, Operand(func_index));
    // Jump to {lazy_compile_target}.
    int offset =
        lazy_compile_target - reinterpret_cast<Address>(pc_) - kPcLoadDelta;
    DCHECK_EQ(0, offset % kInstrSize);
    DCHECK_LT(offset, 1 << 26);   // 26 bit imm
    b(offset);                    // 1 instr
    CheckConstPool(true, false);  // force emit of const pool
  }

  void EmitJumpSlot(Address target) {
    int offset = target - reinterpret_cast<Address>(pc_) - kPcLoadDelta;
    DCHECK_EQ(0, offset % kInstrSize);
    DCHECK_LT(offset, 1 << 26);  // 26 bit imm
    b(offset);
  }

  void NopBytes(int bytes) {
    DCHECK_LE(0, bytes);
    DCHECK_EQ(0, bytes % kInstrSize);
    for (; bytes > 0; bytes -= kInstrSize) {
      nop();
    }
  }

#elif V8_TARGET_ARCH_ARM64
  static constexpr int kJumpTableSlotSize = 3 * kInstructionSize;

  void EmitLazyCompileJumpSlot(uint32_t func_index,
                               Address lazy_compile_target) {
    Mov(w8, func_index);  // max. 2 instr
    int64_t offset = lazy_compile_target - reinterpret_cast<Address>(pc_);
    DCHECK_EQ(0, offset % kInstructionSize);
    DCHECK_LT(offset, int64_t{1} << (26 + kInstructionSize));  // 26 bit imm
    b(static_cast<int>(offset >> kInstructionSizeLog2));       // 1 instr
  }

  inline void EmitJumpSlot(Address target) {
    int64_t offset = target - reinterpret_cast<Address>(pc_);
    DCHECK_EQ(0, offset % kInstructionSize);
    DCHECK_LT(offset, int64_t{1} << (26 + kInstructionSize));  // 26 bit imm
    b(static_cast<int>(offset >> kInstructionSizeLog2));
  }

  void NopBytes(int bytes) {
    DCHECK_LE(0, bytes);
    DCHECK_EQ(0, bytes % kInstructionSize);
    for (; bytes > 0; bytes -= kInstructionSize) {
      Nop();
    }
  }

#else
  static constexpr int kJumpTableSlotSize = 1;

  void EmitLazyCompileJumpSlot(uint32_t func_index,
                               Address lazy_compile_target) {
    UNIMPLEMENTED();
  }

  inline void EmitJumpSlot(Address target) { UNIMPLEMENTED(); }

  void NopBytes(int bytes) {
    DCHECK_LE(0, bytes);
    UNIMPLEMENTED();
  }
#endif

  static void PatchJumpTableSlot(Address slot, Address new_target,
                                 WasmCode::FlushICache flush_i_cache) {
    WasmAssembler wasm_asm(slot);
    wasm_asm.EmitJumpSlot(new_target);
    wasm_asm.NopBytes(kJumpTableSlotSize - wasm_asm.pc_offset());
    if (flush_i_cache) {
      Assembler::FlushICache(slot, kJumpTableSlotSize);
    }
  }
};

}  // namespace wasm
}  // namespace internal
}  // namespace v8

#endif  // V8_WASM_WASM_ASSEMBLER_H_
