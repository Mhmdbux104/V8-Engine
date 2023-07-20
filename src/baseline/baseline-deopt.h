// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BASELINE_BASELINE_DEOPT_H_
#define V8_BASELINE_BASELINE_DEOPT_H_

#include "src/interpreter/bytecodes.h"

namespace v8 {
namespace internal {

enum class BaselineDeoptAction {
  kNone,
  kRestoreAccumulator,
  kStar0AndRestoreAccumulator,
  kStorepair3AndRestoreAccumulator,
};

constexpr static BaselineDeoptAction GetBaselineDeoptAction(
    interpreter::Bytecode bc) {
  switch (bc) {
    case interpreter::Bytecode::kToName:
    case interpreter::Bytecode::kToObject:
      return BaselineDeoptAction::kStar0AndRestoreAccumulator;
    case interpreter::Bytecode::kJumpLoop:
      return BaselineDeoptAction::kRestoreAccumulator;
    case interpreter::Bytecode::kCallRuntimeForPair:
      return BaselineDeoptAction::kStorepair3AndRestoreAccumulator;
    default:
      return BaselineDeoptAction::kNone;
  }
}

}  // namespace internal
}  // namespace v8

#endif  // V8_BASELINE_BASELINE_DEOPT_H_
