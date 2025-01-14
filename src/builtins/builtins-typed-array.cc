// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/base/strings.h"
#include "src/builtins/builtins-utils-inl.h"
#include "src/builtins/builtins.h"
#include "src/common/message-template.h"
#include "src/logging/counters.h"
#include "src/objects/elements.h"
#include "src/objects/heap-number-inl.h"
#include "src/objects/js-array-buffer-inl.h"
#include "src/objects/js-array-buffer.h"
#include "src/objects/objects-inl.h"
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

namespace {

Maybe<simdutf::base64_options> MapOptionAlphabetToSimdutfAlphabet(
    Isolate* isolate, Handle<String> alphabet_string) {
  size_t alphabet_length = alphabet_string->length();
  if (alphabet_length != 6 && alphabet_length != 9) {
    isolate->Throw(
        *isolate->factory()->NewTypeError(MessageTemplate::kInvalidAlphabet));
    return Nothing<simdutf::base64_options>();
  }
  alphabet_string = String::Flatten(isolate, alphabet_string);

  {
    DisallowGarbageCollection no_gc;
    String::FlatContent alphabet_content =
        alphabet_string->GetFlatContent(no_gc);

    if (alphabet_content.IsOneByte()) {
      const unsigned char* alphabet_string_to_compare =
          alphabet_content.ToOneByteVector().data();

      if (CompareCharsEqual(alphabet_string_to_compare, "base64",
                            alphabet_length)) {
        return Just<simdutf::base64_options>(simdutf::base64_default);
      } else if (CompareCharsEqual(alphabet_string_to_compare, "base64url",
                                   alphabet_length)) {
        return Just<simdutf::base64_options>(simdutf::base64_url);
      }
    } else {
      const base::uc16* alphabet_string_to_compare =
          alphabet_content.ToUC16Vector().data();

      if (CompareCharsEqual(alphabet_string_to_compare, "base64",
                            alphabet_length)) {
        return Just<simdutf::base64_options>(simdutf::base64_default);
      } else if (CompareCharsEqual(alphabet_string_to_compare, "base64url",
                                   alphabet_length)) {
        return Just<simdutf::base64_options>(simdutf::base64_url);
      }
    }
  }
  isolate->Throw(
      *isolate->factory()->NewTypeError(MessageTemplate::kInvalidAlphabet));
  return Nothing<simdutf::base64_options>();
}

Maybe<simdutf::last_chunk_handling_options>
MapOptionLastChunkHandlingToSimdutfLastChunkHandling(
    Isolate* isolate, Handle<String> last_chunk_handling_string) {
  size_t last_chunk_handling_length = last_chunk_handling_string->length();
  if (last_chunk_handling_length != 5 && last_chunk_handling_length != 6 &&
      last_chunk_handling_length != 19) {
    isolate->Throw(*isolate->factory()->NewTypeError(
        MessageTemplate::kInvalidLastChunkHandling));
    return Nothing<simdutf::last_chunk_handling_options>();
  }
  last_chunk_handling_string =
      String::Flatten(isolate, last_chunk_handling_string);
  {
    DisallowGarbageCollection no_gc;
    String::FlatContent last_chunk_handling_content =
        last_chunk_handling_string->GetFlatContent(no_gc);

    if (last_chunk_handling_content.IsOneByte()) {
      const unsigned char* last_chunk_handling_string_to_compare =
          last_chunk_handling_content.ToOneByteVector().data();

      if (CompareCharsEqual(last_chunk_handling_string_to_compare, "loose",
                            last_chunk_handling_length)) {
        return Just<simdutf::last_chunk_handling_options>(
            simdutf::last_chunk_handling_options::loose);
      } else if (CompareCharsEqual(last_chunk_handling_string_to_compare,
                                   "strict", last_chunk_handling_length)) {
        return Just<simdutf::last_chunk_handling_options>(
            simdutf::last_chunk_handling_options::strict);
      } else if (CompareCharsEqual(last_chunk_handling_string_to_compare,
                                   "stop-before-partial",
                                   last_chunk_handling_length)) {
        return Just<simdutf::last_chunk_handling_options>(
            simdutf::last_chunk_handling_options::stop_before_partial);
      }
    } else {
      const base::uc16* last_chunk_handling_string_to_compare =
          last_chunk_handling_content.ToUC16Vector().data();

      if (CompareCharsEqual(last_chunk_handling_string_to_compare, "loose",
                            last_chunk_handling_length)) {
        return Just<simdutf::last_chunk_handling_options>(
            simdutf::last_chunk_handling_options::loose);
      } else if (CompareCharsEqual(last_chunk_handling_string_to_compare,
                                   "strict", last_chunk_handling_length)) {
        return Just<simdutf::last_chunk_handling_options>(
            simdutf::last_chunk_handling_options::strict);
      } else if (CompareCharsEqual(last_chunk_handling_string_to_compare,
                                   "stop-before-partial",
                                   last_chunk_handling_length)) {
        return Just<simdutf::last_chunk_handling_options>(
            simdutf::last_chunk_handling_options::stop_before_partial);
      }
    }
  }
  isolate->Throw(*isolate->factory()->NewTypeError(
      MessageTemplate::kInvalidLastChunkHandling));
  return Nothing<simdutf::last_chunk_handling_options>();
}

MessageTemplate MapSimdutfErrorCodeToMessageTemplate(
    simdutf::error_code error) {
  switch (error) {
    case simdutf::error_code::INVALID_BASE64_CHARACTER:
      return MessageTemplate::kInvalidBase64Character;
    case simdutf::error_code::BASE64_INPUT_REMAINDER:
      return MessageTemplate::kBase64InputRemainder;
    case simdutf::error_code::BASE64_EXTRA_BITS:
      return MessageTemplate::kBase64ExtraBits;
    default:
      // Unreachable.
      return MessageTemplate::kUnsuccessfulFromBase64;
  }
}

}  // namespace

