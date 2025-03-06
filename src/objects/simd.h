// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_SIMD_H_
#define V8_OBJECTS_SIMD_H_

#include <cstdint>

#include "src/objects/string.h"

namespace v8 {
namespace internal {

uintptr_t ArrayIndexOfIncludesSmiOrObject(Address array_start,
                                          uintptr_t array_len,
                                          uintptr_t from_index,
                                          Address search_element);
uintptr_t ArrayIndexOfIncludesDouble(Address array_start, uintptr_t array_len,
                                     uintptr_t from_index,
                                     Address search_element);
Tagged<Object> Uint8ArrayToHex(const char* bytes, size_t length,
                               DirectHandle<SeqOneByteString> string_output);

namespace {

V8_ALLOW_UNUSED Maybe<uint8_t> HexToUint8(Isolate* isolate, base::uc16 hex) {
  if (hex >= '0' && hex <= '9') {
    return Just<uint8_t>(hex - '0');
  } else if (hex >= 'a' && hex <= 'f') {
    return Just<uint8_t>(hex - 'a' + 10);
  } else if (hex >= 'A' && hex <= 'F') {
    return Just<uint8_t>(hex - 'A' + 10);
  }

  isolate->Throw(
      *isolate->factory()->NewSyntaxError(MessageTemplate::kInvalidHexString));
  return Nothing<uint8_t>();
}

template <typename T>
Maybe<DirectHandle<JSArrayBuffer>> Uint8ArrayFromHexSlow(
    Isolate* isolate, base::Vector<T> input_vector, size_t& output_length) {
  const char method_name[] = "Uint8Array.fromHex";
  size_t input_length = input_vector.size();
  DirectHandle<JSArrayBuffer> buffer;
  if (input_length % 2 != 0) {
    isolate->Throw(*isolate->factory()->NewSyntaxError(
        MessageTemplate::kInvalidHexString));
    return Nothing<DirectHandle<JSArrayBuffer>>();
  }

  output_length = (input_length / 2);

  MaybeDirectHandle<JSArrayBuffer> result_buffer =
      isolate->factory()->NewJSArrayBufferAndBackingStore(
          output_length, InitializedFlag::kUninitialized);
  if (!result_buffer.ToHandle(&buffer)) {
    isolate->Throw(*isolate->factory()->NewRangeError(
        MessageTemplate::kOutOfMemory,
        isolate->factory()->NewStringFromAsciiChecked(method_name)));
    return Nothing<DirectHandle<JSArrayBuffer>>();
  }

  size_t index = 0;
  for (uint32_t i = 0; i < input_length; i += 2) {
    T higher = input_vector[i];
    T lower = input_vector[i + 1];

    uint8_t result = 0;
    Maybe<uint8_t> maybe_result = HexToUint8(isolate, higher);
    if (!maybe_result.To(&result)) {
      return Nothing<DirectHandle<JSArrayBuffer>>();
    }

    uint8_t result_low = 0;
    Maybe<uint8_t> maybe_result_low = HexToUint8(isolate, lower);
    if (!maybe_result_low.To(&result_low)) {
      return Nothing<DirectHandle<JSArrayBuffer>>();
    }

    result <<= 4;
    result += result_low;
    reinterpret_cast<uint8_t*>(buffer->backing_store())[index++] = result;
  }
  return Just<DirectHandle<JSArrayBuffer>>(buffer);
}

}  // namespace
template <typename T>
Maybe<DirectHandle<JSArrayBuffer>> Uint8ArrayFromHex(
    Isolate* isolate, base::Vector<T> input_vector, size_t& output_length) {
  // #ifdef __SSE3__
  //   if (get_vectorization_kind() == SimdKinds::kAVX2 ||
  //       get_vectorization_kind() == SimdKinds::kSSE) {
  //     {
  //       DisallowGarbageCollection no_gc;
  //       Uint8ArrayFromHexFastWithSSE(bytes, string_output->GetChars(no_gc),
  //       length);
  //     }
  //     return *string_output;
  //   }
  // #endif

  return Uint8ArrayFromHexSlow(isolate, input_vector, output_length);
}

}  // namespace internal
}  // namespace v8

#endif  // V8_OBJECTS_SIMD_H_
