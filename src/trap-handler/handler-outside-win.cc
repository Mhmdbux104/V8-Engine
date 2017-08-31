// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/trap-handler/trap-handler-internal.h"

namespace v8 {
namespace internal {
namespace trap_handler {

V8_EXPORT_PRIVATE bool RegisterDefaultExceptionHandler() {
  // TODO(v8:6743): Register an UnhandledExceptionFilter to enabling trap
  // based bounds checking on Windows.
  return false;
}

}  // namespace trap_handler
}  // namespace internal
}  // namespace v8
