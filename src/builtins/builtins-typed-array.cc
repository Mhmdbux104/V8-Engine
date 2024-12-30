// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <cstdint>
#include <cstring>
#include <memory>
#include <utility>

#include "src/builtins/builtins-utils-inl.h"
#include "src/builtins/builtins.h"
#include "src/common/globals.h"
#include "src/common/message-template.h"
#include "src/handles/handles.h"
#include "src/logging/counters.h"
#include "src/objects/backing-store.h"
#include "src/objects/elements.h"
#include "src/objects/heap-number-inl.h"
#include "src/objects/heap-object.h"
#include "src/objects/js-array-buffer-inl.h"
#include "src/objects/js-array-buffer.h"
#include "src/objects/objects-inl.h"
#include "src/objects/objects.h"
#include "src/utils/memcopy.h"
#include "src/utils/utils.h"
#include "third_party/simdutf/simdutf.h"

namespace v8 {
namespace internal {

// -----------------------------------------------------------------------------
// ES6 section 22.2 TypedArray Objects

// ES6 section 22.2.3.1 get %TypedArray%.prototype.buffer
BUILTIN(TypedArrayPrototypeBuffer) {
  HandleScope scope(isolate);
  CHECK_RECEIVER(JSTypedArray, typed_array,
                 "get %TypedArray%.prototype.buffer");
  return *typed_array->GetBuffer();
}

namespace {

int64_t CapRelativeIndex(DirectHandle<Object> num, int64_t minimum,
                         int64_t maximum) {
  if (V8_LIKELY(IsSmi(*num))) {
    int64_t relative = Smi::ToInt(*num);
    return relative < 0 ? std::max<int64_t>(relative + maximum, minimum)
                        : std::min<int64_t>(relative, maximum);
  } else {
    DCHECK(IsHeapNumber(*num));
    double relative = Cast<HeapNumber>(*num)->value();
    DCHECK(!std::isnan(relative));
    return static_cast<int64_t>(
        relative < 0 ? std::max<double>(relative + maximum, minimum)
                     : std::min<double>(relative, maximum));
  }
}

}  // namespace

BUILTIN(TypedArrayPrototypeCopyWithin) {
  HandleScope scope(isolate);

  DirectHandle<JSTypedArray> array;
  const char* method_name = "%TypedArray%.prototype.copyWithin";
  ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
      isolate, array,
      JSTypedArray::Validate(isolate, args.receiver(), method_name));

  int64_t len = array->GetLength();
  int64_t to = 0;
  int64_t from = 0;
  int64_t final = len;

  if (V8_LIKELY(args.length() > 1)) {
    DirectHandle<Object> num;
    ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
        isolate, num, Object::ToInteger(isolate, args.at<Object>(1)));
    to = CapRelativeIndex(num, 0, len);

    if (args.length() > 2) {
      ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
          isolate, num, Object::ToInteger(isolate, args.at<Object>(2)));
      from = CapRelativeIndex(num, 0, len);

      DirectHandle<Object> end = args.atOrUndefined(isolate, 3);
      if (!IsUndefined(*end, isolate)) {
        ASSIGN_RETURN_FAILURE_ON_EXCEPTION(isolate, num,
                                           Object::ToInteger(isolate, end));
        final = CapRelativeIndex(num, 0, len);
      }
    }
  }

  int64_t count = std::min<int64_t>(final - from, len - to);
  if (count <= 0) return *array;

  // TypedArray buffer may have been transferred/detached during parameter
  // processing above.
  if (V8_UNLIKELY(array->WasDetached())) {
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate, NewTypeError(MessageTemplate::kDetachedOperation,
                              isolate->factory()->NewStringFromAsciiChecked(
                                  method_name)));
  }

  if (V8_UNLIKELY(array->is_backed_by_rab())) {
    bool out_of_bounds = false;
    int64_t new_len = array->GetLengthOrOutOfBounds(out_of_bounds);
    if (out_of_bounds) {
      const MessageTemplate message = MessageTemplate::kDetachedOperation;
      DirectHandle<String> operation =
          isolate->factory()->NewStringFromAsciiChecked(method_name);
      THROW_NEW_ERROR_RETURN_FAILURE(isolate, NewTypeError(message, operation));
    }
    if (new_len < len) {
      // We don't need to account for growing, since we only copy an already
      // determined number of elements and growing won't change it. If to >
      // new_len or from > new_len, the count below will be < 0, so we don't
      // need to check them separately.
      if (final > new_len) {
        final = new_len;
      }
      count = std::min<int64_t>(final - from, new_len - to);
      if (count <= 0) {
        return *array;
      }
    }
  }

  // Ensure processed indexes are within array bounds
  DCHECK_GE(from, 0);
  DCHECK_LT(from, len);
  DCHECK_GE(to, 0);
  DCHECK_LT(to, len);
  DCHECK_GE(len - count, 0);

  size_t element_size = array->element_size();
  to = to * element_size;
  from = from * element_size;
  count = count * element_size;

  uint8_t* data = static_cast<uint8_t*>(array->DataPtr());
  if (array->buffer()->is_shared()) {
    base::Relaxed_Memmove(reinterpret_cast<base::Atomic8*>(data + to),
                          reinterpret_cast<base::Atomic8*>(data + from), count);
  } else {
    std::memmove(data + to, data + from, count);
  }

  return *array;
}

