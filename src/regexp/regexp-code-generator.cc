// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/regexp/regexp-code-generator.h"

#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>

#include "src/codegen/label.h"
#include "src/codegen/macro-assembler.h"
#include "src/common/globals.h"
#include "src/execution/isolate.h"
#include "src/objects/fixed-array-inl.h"
#include "src/regexp/regexp-bytecode-iterator-inl.h"
#include "src/regexp/regexp-bytecodes-inl.h"

namespace v8 {
namespace internal {

#define __ masm_->

RegExpCodeGenerator::RegExpCodeGenerator(
    Isolate* isolate, RegExpMacroAssembler* masm,
    DirectHandle<TrustedByteArray> bytecode)
    : isolate_(isolate),
      zone_(isolate_->allocator(), ZONE_NAME),
      masm_(masm),
      bytecode_(bytecode),
      iter_(bytecode_),
      labels_(zone_.AllocateArray<Label>(bytecode_->length())),
      jump_targets_(bytecode_->length(), &zone_),
      has_unsupported_bytecode_(false) {}

RegExpCodeGenerator::Result RegExpCodeGenerator::Assemble(
    DirectHandle<String> source, RegExpFlags flags) {
  USE(isolate_);
  USE(masm_);
  PreVisitBytecodes();
  iter_.reset();
  VisitBytecodes();
  if (has_unsupported_bytecode_) return Result::UnsupportedBytecode();
  DirectHandle<Code> code = CheckedCast<Code>(masm_->GetCode(source, flags));
  return Result{code};
}

template <typename Operands, typename Operands::Operand Operand>
auto RegExpCodeGenerator::GetArgumentValue(const uint8_t* pc) const {
  constexpr RegExpBytecodeOperandType op_type = Operands::Type(Operand);
  auto value = Operands::template Get<Operand>(pc);

  // If the operand is a Label, we return the Label created during the first
  // pass instead of an offset to the bytecode.
  if constexpr (op_type == ReBcOpType::kLabel) {
    return GetLabel(value);
  } else {
    return value;
  }
}

// Calls |func| passing all operand ids (except paddings) as a template
// parameter pack.
template <typename Operands, typename Func>
void DispatchByOperand(Func&& func) {
  constexpr auto filtered_ops = Operands::GetOperandsTuple();
  std::apply([&](auto... ops) { func.template operator()<ops.value...>(); },
             filtered_ops);
}

template <typename Operands>
auto RegExpCodeGenerator::GetArgumentValuesAsTuple(const uint8_t* pc) const {
  constexpr auto filtered_ops = Operands::GetOperandsTuple();
  return std::apply(
      [&](auto... ops) {
        return std::make_tuple(GetArgumentValue<Operands, ops.value>(pc)...);
      },
      filtered_ops);
}

#define FIRST_ARG(arg1, ...) arg1
#define IS_VA_EMPTY(...) FIRST_ARG(__VA_OPT__(0, ) 1)

#define VISIT(Name, ...)                                                       \
  template <>                                                                  \
  void RegExpCodeGenerator::Visit<RegExpBytecode::k##Name>() {                 \
    VISIT_COMMENT(#Name);                                                      \
    using Operands [[maybe_unused]] =                                          \
        RegExpBytecodeOperands<RegExpBytecode::k##Name>;                       \
    const uint8_t* pc [[maybe_unused]] = iter_.current_address();              \
    __VA_OPT__(auto argument_tuple = GetArgumentValuesAsTuple<Operands>(pc);   \
               static_assert(std::tuple_size_v<decltype(argument_tuple)> ==    \
                                 Operands::kCount,                             \
                             "Number of arguments to VISIT doesn't match the " \
                             "bytecodes operands count");                      \
               auto [__VA_ARGS__] = argument_tuple;)                           \
    static_assert((IS_VA_EMPTY(__VA_ARGS__) == 1) == (Operands::kCount == 0),  \
                  "Number of arguments to VISIT doesn't match the bytecodes "  \
                  "operands count");

#ifdef V8_CODE_COMMENTS

#define VISIT_COMMENT(bc)                                                  \
  std::stringstream comment_stream;                                        \
  comment_stream << std::hex << iter_.current_offset() << std::dec << ": " \
                 << bc;                                                    \
  ASM_CODE_COMMENT_STRING(NativeMasm(), comment_stream.str())
#else
#define VISIT_COMMENT(bc)
#endif

#define GENERATE_VISIT_METHOD(Name, Enum, OperandsTuple, Types)       \
  template <>                                                         \
  void RegExpCodeGenerator::Visit<RegExpBytecode::k##Name>() {        \
    using Operands = RegExpBytecodeOperands<RegExpBytecode::k##Name>; \
    const uint8_t* pc = iter_.current_address();                      \
    VISIT_COMMENT(#Name);                                             \
                                                                      \
    DispatchByOperand<Operands>([&]<auto... operand_ids>() {          \
      __ Name(GetArgumentValue<Operands, operand_ids>(pc)...);        \
    });                                                               \
  }

BASIC_BYTECODE_LIST(GENERATE_VISIT_METHOD)

#undef GENERATE_VISIT_METHOD

// clang-format can't cope with the VISIT format.
// clang-format off

VISIT(Backtrack, return_code)
  USE(return_code);  // Intentionally ignored. Only used in the interpreter.
  __ Backtrack();
}

namespace {

// Convert the 16-byte (128 bit) |table_data| to a 128-byte ByteArray. Every bit
// in |table_data| is translated to its own byte (set to 0 or 1) in the
// ByteArray .
Handle<ByteArray> CreateBitTableByteArray(Isolate* isolate,
                                          const uint8_t* table_data) {
  Handle<ByteArray> table =
      isolate->factory()->NewByteArray(RegExpMacroAssembler::kTableSize);
  for (int i = 0; i < RegExpMacroAssembler::kTableSize / kBitsPerByte; i++) {
    uint8_t byte = table_data[i];
    for (int j = 0; j < kBitsPerByte; j++) {
      bool bit_set = (byte & (1 << j)) != 0;
      table->set(i * kBitsPerByte + j, bit_set);
    }
  }
  return table;
}

}  // namespace

VISIT(CheckBitInTable, on_bit_set, table_data)
  Handle<ByteArray> table = CreateBitTableByteArray(isolate_, table_data);
  __ CheckBitInTable(table, on_bit_set);
}

VISIT(LoadCurrentCharacterUnchecked, cp_offset)
  static constexpr int kChars = 1;
  __ LoadCurrentCharacterImpl(cp_offset, nullptr, false, kChars, kChars);
}

