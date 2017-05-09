// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/streaming-decoder.h"

#include "src/objects-inl.h"

#include "src/handles.h"
#include "src/wasm/decoder.h"
#include "src/wasm/module-decoder.h"
#include "src/wasm/wasm-objects.h"
#include "src/wasm/wasm-result.h"

#include "src/objects/descriptor-array.h"
#include "src/objects/dictionary.h"

using namespace v8::internal;
using namespace v8::internal::wasm;

using DecodingState = StreamingDecoder::DecodingState;
using SectionBuffer = StreamingDecoder::SectionBuffer;

// The maximum size of a VarInt32.
static constexpr int32_t kNumBytesLength = 5;
// The size of the module header.
static constexpr int32_t kModuleHeaderSize = 8;

// An abstract class to share code among the states which decode VarInts. This
// class takes over the decoding of the VarInt and then calls the actual decode
// code with the decoded value.
class DecodeVarInt : public DecodingState {
 public:
  explicit DecodeVarInt(int32_t max_value) : max_value_(max_value) {}

  bool complete_buffer_only() const override { return false; }

  std::unique_ptr<DecodingState> Next(StreamingDecoder* streaming,
                                      int32_t& num_unused_bytes) override;

  virtual std::unique_ptr<DecodingState> NextWithValue(
      StreamingDecoder* streaming, int32_t value, int32_t num_bytes_read) = 0;

 private:
  // The maximum valid value decoded in this state. {Next} returns an error if
  // this value is exceeded.
  int32_t max_value_;
};

class DecodeModuleHeader : public DecodingState {
 public:
  DecodeModuleHeader() : DecodingState() {}

  int32_t size() const override { return kModuleHeaderSize; }
  uint8_t* buffer() override { return byte_buffer_; }

  std::unique_ptr<DecodingState> Next(StreamingDecoder* streaming,
                                      int32_t& num_unused_bytes) override;

 private:
  // Checks if the magic bytes of the module header are correct.
  void CheckHeader(Decoder* decoder);

  uint8_t byte_buffer_[kModuleHeaderSize];
};

class DecodeSectionID : public DecodingState {
 public:
  DecodeSectionID() : DecodingState() {}

  int32_t size() const override { return 1; }
  uint8_t* buffer() override { return &id_; }
  bool is_finishing_allowed() const override { return true; }

  uint8_t id() const { return id_; }

  std::unique_ptr<DecodingState> Next(StreamingDecoder* streaming,
                                      int32_t& num_unused_bytes) override;

 private:
  uint8_t id_ = 0;
};

class DecodeSectionLength : public DecodeVarInt {
 public:
  explicit DecodeSectionLength(uint8_t id)
      : DecodeVarInt(static_cast<int32_t>(kV8MaxWasmModuleSize)),
        section_id_(id) {}

  int32_t size() const override { return kNumBytesLength; }
  uint8_t* buffer() override { return byte_buffer_; }

  uint8_t section_id() const { return section_id_; }

  std::unique_ptr<DecodingState> NextWithValue(StreamingDecoder* streaming,
                                               int32_t value,
                                               int32_t num_bytes_read) override;

 private:
  uint8_t byte_buffer_[kNumBytesLength];
  uint8_t section_id_;
};

class DecodeSectionPayload : public DecodingState {
 public:
  explicit DecodeSectionPayload(SectionBuffer* section_buffer)
      : DecodingState(), section_buffer_(section_buffer) {}

  int32_t size() const override { return section_buffer_->payload_length(); }
  uint8_t* buffer() override {
    return section_buffer_->bytes() + section_buffer_->payload_offset();
  }

  std::unique_ptr<DecodingState> Next(StreamingDecoder* streaming,
                                      int32_t& num_unused_bytes) override;

 private:
  SectionBuffer* section_buffer_;
};

struct DecodeNumberOfFunctions : public DecodeVarInt {
 public:
  explicit DecodeNumberOfFunctions(SectionBuffer* section_buffer)
      : DecodeVarInt(static_cast<int32_t>(kV8MaxWasmFunctions)),
        section_buffer_(section_buffer) {}

  int32_t size() const override { return kNumBytesLength; }
  uint8_t* buffer() override {
    // The number of functions is stored in the first bytes of the code section
    // payload.
    return section_buffer_->bytes() + section_buffer_->payload_offset();
  }

  SectionBuffer* section_buffer() const { return section_buffer_; }

  std::unique_ptr<DecodingState> NextWithValue(StreamingDecoder* streaming,
                                               int32_t value,
                                               int32_t num_bytes_read) override;

 private:
  SectionBuffer* section_buffer_;
};

