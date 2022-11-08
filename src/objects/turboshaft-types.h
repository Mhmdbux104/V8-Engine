// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_TURBOSHAFT_TYPES_H_
#define V8_OBJECTS_TURBOSHAFT_TYPES_H_

#include "src/common/globals.h"
#include "src/objects/heap-object.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8::internal {

#include "torque-generated/src/objects/turboshaft-types-tq.inc"

class TurboshaftType
    : public TorqueGeneratedTurboshaftType<TurboshaftType, HeapObject> {
 public:
  TQ_OBJECT_CONSTRUCTORS(TurboshaftType)
};

class TurboshaftWordType
    : public TorqueGeneratedTurboshaftWordType<TurboshaftWordType,
                                               TurboshaftType> {
 public:
  class BodyDescriptor;

  //    DECL_CAST(TurboshaftWordType)

  TQ_OBJECT_CONSTRUCTORS(TurboshaftWordType)
};

class TurboshaftWord64Type
    : public TorqueGeneratedTurboshaftWord64Type<TurboshaftWord64Type,
                                                 TurboshaftType> {
 public:
  class BodyDescriptor;
  //        DECL_CAST(TurboshaftWord64Type)
  TQ_OBJECT_CONSTRUCTORS(TurboshaftWord64Type)
};

}  // namespace v8::internal

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_TURBOSHAFT_TYPES_H_
