// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_PROMISE_INL_H_
#define V8_OBJECTS_PROMISE_INL_H_

#include "src/objects/promise.h"

#include "src/objects/js-promise.h"
#include "src/objects/microtask.h"

#include "torque-generated/class-definitions-tq-inl.h"
// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

TQ_OBJECT_CONSTRUCTORS_IMPL_NONINLINE(PromiseReactionJobTask)
TQ_OBJECT_CONSTRUCTORS_IMPL_NONINLINE(PromiseFulfillReactionJobTask)
TQ_OBJECT_CONSTRUCTORS_IMPL_NONINLINE(PromiseRejectReactionJobTask)
TQ_OBJECT_CONSTRUCTORS_IMPL_NONINLINE(PromiseResolveThenableJobTask)
TQ_OBJECT_CONSTRUCTORS_IMPL_NONINLINE(PromiseCapability)
TQ_OBJECT_CONSTRUCTORS_IMPL_NONINLINE(PromiseReaction)

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_PROMISE_INL_H_
