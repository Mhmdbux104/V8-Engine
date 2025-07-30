// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_REGEXP_REGEXP_BYTECODES_INL_H_
#define V8_REGEXP_REGEXP_BYTECODES_INL_H_

#include "src/regexp/regexp-bytecodes.h"
// Include the non-inl header before the rest of the headers.

#include <limits>
#include <type_traits>

namespace v8 {
namespace internal {

template <RegExpBytecodeOperandType>
struct RegExpOperandTypeTraits;

#define DECLARE_BASIC_OPERAND_TYPE_TRAITS(Name, CType)                 \
  template <>                                                          \
  struct RegExpOperandTypeTraits<RegExpBytecodeOperandType::k##Name> { \
    static_assert(!std::is_pointer_v<CType>);                          \
    static constexpr uint8_t kSize = sizeof(CType);                    \
    using kCType = CType;                                              \
    static constexpr bool kIsBasic = true;                             \
  };
BASIC_BYTECODE_OPERAND_TYPE_LIST(DECLARE_BASIC_OPERAND_TYPE_TRAITS)
#undef DECLARE_OPERAND_TYPE_TRAITS

#define DECLARE_SPECIAL_OPERAND_TYPE_TRAITS(Name, Size)                \
  template <>                                                          \
  struct RegExpOperandTypeTraits<RegExpBytecodeOperandType::k##Name> { \
    static constexpr uint8_t kSize = Size;                             \
    static constexpr bool kIsBasic = false;                            \
  };
SPECIAL_BYTECODE_OPERAND_TYPE_LIST(DECLARE_SPECIAL_OPERAND_TYPE_TRAITS)
#undef DECLARE_OPERAND_TYPE_TRAITS

namespace detail {

// Calculates total size of a Bytecode considering all operands.
template <size_t N>
consteval int CalculatePackedSize(const std::array<uint8_t, N>& operand_sizes) {
  // Bytecode is 4-byte aligned.
  // We can pack operands if multiple operands fit into 4 bytes.
  constexpr int kAlignment = 4;
  int offset = sizeof(RegExpBytecode);
  for (size_t i = 0; i < N; ++i) {
    uint8_t operand_size = operand_sizes[i];
    if ((offset % kAlignment) + operand_size > kAlignment) {
      // Operand can't be packed into current 4-byte block -> align to next
      // block.
      offset = RoundUp<kAlignment>(offset);
    }
    offset += operand_size;
  }
  return RoundUp<kAlignment>(offset);
}

// Calculates packed offsets for each Bytecode operand.
// Operands are packed into 4-byte blocks right to left.
// Currently we also try to close gaps to the left for backwards-compatibility
// with the old Bytecode format.
// I.e. if operands are of size op1=2, op2=2 and op3=4 they will first be packed
// right to left into 0: bc, 4..5: op1, 6..7: op2, 8..11: op3.
// For backwards-compatibility we will then pack them left to right (the old
// bytecode layout packs the first op with the bytecode without padding (i.e.
// operands packed with bytecode are at 1..3) resulting in: 0: bc, 1..2: op1,
// 4..5: op2, 8..11: op3.
// TODO(pthier): This logic can be vastly simplified once we removed the old
// layout bytecodes.
template <size_t N>
consteval std::array<int, N> CalculatePackedOffsets(
    const std::array<uint8_t, N>& operand_sizes) {
  // Bytecode is 4-byte aligned.
  // We can pack operands if multiple operands fit into 4 bytes.
  constexpr int kAlignment = 4;
  std::array<int, N> offsets{};
  int total_size = CalculatePackedSize(operand_sizes);
  int offset = total_size;
  for (int i = N - 1; i >= 0; --i) {
    uint8_t operand_size = operand_sizes[i];
    offset -= operand_size;
    if ((offset % operand_size) != 0 && (offset % kAlignment) != 0) {
      offset = RoundDown<kAlignment>(offset);
    }
    offsets[i] = offset;
  }

  // Repack everything to the left as much as possible (not across the 4-byte
  // alignment boundary) to avoid holes.
  // TODO(pthier): This is for backwards-compatibility with the old layout and
  // can be removed after the old bytecodes are removed.
  offset = sizeof(RegExpBytecode);
  for (size_t i = 0; i < N; ++i) {
    uint8_t operand_size = operand_sizes[i];
    int alignment = RoundUp<kAlignment>(offset);
    if (alignment < offsets[i] + operand_size) {
      offset = alignment;
    }
    if ((offset % kAlignment) + operand_size > 4) {
      offset = RoundUp<kAlignment>(offset);
    }
    if (offsets[i] > offset) {
      offsets[i] = offset;
    }
    offset = offsets[i] + operand_size;
  }

  return offsets;
}

template <RegExpBytecodeOperandType... ops>
struct RegExpBytecodeOperandsTraits {
  static constexpr int kOperandCount = sizeof...(ops);
  static constexpr std::array<RegExpBytecodeOperandType, kOperandCount>
      kOperandTypes = {ops...};
  static constexpr std::array<uint8_t, kOperandCount> kOperandSizes = {
      RegExpOperandTypeTraits<ops>::kSize...};
  static constexpr std::array<int, kOperandCount> kOperandOffsets =
      CalculatePackedOffsets(kOperandSizes);
  static constexpr int kSize = CalculatePackedSize(kOperandSizes);
};

template <RegExpBytecode bc>
struct RegExpBytecodeOperandNames;

#define DECLARE_OPERAND_NAMES(CamelName, SnakeName, OpNames, OpTypes) \
  template <>                                                         \
  struct RegExpBytecodeOperandNames<RegExpBytecode::k##CamelName> {   \
    enum class Operand { UNPAREN(OpNames) };                          \
    using enum Operand;                                               \
  };
