// Copyright 2012 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_DEBUG_DEBUG_STACK_FRAME_ID_H_
#define V8_DEBUG_DEBUG_STACK_FRAME_ID_H_

#include "src/common/globals.h"

namespace v8 {
namespace internal {

// This file exists to define this type that is used by both debug/ and stack
// frame iterators in frames.h, so that debug.h and frames.h do not need to
// include each other.

// Opaque data type for identifying stack frames. Used extensively
// by the debugger.
// ID_MIN_VALUE and ID_MAX_VALUE are specified to ensure that enumeration type
// has correct value range (see Issue 830 for more details).
enum StackFrameId { ID_MIN_VALUE = kMinInt, ID_MAX_VALUE = kMaxInt, NO_ID = 0 };

}  // namespace internal
}  // namespace v8

#endif  // V8_DEBUG_DEBUG_STACK_FRAME_ID_H_
