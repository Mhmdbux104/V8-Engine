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

void StreamingDecoder::SwitchStateToSectionID() {
  state_ = StreamingState::SectionID;
  byte_buffer_ = &section_id_;
  offset_ = 0;
  remaining_bytes_ = 1;
}

void StreamingDecoder::SwitchStateToLength() {
  state_ = StreamingState::Length;
  byte_buffer_ = length_buffer_;
  offset_ = 0;
  remaining_bytes_ = kNumBytesLength_;
}

void StreamingDecoder::SwitchStateToNumberOfFunctions() {
  state_ = StreamingState::NumberOfFunctions;
  byte_buffer_ = length_buffer_;
  offset_ = 0;
  remaining_bytes_ = kNumBytesLength_;
}

void StreamingDecoder::SwitchStateToPayload(int32_t length) {
  state_ = StreamingState::Payload;
  if (length > static_cast<int32_t>(kV8MaxWasmFunctionSize)) {
    // TODO(ahaas): Fix the error message.
    return decoder_.errorf(nullptr, "size > maximum function size: %d", length);
  }
  byte_buffer_ = new uint8_t[length];
  offset_ = 0;
  remaining_bytes_ = length;
}

#define BYTES(x) (x & 0xff), (x >> 8) & 0xff, (x >> 16) & 0xff, (x >> 24) & 0xff

// Decode the module header. The error state of the decoder stores the result.
void StreamingDecoder::DecodeModuleHeader() {
  // TODO(ahaas): Share code with the module-decoder.
  // Make sure we deallocate the byte buffer of the module header.
  std::unique_ptr<uint8_t[]> buffer(byte_buffer_);
  decoder_.Reset(byte_buffer_, byte_buffer_ + module_header_size);
  const byte* pos = decoder_.pc();
  // TODO(ahaas): Set the correct byte offset in the decoder in case there is an
  // error in consume_u32.
  uint32_t magic_word = decoder_.consume_u32("wasm magic");
  if (magic_word != kWasmMagic) {
    decoder_.errorf(nullptr,
                    "expected magic word %02x %02x %02x %02x, "
                    "found %02x %02x %02x %02x",
                    BYTES(kWasmMagic), BYTES(magic_word));
  }
  pos = decoder_.pc();
  uint32_t magic_version = decoder_.consume_u32("wasm version");
  if (magic_version != kWasmVersion) {
    decoder_.errorf(nullptr,
                    "expected version %02x %02x %02x %02x, "
                    "found %02x %02x %02x %02x",
                    BYTES(kWasmVersion), BYTES(magic_version));
  }
}

// Decode the length from the {length_buffer_}. Return the number of bytes read.
int32_t StreamingDecoder::DecodeLength(int32_t* output) {
  size_t buffer_size = kNumBytesLength_ - remaining_bytes_;
  decoder_.Reset(length_buffer_, length_buffer_ + buffer_size);
  *output = static_cast<size_t>(decoder_.consume_i32v());
  return decoder_.pc() - length_buffer_;
}

