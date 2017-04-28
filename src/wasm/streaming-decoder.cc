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

// returns the buffer
// the start offset

// Decodes the bytes which were read and moves to the next state. The return
// value is the number of bytes which were read but not used in the decoding.
// This can happen because the length fields have variable length, and we read
// the maximum number of bytes before we do the decoding.
int32_t StreamingDecoder::DecodeAndSwitchState() {
  bool incomplete_buffer = (get_remaining_bytes() != 0);
  switch (state_.base.state) {
    case StreamingState::kModuleHeader: {
      if (incomplete_buffer) return 0;
      DecodeModuleHeader();
      if (decoder_.failed()) return 0;
      MoveToState(SectionIDState());
      return 0;
    }
    case StreamingState::kSectionID: {
      DCHECK(!incomplete_buffer);
      MoveToState(SectionLengthState(state_.section_id_state.id));
      return 0;
    }
    case StreamingState::kSectionLength: {
      int32_t length = 0;
      int32_t num_bytes_read = DecodeLength(&length, !incomplete_buffer);
      if (num_bytes_read < 0) return 0;
      int32_t num_unused_bytes = get_offset() - num_bytes_read;
      SectionBuffer* buffer =
          new SectionBuffer(state_.section_length_state.section_id, length,
                            get_buffer(), num_bytes_read);

      // We push the buffer already now so that we do not forget to deallocate
      // it in case of an error.
      section_buffers_.push_back({buffer});
      if (length == 0) {
        MoveToState(SectionIDState());
        return num_unused_bytes;
      }
      if (state_.section_length_state.section_id ==
          SectionCode::kCodeSectionCode) {
        MoveToState(NumberOfFunctionsState(buffer));
        return num_unused_bytes;
      } else {
        if (length > static_cast<int32_t>(kV8MaxWasmFunctionSize)) {
          decoder_.errorf(nullptr, "size > maximum function size: %d", length);
          return 0;
        }
        MoveToState(SectionPayloadState(buffer));
        return num_unused_bytes;
      }
    }
    case StreamingState::kSectionPayload: {
      if (incomplete_buffer) return 0;
      MoveToState(SectionIDState());
      return 0;
    }
    case StreamingState::kNumberOfFunctions: {
      int32_t num_functions = 0;
      int32_t num_bytes_read = DecodeLength(&num_functions, !incomplete_buffer);
      if (num_bytes_read < 0) return 0;
      int32_t num_unused_bytes = get_offset() - num_bytes_read;

      if (num_functions > 0) {
        MoveToState(FunctionLengthState(
            state_.number_of_functions_state.buffer,
            state_.number_of_functions_state.buffer->payload_offset() +
                num_bytes_read));
      } else {
        MoveToState(SectionIDState());
      }
      return num_unused_bytes;
    }
    case StreamingState::kFunctionLength: {
      int32_t length = 0;
      int32_t num_bytes_read = DecodeLength(&length, !incomplete_buffer);
      if (num_bytes_read < 0) return 0;
      int32_t num_unused_bytes = get_offset() - num_bytes_read;

      if (length == 0) {
        decoder_.errorf(nullptr, "Invalid function length (0)");
        return 0;
      } else if (length > static_cast<int32_t>(kV8MaxWasmFunctionSize)) {
        decoder_.errorf(nullptr, "size > maximum function size: %d", length);
        return 0;
      }

      MoveToState(FunctionPayloadState(
          length,
          state_.function_length_state.remaining_code_bytes - num_bytes_read,
          state_.function_length_state.num_remaining_functions));

      // We push the buffer already now so that we do not forget to deallocate
      // it in case of an error.
      code_buffers_.push_back(
          Buffer(std::unique_ptr<const uint8_t[]>(const_cast<const uint8_t*>(
                     state_.function_payload_state.byte_buffer)),
                 state_.function_payload_state.size));
      return num_unused_bytes;
    }
    case StreamingState::kFunctionPayload: {
      if (incomplete_buffer) return 0;
      int32_t num_remaining_functions =
          state_.function_payload_state.num_remaining_functions - 1;
      int32_t remaining_code_bytes =
          state_.function_payload_state.remaining_code_bytes -
          state_.function_payload_state.size;
      if (remaining_code_bytes < 0) {
        decoder_.errorf(nullptr, "not enough code section bytes");
        return 0;
      }
      if (num_remaining_functions > 0) {
        MoveToState(
            FunctionLengthState(remaining_code_bytes, num_remaining_functions));
      } else {
        if (remaining_code_bytes > 0) {
          decoder_.errorf(nullptr, "not all code section bytes were used");
          return 0;
        }
        MoveToState(SectionIDState());
        return 0;
      }
    }
  }
  return 0;
}

