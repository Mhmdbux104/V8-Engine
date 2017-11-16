// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_BASELINE_LIFTOFF_ASSEMBLER_H_
#define V8_WASM_BASELINE_LIFTOFF_ASSEMBLER_H_

#include <memory>

// Clients of this interface shouldn't depend on lots of compiler internals.
// Do not include anything from src/compiler here!
#include "src/base/bits.h"
#include "src/frames.h"
#include "src/macro-assembler.h"
#include "src/wasm/function-body-decoder.h"
#include "src/wasm/wasm-module.h"
#include "src/wasm/wasm-opcodes.h"
#include "src/wasm/wasm-value.h"

// Include platform specific definitions.
#if V8_TARGET_ARCH_IA32
#include "src/wasm/baseline/ia32/liftoff-assembler-ia32-defs.h"
#elif V8_TARGET_ARCH_X64
#include "src/wasm/baseline/x64/liftoff-assembler-x64-defs.h"
#elif V8_TARGET_ARCH_ARM64
#include "src/wasm/baseline/arm64/liftoff-assembler-arm64-defs.h"
#elif V8_TARGET_ARCH_ARM
#include "src/wasm/baseline/arm/liftoff-assembler-arm-defs.h"
#elif V8_TARGET_ARCH_PPC
#include "src/wasm/baseline/ppc/liftoff-assembler-ppc-defs.h"
#elif V8_TARGET_ARCH_MIPS
#include "src/wasm/baseline/mips/liftoff-assembler-mips-defs.h"
#elif V8_TARGET_ARCH_MIPS64
#include "src/wasm/baseline/mips64/liftoff-assembler-mips64-defs.h"
#elif V8_TARGET_ARCH_S390
#include "src/wasm/baseline/s390/liftoff-assembler-s390-defs.h"
#else
#error Unsupported architecture.
#endif

namespace v8 {
namespace internal {
namespace wasm {

// Forward declarations.
struct ModuleEnv;

constexpr ValueType kWasmPtrSizeInt = sizeof(void*) == 8 ? kWasmI64 : kWasmI32;

// This enum and the helper {is_valid_reg_class} need to be defined outside of
// the LiftoffAssembler, such that they can be used in constexpr contexts inside
// of the LiftoffAssembler (such as static_assert).
enum LiftoffRegClass { kLiftoffNoReg, kLiftoffGpReg, kLiftoffFpReg };

static inline constexpr bool is_valid_reg_class(LiftoffRegClass rc) {
  return rc == kLiftoffGpReg || rc == kLiftoffFpReg;
}

class LiftoffAssembler : public TurboAssembler {
 public:
  using RegClass = LiftoffRegClass;
  static constexpr RegClass kGpReg = kLiftoffGpReg;
  static constexpr RegClass kFpReg = kLiftoffFpReg;
  static constexpr RegClass kNoReg = kLiftoffNoReg;

  // {Reg<C>} is {Register} for {C == kGpReg}, {DoubleRegister} for {C ==
  // kFpReg} and does not exist for other values of C.
  template <RegClass rc>
  using Reg = typename std::enable_if<
      is_valid_reg_class(rc),
      typename std::conditional<rc == kGpReg, Register,
                                DoubleRegister>::type>::type;

  template <typename RegType>
  static constexpr bool is_valid_reg_type =
      std::is_same<Reg<kGpReg>, RegType>::value ||
      std::is_same<Reg<kFpReg>, RegType>::value;

  // The inverse of Reg<C>: reg_class<Reg<C>> == C.
  template <typename RegT>
  static constexpr
      typename std::enable_if<is_valid_reg_type<RegT>, RegClass>::type
          reg_class = std::is_same<Reg<kGpReg>, RegT>::value ? kGpReg : kFpReg;

  // kCacheRegs<rc>: RegList of cache registers for RegClass rc.
  template <RegClass rc>
  static constexpr
      typename std::enable_if<is_valid_reg_class(rc), RegList>::type
          kCacheRegs = rc == kGpReg ? kLiftoffAssemblerGpCacheRegs
                                    : kLiftoffAssemblerFpCacheRegs;

  static constexpr RegClass reg_class_for(ValueType type) {
    switch (type) {
      case kWasmI32:
        return kGpReg;
      case kWasmF32:
      case kWasmF64:
        return kFpReg;
      default:
        return kNoReg;
    }
  }

  template <RegClass rc>
  class PinnedRegScope {
   public:
    using Reg = Reg<rc>;

