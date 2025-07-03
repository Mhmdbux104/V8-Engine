// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_STRING_BUILDER_BUFFER_INL_H_
#define V8_OBJECTS_STRING_BUILDER_BUFFER_INL_H_

#include "src/objects/string-builder-buffer.h"
#include "src/objects/tagged-field-inl.h"

namespace v8::internal {

Tagged<SBufferT> StringBuilderBuffer::buffer() const { return buffer_.load(); }

void StringBuilderBuffer::set_buffer(Tagged<SBufferT> value,
                                     WriteBarrierMode mode) {
  buffer_.store(this, value, mode);
}

bool StringBuilderBuffer::IsFlat() const {
  return StringShape{this}.IsStringBuilderBufferDirect();
}

}  // namespace v8::internal

#endif  // V8_OBJECTS_STRING_BUILDER_BUFFER_INL_H_
