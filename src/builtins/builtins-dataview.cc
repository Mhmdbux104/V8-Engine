// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-utils-inl.h"
#include "src/builtins/builtins.h"
#include "src/conversions.h"
#include "src/counters.h"
#include "src/heap/factory.h"
#include "src/isolate.h"
#include "src/objects-inl.h"
#include "src/objects/js-array-buffer-inl.h"

namespace v8 {
namespace internal {

// -----------------------------------------------------------------------------
// ES #sec-dataview-objects

// ES #sec-dataview-constructor
// <specdef
// href="https://tc39.github.io/ecma262/#sec-dataview-buffer-byteoffset-bytelength">
BUILTIN(DataViewConstructor) {
  HandleScope scope(isolate);
  if (args.new_target()->IsUndefined(isolate)) {  // [[Call]]
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate, NewTypeError(MessageTemplate::kConstructorNotFunction,
                              isolate->factory()->NewStringFromAsciiChecked(
                                  "DataView")));
  }
  // [[Construct]]
  Handle<JSFunction> target = args.target();
  Handle<JSReceiver> new_target = Handle<JSReceiver>::cast(args.new_target());
  Handle<Object> buffer = args.atOrUndefined(isolate, 1);
  Handle<Object> byte_offset = args.atOrUndefined(isolate, 2);
  Handle<Object> byte_length = args.atOrUndefined(isolate, 3);

  // <spec
  // href="https://tc39.github.io/ecma262/#sec-dataview-buffer-byteoffset-bytelength"
  // step="2">If Type(buffer) is not Object, throw a TypeError exception.</spec>
  //
  //
  // <spec
  // href="https://tc39.github.io/ecma262/#sec-dataview-buffer-byteoffset-bytelength"
  // step="3">If buffer does not have an [[ArrayBufferData]] internal slot,
  // throw a TypeError exception.</spec>
  if (!buffer->IsJSArrayBuffer()) {
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate, NewTypeError(MessageTemplate::kDataViewNotArrayBuffer));
  }
  Handle<JSArrayBuffer> array_buffer = Handle<JSArrayBuffer>::cast(buffer);

  // <spec
  // href="https://tc39.github.io/ecma262/#sec-dataview-buffer-byteoffset-bytelength"
  // step="4">Let offset be ? ToIndex(byteOffset).</spec>
  ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
      isolate, byte_offset,
      Object::ToIndex(isolate, byte_offset, MessageTemplate::kInvalidOffset));
  size_t view_byte_offset = byte_offset->Number();

  // <spec
  // href="https://tc39.github.io/ecma262/#sec-dataview-buffer-byteoffset-bytelength"
  // step="11">If IsDetachedBuffer(buffer) is true, throw a TypeError
  // exception.</spec>
  //
  //    We currently violate the specification at this point. TODO: Fix that.

  // 6. Let bufferByteLength be the value of buffer's
  //
  // <spec
  // href="https://tc39.github.io/ecma262/#sec-dataview-buffer-byteoffset-bytelength"
  // step="3">... internal slot, ...</spec>
  size_t const buffer_byte_length = array_buffer->byte_length();

  // <spec
  // href="https://tc39.github.io/ecma262/#sec-dataview-buffer-byteoffset-bytelength"
  // step="7">If offset &gt; bufferByteLength, throw a RangeError
  // exception.</spec>
  if (view_byte_offset > buffer_byte_length) {
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate, NewRangeError(MessageTemplate::kInvalidOffset, byte_offset));
  }

  size_t view_byte_length;
  if (byte_length->IsUndefined(isolate)) {
    // <spec
    // href="https://tc39.github.io/ecma262/#sec-dataview-buffer-byteoffset-bytelength"
    // step="8">If byteLength is either not present or undefined, then</spec>
    //
    // <spec
    // href="https://tc39.github.io/ecma262/#sec-dataview-buffer-byteoffset-bytelength"
    // step="8.1">Let viewByteLength be bufferByteLength - offset.</spec>
    view_byte_length = buffer_byte_length - view_byte_offset;
  } else {
    // <spec
    // href="https://tc39.github.io/ecma262/#sec-dataview-buffer-byteoffset-bytelength"
    // step="9.1">Let viewByteLength be ? ToIndex(byteLength).</spec>
    //
    // <spec
    // href="https://tc39.github.io/ecma262/#sec-dataview-buffer-byteoffset-bytelength"
    // step="9.2">If offset + viewByteLength &gt; bufferByteLength, throw a
    // RangeError exception.</spec>
    ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
        isolate, byte_length,
        Object::ToIndex(isolate, byte_length,
                        MessageTemplate::kInvalidDataViewLength));
    if (view_byte_offset + byte_length->Number() > buffer_byte_length) {
      THROW_NEW_ERROR_RETURN_FAILURE(
          isolate, NewRangeError(MessageTemplate::kInvalidDataViewLength));
    }
    view_byte_length = byte_length->Number();
  }

  // <spec
  // href="https://tc39.github.io/ecma262/#sec-dataview-buffer-byteoffset-bytelength"
  // step="10">Let O be ? OrdinaryCreateFromConstructor(NewTarget,
  // "%DataViewPrototype%", « [[DataView]], [[ViewedArrayBuffer]],
  // [[ByteLength]], [[ByteOffset]] »).</spec>
  Handle<JSObject> result;
  ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
      isolate, result,
      JSObject::New(target, new_target, Handle<AllocationSite>::null()));
  for (int i = 0; i < ArrayBufferView::kEmbedderFieldCount; ++i) {
    Handle<JSDataView>::cast(result)->SetEmbedderField(i, Smi::kZero);
  }

  // <spec
  // href="https://tc39.github.io/ecma262/#sec-dataview-buffer-byteoffset-bytelength"
  // step="12">Set O.[[ViewedArrayBuffer]] to buffer.</spec>
  Handle<JSDataView>::cast(result)->set_buffer(*array_buffer);

  // <spec
  // href="https://tc39.github.io/ecma262/#sec-dataview-buffer-byteoffset-bytelength"
  // step="13">Set O.[[ByteLength]] to viewByteLength.</spec>
  Handle<JSDataView>::cast(result)->set_byte_length(view_byte_length);

  // <spec
  // href="https://tc39.github.io/ecma262/#sec-dataview-buffer-byteoffset-bytelength"
  // step="14">Set O.[[ByteOffset]] to offset.</spec>
  Handle<JSDataView>::cast(result)->set_byte_offset(view_byte_offset);

  // <spec
  // href="https://tc39.github.io/ecma262/#sec-dataview-buffer-byteoffset-bytelength"
  // step="15">Return O.</spec>
  return *result;
}

}  // namespace internal
}  // namespace v8
