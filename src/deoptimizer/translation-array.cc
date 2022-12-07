// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/deoptimizer/translation-array.h"

#include "src/base/vlq.h"
#include "src/deoptimizer/translated-state.h"
#include "src/objects/fixed-array-inl.h"

#ifdef V8_USE_ZLIB
#include "third_party/zlib/google/compression_utils_portable.h"
#endif  // V8_USE_ZLIB

namespace v8 {
namespace internal {

namespace {

#ifdef V8_USE_ZLIB
// Constants describing compressed TranslationArray layout. Only relevant if
// --turbo-compress-translation-arrays is enabled.
constexpr int kUncompressedSizeOffset = 0;
constexpr int kUncompressedSizeSize = kInt32Size;
constexpr int kCompressedDataOffset =
    kUncompressedSizeOffset + kUncompressedSizeSize;
constexpr int kTranslationArrayElementSize = kInt32Size;
#endif  // V8_USE_ZLIB

}  // namespace

TranslationArrayIterator::TranslationArrayIterator(TranslationArray buffer,
                                                   int index)
    : buffer_(buffer), index_(index) {
#ifdef V8_USE_ZLIB
  if (V8_UNLIKELY(v8_flags.turbo_compress_translation_arrays)) {
    const int size = buffer_.get_int(kUncompressedSizeOffset);
    uncompressed_contents_.insert(uncompressed_contents_.begin(), size, 0);

    uLongf uncompressed_size = size * kTranslationArrayElementSize;

    CHECK_EQ(zlib_internal::UncompressHelper(
                 zlib_internal::ZRAW,
                 base::bit_cast<Bytef*>(uncompressed_contents_.data()),
                 &uncompressed_size,
                 buffer_.GetDataStartAddress() + kCompressedDataOffset,
                 buffer_.DataSize()),
             Z_OK);
    DCHECK(index >= 0 && index < size);
    return;
  }
#endif  // V8_USE_ZLIB
  DCHECK(!v8_flags.turbo_compress_translation_arrays);
  DCHECK(index >= 0 && index < buffer.length());
  // Starting at a location other than a BEGIN would make
  // MATCH_PREVIOUS_TRANSLATION instructions not work.
  DCHECK_EQ(buffer_.GetDataStartAddress()[index],
            static_cast<byte>(TranslationOpcode::BEGIN));
}

int32_t TranslationArrayIterator::NextOperand() {
  if (V8_UNLIKELY(v8_flags.turbo_compress_translation_arrays)) {
    return uncompressed_contents_[index_++];
  } else if (remaining_ops_to_use_from_previous_translation_) {
    return previous_translation_->NextOperand();
  } else {
    int32_t value = base::VLQDecode(buffer_.GetDataStartAddress(), &index_);
    DCHECK_LE(index_, buffer_.length());
    return value;
  }
}

uint32_t TranslationArrayIterator::NextOperandUnsigned() {
  if (V8_UNLIKELY(v8_flags.turbo_compress_translation_arrays)) {
    return uncompressed_contents_[index_++];
  } else if (remaining_ops_to_use_from_previous_translation_) {
    return previous_translation_->NextOperandUnsigned();
  } else {
    uint32_t value =
        base::VLQDecodeUnsigned(buffer_.GetDataStartAddress(), &index_);
    DCHECK_LE(index_, buffer_.length());
    return value;
  }
}

TranslationOpcode TranslationArrayIterator::NextOpcode() {
  if (V8_UNLIKELY(v8_flags.turbo_compress_translation_arrays)) {
    return static_cast<TranslationOpcode>(NextOperandUnsigned());
  }
  if (remaining_ops_to_use_from_previous_translation_) {
    --remaining_ops_to_use_from_previous_translation_;
  }
  if (remaining_ops_to_use_from_previous_translation_) {
    return previous_translation_->NextOpcode();
  }
  TranslationOpcode opcode =
      static_cast<TranslationOpcode>(NextOperandUnsigned());
  DCHECK_LT(static_cast<uint32_t>(opcode), kNumTranslationOpcodes);
  if (opcode == TranslationOpcode::BEGIN) {
    int temp_index = index_;
    // The first argument for BEGIN is the distance, in bytes, since the
    // previous BEGIN, or zero to indicate that MATCH_PREVIOUS_TRANSLATION will
    // not be used in this translation.
    uint32_t lookback_distance =
        base::VLQDecodeUnsigned(buffer_.GetDataStartAddress(), &temp_index);
    if (lookback_distance) {
      previous_translation_ = std::make_unique<TranslationArrayIterator>(
          buffer_, index_ - 1 - lookback_distance);
    } else {
      previous_translation_ = nullptr;
    }
    ops_since_previous_iterator_was_updated_ = 1;
  } else if (opcode == TranslationOpcode::MATCH_PREVIOUS_TRANSLATION) {
    remaining_ops_to_use_from_previous_translation_ = NextOperandUnsigned();
    for (int i = 0; i < ops_since_previous_iterator_was_updated_; ++i) {
      previous_translation_->SkipOpcodeAndItsOperands();
    }
    ops_since_previous_iterator_was_updated_ = 0;
    opcode = previous_translation_->NextOpcode();
  } else {
    ++ops_since_previous_iterator_was_updated_;
  }
  return opcode;
}

bool TranslationArrayIterator::HasNextOpcode() const {
  if (V8_UNLIKELY(v8_flags.turbo_compress_translation_arrays)) {
    return index_ < static_cast<int>(uncompressed_contents_.size());
  } else {
    return index_ < buffer_.length() ||
           remaining_ops_to_use_from_previous_translation_ > 1;
  }
}

void TranslationArrayIterator::SkipOpcodeAndItsOperands() {
  TranslationOpcode opcode = NextOpcode();
  SkipOperands(TranslationOpcodeOperandCount(opcode));
}

int TranslationArrayBuilder::BeginTranslation(int frame_count,
                                              int jsframe_count,
                                              int update_feedback_count) {
  FinishPendingInstructionIfNeeded();
  int start_index = Size();
  auto opcode = TranslationOpcode::BEGIN;
  int distance_from_last_start = 0;

  if (translations_til_reset_ == 0) {
    translations_til_reset_ = kMaxLookback;
    recent_instructions_.clear();
  } else {
    --translations_til_reset_;
    distance_from_last_start = start_index - index_of_last_translation_start_;
    recent_instructions_.resize(instruction_index_within_translation_);
  }
  instruction_index_within_translation_ = 0;
  index_of_last_translation_start_ = start_index;

  // BEGIN instructions can't be replaced by MATCH_PREVIOUS_TRANSLATION, so
  // write the data directly rather than calling Add().
  if (V8_UNLIKELY(v8_flags.turbo_compress_translation_arrays)) {
    contents_for_compression_.push_back(static_cast<byte>(opcode));
    contents_for_compression_.push_back(distance_from_last_start);
    contents_for_compression_.push_back(frame_count);
    contents_for_compression_.push_back(jsframe_count);
    contents_for_compression_.push_back(update_feedback_count);
  } else {
    contents_.push_back(static_cast<byte>(opcode));
    base::VLQEncodeUnsigned(&contents_, distance_from_last_start);
    base::VLQEncode(&contents_, frame_count);
    base::VLQEncode(&contents_, jsframe_count);
    base::VLQEncode(&contents_, update_feedback_count);
  }
  DCHECK_EQ(TranslationOpcodeOperandCount(opcode), 4);
  return start_index;
}

void TranslationArrayBuilder::FinishPendingInstructionIfNeeded() {
  if (matching_instructions_count_) {
    contents_.push_back(
        static_cast<byte>(TranslationOpcode::MATCH_PREVIOUS_TRANSLATION));
    base::VLQEncodeUnsigned(
        &contents_, static_cast<uint32_t>(matching_instructions_count_));
    matching_instructions_count_ = 0;
  }
}

void TranslationArrayBuilder::SmallUnsignedOperand::WriteVLQ(
    ZoneVector<uint8_t>* buffer) {
  DCHECK_LE(value(), base::kDataMask);
  buffer->push_back(value());
  ;
}

void TranslationArrayBuilder::UnsignedOperand::WriteVLQ(
    ZoneVector<uint8_t>* buffer) {
  base::VLQEncodeUnsigned(buffer, value());
}

void TranslationArrayBuilder::SignedOperand::WriteVLQ(
    ZoneVector<uint8_t>* buffer) {
  base::VLQEncode(buffer, value());
}

namespace {

inline bool OperandsEqual(uint32_t* expected_operands) { return true; }

template <typename TFirst, typename... TRest>
inline bool OperandsEqual(uint32_t* expected_operands, TFirst first_operand,
                          TRest... rest_operands) {
  return *expected_operands == first_operand.value() &&
         OperandsEqual(expected_operands + 1, rest_operands...);
}

}  // namespace

template <typename... T>
void TranslationArrayBuilder::Add(TranslationOpcode opcode, T... operands) {
  DCHECK_EQ(sizeof...(T), TranslationOpcodeOperandCount(opcode));
  if (V8_UNLIKELY(v8_flags.turbo_compress_translation_arrays)) {
    contents_for_compression_.push_back(static_cast<byte>(opcode));
    int dummy[] = {
        0, (contents_for_compression_.push_back(operands.value()), 0)...};
    USE(dummy);
    return;
  }
  bool within_array =
      instruction_index_within_translation_ < recent_instructions_.size();
  if (within_array &&
      opcode ==
          recent_instructions_[instruction_index_within_translation_].opcode &&
      OperandsEqual(
          recent_instructions_[instruction_index_within_translation_].operands,
          operands...)) {
    ++matching_instructions_count_;
  } else {
    FinishPendingInstructionIfNeeded();
    contents_.push_back(static_cast<byte>(opcode));
    int dummy_1[] = {0, (operands.WriteVLQ(&contents_), 0)...};
    USE(dummy_1);
    if (!within_array) {
      DCHECK_EQ(static_cast<size_t>(instruction_index_within_translation_),
                recent_instructions_.size());
      recent_instructions_.push_back(Instruction());
    }
    Instruction& instruction =
        recent_instructions_[instruction_index_within_translation_];
    instruction.opcode = opcode;
    int i = 0;
    int dummy_2[] = {0, (instruction.operands[i++] = operands.value(), 0)...};
    USE(dummy_2);
  }
  ++instruction_index_within_translation_;
}

Handle<TranslationArray> TranslationArrayBuilder::ToTranslationArray(
    Factory* factory) {
#ifdef V8_USE_ZLIB
  if (V8_UNLIKELY(v8_flags.turbo_compress_translation_arrays)) {
    const int input_size = SizeInBytes();
    uLongf compressed_data_size = compressBound(input_size);

    ZoneVector<byte> compressed_data(compressed_data_size, zone());

    CHECK_EQ(
        zlib_internal::CompressHelper(
            zlib_internal::ZRAW, compressed_data.data(), &compressed_data_size,
            base::bit_cast<const Bytef*>(contents_for_compression_.data()),
            input_size, Z_DEFAULT_COMPRESSION, nullptr, nullptr),
        Z_OK);

    const int translation_array_size =
        static_cast<int>(compressed_data_size) + kUncompressedSizeSize;
    Handle<TranslationArray> result =
        factory->NewByteArray(translation_array_size, AllocationType::kOld);

    result->set_int(kUncompressedSizeOffset, Size());
    std::memcpy(result->GetDataStartAddress() + kCompressedDataOffset,
                compressed_data.data(), compressed_data_size);

    return result;
  }
#endif
  DCHECK(!v8_flags.turbo_compress_translation_arrays);
  FinishPendingInstructionIfNeeded();
  Handle<TranslationArray> result =
      factory->NewByteArray(SizeInBytes(), AllocationType::kOld);
  memcpy(result->GetDataStartAddress(), contents_.data(),
         contents_.size() * sizeof(uint8_t));
  if (v8_flags.enable_slow_asserts) {
    // Check that the last translation has the stuff we intended.
    recent_instructions_.resize(instruction_index_within_translation_);
    TranslationArrayIterator it(*result, index_of_last_translation_start_);
    CHECK_EQ(it.NextOpcode(), TranslationOpcode::BEGIN);
    it.SkipOperands(4);
    for (size_t i = 0; i < recent_instructions_.size(); ++i) {
      CHECK(it.HasNextOpcode());
      const Instruction& instruction = recent_instructions_[i];
      CHECK_EQ(instruction.opcode, it.NextOpcode());
      for (int j = 0; j < TranslationOpcodeOperandCount(instruction.opcode);
           ++j) {
        // It's not clear at this point whether the operand was written signed
        // or unsigned, but one of the two should match.
        uint32_t operand = it.NextOperandUnsigned();
        if (instruction.operands[j] != operand) {
          std::vector<byte> signed_value_buffer;
          base::VLQEncode(&signed_value_buffer, instruction.operands[j]);
          int signed_value_index = 0;
          uint32_t expected = base::VLQDecodeUnsigned(
              signed_value_buffer.data(), &signed_value_index);
          CHECK_EQ(expected, operand);
        }
      }
    }
  }
  return result;
}

void TranslationArrayBuilder::BeginBuiltinContinuationFrame(
    BytecodeOffset bytecode_offset, int literal_id, unsigned height) {
  auto opcode = TranslationOpcode::BUILTIN_CONTINUATION_FRAME;
  Add(opcode, SignedOperand(bytecode_offset.ToInt()), SignedOperand(literal_id),
      SignedOperand(height));
}

#if V8_ENABLE_WEBASSEMBLY
void TranslationArrayBuilder::BeginJSToWasmBuiltinContinuationFrame(
    BytecodeOffset bytecode_offset, int literal_id, unsigned height,
    base::Optional<wasm::ValueKind> return_kind) {
  auto opcode = TranslationOpcode::JS_TO_WASM_BUILTIN_CONTINUATION_FRAME;
  Add(opcode, SignedOperand(bytecode_offset.ToInt()), SignedOperand(literal_id),
      SignedOperand(height),
      SignedOperand(return_kind ? static_cast<int>(return_kind.value())
                                : kNoWasmReturnKind));
}
#endif  // V8_ENABLE_WEBASSEMBLY

void TranslationArrayBuilder::BeginJavaScriptBuiltinContinuationFrame(
    BytecodeOffset bytecode_offset, int literal_id, unsigned height) {
  auto opcode = TranslationOpcode::JAVA_SCRIPT_BUILTIN_CONTINUATION_FRAME;
  Add(opcode, SignedOperand(bytecode_offset.ToInt()), SignedOperand(literal_id),
      SignedOperand(height));
}

void TranslationArrayBuilder::BeginJavaScriptBuiltinContinuationWithCatchFrame(
    BytecodeOffset bytecode_offset, int literal_id, unsigned height) {
  auto opcode =
      TranslationOpcode::JAVA_SCRIPT_BUILTIN_CONTINUATION_WITH_CATCH_FRAME;
  Add(opcode, SignedOperand(bytecode_offset.ToInt()), SignedOperand(literal_id),
      SignedOperand(height));
}

void TranslationArrayBuilder::BeginConstructStubFrame(
    BytecodeOffset bytecode_offset, int literal_id, unsigned height) {
  auto opcode = TranslationOpcode::CONSTRUCT_STUB_FRAME;
  Add(opcode, SignedOperand(bytecode_offset.ToInt()), SignedOperand(literal_id),
      SignedOperand(height));
}

void TranslationArrayBuilder::BeginInlinedExtraArguments(int literal_id,
                                                         unsigned height) {
  auto opcode = TranslationOpcode::INLINED_EXTRA_ARGUMENTS;
  Add(opcode, SignedOperand(literal_id), SignedOperand(height));
}

void TranslationArrayBuilder::BeginInterpretedFrame(
    BytecodeOffset bytecode_offset, int literal_id, unsigned height,
    int return_value_offset, int return_value_count) {
  auto opcode = TranslationOpcode::INTERPRETED_FRAME;
  Add(opcode, SignedOperand(bytecode_offset.ToInt()), SignedOperand(literal_id),
      SignedOperand(height), SignedOperand(return_value_offset),
      SignedOperand(return_value_count));
}

void TranslationArrayBuilder::ArgumentsElements(CreateArgumentsType type) {
  auto opcode = TranslationOpcode::ARGUMENTS_ELEMENTS;
  Add(opcode, SignedOperand(static_cast<uint8_t>(type)));
}

void TranslationArrayBuilder::ArgumentsLength() {
  auto opcode = TranslationOpcode::ARGUMENTS_LENGTH;
  Add(opcode);
}

void TranslationArrayBuilder::BeginCapturedObject(int length) {
  auto opcode = TranslationOpcode::CAPTURED_OBJECT;
  Add(opcode, SignedOperand(length));
}

void TranslationArrayBuilder::DuplicateObject(int object_index) {
  auto opcode = TranslationOpcode::DUPLICATED_OBJECT;
  Add(opcode, SignedOperand(object_index));
}

void TranslationArrayBuilder::StoreRegister(TranslationOpcode opcode,
                                            Register reg) {
  static_assert(Register::kNumRegisters - 1 <= base::kDataMask);
  Add(opcode, SmallUnsignedOperand(static_cast<byte>(reg.code())));
}

void TranslationArrayBuilder::StoreRegister(Register reg) {
  auto opcode = TranslationOpcode::REGISTER;
  StoreRegister(opcode, reg);
}

void TranslationArrayBuilder::StoreInt32Register(Register reg) {
  auto opcode = TranslationOpcode::INT32_REGISTER;
  StoreRegister(opcode, reg);
}

void TranslationArrayBuilder::StoreInt64Register(Register reg) {
  auto opcode = TranslationOpcode::INT64_REGISTER;
  StoreRegister(opcode, reg);
}

void TranslationArrayBuilder::StoreSignedBigInt64Register(Register reg) {
  auto opcode = TranslationOpcode::SIGNED_BIGINT64_REGISTER;
  StoreRegister(opcode, reg);
}

void TranslationArrayBuilder::StoreUnsignedBigInt64Register(Register reg) {
  auto opcode = TranslationOpcode::UNSIGNED_BIGINT64_REGISTER;
  StoreRegister(opcode, reg);
}

void TranslationArrayBuilder::StoreUint32Register(Register reg) {
  auto opcode = TranslationOpcode::UINT32_REGISTER;
  StoreRegister(opcode, reg);
}

void TranslationArrayBuilder::StoreBoolRegister(Register reg) {
  auto opcode = TranslationOpcode::BOOL_REGISTER;
  StoreRegister(opcode, reg);
}

void TranslationArrayBuilder::StoreFloatRegister(FloatRegister reg) {
  static_assert(FloatRegister::kNumRegisters - 1 <= base::kDataMask);
  auto opcode = TranslationOpcode::FLOAT_REGISTER;
  Add(opcode, SmallUnsignedOperand(static_cast<byte>(reg.code())));
}

void TranslationArrayBuilder::StoreDoubleRegister(DoubleRegister reg) {
  static_assert(DoubleRegister::kNumRegisters - 1 <= base::kDataMask);
  auto opcode = TranslationOpcode::DOUBLE_REGISTER;
  Add(opcode, SmallUnsignedOperand(static_cast<byte>(reg.code())));
}

void TranslationArrayBuilder::StoreStackSlot(int index) {
  auto opcode = TranslationOpcode::STACK_SLOT;
  Add(opcode, SignedOperand(index));
}

void TranslationArrayBuilder::StoreInt32StackSlot(int index) {
  auto opcode = TranslationOpcode::INT32_STACK_SLOT;
  Add(opcode, SignedOperand(index));
}

void TranslationArrayBuilder::StoreInt64StackSlot(int index) {
  auto opcode = TranslationOpcode::INT64_STACK_SLOT;
  Add(opcode, SignedOperand(index));
}

void TranslationArrayBuilder::StoreSignedBigInt64StackSlot(int index) {
  auto opcode = TranslationOpcode::SIGNED_BIGINT64_STACK_SLOT;
  Add(opcode, SignedOperand(index));
}

void TranslationArrayBuilder::StoreUnsignedBigInt64StackSlot(int index) {
  auto opcode = TranslationOpcode::UNSIGNED_BIGINT64_STACK_SLOT;
  Add(opcode, SignedOperand(index));
}

void TranslationArrayBuilder::StoreUint32StackSlot(int index) {
  auto opcode = TranslationOpcode::UINT32_STACK_SLOT;
  Add(opcode, SignedOperand(index));
}

void TranslationArrayBuilder::StoreBoolStackSlot(int index) {
  auto opcode = TranslationOpcode::BOOL_STACK_SLOT;
  Add(opcode, SignedOperand(index));
}

void TranslationArrayBuilder::StoreFloatStackSlot(int index) {
  auto opcode = TranslationOpcode::FLOAT_STACK_SLOT;
  Add(opcode, SignedOperand(index));
}

void TranslationArrayBuilder::StoreDoubleStackSlot(int index) {
  auto opcode = TranslationOpcode::DOUBLE_STACK_SLOT;
  Add(opcode, SignedOperand(index));
}

void TranslationArrayBuilder::StoreLiteral(int literal_id) {
  auto opcode = TranslationOpcode::LITERAL;
  DCHECK_GE(literal_id, 0);
  Add(opcode, SignedOperand(literal_id));
}

void TranslationArrayBuilder::StoreOptimizedOut() {
  auto opcode = TranslationOpcode::OPTIMIZED_OUT;
  Add(opcode);
}

void TranslationArrayBuilder::AddUpdateFeedback(int vector_literal, int slot) {
  auto opcode = TranslationOpcode::UPDATE_FEEDBACK;
  Add(opcode, SignedOperand(vector_literal), SignedOperand(slot));
}

void TranslationArrayBuilder::StoreJSFrameFunction() {
  StoreStackSlot((StandardFrameConstants::kCallerPCOffset -
                  StandardFrameConstants::kFunctionOffset) /
                 kSystemPointerSize);
}

}  // namespace internal
}  // namespace v8
