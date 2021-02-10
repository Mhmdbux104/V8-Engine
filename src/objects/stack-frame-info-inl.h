// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_STACK_FRAME_INFO_INL_H_
#define V8_OBJECTS_STACK_FRAME_INFO_INL_H_

#include "src/objects/stack-frame-info.h"

#include "src/heap/heap-write-barrier-inl.h"
#include "src/objects/frame-array-inl.h"
#include "src/objects/objects-inl.h"
#include "src/objects/struct-inl.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

#include "torque-generated/src/objects/stack-frame-info-tq-inl.inc"

TQ_OBJECT_CONSTRUCTORS_IMPL(StackFrameInfo)
NEVER_READ_ONLY_SPACE_IMPL(StackFrameInfo)

BOOL_ACCESSORS(StackFrameInfo, flags, is_wasm, IsWasmBit::kShift)
BOOL_ACCESSORS(StackFrameInfo, flags, is_asm_js_wasm, IsAsmJsWasmBit::kShift)
BOOL_ACCESSORS(StackFrameInfo, flags, is_asm_js_at_number_conversion,
               IsAsmJsAtNumberConversionBit::kShift)
BOOL_ACCESSORS(StackFrameInfo, flags, is_strict, IsStrictBit::kShift)
BOOL_ACCESSORS(StackFrameInfo, flags, is_constructor, IsConstructorBit::kShift)
BOOL_ACCESSORS(StackFrameInfo, flags, is_async, IsAsyncBit::kShift)
BOOL_ACCESSORS(StackFrameInfo, flags, is_promise_all, IsPromiseAllBit::kShift)
BOOL_ACCESSORS(StackFrameInfo, flags, is_promise_any, IsPromiseAnyBit::kShift)

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_STACK_FRAME_INFO_INL_H_
