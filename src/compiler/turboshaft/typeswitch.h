// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_TYPESWITCH_H_
#define V8_COMPILER_TURBOSHAFT_TYPESWITCH_H_

#include "src/compiler/turboshaft/assembler.h"

namespace v8::internal::compiler::turboshaft {

#include "src/compiler/turboshaft/define-assembler-macros.inc"

namespace detail {

template <typename A>
struct AssemblerWrapper {
  using assembler_t = A;

  AssemblerWrapper(assembler_t& assembler, Factory* factory)
      : assembler_(assembler), factory_(factory) {}

  inline assembler_t& operator()() { return assembler_; }

  inline Factory* factory() { return factory_; }

  assembler_t assembler_;
  Factory* factory_;
};

}  // namespace detail

class MatchState {
 public:
  MatchState() : value_() {}

  template <typename T>
    requires(std::is_base_of_v<HeapObject, typename T::type>)
  static MatchState FromValue(T value) {
    return MatchState{value};
  }

  template <typename... Ts>
    requires(std::is_base_of_v<HeapObject, Ts> && ...)
  static MatchState FromValue(V<Union<Ts...>> value) {
    return MatchState{V<HeapObject>::Cast(value)};
  }

  V<HeapObject> value() { return value_; }

  template <typename A>
  V<Map> map(detail::AssemblerWrapper<A>& Asm) {
    if (!map_.has_value()) {
      map_ = __ LoadMapField(value_);
    }
    return map_.value();
  }

  template <typename A>
  V<Word32> instance_type(detail::AssemblerWrapper<A>& Asm) {
    if (!instance_type_.has_value()) {
      instance_type_ = __ LoadInstanceTypeField(map(Asm));
    }
    return instance_type_.value();
  }

 private:
  explicit MatchState(V<HeapObject> value) : value_(value) {}

  V<HeapObject> value_;
  OptionalV<Map> map_;
  OptionalV<Word32> instance_type_;
};

template <typename T>
struct MatchCase;

template <>
struct MatchCase<Smi> {
  static constexpr bool kIsSmiCase = true;

  template <typename A>
  static void Match(A& Asm, MatchState& state, Block* block) {
    // Nothing to do here, as Smi has special handling in TypeswitchBuilder.
  }
};

template <>
struct MatchCase<HeapNumber> {
  template <typename A>
  static void Match(A& Asm, MatchState& state, Block* target) {
    __ GotoIf(__ TaggedEqual(state.map(Asm),
                             __ HeapConstant(Asm.factory()->heap_number_map())),
              target);
  }
};

template <>
struct MatchCase<String> {
  template <typename A>
  static void Match(A& Asm, MatchState& state, Block* target) {
#if V8_STATIC_ROOTS_BOOL
    V<Word32> is_string = __ IsStringMap(state.map(Asm));
#else
    V<Word32> instance_type = state.instance_type(Asm);
    V<Word32> is_string =
        __ Uint32LessThan(instance_type, FIRST_NONSTRING_TYPE);
#endif
    __ GotoIf(is_string, target);
  }
};

template <>
struct MatchCase<Oddball> {
  template <typename A>
  static void Match(A& Asm, MatchState& state, Block* target) {
    __ GotoIf(__ Word32Equal(state.instance_type(Asm), ODDBALL_TYPE), target);
  }
};

template <>
struct MatchCase<JSReceiver> {
  template <typename A>
  static void Match(A& Asm, MatchState& state, Block* target) {
    V<Word32> i = state.instance_type(Asm);
    V<Word32> cond =
        __ Word32BitwiseAnd(__ Uint32LessThanOrEqual(FIRST_JS_RECEIVER_TYPE, i),
                            __ Uint32LessThanOrEqual(i, LAST_JS_RECEIVER_TYPE));
    __ GotoIf(cond, target);
  }
};

template <>
struct MatchCase<Symbol> {
  template <typename A>
  static void Match(A& Asm, MatchState& state, Block* target) {
#if V8_STATIC_ROOTS_BOOL
    V<Word32> is_symbol = __ IsSymbolMap(state.map(Asm));
#else
    V<Word32> instance_type = state.instance_type(Asm);
    V<Word32> is_symbol = __ Word32Equal(instance_type, SYMBOL_TYPE);

#endif
    __ GotoIf(is_symbol, target);
  }
};

template <>
struct MatchCase<Object> {
  template <typename A>
  static void Match(A& Asm, MatchState& state, Block* target) {
    __ Goto(target);
  }
};

template <>
struct MatchCase<Undefined> {
  template <typename A>
  static void Match(A& Asm, MatchState& state, Block* target) {
    __ GotoIf(__ TaggedEqual(state.map(Asm),
                             __ HeapConstant(Asm.factory()->undefined_map())),
              target);
  }
};

template <>
struct MatchCase<BigInt> {
  template <typename A>
  static void Match(A& Asm, MatchState& state, Block* target) {
    __ GotoIf(__ TaggedEqual(state.map(Asm),
                             __ HeapConstant(Asm.factory()->bigint_map())),
              target);
  }
};

template <typename... Ts>
struct MatchCase<Union<Ts...>> {
  static constexpr bool kIsSmiCase = (MatchCase<Ts>::kIsSmiCase || ...);

