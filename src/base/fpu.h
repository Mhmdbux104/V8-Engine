// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BASE_FPU_H_
#define V8_BASE_FPU_H_

#include "src/base/macros.h"

namespace v8::base {
class FPU final {
 public:
  V8_EXPORT_PRIVATE static bool GetFlushDenormals();
  V8_EXPORT_PRIVATE static void SetFlushDenormals(bool);
};
V8_EXPORT_PRIVATE class FlushDenormalsScope final {
 public:
  explicit FlushDenormalsScope(bool value)
      : old_flush_state_(FPU::GetFlushDenormals()) {
    FPU::SetFlushDenormals(value);
  }
  ~FlushDenormalsScope() { FPU::SetFlushDenormals(old_flush_state_); }

 private:
  bool old_flush_state_;
};
}  // namespace v8::base

#endif  // V8_BASE_FPU_H_
