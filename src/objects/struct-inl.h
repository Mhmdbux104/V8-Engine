// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_STRUCT_INL_H_
#define V8_OBJECTS_STRUCT_INL_H_

#include "src/objects/struct.h"

#include "src/heap/heap-write-barrier-inl.h"
#include "src/objects/objects-inl.h"
#include "src/objects/oddball.h"
#include "src/roots/roots-inl.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

#include "torque-generated/src/objects/struct-tq-inl.inc"

TQ_OBJECT_CONSTRUCTORS_IMPL(Struct)
TQ_OBJECT_CONSTRUCTORS_IMPL(Tuple2)
TQ_OBJECT_CONSTRUCTORS_IMPL(AccessorPair)

NEVER_READ_ONLY_SPACE_IMPL(AccessorPair)

Object AccessorPair::get(AccessorComponent component) {
  return component == ACCESSOR_GETTER ? getter() : setter();
}

void AccessorPair::set(AccessorComponent component, Object value) {
  if (component == ACCESSOR_GETTER) {
    set_getter(value);
  } else {
    set_setter(value);
  }
}

void AccessorPair::set(AccessorComponent component, Object value,
                       ReleaseStoreTag tag) {
  if (component == ACCESSOR_GETTER) {
    set_getter(value, tag);
  } else {
    set_setter(value, tag);
  }
}

RELEASE_ACQUIRE_ACCESSORS(AccessorPair, getter, Object, kGetterOffset)
RELEASE_ACQUIRE_ACCESSORS(AccessorPair, setter, Object, kSetterOffset)

void AccessorPair::SetComponents(Object getter, Object setter) {
  if (!getter.IsNull()) set_getter(getter);
  if (!setter.IsNull()) set_setter(setter);
}

bool AccessorPair::Equals(Object getter_value, Object setter_value) {
  return (getter() == getter_value) && (setter() == setter_value);
}

TQ_OBJECT_CONSTRUCTORS_IMPL(ClassPositions)

NEVER_READ_ONLY_SPACE_IMPL(ErrorStack)
TQ_OBJECT_CONSTRUCTORS_IMPL(ErrorStack)

bool ErrorStack::HasFormattedStack() const {
  return !call_site_infos_or_formatted_stack().IsFixedArray();
}

ACCESSORS_RELAXED_CHECKED(ErrorStack, formatted_stack, Object,
                          kCallSiteInfosOrFormattedStackOffset,
                          !limit_or_stack_frame_infos().IsSmi())

bool ErrorStack::HasCallSiteInfos() const { return !HasFormattedStack(); }

ACCESSORS_RELAXED_CHECKED(ErrorStack, call_site_infos, FixedArray,
                          kCallSiteInfosOrFormattedStackOffset,
                          !HasFormattedStack())

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_STRUCT_INL_H_
