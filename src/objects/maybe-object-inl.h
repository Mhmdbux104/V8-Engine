// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_MAYBE_OBJECT_INL_H_
#define V8_OBJECTS_MAYBE_OBJECT_INL_H_

#include "include/v8.h"
#include "src/globals.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

bool MaybeObject::IsSmi(Smi** value) {
  if (HAS_SMI_TAG(this)) {
    *value = Smi::cast(reinterpret_cast<Object*>(this));
    return true;
  }
  return false;
}

HeapObject* MaybeObject::GetHeapObject() {
  DCHECK(!IsSmi());
  DCHECK(!IsClearedWeakHeapObject());
  if (Internals::HasWeakHeapObjectTag(this)) {
    return Internals::RemoveWeakHeapObjectBit(this);
  }
  return reinterpret_cast<HeapObject*>(this);
}

bool MaybeObject::IsStrongOrWeakHeapObject() {
  if (IsSmi() || IsClearedWeakHeapObject()) {
    return false;
  }
  return true;
}

bool MaybeObject::IsStrongOrWeakHeapObject(HeapObject** result) {
  if (IsSmi() || IsClearedWeakHeapObject()) {
    return false;
  }
  *result = GetHeapObject();
  return true;
}

bool MaybeObject::IsStrongOrWeakHeapObject(HeapObject** result,
                                           bool* was_weak) {
  if (IsSmi() || IsClearedWeakHeapObject()) {
    return false;
  }
  *was_weak = Internals::HasWeakHeapObjectTag(this);
  *result = GetHeapObject();
  return true;
}

bool MaybeObject::IsStrongHeapObject() {
  return !Internals::HasWeakHeapObjectTag(this) && !IsSmi();
}

bool MaybeObject::IsStrongHeapObject(HeapObject** result) {
  if (!Internals::HasWeakHeapObjectTag(this) && !IsSmi()) {
    *result = reinterpret_cast<HeapObject*>(this);
    return true;
  }
  return false;
}

bool MaybeObject::IsWeakHeapObject() {
  return Internals::HasWeakHeapObjectTag(this) && !IsClearedWeakHeapObject();
}

bool MaybeObject::IsWeakHeapObject(HeapObject** result) {
  if (Internals::HasWeakHeapObjectTag(this) && !IsClearedWeakHeapObject()) {
    *result = GetHeapObject();
    return true;
  }
  return false;
}

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_MAYBE_OBJECT_INL_H_