REGEXP_BYTECODE_LIST(DECLARE_OPERAND_NAMES)
#undef DECLARE_OPERAND_NAMES

template <RegExpBytecode bc, RegExpBytecodeOperandType... OpTypes>
class RegExpBytecodeOperandsBase {
 public:
  using Operand = RegExpBytecodeOperandNames<bc>::Operand;
  static constexpr int kCount =
      RegExpBytecodeOperandsTraits<OpTypes...>::kOperandCount;
  static constexpr int kTotalSize =
      RegExpBytecodeOperandsTraits<OpTypes...>::kSize;
  static consteval int Index(Operand op) { return static_cast<uint8_t>(op); }
  static consteval int Size(Operand op) {
    return RegExpBytecodeOperandsTraits<OpTypes...>::kOperandSizes[Index(op)];
  }
  static consteval int Offset(Operand op) {
    return RegExpBytecodeOperandsTraits<OpTypes...>::kOperandOffsets[Index(op)];
  }
  static consteval RegExpBytecodeOperandType Type(Operand op) {
    return RegExpBytecodeOperandsTraits<OpTypes...>::kOperandTypes[Index(op)];
  }

 private:
  template <RegExpBytecodeOperandType OperandType>
    requires(RegExpOperandTypeTraits<OperandType>::kIsBasic)
  static auto GetAligned(const uint8_t* pc, int offset) {
    DCHECK_EQ(*pc, RegExpBytecodes::ToByte(bc));
    using CType = RegExpOperandTypeTraits<OperandType>::kCType;
    DCHECK(IsAligned(offset, sizeof(CType)));
    return *reinterpret_cast<const CType*>(pc + offset);
  }

  // TODO(pthier): We can remove unaligned packing once we have fully switched
  // to the new bytecode layout. This is for backwards-compatibility with the
  // old layout only.
  template <RegExpBytecodeOperandType OperandType>
    requires(RegExpOperandTypeTraits<OperandType>::kIsBasic)
  static auto GetPacked(const uint8_t* pc, int offset) {
    DCHECK_EQ(*pc, RegExpBytecodes::ToByte(bc));
    // Only unaligned packing of 2-byte values with the bytecode is supported.
    DCHECK_EQ(offset, 1);
    static_assert(RegExpOperandTypeTraits<OperandType>::kSize == 2);
    using CType = RegExpOperandTypeTraits<OperandType>::kCType;
    DCHECK(!IsAligned(offset, sizeof(CType)));
    int32_t packed_value = *reinterpret_cast<const int32_t*>(
        pc + RoundDown<sizeof(int32_t)>(offset));
    return static_cast<CType>(packed_value >> BYTECODE_SHIFT);
  }

