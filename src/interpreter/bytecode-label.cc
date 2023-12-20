// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/interpreter/bytecode-label.h"

#include "src/interpreter/bytecode-array-builder.h"
#include "src/interpreter/bytecode-register-optimizer.h"
#include "src/objects/objects-inl.h"

namespace v8 {
namespace internal {
namespace interpreter {

bool IsSameOrSubTypeHint(BytecodeTypeHint hint1, BytecodeTypeHint hint2) {
  return hint1 == (hint1 | hint2);
}

BytecodeTypeHint CombineTypeHints(BytecodeTypeHint hint1,
                                  BytecodeTypeHint hint2) {
  return static_cast<BytecodeTypeHint>(hint1 | hint2);
}

void TypeHintSavePoint::SaveLocalVariables(BytecodeArrayBuilder* builder) {
  BytecodeRegisterOptimizer* optimizer = builder->GetRegisterOptimizer();
  if (optimizer == nullptr) return;
  const int locals_count = builder->locals_count();
  if (saved_type_hints_.empty()) {
    saved_type_hints_ =
        builder->zone()->NewVector(locals_count, BytecodeTypeHint::kAny);
  }
  DCHECK_EQ(locals_count, saved_type_hints_.length());
  for (int i = 0; i < locals_count; ++i) {
    saved_type_hints_[i] = optimizer->GetTypeHint(builder->Local(i));
  }
}

void TypeHintSavePoint::RestoreLocalVariables(BytecodeArrayBuilder* builder) {
  BytecodeRegisterOptimizer* optimizer = builder->GetRegisterOptimizer();
  if (optimizer == nullptr || saved_type_hints_.empty()) return;
  DCHECK_EQ(builder->locals_count(), saved_type_hints_.length());
  for (int i = 0; i < builder->locals_count(); ++i) {
    optimizer->RestoreTypeHint(builder->Local(i), saved_type_hints_[i]);
  }
}

void TypeHintSavePoint::CombineLocalVariables(BytecodeArrayBuilder* builder) {
  BytecodeRegisterOptimizer* optimizer = builder->GetRegisterOptimizer();
  if (optimizer == nullptr || saved_type_hints_.empty()) return;
  DCHECK_EQ(builder->locals_count(), saved_type_hints_.length());
  for (int i = 0; i < builder->locals_count(); ++i) {
    optimizer->CombineTypeHint(builder->Local(i), saved_type_hints_[i]);
  }
}

void BytecodeLabel::Bind(BytecodeArrayBuilder* builder, bool restore) {
  if (enable_save_point_) {
    if (restore) {
      type_hint_save_point_.RestoreLocalVariables(builder);
    } else {
      type_hint_save_point_.CombineLocalVariables(builder);
    }
  }
  builder->Bind(this);
}

BytecodeLabel* BytecodeLabels::New() {
  DCHECK(!is_bound());
  labels_.emplace_back(BytecodeLabel(enable_save_point_));
  return &labels_.back();
}

void BytecodeLabels::Bind(BytecodeArrayBuilder* builder) {
  DCHECK(!is_bound_);
  is_bound_ = true;
  bool restore_type_hint = builder->RemainderOfBlockIsDead();
  for (auto& label : labels_) {
    label.Bind(builder, restore_type_hint);
    // We just need to restore the type hint for the first label,
    // then combine the type hints for the other labels.
    restore_type_hint = false;
  }
  if (!labels_.empty() && !enable_save_point_) {
    builder->ResetLocalVariablesTypeHints();
  }
}

}  // namespace interpreter
}  // namespace internal
}  // namespace v8