    PinnedRegScope() : pinned_regs_(0) {}
    explicit PinnedRegScope(RegList regs) : pinned_regs_(regs) {}

    Reg pin(Reg reg) {
      pinned_regs_ |= reg.bit();
      return reg;
    }

    RegList pinned_regs() const { return pinned_regs_; }
    bool has(Reg reg) const { return (pinned_regs_ & reg.bit()) != 0; }

   private:
    RegList pinned_regs_ = 0;
  };
  static_assert(IS_TRIVIALLY_COPYABLE(PinnedRegScope<kGpReg>) &&
                    IS_TRIVIALLY_COPYABLE(PinnedRegScope<kFpReg>),
                "PinnedRegScope can be passed by value");

  class VarState {
   public:
    enum Location { kStack, kGpRegister, kFpRegister, kConstant };

    VarState() : loc_(kStack) {}
    explicit VarState(Register r) : loc_(kGpRegister), gp_reg_(r) {}
    explicit VarState(DoubleRegister r) : loc_(kFpRegister), fp_reg_(r) {}
    explicit VarState(WasmValue constant)
        : loc_(kConstant), constant_(constant) {}

    bool operator==(const VarState& other) const {
      if (loc_ != other.loc_) return false;
      switch (loc_) {
        case kStack:
          return true;
        case kGpRegister:
          return gp_reg_ == other.gp_reg_;
        case kFpRegister:
          return fp_reg_ == other.fp_reg_;
        case kConstant:
          return constant_ == other.constant_;
      }
      UNREACHABLE();
    }

    bool is_stack() const { return loc_ == kStack; }
    bool is_gp_reg() const { return loc_ == kGpRegister; }
    bool is_fp_reg() const { return loc_ == kFpRegister; }
    bool is_reg() const { return is_gp_reg() || is_fp_reg(); }
    bool is_const() const { return loc_ == kConstant; }

    template <RegClass rc>
    bool is() const {
      static_assert(is_valid_reg_class(rc), "illegal instantiation");
      return rc == kGpReg ? is_gp_reg() : is_fp_reg();
    }

    Location loc() const { return loc_; }

    WasmValue constant() const {
      DCHECK_EQ(loc_, kConstant);
      return constant_;
    }
    Register gp_reg() const {
      DCHECK_EQ(loc_, kGpRegister);
      return gp_reg_;
    }
    DoubleRegister fp_reg() const {
      DCHECK_EQ(loc_, kFpRegister);
      return fp_reg_;
    }

    // Specializations below.
    template <RegClass rc>
    inline Reg<rc> reg() const;

   private:
    Location loc_;

    union {
      Register gp_reg_;
      DoubleRegister fp_reg_;
      WasmValue constant_;
    };
  };

  static_assert(IS_TRIVIALLY_COPYABLE(VarState),
                "VarState should be trivially copyable");
  // TODO(clemensh): Use WasmRawValue in Release mode to make the size <= 2 *
  // sizeof(uint64_t).
  static_assert(sizeof(VarState) <= 4 * sizeof(uint64_t),
                "VarState should be compact");

  template <RegClass rc>
  class RegfileState {
    static_assert(is_valid_reg_class(rc), "illegal instantiation");
    using Reg = typename LiftoffAssembler::Reg<rc>;

    static_assert(
        base::bits::CountPopulation(kCacheRegs<rc>) >= 2,
        "We need at least two cache registers to execute binary operations");

   public:
    // Allow default construction, move construction and move assignment.
    RegfileState() = default;
    RegfileState(RegfileState&&) = default;
    RegfileState& operator=(RegfileState&&) = default;

    // Use this method if you need to create a copy of a RegfileState.
    void CopyFrom(const RegfileState& other) { *this = other; }

    bool has_unused_register(PinnedRegScope<rc> pinned_scope = {}) const {
      RegList available_regs =
          kCacheRegs<rc> & ~used_registers_ & ~pinned_scope.pinned_regs();
      return available_regs != 0;
    }

    Reg unused_register(PinnedRegScope<rc> pinned_scope = {}) const {
      RegList available_regs =
          kCacheRegs<rc> & ~used_registers_ & ~pinned_scope.pinned_regs();
      Reg reg = Reg::from_code(base::bits::CountTrailingZeros(available_regs));
      DCHECK_EQ(0, used_registers_ & reg.bit());
      return reg;
    }

