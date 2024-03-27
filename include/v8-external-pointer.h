// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_V8_EXTERNAL_POINTER_H_
#define INCLUDE_V8_EXTERNAL_POINTER_H_

#include "v8-internal.h"  // NOLINT(build/include_directory)
#include "v8-local-handle.h"

namespace v8 {

class Object;

using CppHeapTag = uint64_t;
static constexpr CppHeapTag kDefaultTag = internal::kExternalObjectValueTag;

namespace internal {

// Internal version for unwrapping. Should only be used when receivers are known
// to be API objects.
template <typename T, v8::CppHeapTag tag>
V8_INLINE T* UnwrapCppHeapWrapper(v8::Isolate* isolate,
                                  Local<Object> api_object) {
  using I = internal::Internals;
  using A = internal::Address;
  A obj = internal::ValueHelper::ValueAsAddress(*api_object);
  int offset = I::kJSObjectHeaderSize;
  A value =
      I::ReadExternalPointerField<static_cast<internal::ExternalPointerTag>(
          tag)>(isolate, obj, offset);
  return reinterpret_cast<void*>(value);
}

}  // namespace internal

}  // namespace v8

#endif  // INCLUDE_V8_EXTERNAL_POINTER_H_
