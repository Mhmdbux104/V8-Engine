// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_EXECUTION_FAST_PATH_PROTECTOR_INL_H_
#define V8_EXECUTION_FAST_PATH_PROTECTOR_INL_H_

#include "src/execution/fast-path-protector.h"
#include "src/objects/contexts-inl.h"
#include "src/objects/property-cell-inl.h"
#include "src/objects/smi.h"

namespace v8 {
namespace internal {

#define DEFINE_PROTECTOR_CHECK(name, cell)                          \
  bool FastPathProtector::Is##name##ProtectorIntact(                \
      Handle<NativeContext> native_context) {                       \
    PropertyCell species_cell = native_context->cell##_protector(); \
    return species_cell.value().IsSmi() &&                          \
           Smi::ToInt(species_cell.value()) == kProtectorValid;     \
  }
DECLARED_PROTECTORS(DEFINE_PROTECTOR_CHECK)

}  // namespace internal
}  // namespace v8

#endif  // V8_EXECUTION_FAST_PATH_PROTECTOR_INL_H_
