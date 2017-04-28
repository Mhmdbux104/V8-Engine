// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_STREAMING_DECODER_H_
#define V8_WASM_STREAMING_DECODER_H_

#include <vector>
#include "src/isolate.h"
#include "src/wasm/decoder.h"
#include "src/wasm/wasm-objects.h"

namespace v8 {
namespace internal {
namespace wasm {

class StreamingDecoder {
 public:
  explicit StreamingDecoder(Isolate* isolate)
      : isolate_(isolate),
        state_(ModuleHeaderState()),
        decoder_(nullptr, nullptr) {
    USE(isolate_);
  }

  // The buffer passed into OnBytesReceived is owned by the caller.
  void OnBytesReceived(const uint8_t*, size_t size);

  MaybeHandle<WasmModuleObject> Finish();

  bool FinishForTesting();

 private:
  static constexpr int32_t kNumBytesLength = 5;
  static constexpr int32_t kModuleHeaderSize = 8;

  class SectionBuffer {
   public:
    SectionBuffer(uint8_t id, uint32_t length, uint8_t* length_bytes,
                  int32_t num_length_bytes)
        :  // ID + length + payload
          length_(1 + num_length_bytes + length),
          bytes_(new uint8_t[length_]),
          payload_offset_(1 + num_length_bytes) {
      bytes_[0] = id;
      memcpy(bytes_.get() + 1, length_bytes, num_length_bytes);
    }
    uint8_t* bytes() { return bytes_.get(); }
    int32_t length() { return length_; }
    int32_t payload_offset() { return payload_offset_; }
    int32_t payload_length() { return length_ - payload_offset_; }

   private:
    int32_t length_;
    std::unique_ptr<uint8_t[]> bytes_;
    int32_t payload_offset_;
  };

  enum StreamingState {
    kModuleHeader,
    kSectionID,
    kSectionLength,
    kSectionPayload,
    kNumberOfFunctions,
    kFunctionLength,
    kFunctionPayload
  };

  struct StateBase {
    explicit StateBase(StreamingState state) : state(state), offset(0) {}
    StreamingState state;
    int32_t offset;
  };

  struct ModuleHeaderState : public StateBase {
    ModuleHeaderState() : StateBase(StreamingState::kModuleHeader) {}
    uint8_t byte_buffer[kModuleHeaderSize];
  };

  struct SectionIDState : public StateBase {
    SectionIDState() : StateBase(StreamingState::kSectionID) {}
    uint8_t id = 0;
  };

  struct SectionLengthState : public StateBase {
    explicit SectionLengthState(uint8_t id)
        : StateBase(StreamingState::kSectionLength), section_id(id) {}
    uint8_t byte_buffer[kNumBytesLength];
    uint8_t section_id;
  };

  struct SectionPayloadState : public StateBase {
    explicit SectionPayloadState(SectionBuffer* buffer)
        : StateBase(StreamingState::kSectionPayload), buffer(buffer) {}
    SectionBuffer* buffer;
  };

  struct NumberOfFunctionsState : public StateBase {
    explicit NumberOfFunctionsState(SectionBuffer* buffer)
        : StateBase(StreamingState::kNumberOfFunctions), buffer(buffer) {}
    SectionBuffer* buffer;
  };

  struct FunctionLengthState : public StateBase {
    explicit FunctionLengthState(SectionBuffer* buffer, int32_t buffer_offset,
                                 int32_t num_remaining_functions)
        : StateBase(StreamingState::kFunctionLength),
          buffer(buffer),
          buffer_offset(buffer_offset),
          num_remaining_functions(num_remaining_functions) {}
    SectionBuffer* buffer;
    int32_t buffer_offset;
    int32_t num_remaining_functions;
  };

  struct FunctionPayloadState : public StateBase {
    explicit FunctionPayloadState(SectionBuffer* buffer, int32_t buffer_offset,
                                  int32_t function_length,
                                  int32_t num_remaining_functions)
        : StateBase(StreamingState::kFunctionPayload),
          buffer(buffer),
          size(size),
          remaining_code_bytes(remaining_code_bytes),
          num_remaining_functions(num_remaining_functions) {}

    SectionBuffer* buffer;
    int32_t size;
    int32_t remaining_code_bytes;
    int32_t num_remaining_functions;
  };

  union DecoderState {
    DecoderState(ModuleHeaderState module_header_state)
        : module_header_state(module_header_state) {}
    StateBase base;
    ModuleHeaderState module_header_state;
    SectionIDState section_id_state;
    SectionLengthState section_length_state;
    SectionPayloadState section_payload_state;
    NumberOfFunctionsState number_of_functions_state;
    FunctionLengthState function_length_state;
    FunctionPayloadState function_payload_state;
  };

  void MoveToState(StateBase&& state);

  uint8_t* get_buffer();
  int32_t get_size();
  int32_t get_offset();
  void increase_offset(int32_t value);
  int32_t get_remaining_bytes();

  int32_t DecodeAndSwitchState();

  typedef std::pair<std::unique_ptr<const uint8_t[]>, int32_t> Buffer;

  // Disable copy semantics *in this implementation*. We can choose to
  // relax this, albeit it's not clear why.
  StreamingDecoder(const StreamingDecoder&) = delete;

  StreamingDecoder(StreamingDecoder&&) = default;

  StreamingDecoder& operator=(const StreamingDecoder&) = delete;

  StreamingDecoder& operator=(StreamingDecoder&&) = default;

  void DecodeModuleHeader();

  int32_t DecodeLength(int32_t* output, bool check);

  Isolate* isolate_;
  DecoderState state_;
  // The decoder is an instance variable because we use it for error handling.
  Decoder decoder_;
  std::vector<std::unique_ptr<SectionBuffer>> section_buffers_;
  std::vector<Buffer> code_buffers_;
  int32_t total_size_ = 0;
};

}  // namespace wasm
}  // namespace internal
}  // namespace v8

#endif  // V8_WASM_STREAMING_DECODER_H_
