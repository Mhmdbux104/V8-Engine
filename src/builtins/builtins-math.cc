// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-utils-inl.h"
#include "src/builtins/builtins.h"
#include "src/builtins/math-xsum-helper.h"
#include "src/objects/byte-array-inl.h"
#include "src/objects/objects-inl.h"

namespace v8 {
namespace internal {

BUILTIN(XsumSmallInit) {
  HandleScope scope(isolate);
  CHECK_RECEIVER(ByteArray, accumulator_byte_array, "XsumSmallInit");
  CHECK_EQ(accumulator_byte_array->length(), sizeof(xsum_small_accumulator));
  xsum_small_accumulator* accumulator =
      reinterpret_cast<xsum_small_accumulator*>(
          accumulator_byte_array->GetDataStartAddress());
  xsum_small_init(accumulator);
  return ReadOnlyRoots(isolate).undefined_value();
}

BUILTIN(XsumSmallAdd1) {
  HandleScope scope(isolate);
  CHECK_RECEIVER(ByteArray, accumulator_byte_array, "XsumSmallAdd1");
  CHECK_EQ(accumulator_byte_array->length(), sizeof(xsum_small_accumulator));
  xsum_small_accumulator* accumulator =
      reinterpret_cast<xsum_small_accumulator*>(
          accumulator_byte_array->GetDataStartAddress());

  DirectHandle<Object> value_obj = args.atOrUndefined(isolate, 1);
  if (!IsNumber(*value_obj)) {
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate, NewTypeError(MessageTemplate::kNumberExpected));
  }

  double value = Cast<Number>(*value_obj)->Value();
  xsum_small_add1(accumulator, value);

  return ReadOnlyRoots(isolate).undefined_value();
}

BUILTIN(XsumSmallRound) {
  HandleScope scope(isolate);
  CHECK_RECEIVER(ByteArray, accumulator_byte_array, "XsumSmallRound");
  CHECK_EQ(accumulator_byte_array->length(), sizeof(xsum_small_accumulator));
  xsum_small_accumulator* accumulator =
      reinterpret_cast<xsum_small_accumulator*>(
          accumulator_byte_array->GetDataStartAddress());

  double result = xsum_small_round(accumulator);
  return *isolate->factory()->NewNumber(result);
}

}  // namespace internal
}  // namespace v8
