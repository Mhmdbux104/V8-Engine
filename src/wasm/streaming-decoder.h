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

constexpr size_t module_header_size = 8;

class StreamingDecoder {
 public:
  explicit StreamingDecoder(Isolate* isolate)
      : isolate_(isolate),
        decoder_(nullptr, nullptr),
        byte_buffer_(new uint8_t[module_header_size]),
        remaining_bytes_(module_header_size) {
    USE(isolate_);
  }

  // The buffer passed into OnBytesReceived is owned by the caller.
  void OnBytesReceived(const uint8_t*, size_t size);

  MaybeHandle<WasmModuleObject> Finish();

  bool FinishForTesting();

 private:
  enum StreamingState {
    ModuleHeader,
    SectionID,
    Length,
    Payload,
    NumberOfFunctions,
    FunctionLength
  };
  typedef std::pair<std::unique_ptr<const uint8_t[]>, int32_t> Buffer;

  // Disable copy semantics *in this implementation*. We can choose to
  // relax this, albeit it's not clear why.
  StreamingDecoder(const StreamingDecoder&) = delete;

  StreamingDecoder(StreamingDecoder&&) = default;

  StreamingDecoder& operator=(const StreamingDecoder&) = delete;

  StreamingDecoder& operator=(StreamingDecoder&&) = default;

  void SwitchStateToSectionID();
  void SwitchStateToLength();
  void SwitchStateToNumberOfFunctions();
  void SwitchStateToPayload(int32_t length);

  void DecodeModuleHeader();

  int32_t DecodeLength(int32_t* output);

  int32_t DecodeBufferAndSwitchState();

  void Decode(const uint8_t* bytes, int32_t size, bool always_read_next);

  Isolate* isolate_;
  // The decoder is an instance variable because we use it for error handling.
  Decoder decoder_;
  StreamingState state_ = ModuleHeader;
  // The maximum length of the length field is 5.
  static constexpr size_t kNumBytesLength_ = 5;
  uint8_t length_buffer_[kNumBytesLength_];
  // The buffer to receive the next bytes.
  uint8_t* byte_buffer_;
  // The offset where to continue filling the buffer.
  int32_t offset_ = 0;
  // The number of bytes which still have to be filled in the current buffer.
  int32_t remaining_bytes_;

  // The id of the current section.
  uint8_t section_id_ = 0;
  // The length of the current segment.
  int32_t segment_length_ = 0;
  // Size of the code section.
  int32_t remaining_code_bytes_ = 0;
  int32_t remaining_functions_ = -1;

  std::vector<Buffer> section_buffers_;
  std::vector<Buffer> code_buffers_;
  size_t total_size_ = 0;
};

}  // namespace wasm
}  // namespace internal
}  // namespace v8

#endif  // V8_WASM_STREAMING_DECODER_H_
