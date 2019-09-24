// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "debug-helper-internal.h"
#include "torque-generated/class-debug-readers-tq.h"

namespace di = v8_debug_helper_internal;

extern "C" {
V8_DEBUG_HELPER_EXPORT d::ClassList* _v8_debug_helper_ListObjectClasses() {
  return std::make_unique<di::ClassList>(di::ListObjectClasses())
      .release()
      ->GetPublicView();
}
V8_DEBUG_HELPER_EXPORT void _v8_debug_helper_Free_ClassList(
    d::ClassList* result) {
  std::unique_ptr<di::ClassList> ptr(
      static_cast<di::ClassListExtended*>(result)->base);
}
}