    void inc_used(Reg reg) {
      used_registers_ |= reg.bit();
      DCHECK_GE(kMaxRegisterCode, reg.code());
      DCHECK_GT(kMaxInt, register_use_count_[reg.code()]);
      ++register_use_count_[reg.code()];
    }

    // Returns whether this was the last use.
    bool dec_used(Reg reg) {
      DCHECK(is_used(reg));
      DCHECK_GE(kMaxRegisterCode, reg.code());
      DCHECK_LT(0, register_use_count_[reg.code()]);
      if (--register_use_count_[reg.code()] == 0) {
        used_registers_ &= ~reg.bit();
        return true;
      }
      return false;
    }

    bool is_used(Reg reg) const {
      DCHECK_GE(kMaxRegisterCode, reg.code());
      bool used = used_registers_ & reg.bit();
      DCHECK_EQ(used, register_use_count_[reg.code()] != 0);
      return used;
    }

    uint32_t get_use_count(Reg reg) const {
      DCHECK_GE(kMaxRegisterCode, reg.code());
      return register_use_count_[reg.code()];
    }

    void clear_used(Reg reg) {
      DCHECK_GE(kMaxRegisterCode, reg.code());
      register_use_count_[reg.code()] = 0;
      used_registers_ &= ~reg.bit();
    }

    bool is_free(Reg reg) const { return !is_used(reg); }

    Reg GetNextSpillReg(PinnedRegScope<rc> scope = {}) {
      uint32_t mask = (1u << (last_spilled_reg_.code() + 1)) - 1;
      RegList unpinned_regs = kCacheRegs<rc> & ~scope.pinned_regs();
      DCHECK_NE(0, unpinned_regs);
      RegList remaining_regs = unpinned_regs & ~mask;
      if (!remaining_regs) remaining_regs = unpinned_regs;
      last_spilled_reg_ =
          Reg::from_code(base::bits::CountTrailingZeros(remaining_regs));
      return last_spilled_reg_;
    }

    Reg get_last_spilled_reg() const { return last_spilled_reg_; }
    void set_last_spilled_reg(Reg reg) { last_spilled_reg_ = reg; }

   private:
    RegList used_registers_ = 0;
    static constexpr int kMaxRegisterCode =
        8 * sizeof(kCacheRegs<rc>) -
        base::bits::CountLeadingZeros(kCacheRegs<rc>);
    uint32_t register_use_count_[kMaxRegisterCode + 1] = {0};
    Reg last_spilled_reg_ = Reg::template from_code<0>();

    // Disallow copy construction. Copy assignment used in {CopyFrom}.
    RegfileState(const RegfileState&) = delete;
    RegfileState& operator=(const RegfileState&) = default;
  };

  // TODO(clemensh): Make this a proper class.
  struct CacheState {
    MOVE_ONLY_WITH_DEFAULT_CONSTRUCTORS(CacheState);

    // TODO(clemensh): Improve memory management here; avoid std::vector.
    std::vector<VarState> stack_state;
    RegfileState<kGpReg> gp;
    RegfileState<kFpReg> fp;
    // TODO(clemensh): Remove stack_base; use ControlBase::stack_depth.
    uint32_t stack_base = 0;

    // TODO(clemensh): Don't copy the full parent state (this makes us N^2).
    void InitMerge(const CacheState& source, uint32_t num_locals,
                   uint32_t arity);

    void Steal(CacheState& source);

    void Split(const CacheState& source);

    uint32_t stack_height() const {
      return static_cast<uint32_t>(stack_state.size());
    }

    // Specializations below.
    template <RegClass rc>
    inline RegfileState<rc>& reg_state();
  };

  explicit LiftoffAssembler(Isolate* isolate);
  ~LiftoffAssembler();

  template <RegClass rc>
  Reg<rc> GetBinaryOpTargetRegister(PinnedRegScope<rc> pinned_regs = {}) {
    auto& slot_lhs = *(cache_state_.stack_state.end() - 2);
    if (slot_lhs.is<rc>() && GetNumUses(slot_lhs.reg<rc>()) == 1) {
      return slot_lhs.reg<rc>();
    }
    auto& slot_rhs = *(cache_state_.stack_state.end() - 1);
    if (slot_rhs.is<rc>() && GetNumUses(slot_rhs.reg<rc>()) == 1) {
      return slot_rhs.reg<rc>();
    }
    return GetUnusedRegister<rc>(pinned_regs);
  }

