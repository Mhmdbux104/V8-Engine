// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_MICROTASK_INL_H_
#define V8_OBJECTS_MICROTASK_INL_H_

#include "src/objects/microtask.h"

#include "src/heap/heap-write-barrier.h"
#include "src/objects/contexts.h"
#include "src/objects/foreign.h"
#include "src/objects/js-objects.h"

#include "torque-generated/class-definitions-tq-inl.h"
// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

TQ_OBJECT_CONSTRUCTORS_IMPL_NONINLINE(Microtask)
TQ_OBJECT_CONSTRUCTORS_IMPL_NONINLINE(CallbackTask)
TQ_OBJECT_CONSTRUCTORS_IMPL_NONINLINE(CallableTask)

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_MICROTASK_INL_H_
