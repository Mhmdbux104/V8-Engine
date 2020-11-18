// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_DATA_HANDLER_INL_H_
#define V8_OBJECTS_DATA_HANDLER_INL_H_

#include "src/objects/data-handler.h"
#include "src/objects/objects-inl.h"  // Needed for write barriers

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

#include "torque-generated/src/objects/data-handler-tq-inl.inc"

OBJECT_CONSTRUCTORS_IMPL(DataHandler, Struct)

CAST_ACCESSOR(DataHandler)

ACCESSORS(DataHandler, smi_handler, Object, kSmiHandlerOffset)
ACCESSORS(DataHandler, validity_cell, Object, kValidityCellOffset)

int DataHandler::data_field_count() const {
  return (map().instance_size() - kSizeWithData0) / kTaggedSize;
}

bool DataHandler::DeepEquals(DataHandler that) const {
  if (!smi_handler().IsSmi()) return false;
  if (!that.smi_handler().IsSmi()) return false;

  if (Smi::cast(smi_handler()).value() !=
      Smi::cast(that.smi_handler()).value()) {
    return false;
  }

  if (validity_cell().IsSmi() && that.validity_cell().IsSmi()) {
    if (Smi::cast(validity_cell()).value() !=
        Smi::cast(that.validity_cell()).value()) {
      return false;
    }
  } else if (validity_cell().IsCell() && that.validity_cell().IsCell()) {
    if (Cell::cast(validity_cell()).value().ptr() !=
        Cell::cast(that.validity_cell()).value().ptr()) {
      return false;
    }
  } else {
    return false;
  }

  if (data_field_count() != that.data_field_count()) {
    return false;
  }

  int count = data_field_count();
  if (count > 0) {
    if (data1().ptr() != that.data1().ptr()) return false;
  }

  if (count > 1) {
    if (data2().ptr() != that.data2().ptr()) return false;
  }

  if (count > 2) {
    if (data3().ptr() != that.data3().ptr()) return false;
  }

  return true;
}

WEAK_ACCESSORS_CHECKED(DataHandler, data1, kData1Offset,
                       map().instance_size() >= kSizeWithData1)
WEAK_ACCESSORS_CHECKED(DataHandler, data2, kData2Offset,
                       map().instance_size() >= kSizeWithData2)
WEAK_ACCESSORS_CHECKED(DataHandler, data3, kData3Offset,
                       map().instance_size() >= kSizeWithData3)

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_DATA_HANDLER_INL_H_