struct DecodeFunctionLength : public DecodeVarInt {
 public:
  explicit DecodeFunctionLength(SectionBuffer* section_buffer,
                                int32_t buffer_offset,
                                int32_t num_remaining_functions)
      : DecodeVarInt(static_cast<int32_t>(kV8MaxWasmFunctionSize)),
        section_buffer_(section_buffer),
        buffer_offset_(buffer_offset),
        // We are reading a new function, so one function less is remaining.
        num_remaining_functions_(num_remaining_functions - 1) {}

  int32_t size() const override { return kNumBytesLength; }
  uint8_t* buffer() override {
    return section_buffer_->bytes() + buffer_offset_;
  }

  int32_t num_remaining_functions() const { return num_remaining_functions_; }
  int32_t buffer_offset() const { return buffer_offset_; }
  SectionBuffer* section_buffer() const { return section_buffer_; }

  std::unique_ptr<DecodingState> NextWithValue(StreamingDecoder* streaming,
                                               int32_t value,
                                               int32_t num_bytes_read) override;

 private:
  SectionBuffer* section_buffer_;
  int32_t buffer_offset_;
  int32_t num_remaining_functions_;
};

class DecodeFunctionBody : public DecodingState {
 public:
  explicit DecodeFunctionBody(SectionBuffer* section_buffer,
                              int32_t buffer_offset, int32_t function_length,
                              int32_t num_remaining_functions)
      : DecodingState(),
        section_buffer_(section_buffer),
        buffer_offset_(buffer_offset),
        size_(function_length),
        num_remaining_functions_(num_remaining_functions) {}

  int32_t size() const override { return size_; }
  uint8_t* buffer() override {
    return section_buffer_->bytes() + buffer_offset_;
  }
  int32_t num_remaining_functions() const { return num_remaining_functions_; }
  int32_t buffer_offset() const { return buffer_offset_; }
  SectionBuffer* section_buffer() const { return section_buffer_; }

  std::unique_ptr<DecodingState> Next(StreamingDecoder* streaming,
                                      int32_t& num_unused_bytes) override;

 private:
  SectionBuffer* section_buffer_;
  int32_t buffer_offset_;
  int32_t size_;
  int32_t num_remaining_functions_;
};

std::unique_ptr<DecodingState> DecodeVarInt::Next(StreamingDecoder* streaming,
                                                  int32_t& num_unused_bytes) {
  streaming->decoder()->Reset(buffer(), buffer() + offset());
  int32_t value = streaming->decoder()->consume_i32v();
  int32_t num_bytes_read =
      static_cast<int32_t>(streaming->decoder()->pc() - buffer());
  if (remaining() != 0 && streaming->decoder()->failed()) {
    // We did not decode a full buffer, so we ignore errors. Maybe the decoding
    // will succeed when we have more bytes.
    streaming->decoder()->Reset(nullptr, nullptr);
    num_unused_bytes = 0;
    return std::unique_ptr<DecodingState>(nullptr);
  }

  num_unused_bytes = offset() - num_bytes_read;
  if (value > max_value_) {
    streaming->decoder()->errorf(nullptr, "size > maximum function size: %d",
                                 value);
    return std::unique_ptr<DecodingState>(nullptr);
  }

  return NextWithValue(streaming, value, num_bytes_read);
}

#define BYTES(x) (x & 0xff), (x >> 8) & 0xff, (x >> 16) & 0xff, (x >> 24) & 0xff
// Decode the module header. The error state of the decoder stores the result.
void DecodeModuleHeader::CheckHeader(Decoder* decoder) {
  // TODO(ahaas): Share code with the module-decoder.
  // Make sure we deallocate the byte buffer of the module header.
  decoder->Reset(buffer(), buffer() + size());
  // TODO(ahaas): Set the correct byte offset in the decoder in case there is an
  // error in consume_u32.
  uint32_t magic_word = decoder->consume_u32("wasm magic");
  if (magic_word != kWasmMagic) {
    decoder->errorf(nullptr,
                    "expected magic word %02x %02x %02x %02x, "
                    "found %02x %02x %02x %02x",
                    BYTES(kWasmMagic), BYTES(magic_word));
  }
  uint32_t magic_version = decoder->consume_u32("wasm version");
  if (magic_version != kWasmVersion) {
    decoder->errorf(nullptr,
                    "expected version %02x %02x %02x %02x, "
                    "found %02x %02x %02x %02x",
                    BYTES(kWasmVersion), BYTES(magic_version));
  }
}
#undef BYTES

std::unique_ptr<DecodingState> DecodeModuleHeader::Next(
    StreamingDecoder* streaming, int32_t& num_unused_bytes) {
  CheckHeader(streaming->decoder());
  return std::unique_ptr<DecodingState>(new DecodeSectionID());
}

std::unique_ptr<DecodingState> DecodeSectionID::Next(
    StreamingDecoder* streaming, int32_t& num_unused_bytes) {
  return std::unique_ptr<DecodingState>(new DecodeSectionLength(id()));
}