void StreamingDecoder::MoveToState(StateBase&& state) {
  switch (state.state) {
    case kModuleHeader:
      state_.module_header_state = static_cast<ModuleHeaderState&&>(state);
      break;
    case kSectionID:
      state_.section_id_state = static_cast<SectionIDState&&>(state);
      break;
    case kSectionLength:
      state_.section_length_state = static_cast<SectionLengthState&&>(state);
      break;
    case kSectionPayload:
      state_.section_payload_state = static_cast<SectionPayloadState&&>(state);
      break;
    case kNumberOfFunctions:
      state_.number_of_functions_state =
          static_cast<NumberOfFunctionsState&&>(state);
      break;
    case kFunctionLength:
      state_.function_length_state = static_cast<FunctionLengthState&&>(state);
      break;
    case kFunctionPayload:
      state_.function_payload_state =
          static_cast<FunctionPayloadState&&>(state);
      break;
  }
}

uint8_t* StreamingDecoder::get_buffer() {
  switch (state_.base.state) {
    case StreamingState::kModuleHeader:
      return state_.module_header_state.byte_buffer;
    case StreamingState::kSectionID:
      return &state_.section_id_state.id;
    case StreamingState::kSectionLength:
      return state_.section_length_state.byte_buffer;
    case StreamingState::kSectionPayload:
      SectionBuffer* buffer = state_.section_payload_state.buffer;
      return buffer->bytes() + buffer->payload_offset();
    case StreamingState::kNumberOfFunctions:
      SectionBuffer* buffer = state_.number_of_functions_state.buffer;
      return buffer->bytes() + buffer->payload_offset();
    case StreamingState::kFunctionLength:
      SectionBuffer* buffer = state_.function_length_state.buffer;
      return buffer->bytes() + state_.function_length_state.buffer_offset;
    case StreamingState::kFunctionPayload:
      return state_.function_payload_state.byte_buffer;
  }
  UNREACHABLE();
  return nullptr;
}

int32_t StreamingDecoder::get_size() {
  switch (state_.base.state) {
    case StreamingState::kModuleHeader:
      return kModuleHeaderSize;
    case StreamingState::kSectionID:
      return 1;
    case StreamingState::kSectionLength:
      return kNumBytesLength;
    case StreamingState::kSectionPayload:
      return state_.section_payload_state.buffer->payload_length();
    case StreamingState::kNumberOfFunctions:
      return kNumBytesLength;
    case StreamingState::kFunctionLength:
      return kNumBytesLength;
    case StreamingState::kFunctionPayload:
      return state_.function_payload_state.size;
  }
  UNREACHABLE();
  return 0;
}

int32_t StreamingDecoder::get_offset() { return state_.base.offset; }

void StreamingDecoder::increase_offset(int32_t value) {
  state_.base.offset += value;
}

int32_t StreamingDecoder::get_remaining_bytes() {
  return get_size() - get_offset();
}

void StreamingDecoder::OnBytesReceived(const uint8_t* bytes, size_t size) {
  // The current reading position in the bytes array.
  const uint8_t* end = bytes + size;
  while (decoder_.ok() && bytes < end) {
    int32_t num_bytes =
        std::min(static_cast<int32_t>(end - bytes), get_remaining_bytes());
    memcpy(get_buffer() + get_offset(), bytes, num_bytes);
    bytes += num_bytes;
    increase_offset(num_bytes);
    if (get_remaining_bytes() == 0 || bytes == end) {
      bytes -= DecodeAndSwitchState();
    }
  }
  total_size_ += size;
}

MaybeHandle<WasmModuleObject> StreamingDecoder::Finish() {
  return Handle<WasmModuleObject>::null();
}

bool StreamingDecoder::FinishForTesting() {
  return decoder_.ok() && state_.base.state == StreamingState::kSectionID;
}

#define BYTES(x) (x & 0xff), (x >> 8) & 0xff, (x >> 16) & 0xff, (x >> 24) & 0xff
// Decode the module header. The error state of the decoder stores the result.
void StreamingDecoder::DecodeModuleHeader() {
  // TODO(ahaas): Share code with the module-decoder.
  // Make sure we deallocate the byte buffer of the module header.
  decoder_.Reset(get_buffer(), get_buffer() + get_size());
  // TODO(ahaas): Set the correct byte offset in the decoder in case there is an
  // error in consume_u32.
  uint32_t magic_word = decoder_.consume_u32("wasm magic");
  if (magic_word != kWasmMagic) {
    decoder_.errorf(nullptr,
                    "expected magic word %02x %02x %02x %02x, "
                    "found %02x %02x %02x %02x",
                    BYTES(kWasmMagic), BYTES(magic_word));
  }
  uint32_t magic_version = decoder_.consume_u32("wasm version");
  if (magic_version != kWasmVersion) {
    decoder_.errorf(nullptr,
                    "expected version %02x %02x %02x %02x, "
                    "found %02x %02x %02x %02x",
                    BYTES(kWasmVersion), BYTES(magic_version));
  }
}
#undef BYTES

// Decode the length from the {length_buffer_}. Return the number of bytes read.
int32_t StreamingDecoder::DecodeLength(int32_t* output, bool check) {
  decoder_.Reset(get_buffer(), get_buffer() + get_offset());
  *output = decoder_.consume_i32v();
  int32_t result = static_cast<int32_t>(decoder_.pc() - get_buffer());
  if (!check && decoder_.failed()) {
    decoder_.Reset(nullptr, nullptr);
    return -1;
  }
  return result;
}
