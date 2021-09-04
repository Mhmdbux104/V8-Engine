// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_JS_TEMPORAL_PLAIN_DATE_INL_H_
#define V8_OBJECTS_JS_TEMPORAL_PLAIN_DATE_INL_H_

#include "src/api/api-inl.h"
#include "src/objects/js-temporal-inl.h"
#include "src/objects/js-temporal-plain-date.h"
#include "src/objects/objects-inl.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

#include "torque-generated/src/objects/js-temporal-plain-date-tq-inl.inc"

TEMPORAL_DATE_INLINE_GETTER_SETTER(JSTemporalPlainDate, year_month_day)

TQ_OBJECT_CONSTRUCTORS_IMPL(JSTemporalPlainDate)

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_JS_TEMPORAL_PLAIN_DATE_INL_H_
