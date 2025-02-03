// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BASE_FPU_H_
#define V8_BASE_FPU_H_

namespace v8::base {
class FPU final {
 public:
  static bool GetFlushDenorms();
  static void SetFlushDenorms(bool);
};
class FlushDenormsScope final {
 public:
  explicit FlushDenormsScope(bool value)
      : old_flush_state_(FPU::GetFlushDenorms()) {
    FPU::SetFlushDenorms(value);
  }
  ~FlushDenormsScope() { FPU::SetFlushDenorms(old_flush_state_); }

 private:
  bool old_flush_state_;
};
}  // namespace v8::base

#endif  // V8_BASE_FPU_H_