// https://tc39.es/proposal-arraybuffer-base64/spec/#sec-uint8array.frombase64
BUILTIN(Uint8ArrayFromBase64) {
  HandleScope scope(isolate);

  const char method_name[] = "Uint8Array.fromBase64";
  // 1. If string is not a String, throw a TypeError exception.
  Handle<Object> input = args.atOrUndefined(isolate, 1);
  if (!IsString(*input)) {
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate, NewTypeError(MessageTemplate::kArgumentIsNonString,
                              isolate->factory()->NewStringFromAsciiChecked(
                                  method_name)));
  }

  // Handle<String> input_string;
  // ASSIGN_RETURN_FAILURE_ON_EXCEPTION(isolate, input_string,
  //                                    Object::ToString(isolate, input));
  Handle<String> input_string = String::Flatten(
      isolate, Object::ToString(isolate, input).ToHandleChecked());

  // 2. Let opts be ? GetOptionsObject(options).
  Handle<Object> options = args.atOrUndefined(isolate, 2);

  // 3. Let alphabet be ? Get(opts, "alphabet").
  Handle<Object> opt_alphabet;
  ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
      isolate, opt_alphabet,
      JSObject::ReadFromOptionsBag(
          options, isolate->factory()->alphabet_string(), isolate));

  // 4. If alphabet is undefined, set alphabet to "base64".
  simdutf::base64_options alphabet;
  if (IsUndefined(*opt_alphabet)) {
    alphabet = simdutf::base64_default;
  } else if (!IsString(*opt_alphabet)) {
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate, NewTypeError(MessageTemplate::kInvalidAlphabet));
  } else {
    // 5. If alphabet is neither "base64" nor "base64url", throw a TypeError
    // exception.
    Handle<String> alphabet_string;
    ASSIGN_RETURN_FAILURE_ON_EXCEPTION(isolate, alphabet_string,
                                       Object::ToString(isolate, opt_alphabet));

    Maybe<simdutf::base64_options> maybe_alphabet =
        MapOptionAlphabetToSimdutfAlphabet(isolate, alphabet_string);
    if (!maybe_alphabet.IsNothing()) {
      alphabet = maybe_alphabet.FromJust();
    } else {
      return ReadOnlyRoots(isolate).exception();
    }
  }

  // 6. Let lastChunkHandling be ? Get(opts, "lastChunkHandling").
  Handle<Object> opt_last_chunk_handling;
  ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
      isolate, opt_last_chunk_handling,
      JSObject::ReadFromOptionsBag(
          options, isolate->factory()->last_chunk_handling_string(), isolate));

  // 7. If lastChunkHandling is undefined, set lastChunkHandling to "loose".
  simdutf::last_chunk_handling_options last_chunk_handling;
  if (IsUndefined(*opt_last_chunk_handling)) {
    last_chunk_handling = simdutf::last_chunk_handling_options::loose;
  } else if (!IsString(*opt_last_chunk_handling)) {
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate, NewTypeError(MessageTemplate::kInvalidLastChunkHandling));
  } else {
    // 8. If lastChunkHandling is not one of "loose", "strict", or
    // "stop-before-partial", throw a TypeError exception.
    Handle<String> last_chunk_handling_string;
    ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
        isolate, last_chunk_handling_string,
        Object::ToString(isolate, opt_last_chunk_handling));

    Maybe<simdutf::last_chunk_handling_options> maybe_last_chunk_handling =
        MapOptionLastChunkHandlingToSimdutfLastChunkHandling(
            isolate, last_chunk_handling_string);
    if (!maybe_last_chunk_handling.IsNothing()) {
      last_chunk_handling = maybe_last_chunk_handling.FromJust();
    } else {
      return ReadOnlyRoots(isolate).exception();
    }
  }

  // 9. Let result be ? FromBase64(string, alphabet, lastChunkHandling).
  size_t input_length;
  size_t output_length;
  simdutf::result simd_result;
  MaybeHandle<JSArrayBuffer> result_buffer;
  Handle<JSArrayBuffer> buffer;
  {
    DisallowGarbageCollection no_gc;
    String::FlatContent input_content = input_string->GetFlatContent(no_gc);
    if (input_content.IsOneByte()) {
      const unsigned char* input_vector =
          input_content.ToOneByteVector().data();
      input_length = input_content.ToOneByteVector().size();

      output_length = simdutf::maximal_binary_length_from_base64(
          reinterpret_cast<const char*>(input_vector), input_length);

      {
        AllowGarbageCollection gc;
        char* output = new char[output_length];
        simd_result = simdutf::base64_to_binary_safe(
            reinterpret_cast<const char*>(input_vector), input_length, output,
            output_length, alphabet, last_chunk_handling);

        result_buffer = isolate->factory()->NewJSArrayBufferAndBackingStore(
            output_length, InitializedFlag::kUninitialized);

        if (!result_buffer.ToHandle(&buffer)) {
          THROW_NEW_ERROR_RETURN_FAILURE(
              isolate,
              NewRangeError(
                  MessageTemplate::kOutOfMemory,
                  isolate->factory()->NewStringFromAsciiChecked(method_name)));
        }

        for (size_t i = 0; i < output_length; i++) {
          reinterpret_cast<char*>(buffer->backing_store())[i] = output[i];
        }
      }
    } else {
      const base::uc16* input_vector = input_content.ToUC16Vector().data();
      input_length = input_content.ToUC16Vector().size();
      output_length = simdutf::maximal_binary_length_from_base64(
          reinterpret_cast<const char16_t*>(input_vector), input_length);

      {
        AllowGarbageCollection gc;
        char* output = new char[output_length];

        simd_result = simdutf::base64_to_binary_safe(
            reinterpret_cast<const char16_t*>(input_vector), input_length,
            output, output_length, alphabet, last_chunk_handling);

        result_buffer = isolate->factory()->NewJSArrayBufferAndBackingStore(
            output_length, InitializedFlag::kUninitialized);
        if (!result_buffer.ToHandle(&buffer)) {
          THROW_NEW_ERROR_RETURN_FAILURE(
              isolate,
              NewRangeError(
                  MessageTemplate::kOutOfMemory,
                  isolate->factory()->NewStringFromAsciiChecked(method_name)));
        }

        for (size_t i = 0; i < output_length; i++) {
          reinterpret_cast<char*>(buffer->backing_store())[i] = output[i];
        }
      }
    }
  }

  // 10. If result.[[Error]] is not none, then
  //    a. Throw result.[[Error]].
  if (simd_result.error != simdutf::error_code::SUCCESS) {
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate, NewSyntaxError(
                     MapSimdutfErrorCodeToMessageTemplate(simd_result.error)));
  }

  // 11. Let resultLength be the length of result.[[Bytes]].
  // 12. Let ta be ? AllocateTypedArray("Uint8Array", %Uint8Array%,
  // "%Uint8Array.prototype%", resultLength).
  // 13. Set the value at each index of
  // ta.[[ViewedArrayBuffer]].[[ArrayBufferData]] to the value at the
  // corresponding index of result.[[Bytes]].
  // 14. Return ta.
  Handle<JSTypedArray> result_typed_array = isolate->factory()->NewJSTypedArray(
      kExternalUint8Array, buffer, 0, output_length);
  return *result_typed_array;
}

}  // namespace internal
}  // namespace v8
