// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_JS_TEMPORAL_DURATION_H_
#define V8_OBJECTS_JS_TEMPORAL_DURATION_H_

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/objects.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

#include "torque-generated/src/objects/js-temporal-duration-tq.inc"

class JSTemporalDuration
    : public TorqueGeneratedJSTemporalDuration<JSTemporalDuration, JSObject> {
 public:
  // Abstract Operations

  // #sec-temporal-createtemporalduration
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalDuration>
  CreateTemporalDuration(Isolate* isolate, Handle<JSFunction> target,
                         Handle<HeapObject> new_target, int32_t years,
                         int32_t months, int32_t weeks, int32_t days,
                         int32_t hours, int32_t minutes, int32_t seconds,
                         int32_t milliseconds, int32_t microseconds,
                         int32_t nanoseconds);

  DECL_PRINTER(JSTemporalDuration)

  TQ_OBJECT_CONSTRUCTORS(JSTemporalDuration)
};

}  // namespace internal
}  // namespace v8
#include "src/objects/object-macros-undef.h"
#endif  // V8_OBJECTS_JS_TEMPORAL_DURATION_H_
