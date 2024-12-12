// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <cstring>
#include <memory>
#include <utility>

#include "src/builtins/builtins-utils-inl.h"
#include "src/builtins/builtins.h"
#include "src/common/globals.h"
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

  // one byte or two byte two byte
  // immidiately throw error if one byte content.ToOneByteVector().data()
  // Strncmp
  // strncmp(contents.ToOneByteVector().data(), "base64", strlen("base64"))
  // check contects is long enough
  // result == 0
  // https://source.chromium.org/chromium/chromium/src/+/main:v8/src/objects/option-utils.cc;l=46;drc=e8cccbad183b8113cbdaeb9ee3526ee5462c3d02
  // https://source.chromium.org/chromium/chromium/src/+/main:v8/src/objects/option-utils.h;l=125
  if (CompareCharsEqual(alphabet_content.ToOneByteVector().data(), "base64",
                        strlen("base64"))) {
    return simdutf::base64_default;
  } else if (CompareCharsEqual(alphabet_content.ToOneByteVector().data(),
                               "base64", strlen("base64url"))) {
    return simdutf::base64_url;
  }

  // returning anything other than base64 and base64url
  return simdutf::base64_url_with_padding;
}

simdutf::last_chunk_handling_options MapOptLastChunkHandling(
    Isolate* isolate, Handle<String> lastChunkHandling_string) {
  lastChunkHandling_string = String::Flatten(isolate, lastChunkHandling_string);

  DisallowGarbageCollection no_gc;
  String::FlatContent lastChunkHandling_content =
      lastChunkHandling_string->GetFlatContent(no_gc);

  if (CompareCharsEqual(lastChunkHandling_content.ToOneByteVector().data(),
                        "loose", strlen("loose"))) {
    return simdutf::last_chunk_handling_options::loose;
  } else if (CompareCharsEqual(
                 lastChunkHandling_content.ToOneByteVector().data(), "strict",
                 strlen("strict"))) {
    return simdutf::last_chunk_handling_options::strict;
  } else if (CompareCharsEqual(
                 lastChunkHandling_content.ToOneByteVector().data(),
                 "stop-before-partial", strlen("stop-before-partial"))) {
    return simdutf::last_chunk_handling_options::stop_before_partial;
  }

  // Should throw error here
  return simdutf::last_chunk_handling_options::loose;
}

Handle<Object> Uint8ArrayFromBase64SlowPath(
    Handle<Object> input, simdutf::base64_options alphabet,
    simdutf::last_chunk_handling_options lastChunkHandling) {
  return Handle<Object>();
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

  // 7. If lastChunkHandling is undefined, set lastChunkHandling to "loose".
  simdutf::last_chunk_handling_options lastChunkHandling;
  if (IsUndefined(*opt_lastChunkHandling)) {
    lastChunkHandling = simdutf::last_chunk_handling_options::loose;
  } else {
    Handle<String> lastChunkHandling_string;
    ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
        isolate, lastChunkHandling_string,
        Object::ToString(isolate, opt_lastChunkHandling));

    lastChunkHandling =
        MapOptLastChunkHandling(isolate, lastChunkHandling_string);
  }

  // 8. If lastChunkHandling is not one of "loose", "strict", or
  // "stop-before-partial", throw a TypeError exception.
  if (lastChunkHandling != simdutf::last_chunk_handling_options::loose &&
      lastChunkHandling != simdutf::last_chunk_handling_options::strict &&
      lastChunkHandling !=
          simdutf::last_chunk_handling_options::stop_before_partial) {
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate, NewTypeError(MessageTemplate::kInvalidAlphabet));
  }

  const unsigned char* input_vector;
  size_t input_length;
  size_t output_length;
  {
    DisallowGarbageCollection no_gc;
    String::FlatContent input_content = input_string->GetFlatContent(no_gc);
    input_vector = input_content.ToOneByteVector().data();
    input_length = input_content.ToOneByteVector().size();
    output_length = simdutf::maximal_binary_length_from_base64(
        const_cast<char*>(reinterpret_cast<const char*>(input_vector)),
        input_length);
  }

  simdutf::result simd_result;
  uint8_t* output_vector = new uint8_t[output_length];
  // 9. Let result be ? FromBase64(string, alphabet, lastChunkHandling).
  if (lastChunkHandling == simdutf::last_chunk_handling_options::loose) {
    simd_result = simdutf::base64_to_binary_safe(
        const_cast<char*>(reinterpret_cast<const char*>(input_vector)),
        input_length,
        const_cast<char*>(reinterpret_cast<const char*>(output_vector)),
        output_length, alphabet, lastChunkHandling);
  } else {
    // result = Uint8ArrayFromBase64SlowPath(string, alphabet,
    // lastChunkHandling);
  }

  // 10. Let resultLength be the length of result.[[Bytes]].
  // 11. Let ta be ? AllocateTypedArray("Uint8Array", %Uint8Array%,
  // "%Uint8Array.prototype%", resultLength).
  // 12. Set the value at each index of
  // ta.[[ViewedArrayBuffer]].[[ArrayBufferData]] to the value at the
  // corresponding index of result.[[Bytes]].
  // 13. Return ta.
  // trusted space
  int* output_int = new int[output_length];
  for (size_t i = 0; i < output_length; i++) {
    output_int[i] = static_cast<int>(output_vector[i]);
  }
  // backing store
  // Arraybuffer slice/ typedarray slice
  std::unique_ptr<BackingStore> backing_store = BackingStore::WrapAllocation(
      output_int, output_length, nullptr, nullptr, SharedFlag::kNotShared);
  Handle<JSArrayBuffer> result_buffer =
      isolate->factory()->NewJSArrayBuffer(std::move(backing_store));
  // Handle<JSArrayBuffer> result_buffer =
  //     isolate->factory()
  //         ->NewJSArrayBufferAndBackingStore(output_length,
  //                                           InitializedFlag::kUninitialized)
  //         .ToHandleChecked();

  // result_buffer->set_backing_store(isolate, backing_store);

  Handle<JSTypedArray> result_typed_array = isolate->factory()->NewJSTypedArray(
      kExternalUint8Array, result_buffer, 0, output_length);
  return *result_typed_array;
}

}  // namespace internal
}  // namespace v8