BUILTIN(TypedArrayPrototypeFill) {
  HandleScope scope(isolate);

  DirectHandle<JSTypedArray> array;
  const char* method_name = "%TypedArray%.prototype.fill";
  ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
      isolate, array,
      JSTypedArray::Validate(isolate, args.receiver(), method_name));
  ElementsKind kind = array->GetElementsKind();

  DirectHandle<Object> obj_value = args.atOrUndefined(isolate, 1);
  if (IsBigIntTypedArrayElementsKind(kind)) {
    ASSIGN_RETURN_FAILURE_ON_EXCEPTION(isolate, obj_value,
                                       BigInt::FromObject(isolate, obj_value));
  } else {
    ASSIGN_RETURN_FAILURE_ON_EXCEPTION(isolate, obj_value,
                                       Object::ToNumber(isolate, obj_value));
  }

  int64_t len = array->GetLength();
  int64_t start = 0;
  int64_t end = len;

  if (args.length() > 2) {
    DirectHandle<Object> num = args.atOrUndefined(isolate, 2);
    if (!IsUndefined(*num, isolate)) {
      ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
          isolate, num, Object::ToInteger(isolate, num));
      start = CapRelativeIndex(num, 0, len);

      num = args.atOrUndefined(isolate, 3);
      if (!IsUndefined(*num, isolate)) {
        ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
            isolate, num, Object::ToInteger(isolate, num));
        end = CapRelativeIndex(num, 0, len);
      }
    }
  }

  if (V8_UNLIKELY(array->WasDetached())) {
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate, NewTypeError(MessageTemplate::kDetachedOperation,
                              isolate->factory()->NewStringFromAsciiChecked(
                                  method_name)));
  }

  if (V8_UNLIKELY(array->IsVariableLength())) {
    if (array->IsOutOfBounds()) {
      const MessageTemplate message = MessageTemplate::kDetachedOperation;
      DirectHandle<String> operation =
          isolate->factory()->NewStringFromAsciiChecked(method_name);
      THROW_NEW_ERROR_RETURN_FAILURE(isolate, NewTypeError(message, operation));
    }
    end = std::min(end, static_cast<int64_t>(array->GetLength()));
  }

  int64_t count = end - start;
  if (count <= 0) return *array;

  // Ensure processed indexes are within array bounds
  DCHECK_GE(start, 0);
  DCHECK_LT(start, len);
  DCHECK_GE(end, 0);
  DCHECK_LE(end, len);
  DCHECK_LE(count, len);

  RETURN_RESULT_OR_FAILURE(isolate, ElementsAccessor::ForKind(kind)->Fill(
                                        array, obj_value, start, end));
}

