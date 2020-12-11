// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/data-handler.h"

#include "src/objects/objects-inl.h"

namespace v8 {
namespace internal {

bool DataHandler::IsSameMinimorphicLoadIC(DataHandler that) const {
  DisallowGarbageCollection scope;

  if (smi_handler().IsSmi() && that.smi_handler().IsSmi()) {
    if (Smi::cast(smi_handler()).value() !=
        Smi::cast(that.smi_handler()).value()) {
      return false;
    }
  } else {
    return false;
  }

  if (LoadHandler::GetHandlerKind(Smi::cast(smi_handler())) !=
      LoadHandler::Kind::kField) {
    return false;
  }

  if (LoadHandler::GetHandlerKind(Smi::cast(that.smi_handler())) !=
      LoadHandler::Kind::kField) {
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

}  // namespace internal
}  // namespace v8