VISIT(Load2CurrentChars, cp_offset, on_failure)
  static constexpr int kChars = 2;
  __ LoadCurrentCharacterImpl(cp_offset, on_failure, true, kChars, kChars);
}

VISIT(Load2CurrentCharsUnchecked, cp_offset)
  static constexpr int kChars = 2;
  __ LoadCurrentCharacterImpl(cp_offset, nullptr, false, kChars, kChars);
}

VISIT(Load4CurrentChars, cp_offset, on_failure)
  static constexpr int kChars = 4;
  __ LoadCurrentCharacterImpl(cp_offset, on_failure, true, kChars, kChars);
}

VISIT(Load4CurrentCharsUnchecked, cp_offset)
  static constexpr int kChars = 4;
  __ LoadCurrentCharacterImpl(cp_offset, nullptr, false, kChars, kChars);
}

VISIT(Check4Chars, characters, on_equal)
  __ CheckCharacter(characters, on_equal);
}

VISIT(CheckNot4Chars, characters, on_not_equal)
  __ CheckNotCharacter(characters, on_not_equal);
}

VISIT(AndCheck4Chars, characters, mask, on_equal)
  __ CheckCharacterAfterAnd(characters, mask, on_equal);
}

VISIT(AdvanceCpAndGoto, by, on_goto)
  __ AdvanceCurrentPosition(by);
  __ GoTo(on_goto);
}

VISIT(CheckNotBackRef, start_reg, on_not_equal)
  __ CheckNotBackReference(start_reg, false, on_not_equal);
}

VISIT(CheckNotBackRefNoCase, start_reg, on_not_equal)
  __ CheckNotBackReferenceIgnoreCase(start_reg, false, false, on_not_equal);
}

VISIT(CheckNotBackRefNoCaseUnicode, start_reg, on_not_equal)
  __ CheckNotBackReferenceIgnoreCase(start_reg, false, true, on_not_equal);
}

VISIT(CheckNotBackRefBackward, start_reg, on_not_equal)
  __ CheckNotBackReference(start_reg, true, on_not_equal);
}

VISIT(CheckNotBackRefNoCaseBackward, start_reg, on_not_equal)
  __ CheckNotBackReferenceIgnoreCase(start_reg, true, false, on_not_equal);
}

VISIT(CheckNotBackRefNoCaseUnicodeBackward, start_reg, on_not_equal)
  __ CheckNotBackReferenceIgnoreCase(start_reg, true, true, on_not_equal);
}

VISIT(CheckNotRegsEqual, reg1, reg2, on_not_equal)
  // Unused bytecode.
  UNREACHABLE();
  // Make the compiler happy.
  USE(reg1);
  USE(reg2);
  USE(on_not_equal);
}

// clang-format on

template <RegExpBytecode bc>
void RegExpCodeGenerator::Visit() {
  if (v8_flags.trace_regexp_assembler) {
    std::cout << "RegExp Code Generator: Unsupported Bytecode "
              << RegExpBytecodes::Name(bc) << std::endl;
  }
  has_unsupported_bytecode_ = true;
}

void RegExpCodeGenerator::PreVisitBytecodes() {
  iter_.ForEachBytecode([&]<RegExpBytecode bc>() {
    using Operands = RegExpBytecodeOperands<bc>;
    auto ensure_label = [&]<auto operand>() {
      const uint8_t* pc = iter_.current_address();
      uint32_t offset = Operands::template Get<operand>(pc);
      if (!jump_targets_.Contains(offset)) {
        jump_targets_.Add(offset);
        Label* label = &labels_[offset];
        new (label) Label();
      }
    };
    Operands::template ForEachOperandOfType<RegExpBytecodeOperandType::kLabel>(
        ensure_label);
  });
}

void RegExpCodeGenerator::VisitBytecodes() {
  for (; !iter_.done() && !has_unsupported_bytecode_; iter_.advance()) {
    if (jump_targets_.Contains(iter_.current_offset())) {
      __ Bind(&labels_[iter_.current_offset()]);
    }
    RegExpBytecodes::DispatchOnBytecode(
        iter_.current_bytecode(), [this]<RegExpBytecode bc>() { Visit<bc>(); });
  }
}

Label* RegExpCodeGenerator::GetLabel(uint32_t offset) const {
  DCHECK(jump_targets_.Contains(offset));
  return &labels_[offset];
}

MacroAssembler* RegExpCodeGenerator::NativeMasm() {
  MacroAssembler* masm = masm_->masm();
  DCHECK_NOT_NULL(masm);
  return masm;
}

}  // namespace internal
}  // namespace v8
