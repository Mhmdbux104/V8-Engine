// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/parsing/preparsed-scope-data.h"

#include "src/ast/scopes.h"
#include "src/ast/variables.h"
#include "src/objects-inl.h"

namespace v8 {
namespace internal {

namespace {

enum Flag {
  kNoFlags = 0,
  kVariableContextAllocated = 1 << 0,
  kVariableMaybeAssigned = 1 << 1,
  kVariableIsUsed = 1 << 2
};
};

bool PreParsedScopeData::SaveData(Scope* scope) {
  bool got_data = false;

  if (!scope->is_hidden()) {
    for (Variable* var : *scope->locals()) {
      if (var->mode() == VAR || var->mode() == LET || var->mode() == CONST) {
        got_data = true;
        SaveDataForVariable(var);
      }
    }
  }
  for (Scope* inner = scope->inner_scope(); inner != nullptr;
       inner = inner->sibling()) {
    if (SaveData(inner)) {
      got_data = true;
    }
  }

  if (!got_data) {
    // No interesting data for this scope (or its children); no need to add
    // information about the scope into the data.
    return false;
  }

#ifdef DEBUG
  backing_store_.push_back(scope->scope_type());
  backing_store_.push_back(scope->start_position());
  backing_store_.push_back(scope->end_position());
#endif

  backing_store_.push_back(scope->inner_scope_calls_eval());
  return true;
}

bool PreParsedScopeData::RestoreData(Scope* scope, int* index_ptr) const {
  int& index = *index_ptr;
  bool got_data = false;

  if (!scope->is_hidden()) {
    for (Variable* var : *scope->locals()) {
      if (var->mode() == VAR || var->mode() == LET || var->mode() == CONST) {
        RestoreDataForVariable(var, index_ptr);
        got_data = true;
      }
    }
  }
  for (Scope* inner = scope->inner_scope(); inner != nullptr;
       inner = inner->sibling()) {
    if (RestoreData(inner, index_ptr)) {
      got_data = true;
    }
  }

  if (!got_data) {
    return false;
  }

#ifdef DEBUG
  DCHECK_EQ(backing_store_[index++], scope->scope_type());
  DCHECK_EQ(backing_store_[index++], scope->start_position());
  DCHECK_EQ(backing_store_[index++], scope->end_position());
#endif

  if (backing_store_[index++]) {
    scope->RecordEvalCall();
  }
  return true;
}

void PreParsedScopeData::SaveDataForVariable(Variable* var) {
#ifdef DEBUG
  // Store the variable name in debug mode; this way we can check that we
  // restore data to the correct variable.
  const AstRawString* name = var->raw_name();
  backing_store_.push_back(name->length());
  for (int i = 0; i < name->length(); ++i) {
    backing_store_.push_back(name->raw_data()[i]);
  }
#endif
  int variable_data =
      var->has_forced_context_allocation() * kVariableContextAllocated |
      (var->maybe_assigned() == kMaybeAssigned) * kVariableMaybeAssigned |
      var->is_used() * kVariableIsUsed;
  backing_store_.push_back(variable_data);
}

void PreParsedScopeData::RestoreDataForVariable(Variable* var,
                                                int* index_ptr) const {
  int& index = *index_ptr;
#ifdef DEBUG
  const AstRawString* name = var->raw_name();
  DCHECK_EQ(backing_store_[index++], name->length());
  for (int i = 0; i < name->length(); ++i) {
    DCHECK_EQ(backing_store_[index++], name->raw_data()[i]);
  }
#endif
  int variable_data = backing_store_[index++];
  if (variable_data & kVariableContextAllocated) {
    var->ForceContextAllocation();
  }
  if (variable_data & kVariableMaybeAssigned) {
    var->set_maybe_assigned();
  }
  if (variable_data & kVariableIsUsed) {
    var->set_is_used();
  }
}

}  // namespace internal
}  // namespace v8
