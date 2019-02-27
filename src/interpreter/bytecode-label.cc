// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/interpreter/bytecode-label.h"

#include "src/interpreter/bytecode-array-builder.h"
#include "src/objects-inl.h"

namespace v8 {
namespace internal {
namespace interpreter {

BytecodeLabel* BytecodeLabels::New() {
  DCHECK(!is_bound());
  labels_.emplace_back(BytecodeLabel());
  return &labels_.back();
}

void BytecodeLabels::Bind(BytecodeArrayBuilder* builder) {
  for (auto it = labels_.begin(); it != labels_.end();) {
    BytecodeLabel& label = *it;
    builder->Bind(&label);

    // Remove labels that weren't bound (because their corresponding jump is
    // dead).
    if (!label.is_bound()) {
      it = labels_.erase(it);
    } else {
      ++it;
    }
  }
}

}  // namespace interpreter
}  // namespace internal
}  // namespace v8