std::unique_ptr<DecodingState> DecodeSectionLength::NextWithValue(
    StreamingDecoder* streaming, int32_t value, int32_t num_bytes_read) {
  // We push the buffer already now so that we do not forget to deallocate
  // it in case of an error.
  SectionBuffer* buf =
      streaming->CreateNewBuffer(section_id(), value, buffer(), num_bytes_read);
  if (value == 0) {
    // There is no payload, we go to the next section immediately.
    return std::unique_ptr<DecodingState>(new DecodeSectionID());
  } else if (section_id() == SectionCode::kCodeSectionCode) {
    // We reached the code section. All functions of the code section are put
    // into the same SectionBuffer.
    return std::unique_ptr<DecodingState>(new DecodeNumberOfFunctions(buf));
  } else {
    return std::unique_ptr<DecodingState>(new DecodeSectionPayload(buf));
  }
}

std::unique_ptr<DecodingState> DecodeSectionPayload::Next(
    StreamingDecoder* streaming, int32_t& num_unused_bytes) {
  return std::unique_ptr<DecodingState>(new DecodeSectionID());
}

std::unique_ptr<DecodingState> DecodeNumberOfFunctions::NextWithValue(
    StreamingDecoder* streaming, int32_t value, int32_t num_bytes_read) {
  // {value} is the number of functions.
  if (value > 0) {
    return std::unique_ptr<DecodingState>(new DecodeFunctionLength(
        section_buffer(), section_buffer()->payload_offset() + num_bytes_read,
        value));
  } else {
    return std::unique_ptr<DecodingState>(new DecodeSectionID());
  }
}

std::unique_ptr<DecodingState> DecodeFunctionLength::NextWithValue(
    StreamingDecoder* streaming, int32_t value, int32_t num_bytes_read) {
  // {value} is the length of the function.
  if (value == 0) {
    streaming->decoder()->errorf(nullptr, "Invalid function length (0)");
    return std::unique_ptr<DecodingState>(nullptr);
  } else if (buffer_offset() + num_bytes_read + value >
             section_buffer()->length()) {
    streaming->decoder()->errorf(nullptr, "not enough code section bytes");
    return std::unique_ptr<DecodingState>(nullptr);
  }

  return std::unique_ptr<DecodingState>(
      new DecodeFunctionBody(section_buffer(), buffer_offset() + num_bytes_read,
                             value, num_remaining_functions()));
}

std::unique_ptr<DecodingState> DecodeFunctionBody::Next(
    StreamingDecoder* streaming, int32_t& num_unused_bytes) {
  // TODO(ahaas): Start compilation of the function here.
  if (num_remaining_functions() != 0) {
    return std::unique_ptr<DecodingState>(new DecodeFunctionLength(
        section_buffer(), buffer_offset() + size(), num_remaining_functions()));
  } else {
    if (buffer_offset() + size() != section_buffer()->length()) {
      streaming->decoder()->errorf(nullptr,
                                   "not all code section bytes were used");
      return std::unique_ptr<DecodingState>(nullptr);
    }
    return std::unique_ptr<DecodingState>(new DecodeSectionID());
  }
}

StreamingDecoder::StreamingDecoder(Isolate* isolate)
    : isolate_(isolate),
      // A module always starts with a module header.
      state_(new DecodeModuleHeader()),
      decoder_(nullptr, nullptr) {
  USE(isolate_);
}

void StreamingDecoder::OnBytesReceived(const uint8_t* bytes, size_t size) {
  // The current reading position in the bytes array.
  const uint8_t* end = bytes + size;
  while (decoder_.ok() && bytes < end) {
    int32_t num_bytes =
        std::min(static_cast<int32_t>(end - bytes), state_->remaining());
    memcpy(state_->buffer() + state_->offset(), bytes, num_bytes);
    bytes += num_bytes;
    state_->increase_offset(num_bytes);
    if (state_->remaining() == 0 ||
        (!state_->complete_buffer_only() && bytes == end)) {
      // If we got all bytes of a state, or if we reached the end of the current
      // chunk but the current state has variable length, then we decode the
      // bytes we read for the current state and try tomove on to the next
      // state
      int32_t num_unused_bytes = 0;
      std::unique_ptr<DecodingState> next_state =
          state_->Next(this, num_unused_bytes);
      if (next_state.get() != nullptr) {
        state_ = std::move(next_state);
      }
      bytes -= num_unused_bytes;
    }
  }
  total_size_ += size;
}

MaybeHandle<WasmModuleObject> StreamingDecoder::Finish() {
  return Handle<WasmModuleObject>::null();
}

bool StreamingDecoder::FinishForTesting() {
  return decoder_.ok() && state_->is_finishing_allowed();
}