// Decodes the bytes which were read and moves to the next state. The return
// value is the number of bytes which were read but not used in the decoding.
// This can happen because the length fields have variable length, and we read
// the maximum number of bytes before we do the decoding.
int32_t StreamingDecoder::DecodeBufferAndSwitchState() {
  if (decoder_.failed()) return 0;
  switch (state_) {
    case StreamingState::ModuleHeader: {
      if (remaining_bytes_ > 0) {
        // There are not enough bytes for the module header.
        decoder_.errorf(nullptr, "Not enough bytes for the module header");
        return 0;
      }
      DecodeModuleHeader();
      if (decoder_.failed()) return 0;
      SwitchStateToSectionID();
      return 0;
    }
    case StreamingState::SectionID: {
      if (remaining_bytes_ > 0) {
        // The section ID was not read, we remain in this state.
        return 0;
      }
      // We read the section id directly into the section_id_ field. There is
      // nothing to do here.
      SwitchStateToLength();
      return 0;
    }
    case StreamingState::NumberOfFunctions: {
      int32_t num_bytes_read = DecodeLength(&remaining_functions_);
      if (decoder_.failed()) return 0;
      int32_t num_unused_bytes =
          (kNumBytesLength_ - remaining_bytes_) - num_bytes_read;
      remaining_code_bytes_ -= num_bytes_read;
      if (remaining_functions_ > 0) {
        SwitchStateToLength();
      } else {
        SwitchStateToSectionID();
      }
      return num_unused_bytes;
    }
    case StreamingState::Length: {
      int32_t num_bytes_read = DecodeLength(&segment_length_);
      if (decoder_.failed()) return 0;
      int32_t num_unused_bytes =
          (kNumBytesLength_ - remaining_bytes_) - num_bytes_read;
      // We just read from within the code section.
      if (remaining_functions_ > 0) {
        remaining_code_bytes_ -= num_bytes_read;
        if (segment_length_ == 0) {
          decoder_.errorf(nullptr, "Invalid code length");
          return 0;
        }
      }

      if (remaining_functions_ < 0 &&
          section_id_ == SectionCode::kCodeSectionCode && segment_length_ > 0) {
        remaining_code_bytes_ = segment_length_;
        // We just read the payload length of the code section, so instead of
        // the payload we first read the number of functions.
        SwitchStateToNumberOfFunctionsNext();
      } else {
        SwitchStateToPayload(segment_length_);
      }

      return num_unused_bytes;
    }
    case StreamingState::Payload: {
      if (remaining_bytes_ > 0) {
        // There are not enough bytes for the module header.
        decoder_.errorf(nullptr, "Not enough bytes for the module header");
        return 0;
      }
      if (remaining_functions_ > 0) {
        // We just read a function body.
        remaining_code_bytes_ -= segment_length_;
        if (remaining_code_bytes_ < 0) {
          decoder_.errorf(nullptr, "Code does not fit into the code section");
        }
        code_buffers_.push_back(
            Buffer(std::unique_ptr<const uint8_t[]>(
                       const_cast<const uint8_t*>(byte_buffer_)),
                   segment_length_));
        if (--remaining_functions_ == 0) {
          if (remaining_code_bytes_ != 0) {
            decoder_.Reset(byte_buffer_, byte_buffer_ + segment_length_);
            decoder_.errorf(nullptr, "trailing bytes in the code section");
          }
          SwitchStateToSectionID();
        } else {
          SwitchStateToLength();
        }
      } else {
        section_buffers_.push_back(
            Buffer(std::unique_ptr<const uint8_t[]>(
                       const_cast<const uint8_t*>(byte_buffer_)),
                   segment_length_));
        SwitchStateToSectionID();
      }
      return 0;
    }
    default:
      UNREACHABLE();
  }
  return 0;
}

namespace {
int32_t read_bytes(const uint8_t* source, size_t source_length, uint8_t* target,
                   size_t target_length) {
  size_t num_bytes = std::min(source_length, target_length);
  memcpy(target, source, num_bytes);
  return num_bytes;
}
}  // namespace

void StreamingDecoder::Decode(const uint8_t* bytes, int32_t size,
                              bool always_read_next) {
  // The current reading position in the bytes array.
  int32_t current = 0;
  while (current != static_cast<int32_t>(size)) {
    if (decoder_.failed()) return;
    int32_t num_bytes_read =
        read_bytes(bytes + current, size - current, byte_buffer_ + offset_,
                   remaining_bytes_);
    remaining_bytes_ -= num_bytes_read;
    offset_ += num_bytes_read;
    if (always_read_next || remaining_bytes_ == 0) {
      num_bytes_read -= DecodeBufferAndSwitchState();
      if (decoder_.failed()) return;
    }
    current += num_bytes_read;
  }
}

void StreamingDecoder::OnBytesReceived(const uint8_t* bytes, size_t size) {
  Decode(bytes, static_cast<int32_t>(size), false);
  total_size_ += size;
}

MaybeHandle<WasmModuleObject> StreamingDecoder::Finish() {
  return Handle<WasmModuleObject>::null();
}

bool StreamingDecoder::FinishForTesting() {
  int32_t old_remaining_bytes = remaining_bytes_;
  // Number of bytes we still have to decode.
  int32_t buffer_size = DecodeBufferAndSwitchState();
  if (buffer_size == 0) {
    return decoder_.ok();
  }
  int32_t offset = kNumBytesLength_ - old_remaining_bytes - buffer_size;
  std::unique_ptr<uint8_t[]> bytes(new uint8_t[buffer_size]);
  memcpy(bytes.get(), length_buffer_ + offset, buffer_size);

  Decode(bytes.get(), buffer_size, true);

  if (remaining_functions_ > 0) {
    decoder_.errorf(nullptr, "Not all functions were received");
  }

  return decoder_.ok();
}
