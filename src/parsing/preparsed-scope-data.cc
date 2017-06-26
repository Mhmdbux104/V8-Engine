// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/parsing/preparsed-scope-data.h"

#include "src/ast/scopes.h"
#include "src/ast/variables.h"
#include "src/handles.h"
#include "src/objects-inl.h"
#include "src/objects/shared-function-info.h"
#include "src/parsing/preparser.h"

namespace v8 {
namespace internal {

namespace {

// FIXME: delete the data when we no longer need it (when we have compiled the
// lazy function).

class VariableIsUsedField : public BitField16<bool, 0, 1> {};
class VariableMaybeAssignedField
    : public BitField16<bool, VariableIsUsedField::kNext, 1> {};
class VariableContextAllocatedField
    : public BitField16<bool, VariableMaybeAssignedField::kNext, 1> {};

const int magic_value = 0xc0de;

}  // namespace

/*

  Internal data format for the backing store:

  Skippable function data:
  ------------------------------------
  | data for inner function 1        |
  | ...                              |
  ------------------------------------
  | data for inner function n        |
  | ...                              |
  ------------------------------------
  magic value
  ------------------------------------
  Scope allocation data:
  ------------------------------------
  | scope type << only in debug      |
  | inner_scope_calls_eval_          |
  | ----------------------           |
  | | data for variables |           |
  | | ...                |           |
  | ----------------------           |
  ------------------------------------
  ------------------------------------
  | data for inner scope 1           | << but not for function scopes
  | ...                              |
  ------------------------------------
  ...
  ------------------------------------
  | data for inner scope m           |
  | ...                              |
  ------------------------------------
 */

ProducedPreParsedScopeData::DataGatheringScope::DataGatheringScope(DeclarationScope* function_scope, PreParser* preparser)
    : function_scope_(function_scope), preparser_(preparser), parent_data_(preparser->produced_preparsed_scope_data()) {
  if (FLAG_experimental_preparser_scope_analysis) {
    Zone* main_zone = preparser->main_zone();
    auto* new_data = new (main_zone) ProducedPreParsedScopeData(main_zone);
    if (parent_data_ != nullptr) {
      parent_data_->data_for_inner_functions_.push_back(new_data);
    }
    preparser->set_produced_preparsed_scope_data(new_data);
    function_scope->set_produced_preparsed_scope_data(new_data);
  }
}

ProducedPreParsedScopeData::DataGatheringScope::~DataGatheringScope() {
  if (FLAG_experimental_preparser_scope_analysis) {
    preparser_->set_produced_preparsed_scope_data(parent_data_);
  }
}

void ProducedPreParsedScopeData::DataGatheringScope::MarkFunctionAsSkippable(int end_position, int num_inner_functions) {
  fprintf(stderr, "skippable function: %d %d\n",function_scope_->start_position(),
          end_position);
  DCHECK(FLAG_experimental_preparser_scope_analysis);
  DCHECK_NOT_NULL(parent_data_);
  parent_data_->AddSkippableFunction(
      function_scope_->start_position(),
      end_position, function_scope_->num_parameters(),
      num_inner_functions, function_scope_->language_mode(),
      function_scope_->uses_super_property());
}

void ProducedPreParsedScopeData::AddSkippableFunction(int start_position, int end_position, int num_parameters, int num_inner_functions, LanguageMode language_mode, bool uses_super_property) {
  DCHECK(FLAG_experimental_preparser_scope_analysis);
  DCHECK_EQ(scope_data_start_, -1);
  backing_store_.push_back(start_position);
  backing_store_.push_back(end_position);
  backing_store_.push_back(num_parameters);
  backing_store_.push_back(num_inner_functions);
  // FIXME: add an assert that the language mode fits
  backing_store_.push_back(is_strict(language_mode) << 1 | uses_super_property);
}

// FIXME: check somewhere that we haven't aborted... or can that ever happen... only for the top-level lazy... but like... that should be solved already... we might have produced some data but we just discard it, right?
void ProducedPreParsedScopeData::SaveScopeAllocationData(DeclarationScope* scope) {
  DCHECK(FLAG_experimental_preparser_scope_analysis);
  DCHECK_EQ(scope_data_start_, -1);

  scope_data_start_ = static_cast<int>(backing_store_.size());

  fprintf(stderr, "saving for decl scope %d %d\n", scope->start_position(), scope->end_position());
  // If there are no skippable inner functions, we don't need to save anything.
  if (backing_store_.size() == 0) {
    fprintf(stderr, "early return\n");
    return;
  }

  fprintf(stderr, "magic value to %zu in %p\n", backing_store_.size(), this);
  backing_store_.push_back(magic_value);

  // For a data integrity check, write a value between data about skipped inner
  // funcs and data about variables.
  SaveDataForScope(scope);
}

Handle<PreParsedScopeDataOnHeap> ProducedPreParsedScopeData::Serialize(Isolate* isolate) {
  fprintf(stderr, "serialize %p\n", this);
  if (!previously_produced_preparsed_scope_data_.is_null()) {
    fprintf(stderr, "got some previously existing data\n");
    return previously_produced_preparsed_scope_data_;
  }
  // FIXME(marja): save space by using a byte array and converting
  // function data to bytes.
  size_t length = backing_store_.size();
  if (length == 0) {
    fprintf(stderr, "returning empty\n");
    return Handle<PreParsedScopeDataOnHeap>();
  }

  Handle<PodArray<uint32_t>> data_array =
      PodArray<uint32_t>::New(isolate, static_cast<int>(length + 1), TENURED);
  fprintf(stderr, "creating array of length %zu\n", length + 1);

  DCHECK_GE(scope_data_start_, 0);
  data_array->set(0, scope_data_start_);
  int i = 1;
  for (const auto& item : backing_store_) {
    fprintf(stderr, "%d ", item);
    data_array->set(i++, item);
  }
  fprintf(stderr, "\n");

  Handle<PreParsedScopeDataOnHeap> data = PreParsedScopeDataOnHeap::New(isolate);

  int child_data_length = static_cast<int>(data_for_inner_functions_.size());
  if (child_data_length == 0) {
    data->set_child_data(*(isolate->factory()->empty_fixed_array()));
  } else {
    Handle<FixedArray> child_array = isolate->factory()->NewFixedArray(child_data_length, TENURED);
    i = 0;
    for (const auto& item : data_for_inner_functions_) {
      Handle<PreParsedScopeDataOnHeap> child_data = item->Serialize(isolate);
      if (child_data.is_null()) {
        child_array->set(i++, *(isolate->factory()->empty_fixed_array()));
      } else {
        child_array->set(i++, *child_data);
      }
    }
    data->set_child_data(*child_array);
  }

  data->set_scope_data(*data_array);
  return data;
}

bool ProducedPreParsedScopeData::ScopeNeedsData(Scope* scope) {
  if (scope->scope_type() == ScopeType::FUNCTION_SCOPE) {
    // Default constructors don't need data (they cannot contain inner functions
    // defined by the user). Other functions do.
    return !IsDefaultConstructor(scope->AsDeclarationScope()->function_kind());
  }
  if (!scope->is_hidden()) {
    for (Variable* var : *scope->locals()) {
      if (var->mode() == VAR || var->mode() == LET || var->mode() == CONST) {
        fprintf(stderr, "scope needs data because of var %.*s\n", var->raw_name()->length(), var->raw_name()->raw_data());
        return true;
      }
    }
  }
  for (Scope* inner = scope->inner_scope(); inner != nullptr;
       inner = inner->sibling()) {
    if (ScopeNeedsData(inner)) {
      return true;
    }
  }
  return false;
}

bool ProducedPreParsedScopeData::ScopeIsSkippableFunctionScope(Scope* scope) {
  // Lazy non-arrow function scopes are skippable. Lazy functions are exactly
  // those which don't have their own ProducedPreParsedScopeData object. This
  // logic ensures that the scope allocation data is consistent with the
  // skippable function data (both agree on where the lazy function boundaries
  // are).
  if (scope->scope_type() != ScopeType::FUNCTION_SCOPE) {
    return false;
  }
  DeclarationScope* declaration_scope = scope->AsDeclarationScope();
  return !declaration_scope->is_arrow_scope() && declaration_scope->produced_preparsed_scope_data() != nullptr;
}

void ProducedPreParsedScopeData::SaveDataForScope(Scope* scope) {
  fprintf(stderr, "saving for scope %d %d %d\n", scope->start_position(), scope->end_position(), scope->is_hidden());
  // FIXME:assert we don't have the previously produced data

  DCHECK_NE(scope->end_position(), kNoSourcePosition);

  // We're not trying to save data for default constructors because the
  // PreParser doesn't construct them.
  DCHECK_IMPLIES(scope->scope_type() == ScopeType::FUNCTION_SCOPE,
                 (scope->AsDeclarationScope()->function_kind() &
                  kDefaultConstructor) == 0);

  if (!ScopeNeedsData(scope)) {
    return;
  }

#ifdef DEBUG
  backing_store_.push_back(scope->scope_type());
#endif
  backing_store_.push_back(scope->inner_scope_calls_eval());

  if (scope->scope_type() == ScopeType::FUNCTION_SCOPE) {
    Variable* function = scope->AsDeclarationScope()->function_var();
    if (function != nullptr) {
      SaveDataForVariable(function);
    }
  }

  for (Variable* var : *scope->locals()) {
    if (IsDeclaredVariableMode(var->mode())) {
      SaveDataForVariable(var);
    }
  }

  SaveDataForInnerScopes(scope);
}

void ProducedPreParsedScopeData::SaveDataForVariable(Variable* var) {
#ifdef DEBUG
  // Store the variable name in debug mode; this way we can check that we
  // restore data to the correct variable.
  const AstRawString* name = var->raw_name();
  backing_store_.push_back(name->length());
  for (int i = 0; i < name->length(); ++i) {
    backing_store_.push_back(name->raw_data()[i]);
  }
#endif
  fprintf(stderr, "saving for variable %.*s %d\n",
          name->length(), name->raw_data(), var->maybe_assigned());
  // FIXME(marja): Only 3 bits needed, not a full byte.
  byte variable_data = VariableIsUsedField::encode(var->is_used()) |
                       VariableMaybeAssignedField::encode(
                           var->maybe_assigned() == kMaybeAssigned) |
                       VariableContextAllocatedField::encode(
                           var->has_forced_context_allocation());

  backing_store_.push_back(variable_data);
}

void ProducedPreParsedScopeData::SaveDataForInnerScopes(Scope* scope) {
  // Inner scopes are stored in the reverse order, but we'd like to write the
  // data in the logical order. There might be many inner scopes, so we don't
  // want to recurse here.
  std::vector<Scope*> scopes;
  for (Scope* inner = scope->inner_scope(); inner != nullptr;
       inner = inner->sibling()) {
    fprintf(stderr, "thinking about inner scope %p\n", inner);
    if (ScopeIsSkippableFunctionScope(inner)) {
      fprintf(stderr, "is skippable function scope so not saving %p\n", inner);
      // Don't save data about function scopes, since they'll have their own
      // ProducedPreParsedScopeData where their data is saved.
      DCHECK(inner->AsDeclarationScope()->produced_preparsed_scope_data() != nullptr);
      continue;
    }
    fprintf(stderr, "gonna save %p\n", inner);
    scopes.push_back(inner);
  }
  for (int i = static_cast<int>(scopes.size()) - 1; i >= 0; --i) {
    SaveDataForScope(scopes[i]);
  }
}

void ConsumedPreParsedScopeData::SetData(Handle<PreParsedScopeDataOnHeap> data) {
  data_ = data;
#ifdef DEBUG
  DisallowHeapAllocation no_gc;
  PodArray<uint32_t>* scope_data = data_->scope_data();
  DCHECK_GT(scope_data->length(), 2);
  fprintf(stderr, "setting scope data of length %d to %p\n", scope_data->length(), this);
  fprintf(stderr, "magic value should be in %d\n", scope_data->get(0));
  for (int i = 0; i< scope_data->length(); ++i) {
    fprintf(stderr, "%d ", scope_data->get(i));
  }
  fprintf(stderr, "\n");

  DCHECK_EQ(scope_data->get(scope_data->get(0) + 1), magic_value);
#endif
}

void ConsumedPreParsedScopeData::GetDataForSkippableFunction(int start_position, int* end_position, int* num_parameters, int* num_inner_functions, bool* uses_super_property, LanguageMode* language_mode, ProducedPreParsedScopeData** produced_preparsed_scope_data, Zone* zone) {
  // FIXME: add a start position to Produced & ConsumedPreParsedScopeData and sanity check it.
  DisallowHeapAllocation no_gc;
  PodArray<uint32_t>* scope_data = data_->scope_data();
  fprintf(stderr, "looking for data for skippable function %d\n", start_position);
  fprintf(stderr, "my data is: ");
  for (int i = 0; i< scope_data->length(); ++i) {
    fprintf(stderr, "%d ", scope_data->get(i));
  }
  fprintf(stderr, "\n");

  // The skippable function *must* be the next function in the data. Use the
  // start position as a sanity check.
  CHECK_GE(scope_data->length(), index_ + 5);
  int start_position_from_data = scope_data->get(index_++);
  CHECK_EQ(start_position, start_position_from_data);

  *end_position = scope_data->get(index_++);
  DCHECK_GT(*end_position, start_position);
  *num_parameters = scope_data->get(index_++);
  *num_inner_functions = scope_data->get(index_++);

  int data = scope_data->get(index_++);
  *uses_super_property = data & 1;
  // FIXME: add an assert that the language mode fits
  *language_mode = LanguageMode(data >> 1);

  // Retrieve the corresponding PreParsedScopeDataOnHeap and associate it to the
  // skipped function. If the skipped functions contains inner functions, those
  // can be skipped when the skipped function is eagerly parsed.
  FixedArray* children = data_->child_data();
  CHECK_GT(children->length(), child_index_);
  // FIXME: add a sanity check that this is the correct data!
  PreParsedScopeDataOnHeap* child_data = PreParsedScopeDataOnHeap::cast(children->get(child_index_++));
  Handle<PreParsedScopeDataOnHeap> child_data_handle(child_data);
  *produced_preparsed_scope_data = new (zone) ProducedPreParsedScopeData(child_data_handle, zone);
}

void ConsumedPreParsedScopeData::RestoreScopeAllocationData(DeclarationScope* scope) {
  fprintf(stderr, "restoring\n");
  DCHECK(FLAG_experimental_preparser_scope_analysis);
  DCHECK_EQ(scope->scope_type(), ScopeType::FUNCTION_SCOPE);
  DCHECK(!data_.is_null());

  DisallowHeapAllocation no_gc;
  PodArray<uint32_t>* scope_data = data_->scope_data();
  int magic_value_from_data = scope_data->get(index_++);
  CHECK_EQ(magic_value_from_data, magic_value);

  RestoreData(scope, scope_data, true);
}

void ConsumedPreParsedScopeData::SkipFunctionDataForTesting() {
  DCHECK_EQ(index_, 1);
  DisallowHeapAllocation no_gc;
  PodArray<uint32_t>* scope_data = data_->scope_data();
  DCHECK_GT(scope_data->length(), 2);
  index_ = scope_data->get(0) + 1;
}

void ConsumedPreParsedScopeData::RestoreData(Scope* scope, PodArray<uint32_t>* scope_data, bool root_scope) {
  fprintf(stderr, "RestoreData %p %d %d\n", scope, scope->start_position(), scope->end_position());
  // FIXME: root scope not needed

  if (scope->is_declaration_scope() && scope->AsDeclarationScope()->is_skipped_function()) {
    fprintf(stderr, "that thing just got skipped\n");
    return;
  }

  // It's possible that scope is not present in the data at all (since PreParser
  // doesn't create the corresponding scope). In this case, the Scope won't
  // contain any variables for which we need the data.
  if (!ProducedPreParsedScopeData::ScopeNeedsData(scope)) {
    return;
  }

  // scope_type is stored only in debug mode.
  CHECK_GE(scope_data->length(), index_ + 1);
  DCHECK_GE(scope_data->length(), index_ + 2);
  DCHECK_EQ(scope_data->get(index_++), scope->scope_type());

  if (scope_data->get(index_++)) {
    scope->RecordEvalCall();
  }

  if (scope->scope_type() == ScopeType::FUNCTION_SCOPE) {
    Variable* function = scope->AsDeclarationScope()->function_var();
    if (function != nullptr) {
      RestoreDataForVariable(function, scope_data);
    }
  }

  for (Variable* var : *scope->locals()) {
    if (var->mode() == VAR || var->mode() == LET || var->mode() == CONST) {
      RestoreDataForVariable(var, scope_data);
    }
  }

  RestoreDataForInnerScopes(scope, scope_data);
}

void ConsumedPreParsedScopeData::RestoreDataForVariable(Variable* var, PodArray<uint32_t>* scope_data) {
#ifdef DEBUG
  const AstRawString* name = var->raw_name();
  DCHECK_GT(scope_data->length(), index_ + name->length());
  DCHECK_EQ(scope_data->get(index_++), static_cast<uint32_t>(name->length()));
  for (int i = 0; i < name->length(); ++i) {
    DCHECK_EQ(scope_data->get(index_++), name->raw_data()[i]);
  }
#endif
  CHECK_GT(scope_data->length(), index_);
  byte variable_data = scope_data->get(index_++);
  if (VariableIsUsedField::decode(variable_data)) {
    var->set_is_used();
  }
  if (VariableMaybeAssignedField::decode(variable_data)) {
    var->set_maybe_assigned();
  }
  if (VariableContextAllocatedField::decode(variable_data)) {
    var->ForceContextAllocation();
  }
  fprintf(stderr, "restoring data for variable %.*s %d\n", name->length(), name->raw_data(), var->maybe_assigned());
}

void ConsumedPreParsedScopeData::RestoreDataForInnerScopes(Scope* scope, PodArray<uint32_t>* scope_data) {
  std::vector<Scope*> scopes;
  for (Scope* inner = scope->inner_scope(); inner != nullptr;
       inner = inner->sibling()) {
    scopes.push_back(inner);
  }
  for (int i = static_cast<int>(scopes.size()) - 1; i >= 0; --i) {
    RestoreData(scopes[i], scope_data, false);
  }
}

}  // namespace internal
}  // namespace v8
