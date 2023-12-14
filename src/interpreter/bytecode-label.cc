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

TypeHintSavePoint::TypeHintSavePoint(Zone* zone, BytecodeArrayBuilder* builder)
    : builder_(builder), saved_type_hints_(zone) {}

void TypeHintSavePoint::SaveLocalVariables() {
  BytecodeRegisterOptimizer* optimizer = builder_->GetRegisterOptimizer();
  if (optimizer == nullptr) return;
  const int locals_count = builder_->locals_count();
  if (saved_type_hints_.empty()) {
    saved_type_hints_.resize(locals_count, BytecodeTypeHint::kAny);
  }
  DCHECK_EQ(locals_count, static_cast<int>(saved_type_hints_.size()));
  for (int i = 0; i < locals_count; ++i) {
    Register reg = builder_->Local(i);
    saved_type_hints_[i] = optimizer->GetTypeHint(reg);
  }
}

void TypeHintSavePoint::RestoreLocalVariables() {
  BytecodeRegisterOptimizer* optimizer = builder_->GetRegisterOptimizer();
  if (optimizer == nullptr || saved_type_hints_.empty()) return;
  DCHECK_EQ(builder_->locals_count(),
            static_cast<int>(saved_type_hints_.size()));
  for (int i = 0; i < builder_->locals_count(); ++i) {
    Register reg = builder_->Local(i);
    optimizer->RestoreTypeHint(reg, saved_type_hints_[i]);
  }
}

void TypeHintSavePoint::CombineLocalVariables() {
  BytecodeRegisterOptimizer* optimizer = builder_->GetRegisterOptimizer();
  if (optimizer == nullptr || saved_type_hints_.empty()) return;
  DCHECK_EQ(builder_->locals_count(),
            static_cast<int>(saved_type_hints_.size()));
  for (int i = 0; i < builder_->locals_count(); ++i) {
    Register reg = builder_->Local(i);
    optimizer->CombineTypeHint(reg, saved_type_hints_[i]);
  }
}

void TypeHintSavePoint::Combine(const TypeHintSavePoint& other) {
  if (other.saved_type_hints_.empty()) return;
  if (saved_type_hints_.empty()) {
    DCHECK_NE(this, &other);
    saved_type_hints_ = other.saved_type_hints_;
  }
  DCHECK_EQ(saved_type_hints_.size(), other.saved_type_hints_.size());
  for (int i = 0; i < static_cast<int>(saved_type_hints_.size()); ++i) {
    saved_type_hints_[i] =
        CombineTypeHints(saved_type_hints_[i], other.saved_type_hints_[i]);
  }
}

BytecodeLabel* BytecodeLabels::New() {
  DCHECK(!is_bound());
  BytecodeLabel* new_label = nullptr;
  if (builder_ != nullptr) {
    new_label = zone_->New<BytecodeLabelWithSavePoint>(zone_, builder_);
  } else {
    new_label = zone_->New<BytecodeLabel>();
  }
  labels_.push_back(new_label);
  return new_label;
}

void BytecodeLabels::Bind(BytecodeArrayBuilder* builder) {
  DCHECK(!is_bound_);
  is_bound_ = true;
  bool keep_type_hint = false;
  // Combine type hints.
  if (builder_ != nullptr) {
    DCHECK_EQ(builder_, builder);
    if (!labels_.empty()) {
      auto label_iter = labels_.begin();
      DCHECK((*label_iter)->has_save_point());
      TypeHintSavePoint& first_save_point =
          static_cast<BytecodeLabelWithSavePoint*>(*label_iter)->save_point();
      while (++label_iter != labels_.end()) {
        DCHECK((*label_iter)->has_save_point());
        first_save_point.Combine(
            static_cast<BytecodeLabelWithSavePoint*>(*label_iter)
                ->save_point());
      }
      Bytecode last_bytecode = builder_->LastBytecode();
      if (last_bytecode == Bytecode::kJump ||
          last_bytecode == Bytecode::kJumpConstant) {
        first_save_point.RestoreLocalVariables();
      } else {
        first_save_point.CombineLocalVariables();
      }
      keep_type_hint = true;
    }
  }
  for (auto label : labels_) {
    builder->Bind(label, keep_type_hint);
  }
}

}  // namespace interpreter
}  // namespace internal
}  // namespace v8
