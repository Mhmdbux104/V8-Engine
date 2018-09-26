// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/torque/cfg.h"

#include "src/torque/type-oracle.h"

namespace v8 {
namespace internal {
namespace torque {

void Block::SetInputTypes(const Stack<const Type*>& input_types) {
  if (!input_types_) {
    input_types_ = input_types;
  } else if (*input_types_ != input_types) {
    std::stringstream error;
    error << "incompatible types at branch:\n";
    for (intptr_t i = std::max(input_types_->Size(), input_types.Size()) - 1;
         i >= 0; --i) {
      base::Optional<const Type*> left;
      base::Optional<const Type*> right;
      if (size_t{i} < input_types.Size()) {
        left = input_types.Peek(BottomOffset{i});
      }
      if (size_t{i} < input_types_->Size()) {
        right = input_types_->Peek(BottomOffset{i});
      }
      if (left && right && *left == *right) {
        error << **left << "\n";
      } else {
        if (left) {
          error << **left;
        } else {
          error << "/*missing/*";
        }
        error << "   =>   ";
        if (right) {
          error << **right;
        } else {
          error << "/*missing/*";
        }
        error << "\n";
      }
    }
    ReportError(error.str());
  }
}

}  // namespace torque
}  // namespace internal
}  // namespace v8