BUILTIN(TypedArrayPrototypeIncludes) {
  HandleScope scope(isolate);

  DirectHandle<JSTypedArray> array;
  const char* method_name = "%TypedArray%.prototype.includes";
  ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
      isolate, array,
      JSTypedArray::Validate(isolate, args.receiver(), method_name));

  if (args.length() < 2) return ReadOnlyRoots(isolate).false_value();

  int64_t len = array->GetLength();
  if (len == 0) return ReadOnlyRoots(isolate).false_value();

  int64_t index = 0;
  if (args.length() > 2) {
    DirectHandle<Object> num;
    ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
        isolate, num, Object::ToInteger(isolate, args.at<Object>(2)));
    index = CapRelativeIndex(num, 0, len);
  }

  DirectHandle<Object> search_element = args.atOrUndefined(isolate, 1);
  ElementsAccessor* elements = array->GetElementsAccessor();
  Maybe<bool> result =
      elements->IncludesValue(isolate, array, search_element, index, len);
  MAYBE_RETURN(result, ReadOnlyRoots(isolate).exception());
  return *isolate->factory()->ToBoolean(result.FromJust());
}

BUILTIN(TypedArrayPrototypeIndexOf) {
  HandleScope scope(isolate);

  DirectHandle<JSTypedArray> array;
  const char* method_name = "%TypedArray%.prototype.indexOf";
  ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
      isolate, array,
      JSTypedArray::Validate(isolate, args.receiver(), method_name));

  int64_t len = array->GetLength();
  if (len == 0) return Smi::FromInt(-1);

  int64_t index = 0;
  if (args.length() > 2) {
    DirectHandle<Object> num;
    ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
        isolate, num, Object::ToInteger(isolate, args.at<Object>(2)));
    index = CapRelativeIndex(num, 0, len);
  }

  if (V8_UNLIKELY(array->WasDetached())) return Smi::FromInt(-1);

  if (V8_UNLIKELY(array->IsVariableLength() && array->IsOutOfBounds())) {
    return Smi::FromInt(-1);
  }

  DirectHandle<Object> search_element = args.atOrUndefined(isolate, 1);
  ElementsAccessor* elements = array->GetElementsAccessor();
  Maybe<int64_t> result =
      elements->IndexOfValue(isolate, array, search_element, index, len);
  MAYBE_RETURN(result, ReadOnlyRoots(isolate).exception());
  return *isolate->factory()->NewNumberFromInt64(result.FromJust());
}

BUILTIN(TypedArrayPrototypeLastIndexOf) {
  HandleScope scope(isolate);

  DirectHandle<JSTypedArray> array;
  const char* method_name = "%TypedArray%.prototype.lastIndexOf";
  ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
      isolate, array,
      JSTypedArray::Validate(isolate, args.receiver(), method_name));

  int64_t len = array->GetLength();
  if (len == 0) return Smi::FromInt(-1);

  int64_t index = len - 1;
  if (args.length() > 2) {
    DirectHandle<Object> num;
    ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
        isolate, num, Object::ToInteger(isolate, args.at<Object>(2)));
    // Set a negative value (-1) for returning -1 if num is negative and
    // len + num is still negative. Upper bound is len - 1.
    index = std::min<int64_t>(CapRelativeIndex(num, -1, len), len - 1);
  }

  if (index < 0) return Smi::FromInt(-1);

  if (V8_UNLIKELY(array->WasDetached())) return Smi::FromInt(-1);
  if (V8_UNLIKELY(array->IsVariableLength() && array->IsOutOfBounds())) {
    return Smi::FromInt(-1);
  }

  DirectHandle<Object> search_element = args.atOrUndefined(isolate, 1);
  ElementsAccessor* elements = array->GetElementsAccessor();
  Maybe<int64_t> result =
      elements->LastIndexOfValue(array, search_element, index);
  MAYBE_RETURN(result, ReadOnlyRoots(isolate).exception());
  return *isolate->factory()->NewNumberFromInt64(result.FromJust());
}

BUILTIN(TypedArrayPrototypeReverse) {
  HandleScope scope(isolate);

  DirectHandle<JSTypedArray> array;
  const char* method_name = "%TypedArray%.prototype.reverse";
  ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
      isolate, array,
      JSTypedArray::Validate(isolate, args.receiver(), method_name));

  ElementsAccessor* elements = array->GetElementsAccessor();
  elements->Reverse(*array);
  return *array;
}