 public:
  template <Operand op>
    requires(RegExpOperandTypeTraits<Type(op)>::kIsBasic)
  static auto Get(const uint8_t* pc) {
    constexpr RegExpBytecodeOperandType OperandType = Type(op);
    constexpr int offset = Offset(op);
    using CType = RegExpOperandTypeTraits<OperandType>::kCType;
    // TODO(pthier): We can remove unaligned packing once we have fully switched
    // to the new bytecode layout. This is for backwards-compatibility with the
    // old layout only.
    if constexpr (!IsAligned(offset, sizeof(CType))) {
      return GetPacked<OperandType>(pc, offset);
    } else {
      return GetAligned<OperandType>(pc, offset);
    }
  }

  template <Operand op>
    requires(Type(op) == RegExpBytecodeOperandType::kBitTable)
  static auto Get(const uint8_t* pc) {
    DCHECK_EQ(*pc, RegExpBytecodes::ToByte(bc));
    constexpr int offset = Offset(op);
    return pc + offset;
  }
};

}  // namespace detail

#define PACK_OPTIONAL(x, ...) x __VA_OPT__(, ) __VA_ARGS__

#define DECLARE_OPERANDS(CamelName, SnakeName, OpNames, OpTypes)   \
  template <>                                                      \
  class RegExpBytecodeOperands<RegExpBytecode::k##CamelName> final \
      : public detail::RegExpBytecodeOperandsBase<PACK_OPTIONAL(   \
            RegExpBytecode::k##CamelName, UNPAREN(OpTypes))>,      \
        public AllStatic {                                         \
   public:                                                         \
    using enum Operand;                                            \
  };

REGEXP_BYTECODE_LIST(DECLARE_OPERANDS)
#undef DECLARE_OPERANDS

// static
constexpr const char* RegExpBytecodes::Name(RegExpBytecode bytecode) {
  switch (bytecode) {
#define CASE(Name, ...)         \
  case RegExpBytecode::k##Name: \
    return #Name;
    REGEXP_BYTECODE_LIST(CASE)
#undef CASE
  }
  UNREACHABLE();
}

// static
constexpr const char* RegExpBytecodes::Name(uint8_t bytecode) {
  return Name(FromByte(bytecode));
}

// static
constexpr uint8_t RegExpBytecodes::Size(RegExpBytecode bytecode) {
  switch (bytecode) {
#define CASE(Name, ...)         \
  case RegExpBytecode::k##Name: \
    return RegExpBytecodeOperands<RegExpBytecode::k##Name>::kTotalSize;
    REGEXP_BYTECODE_LIST(CASE)
#undef CASE
  }
  UNREACHABLE();
}

// static
constexpr uint8_t RegExpBytecodes::Size(uint8_t bytecode) {
  return Size(FromByte(bytecode));
}

// Checks for backwards compatibility.
// TODO(pthier): Remove once we removed the old bytecode format.
static_assert(kRegExpBytecodeCount == RegExpBytecodes::kCount);

#define CHECK_BYTECODE_VALUE(CamelName, SnakeName, ...)                  \
  static_assert(RegExpBytecodes::ToByte(RegExpBytecode::k##CamelName) == \
                BC_##SnakeName);
REGEXP_BYTECODE_LIST(CHECK_BYTECODE_VALUE)
#undef CHECK_BYTECODE_VALUE

#define CHECK_LENGTH(CamelName, SnakeName, ...)                        \
  static_assert(RegExpBytecodes::Size(RegExpBytecode::k##CamelName) == \
                RegExpBytecodeLength(BC_##SnakeName));
REGEXP_BYTECODE_LIST(CHECK_LENGTH)
#undef CHECK_LENGTH

}  // namespace internal
}  // namespace v8

#endif  // V8_REGEXP_REGEXP_BYTECODES_INL_H_
