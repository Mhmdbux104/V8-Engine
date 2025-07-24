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

#define DECLARE_OPERAND_TYPE_TRAITS(Name, Size, CType)                       \
  template <>                                                                \
  struct RegExpOperandTypeTraits<RegExpBytecodeOperandType::k##Name> {       \
    static constexpr uint8_t kSize = Size;                                   \
    static constexpr bool kIsSigned = std::is_signed_v<CType>;               \
    static constexpr int64_t kMinValue =                                     \
        kIsSigned ? ((kSize > 8) ? std::numeric_limits<int64_t>::min()       \
                                 : -(int64_t{1} << (kSize * kByteSize - 1))) \
                  : 0;                                                       \
    static constexpr int64_t kMaxValue =                                     \
        (kSize > 8)                                                          \
            ? std::numeric_limits<int64_t>::max()                            \
            : (kIsSigned ? ((int64_t{1} << (kSize * kByteSize - 1)) - 1)     \
                         : ((uint64_t{1} << (kSize * kByteSize)) - 1));      \
    using kCType = CType;                                                    \
  };
BYTECODE_OPERAND_LIST(DECLARE_OPERAND_TYPE_TRAITS)
#undef DECLARE_OPERAND_TYPE_TRAITS

namespace detail {

// Calculates total size of a Bytecode considering all operands.
template <size_t N>
consteval int CalculatePackedSize(const std::array<uint8_t, N>& operand_sizes) {
  int offset = sizeof(RegExpBytecode);
  for (size_t i = 0; i < N; ++i) {
    uint8_t operand_size = operand_sizes[i];
    if ((offset % 4) + operand_size > 4) {
      offset = RoundUp<4>(offset);
    }
    offset += operand_size;
  }
  return RoundUp<4>(offset);
}

// Calculates packed offsets for each Bytecode operand.
// Operands are packed right to left. Currently we also try to close gaps to the
// left for backwards-compatibility with the old Bytecode format.
template <size_t N>
consteval std::array<int, N> CalculatePackedOffsets(
    const std::array<uint8_t, N>& operand_sizes) {
  std::array<int, N> offsets{};
  int total_size = CalculatePackedSize(operand_sizes);
  int offset = total_size;
  for (int i = N - 1; i >= 0; --i) {
    uint8_t operand_size = operand_sizes[i];
    offset -= operand_size;
    if ((offset % operand_size) != 0 && (offset % 4) != 0) {
      offset = RoundDown<4>(offset);
    }
    offsets[i] = offset;
  }

  // Repack everything to the left as much as possible (not across the 4-byte
  // alignment boundary) to avoid holes.
  // TODO(pthier): This is for backwards-compatibility with the old layout and
  // can be removed after the old bytecodes are removed.
  offset = 1;
  for (size_t i = 0; i < N; ++i) {
    uint8_t operand_size = operand_sizes[i];
    int alignment = RoundUp<4>(offset);
    if (alignment < offsets[i] + operand_size) {
      offset = alignment;
    }
    if ((offset % 4) + operand_size > 4) {
      offset = RoundUp<4>(offset);
    }
    if (offsets[i] > offset) {
      offsets[i] = offset;
    }
    offset = offsets[i] + operand_size;
  }

  return offsets;
}

template <RegExpBytecodeOperandType... ops>
struct RegExpBytecodeOperandTraits {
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
    enum class Ops { UNPAREN(OpNames) };                              \
    using enum Ops;                                                   \
  };
REGEXP_BYTECODE_LIST(DECLARE_OPERAND_NAMES)
#undef DECLARE_OPERAND_NAMES

template <RegExpBytecode bc, RegExpBytecodeOperandType... OpTypes>
class RegExpBytecodeOperandsBase {
 public:
  using Ops = RegExpBytecodeOperandNames<bc>::Ops;
  static constexpr int kCount =
      detail::RegExpBytecodeOperandTraits<OpTypes...>::kOperandCount;
  static constexpr int kTotalSize =
      detail::RegExpBytecodeOperandTraits<OpTypes...>::kSize;
  static consteval int Index(Ops op) { return static_cast<uint8_t>(op); }
  static consteval int Size(Ops op) {
    return detail::RegExpBytecodeOperandTraits<OpTypes...>::kOperandSizes[Index(
        op)];
  }
  static consteval int Offset(Ops op) {
    return detail::RegExpBytecodeOperandTraits<
        OpTypes...>::kOperandOffsets[Index(op)];
  }
  static consteval RegExpBytecodeOperandType Type(Ops op) {
    return detail::RegExpBytecodeOperandTraits<OpTypes...>::kOperandTypes[Index(
        op)];
  }

  template <Ops op>
  static auto Get(const uint8_t* bytecode_array) {
    DCHECK_EQ(*bytecode_array, RegExpBytecodes::ToByte(bc));
    using OpType = typename RegExpOperandTypeTraits<Type(op)>::kCType;
    constexpr int offset = Offset(op);
    // TODO(pthier): We can remove unaligned packing once we have fully switched
    // to the new bytecode layout. This is for backwards-compatibility with the
    // old layout only.
    if constexpr (!IsAligned(offset, sizeof(OpType))) {
      // Only unaligned packing of 2-byte values with the bytecode is supported.
      DCHECK_EQ(offset, 1);
      DCHECK_EQ(RegExpOperandTypeTraits<Type(op)>::kSize, 2);
      DCHECK(!std::is_pointer_v<OpType>);
      int32_t packed_value = *reinterpret_cast<const int32_t*>(
          bytecode_array + RoundDown<4>(offset));
      return packed_value >> BYTECODE_SHIFT;
    } else {
      if constexpr (std::is_pointer_v<OpType>) {
        // bytecode_array is a const uint8_t*, so we can't/shouldn't cast away
        // the const qualifier. However "const OpType" will result in uint8_t*
        // const instead of const uint8_t*, so we need to jump through the hoop
        // of const std::remove_pointer_t<>*.
        return reinterpret_cast<const std::remove_pointer_t<OpType>*>(
            bytecode_array + offset);
      } else {
        return *reinterpret_cast<const OpType*>(bytecode_array + offset);
      }
    }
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
    using enum Ops;                                                \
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