  template <RegClass rc>
  Reg<rc> PopToRegister(PinnedRegScope<rc> pinned_regs = {}) {
    DCHECK(!cache_state_.stack_state.empty());
    VarState slot = cache_state_.stack_state.back();
    cache_state_.stack_state.pop_back();
    switch (slot.loc()) {
      case VarState::kStack: {
        Reg<rc> reg = GetUnusedRegister<rc>(pinned_regs);
        Fill(reg, cache_state_.stack_height());
        return reg;
      }
      case VarState::kGpRegister:
      case VarState::kFpRegister:
        DCHECK_EQ(slot.loc(),
                  rc == kGpReg ? VarState::kGpRegister : VarState::kFpRegister);
        cache_state_.reg_state<rc>().dec_used(slot.reg<rc>());
        return slot.reg<rc>();
      case VarState::kConstant: {
        Reg<rc> reg = GetUnusedRegister<rc>(pinned_regs);
        LoadConstant(reg, slot.constant());
        return reg;
      }
    }
    UNREACHABLE();
  }

  template <typename Reg>
  void PushRegister(Reg reg) {
    cache_state_.reg_state<reg_class<Reg>>().inc_used(reg);
    cache_state_.stack_state.emplace_back(reg);
  }

  template <typename Reg>
  uint32_t GetNumUses(Reg reg) {
    return cache_state_.reg_state<reg_class<Reg>>().get_use_count(reg);
  }

  template <RegClass rc>
  Reg<rc> GetUnusedRegister(PinnedRegScope<rc> pinned_regs = {}) {
    auto& reg_state = cache_state_.reg_state<rc>();
    if (reg_state.has_unused_register(pinned_regs)) {
      return reg_state.unused_register(pinned_regs);
    }
    return SpillRegister<rc>(pinned_regs);
  }

  void DropStackSlot(VarState* slot) {
    // Free the register, then set the loc to "stack".
    // No need to write back, the value should be dropped.
    switch (slot->loc()) {
      case VarState::kGpRegister:
        cache_state_.gp.dec_used(slot->gp_reg());
        break;
      case VarState::kFpRegister:
        cache_state_.fp.dec_used(slot->fp_reg());
        break;
      default:
        // The only loc we care about is register. Other types don't occupy
        // anything.
        return;
    }
    *slot = VarState();
  }

  void MergeFullStackWith(CacheState&);
  void MergeStackWith(CacheState&, uint32_t arity);

  void Spill(uint32_t index);
  void SpillLocals();

  ////////////////////////////////////
  // Platform-specific part.        //
  ////////////////////////////////////

  inline void ReserveStackSpace(uint32_t);

  inline void LoadConstant(Register, WasmValue);
  inline void LoadConstant(DoubleRegister, WasmValue);
  inline void LoadpFromContext(Register dst, uint32_t offset);
  inline void SpillContext(Register context);
  template <RegClass rc>
  inline void Load(Reg<rc> dst, Register src_addr, Register offset_reg,
                   uint32_t offset_imm, int size, PinnedRegScope<kGpReg> = {});
  template <RegClass rc>
  inline void Store(Register dst_addr, Register offset_reg, uint32_t offset_imm,
                    Reg<rc> src, int size, PinnedRegScope<kGpReg> = {});
  inline void LoadCallerFrameSlot(Register, uint32_t caller_slot_idx);
  inline void LoadCallerFrameSlot(DoubleRegister, uint32_t caller_slot_idx);
  inline void MoveStackValue(uint32_t dst_index, uint32_t src_index, ValueType);

  template <RegClass rc>
  inline void MoveToReturnRegister(Reg<rc>);

  inline void Spill(uint32_t index, Register);
  inline void Spill(uint32_t index, DoubleRegister);
  inline void Spill(uint32_t index, WasmValue);
  inline void Fill(Register, uint32_t index);
  inline void Fill(DoubleRegister, uint32_t index);

  inline void emit_i32_add(Register dst, Register lhs, Register rhs);
  inline void emit_i32_sub(Register dst, Register lhs, Register rhs);
  inline void emit_i32_mul(Register dst, Register lhs, Register rhs);
  inline void emit_i32_and(Register dst, Register lhs, Register rhs);
  inline void emit_i32_ior(Register dst, Register lhs, Register rhs);
  inline void emit_i32_eor(Register dst, Register lhs, Register rhs);

  inline void emit_ptrsize_add(Register dst, Register lhs, Register rhs);