simdutf::base64_options MapOptAlphabetToSimdAlphabet(
    Isolate* isolate, Handle<String> alphabet_string) {
  alphabet_string = String::Flatten(isolate, alphabet_string);

  DisallowGarbageCollection no_gc;
  String::FlatContent alphabet_content = alphabet_string->GetFlatContent(no_gc);

  const unsigned char* alphabet_string_to_compare =
      alphabet_content.ToOneByteVector().data();
  size_t alphabet_length =
      strlen(reinterpret_cast<const char*>(alphabet_string_to_compare));

  if (CompareCharsEqual(alphabet_string_to_compare, "base64",
                        alphabet_length)) {
    return simdutf::base64_default;
  } else if (CompareCharsEqual(alphabet_string_to_compare, "base64url",
                               alphabet_length)) {
    return simdutf::base64_url;
  }

  // returning anything other than base64 and base64url
  return simdutf::base64_reverse_padding;
}

const char* MapSimdErrorCodeToString(simdutf::error_code error) {
  switch (error) {
    case simdutf::error_code::INVALID_BASE64_CHARACTER:
      return "Found a character that cannot be part of a valid base64 string.";
    case simdutf::error_code::BASE64_INPUT_REMAINDER:
      return "The base64 input terminates with a single character, excluding "
             "padding (=).";
    default:
      // Probably unreachanle
      return "Something went wrong.";
  }
}

