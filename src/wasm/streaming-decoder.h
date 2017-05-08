// Copyright 2017 the V8 project authors. All rights reserved.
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
  // The SectionBuffer is the data object for the content of a single section.
  // It stores all bytes of the section (including section id and section
  // length), and the offset where the actual payload starts.
  class SectionBuffer {
   public:
    // id: The section id.
    // payload_length: The length of the payload.
    // length_bytes: The section length, as it is encoded in the module bytes.
    // num_length_bytes: The length of the {length_bytes} array.
    SectionBuffer(uint8_t id, uint32_t payload_length, uint8_t* length_bytes,
                  int32_t num_length_bytes)
        :  // ID + length + payload
          length_(1 + num_length_bytes + payload_length),
          bytes_(new uint8_t[length_]),
          payload_offset_(1 + num_length_bytes) {
      bytes_[0] = id;
      memcpy(bytes_.get() + 1, length_bytes, num_length_bytes);
    }
    uint8_t* bytes() const { return bytes_.get(); }
    int32_t length() const { return length_; }
    int32_t payload_offset() const { return payload_offset_; }
    int32_t payload_length() const { return length_ - payload_offset_; }

   private:
    int32_t length_;
    std::unique_ptr<uint8_t[]> bytes_;
    int32_t payload_offset_;
  };

  // The decoding of a stream of wasm module bytes is organized in phases. Each
  // phase provides a buffer to store the bytes required for the current phase,
  // information on how many bytes have already been received, how many bytes
  // are needed, and a {Next} function which starts the next phase once all
  // bytes of the current phase were received.
  //
  // The phases change according to the following state diagram:
  //
  //      Start
  //        |
  //        |
  //        v
  // ModuleHeaderPhase
  //         |   _________________________________________
  //         |   |                                        |
  //         v   v                                        |
  //   SectionIDPhase --> SectionLengthPhase --> SectionPayloadPhase
  //         A                  |
  //         |                  | (if the section id == code)
  //         |                  v
  //         |         NumberOfFunctionsPhase -- > FunctionLength
  //         |                                        A    |
  //         |                                        |    |
  //         |  (after all functions were read)       |    v
  //         ------------------------------------- FunctionPayload
  //
  class Phase {
   public:
    Phase() : offset_(0) {}

    virtual ~Phase() = default;

    // Returns the next phase of the streaming decoding.
    // decoder: the owning StreamingDecoder
    // num_unused_bytes: for phases which decode VarInts, to return how many
    // bytes where actually not needed.
    virtual std::unique_ptr<Phase> Next(StreamingDecoder* decoder,
                                        int32_t& num_unused_bytes) = 0;
    // The number of bytes to be received.
    virtual int32_t size() const = 0;
    // The buffer to store the received bytes.
    virtual uint8_t* buffer() = 0;
    // The number of bytes which were already received.
    int32_t offset() const { return offset_; }
    void increase_offset(int32_t value) { offset_ += value; }
    // The number of bytes which are still needed.
    int32_t remaining() const { return size() - offset(); }
    // A flag to indicate if the current phase is the SectionIDPhase
    virtual bool is_section_id_phase() const { return false; }
    // A flag which indicates if also an incomplete buffer should be decoded.
    // The flag is false only for phases which decode VarInts.
    virtual bool complete_buffer_only() const { return true; }

   private:
    int32_t offset_;
  };

  explicit StreamingDecoder(Isolate* isolate);

  // The buffer passed into OnBytesReceived is owned by the caller.
  void OnBytesReceived(const uint8_t*, size_t size);

  MaybeHandle<WasmModuleObject> Finish();

  bool FinishForTesting();

  // Creates a buffer for the next section of the module.
  SectionBuffer* CreateNewBuffer(uint8_t id, uint32_t length,
                                 uint8_t* length_bytes,
                                 int32_t num_length_bytes) {
    section_buffers_.emplace_back(
        new SectionBuffer(id, length, length_bytes, num_length_bytes));
    return section_buffers_.back().get();
  }

  Decoder* decoder() { return &decoder_; }

  // Disable copy semantics *in this implementation*. We can choose to
  // relax this, albeit it's not clear why.
  StreamingDecoder(const StreamingDecoder&) = delete;

  StreamingDecoder(StreamingDecoder&&) = default;

  StreamingDecoder& operator=(const StreamingDecoder&) = delete;

  StreamingDecoder& operator=(StreamingDecoder&&) = default;

 private:
  Isolate* isolate_;
  std::unique_ptr<Phase> phase_;
  // The decoder is an instance variable because we use it for error handling.
  Decoder decoder_;
  std::vector<std::unique_ptr<SectionBuffer>> section_buffers_;
  int32_t total_size_ = 0;
};

}  // namespace wasm
}  // namespace internal
}  // namespace v8

#endif  // V8_WASM_STREAMING_DECODER_H_
