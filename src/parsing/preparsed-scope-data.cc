// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/parsing/preparsed-scope-data.h"

#include "src/ast/variables.h"
#include "src/handles.h"
#include "src/objects-inl.h"

namespace v8 {
namespace internal {

PreParsedScopeData::ScopeScope::ScopeScope(PreParsedScopeData* data,
                                           ScopeType scope_type,
                                           int start_position, int end_position)
    : data_(data),
      previous_scope_(data->current_scope_),
      inner_scope_count_(0),
      variable_count_(0) {
  data->current_scope_ = this;
  if (previous_scope_ != nullptr) {
    ++previous_scope_->inner_scope_count_;
  }

  if (scope_type == ScopeType::FUNCTION_SCOPE) {
    data->function_index_.push_back(start_position);
    data->function_index_.push_back(end_position);
    data->function_index_.push_back(data->backing_store_.size());
  }

  // FIXME(marja): these are redundant now.
  // FIXME(marja): scope_type probably needed only in debug mode for checks.
  data->backing_store_.push_back(scope_type);
  data->backing_store_.push_back(start_position);
  data->backing_store_.push_back(end_position);
  // Reserve space for variable and inner scope count (we don't know yet how
  // many will be added).
  index_in_data_ = data->backing_store_.size();
  data->backing_store_.push_back(-1);
  data->backing_store_.push_back(-1);
}

PreParsedScopeData::ScopeScope::~ScopeScope() {
  data_->current_scope_ = previous_scope_;
  data_->backing_store_[index_in_data_] = inner_scope_count_;
  data_->backing_store_[index_in_data_ + 1] = variable_count_;
}

void PreParsedScopeData::ScopeScope::MaybeAddVariable(Variable* var) {
  if (var->mode() == VAR || var->mode() == LET || var->mode() == CONST) {
#ifdef DEBUG
    // For tests (which check that the data is about the same variables).
    const AstRawString* name = var->raw_name();
    data_->backing_store_.push_back(name->length());
    for (int i = 0; i < name->length(); ++i) {
      data_->backing_store_.push_back(name->raw_data()[i]);
    }
#endif
    // FIXME(marja): 2 bits are enough.
    data_->backing_store_.push_back(var->location());
    data_->backing_store_.push_back(var->maybe_assigned());
    ++variable_count_;
  }
}

FixedUint32Array* PreParsedScopeData::Internalize(Isolate* isolate) const {
  // FIXME(marja): can it be that int32 is not enough? Or maybe we should use int16?

  Handle<JSTypedArray> js_array = isolate->factory()->NewJSTypedArray(UINT32_ELEMENTS, function_index_.size() + backing_store_.size());
  FixedUint32Array* array = FixedUint32Array::cast(js_array->elements());

  array->set(0, static_cast<uint32_t>(function_index_.size()));
  size_t i = 0;
  for (; i < function_index_.size(); ++i) {
    array->set(i + 1, static_cast<uint32_t>(function_index_[i]));
  }

  for (size_t j = 0; j < backing_store_.size(); ++j) {
    array->set(i + j, static_cast<uint32_t>(backing_store_[j]));
  }
  return array;
}

void PreParsedScopeData::Outernalize(FixedUint32Array* array) {
  DCHECK_NOT_NULL(array);
  has_data_ = true;
  if (array->length() == 0) {
    return;
  }
  size_t function_count = array->get_scalar(0);
  // FIXME: magic numbers
  function_index_.reserve(function_count * 3);
  size_t i = 1;
  for (; i < 3 * function_count + 1; ++i) {
    function_index_.push_back(array->get_scalar(i));
  }
  CHECK_EQ(function_index_.size(), function_count * 3);

  backing_store_.reserve(array->length() - i);
  for (; static_cast<int>(i) < array->length(); ++i) {
    backing_store_.push_back(array->get_scalar(i));
  }
}

bool PreParsedScopeData::FindFunction(int start_pos, int* end_pos) const {
  // FIXME(marja): Binary search.
  CHECK(function_index_.size() % 3 == 0);
  for (size_t i = 0; i < function_index_.size(); i += 3) {
    if (function_index_[i] == start_pos) {
      *end_pos = function_index_[i + 1];
      return true;
    }
  }
  return false;
}

}  // namespace internal
}  // namespace v8