// https://tc39.es/proposal-arraybuffer-base64/spec/#sec-uint8array.frombase64
BUILTIN(Uint8ArrayFromBase64) {
  HandleScope scope(isolate);

  const char* method_name = "Uint8Array.fromBase64";

  // 1. If string is not a String, throw a TypeError exception.
  Handle<Object> input = args.at(1);
  if (!IsString(*input)) {
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate, NewTypeError(MessageTemplate::kArgumentIsNonString,
                              isolate->factory()->NewStringFromAsciiChecked(
                                  method_name)));
  }

  Handle<String> input_string;
  ASSIGN_RETURN_FAILURE_ON_EXCEPTION(isolate, input_string,
                                     Object::ToString(isolate, input));
  input_string = String::Flatten(isolate, input_string);

  // 2. Let opts be ? GetOptionsObject(options).
  Handle<Object> options = args.atOrUndefined(isolate, 2);

  // 3. Let alphabet be ? Get(opts, "alphabet").
  Handle<Object> opt_alphabet;
  ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
      isolate, opt_alphabet,
      JSObject::ReadFromOptionsBag(
          options, isolate->factory()->NewStringFromAsciiChecked("alphabet"),
          isolate));

  if (IsJSObject(*opt_alphabet)) {
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate, NewTypeError(MessageTemplate::kInvalidAlphabet));
  }
  // 4. If alphabet is undefined, set alphabet to "base64".
  simdutf::base64_options alphabet;
  if (IsUndefined(*opt_alphabet)) {
    alphabet = simdutf::base64_default;
  } else {
    Handle<String> alphabet_string;
    ASSIGN_RETURN_FAILURE_ON_EXCEPTION(isolate, alphabet_string,
                                       Object::ToString(isolate, opt_alphabet));

    alphabet = MapOptAlphabetToSimdAlphabet(isolate, alphabet_string);
  }

  // 5. If alphabet is neither "base64" nor "base64url", throw a TypeError
  // exception.
  if (alphabet != simdutf::base64_default && alphabet != simdutf::base64_url) {
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate, NewTypeError(MessageTemplate::kInvalidAlphabet));
  }

  // 6. Let lastChunkHandling be ? Get(opts, "lastChunkHandling").
  Handle<Object> opt_lastChunkHandling;
  ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
      isolate, opt_lastChunkHandling,
      JSObject::ReadFromOptionsBag(
          options,
          isolate->factory()->NewStringFromAsciiChecked("lastChunkHandling"),
          isolate));

  if (IsJSObject(*opt_lastChunkHandling)) {
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate, NewTypeError(MessageTemplate::kInvalidLastChunkHandling));
  }

  // 7. If lastChunkHandling is undefined, set lastChunkHandling to "loose".
  simdutf::last_chunk_handling_options lastChunkHandling;
  if (IsUndefined(*opt_lastChunkHandling)) {
    lastChunkHandling = simdutf::last_chunk_handling_options::loose;
  } else {
    // 8. If lastChunkHandling is not one of "loose", "strict", or
    // "stop-before-partial", throw a TypeError exception.
    Handle<String> lastChunkHandling_string;
    ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
        isolate, lastChunkHandling_string,
        Object::ToString(isolate, opt_lastChunkHandling));

    lastChunkHandling_string =
        String::Flatten(isolate, lastChunkHandling_string);

    const unsigned char* lastChunkHandling_string_to_compare;
    {
      DisallowGarbageCollection no_gc;
      String::FlatContent lastChunkHandling_content =
          lastChunkHandling_string->GetFlatContent(no_gc);
      lastChunkHandling_string_to_compare =
          lastChunkHandling_content.ToOneByteVector().data();
    }
    size_t lastChunkHandling_length = strlen(
        reinterpret_cast<const char*>(lastChunkHandling_string_to_compare));
    if (CompareCharsEqual(lastChunkHandling_string_to_compare, "loose",
                          lastChunkHandling_length)) {
      lastChunkHandling = simdutf::last_chunk_handling_options::loose;
    } else if (CompareCharsEqual(lastChunkHandling_string_to_compare, "strict",
                                 lastChunkHandling_length)) {
      lastChunkHandling = simdutf::last_chunk_handling_options::strict;
    } else if (CompareCharsEqual(lastChunkHandling_string_to_compare,
                                 "stop-before-partial",
                                 lastChunkHandling_length)) {
      lastChunkHandling =
          simdutf::last_chunk_handling_options::stop_before_partial;
    } else {
      THROW_NEW_ERROR_RETURN_FAILURE(
          isolate, NewTypeError(MessageTemplate::kInvalidLastChunkHandling));
    }
  }

  const unsigned char* input_vector;
  size_t input_length;
  size_t output_length;
  {
    DisallowGarbageCollection no_gc;
    String::FlatContent input_content = input_string->GetFlatContent(no_gc);
    if (input_content.IsOneByte()) {
      input_vector = input_content.ToOneByteVector().data();
      input_length = input_content.ToOneByteVector().size();
    } else {  // IsTwoByte()
      // To handle test case of illegal characters. We may need two different
      // paths
      input_vector = static_cast<const unsigned char*>(
          reinterpret_cast<const void*>(input_content.ToUC16Vector().data()));
      input_length = input_content.ToUC16Vector().size();
    }
    output_length = simdutf::maximal_binary_length_from_base64(
        const_cast<char*>(reinterpret_cast<const char*>(input_vector)),
        input_length);
  }

  simdutf::result simd_result;
  Handle<JSArrayBuffer> result_buffer =
      isolate->factory()
          ->NewJSArrayBufferAndBackingStore(output_length,
                                            InitializedFlag::kUninitialized)
          .ToHandleChecked();
  // 9. Let result be ? FromBase64(string, alphabet, lastChunkHandling).
  simd_result = simdutf::base64_to_binary_safe(
      const_cast<char*>(reinterpret_cast<const char*>(input_vector)),
      input_length,
      const_cast<char*>(
          reinterpret_cast<const char*>(result_buffer->backing_store())),
      output_length, alphabet, lastChunkHandling);

  // 10. If result.[[Error]] is not none, then
  // a. Throw result.[[Error]].
  if (simd_result.error != simdutf::error_code::SUCCESS) {
    const char* error_message = MapSimdErrorCodeToString(simd_result.error);
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate, NewSyntaxError(MessageTemplate::kUnsuccessfulFromBase64,
                                isolate->factory()->NewStringFromAsciiChecked(
                                    error_message)));
  }

  // 10. Let resultLength be the length of result.[[Bytes]].
  // 11. Let ta be ? AllocateTypedArray("Uint8Array", %Uint8Array%,
  // "%Uint8Array.prototype%", resultLength).
  // 12. Set the value at each index of
  // ta.[[ViewedArrayBuffer]].[[ArrayBufferData]] to the value at the
  // corresponding index of result.[[Bytes]].
  // 13. Return ta.
  Handle<JSTypedArray> result_typed_array = isolate->factory()->NewJSTypedArray(
      kExternalUint8Array, result_buffer, 0, output_length);
  result_buffer->set_byte_length(
      result_typed_array
          ->length());  // But isn't there anything else we can do?
  return *result_typed_array;
}

}  // namespace internal
}  // namespace v8
