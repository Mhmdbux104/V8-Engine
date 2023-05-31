// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_CASTING_INL_H_
#define V8_OBJECTS_CASTING_INL_H_

#include "src/objects/casting.h"
#include "src/objects/heap-object.h"
#include "src/objects/instance-type-inl.h"
#include "src/objects/object-list-macros.h"
#include "src/utils/casting.h"

namespace v8::internal {

#define TYPE_LIST_FOR_INSTANCE_TYPE_CHECK(V) \
  V(FixedArray)                              \
  V(FixedArrayBase)                          \
  V(FixedDoubleArray)                        \
  V(JSObject)                                \
  V(JSReceiver)                              \
  V(NumberDictionary)                        \
  V(String)

#define DOWNCAST_TRAIT_USING_INSTANCE_TYPE_CHECKER(Type)                  \
  class Type;                                                             \
  template <>                                                             \
  struct DowncastTraits<Type> {                                           \
    static constexpr bool AllowFrom(const Tagged<Smi>&) { return false; } \
    static constexpr bool AllowFrom(const Tagged<HeapObject>& tagged) {   \
      const InstanceType instance_type =                                  \
          HeapObject::cast(tagged.ToRawPtr()).map().instance_type();      \
      return InstanceTypeChecker::Is##Type(instance_type);                \
    }                                                                     \
    static constexpr bool AllowFrom(const Tagged<Object>& tagged) {       \
      return IsA<Smi>(tagged) && IsA<Type>(Cast<HeapObject>(tagged));     \
    }                                                                     \
  };

TYPE_LIST_FOR_INSTANCE_TYPE_CHECK(DOWNCAST_TRAIT_USING_INSTANCE_TYPE_CHECKER)

#undef DOWNCAST_TRAIT_FOR
#undef TYPE_LIST_FOR_INSTANCE_TYPE_CHECK

}  // namespace v8::internal

#endif  // V8_OBJECTS_CASTING_INL_H_