  inline void emit_f32_add(DoubleRegister dst, DoubleRegister lhs,
                           DoubleRegister rhs);
  inline void emit_f32_sub(DoubleRegister dst, DoubleRegister lhs,
                           DoubleRegister rhs);
  inline void emit_f32_mul(DoubleRegister dst, DoubleRegister lhs,
                           DoubleRegister rhs);

  inline void JumpIfZero(Register, Label*);

  ////////////////////////////////////
  // End of platform-specific part. //
  ////////////////////////////////////

  uint32_t num_locals() const { return num_locals_; }
  void set_num_locals(uint32_t num_locals);

  ValueType local_type(uint32_t index) {
    DCHECK_GT(num_locals_, index);
    ValueType* locals =
        num_locals_ <= kInlineLocalTypes ? local_types_ : more_local_types_;
    return locals[index];
  }

  void set_local_type(uint32_t index, ValueType type) {
    ValueType* locals =
        num_locals_ <= kInlineLocalTypes ? local_types_ : more_local_types_;
    locals[index] = type;
  }

  CacheState* cache_state() { return &cache_state_; }

 private:
  uint32_t num_locals_ = 0;
  uint32_t stack_space_ = 0;
  static constexpr uint32_t kInlineLocalTypes = 8;
  union {
    ValueType local_types_[kInlineLocalTypes];
    ValueType* more_local_types_;
  };
  static_assert(sizeof(ValueType) == 1,
                "Reconsider this inlining if ValueType gets bigger");
  CacheState cache_state_;

  template <RegClass rc>
  Reg<rc> SpillRegister(PinnedRegScope<rc> pinned_regs) {
    // Spill one cached value to free a register.
    auto& reg_state = cache_state_.reg_state<rc>();
    Reg<rc> spill_reg = reg_state.GetNextSpillReg(pinned_regs);
    int remaining_uses = reg_state.get_use_count(spill_reg);
    DCHECK_LT(0, remaining_uses);
    for (uint32_t idx = cache_state_.stack_height() - 1;; --idx) {
      DCHECK_GT(cache_state_.stack_height(), idx);
      auto& slot = cache_state_.stack_state[idx];
      if (!slot.is<rc>() || slot.reg<rc>() != spill_reg) continue;
      Spill(idx, spill_reg);
      slot = VarState();
      if (--remaining_uses == 0) break;
    }
    reg_state.clear_used(spill_reg);
    return spill_reg;
  }
};

template <>
inline Register LiftoffAssembler::VarState::reg<LiftoffAssembler::kGpReg>()
    const {
  return gp_reg();
}
template <>
inline DoubleRegister
LiftoffAssembler::VarState::reg<LiftoffAssembler::kFpReg>() const {
  return fp_reg();
}

template <>
inline LiftoffAssembler::RegfileState<LiftoffAssembler::kGpReg>&
LiftoffAssembler::CacheState::reg_state<LiftoffAssembler::kGpReg>() {
  return gp;
}
template <>
inline LiftoffAssembler::RegfileState<LiftoffAssembler::kFpReg>&
LiftoffAssembler::CacheState::reg_state<LiftoffAssembler::kFpReg>() {
  return fp;
}

}  // namespace wasm
}  // namespace internal
}  // namespace v8

// Include platform specific implementation.
#if V8_TARGET_ARCH_IA32
#include "src/wasm/baseline/ia32/liftoff-assembler-ia32.h"
#elif V8_TARGET_ARCH_X64
#include "src/wasm/baseline/x64/liftoff-assembler-x64.h"
#elif V8_TARGET_ARCH_ARM64
#include "src/wasm/baseline/arm64/liftoff-assembler-arm64.h"
#elif V8_TARGET_ARCH_ARM
#include "src/wasm/baseline/arm/liftoff-assembler-arm.h"
#elif V8_TARGET_ARCH_PPC
#include "src/wasm/baseline/ppc/liftoff-assembler-ppc.h"
#elif V8_TARGET_ARCH_MIPS
#include "src/wasm/baseline/mips/liftoff-assembler-mips.h"
#elif V8_TARGET_ARCH_MIPS64
#include "src/wasm/baseline/mips64/liftoff-assembler-mips64.h"
#elif V8_TARGET_ARCH_S390
#include "src/wasm/baseline/s390/liftoff-assembler-s390.h"
#else
#error Unsupported architecture.
#endif

#endif  // V8_WASM_BASELINE_LIFTOFF_ASSEMBLER_H_