  template <typename Assembler>
  static void Match(Assembler& Asm, MatchState& state, Block* target) {
    std::initializer_list<int> _{
        (MatchCase<Ts>::Match(Asm, state, target), 0)...};
  }
};

namespace detail {
template <typename T, typename = void>
struct TestIsSmiCase : std::false_type {};

template <typename T>
struct TestIsSmiCase<T, std::void_t<decltype(MatchCase<T>::kIsSmiCase)>>
    : std::true_type {};
}  // namespace detail

template <typename A>
class TypeswitchBuilder {
  enum ControlState : int {
    kUninitialized = -3,
    kCollectCases = -2,
    kEmitBranches = -1,
    // NOTE: non-negative values are used for case numbers.
  };

  struct Case {
    int ref;
    Block* block;
  };

 public:
  using assembler_t = A;

  template <typename T>
  TypeswitchBuilder(assembler_t& assembler, PipelineData* data, V<T> value)
      : assembler_(assembler), data_(data), value_(value) {
    if constexpr (std::is_base_of_v<HeapObject, T>) {
      state_ = MatchState::FromValue(value);
      can_be_smi_ = false;
    } else if constexpr (std::is_same_v<Object, T>) {
      state_ = MatchState::FromValue(V<HeapObject>::Cast(value));
      can_be_smi_ = true;
    } else {
      static_assert(std::is_base_of_v<HeapObject, T>,
                    "Cannot TYPESWITCH over this type");
    }
  }

  template <typename T>
  std::pair<bool, T> BeginCase(int case_ref) {
    if (control_state_ == ControlState::kUninitialized) {
      UNREACHABLE();
    } else if (control_state_ == ControlState::kCollectCases) {
      cases_.emplace_back(case_ref, assembler_.NewBlock());
      if (smi_target_ == nullptr &&
          detail::TestIsSmiCase<typename T::type>::value) {
        smi_target_ = cases_.back().block;
      }
      return {false, T::Invalid()};
    } else if (control_state_ == ControlState::kEmitBranches) {
      detail::AssemblerWrapper<assembler_t> Asm(assembler_,
                                                data_->isolate()->factory());
      auto it =
          std::find_if(cases_.begin(), cases_.end(),
                       [case_ref](const Case& c) { return c.ref == case_ref; });
      DCHECK_NE(it, cases_.end());
      MatchCase<typename T::type>::Match(Asm, state_, it->block);
      return {false, T::Cast(value_)};
    }
    if (cases_[control_state_].ref == case_ref) {
      // Emit this block.
      const bool bound = assembler_.Bind(cases_[control_state_].block);
      if (!bound) FATAL("CASE of TYPESWITCH is unreachable");
      return {true, T::Cast(state_.value())};
    }
    return {false, T::Invalid()};
  }

  void EndCase(int case_ref) {
    DCHECK_NOT_NULL(exit_block_);
    if (assembler_.current_block() == nullptr) return;
    assembler_.Goto(exit_block_);
  }

  bool NextState() {
    ++control_state_;
    if (control_state_ == ControlState::kCollectCases) return true;
    if (control_state_ == ControlState::kEmitBranches) {
      DCHECK_NULL(exit_block_);
      exit_block_ = assembler_.NewBlock();

      // We explicitly handle smi case here if applicable.
      if (can_be_smi_) {
        if (!smi_target_) smi_target_ = exit_block_;
        assembler_.GotoIf(assembler_.IsSmi(value_), smi_target_);
      }
      return true;
    }
    if (control_state_ >= static_cast<int>(cases_.size())) {
      // We are done emitting cases. Bind the exit block and terminate the loop.
      assembler_.Bind(exit_block_);
      return false;
    }

    // Otherwise we are emitting the code for cases_[control_state_].
    if (control_state_ == 0) {
      // Before the first case, we emit a jump to the exit block if the
      // TYPESWITCH is not exhaustive.
      if (!assembler_.generating_unreachable_operations()) {
        assembler_.Goto(exit_block_);
      }
    }
    return true;
  }

 private:
  assembler_t& assembler_;
  PipelineData* data_;
  OpIndex value_;
  bool can_be_smi_;
  MatchState state_;
  int control_state_ = ControlState::kUninitialized;
  base::SmallVector<Case, 8> cases_;
  Block* smi_target_ = nullptr;
  Block* exit_block_ = nullptr;
};

#include "src/compiler/turboshaft/undef-assembler-macros.inc"

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_TYPESWITCH_H_
