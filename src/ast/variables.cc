// Copyright 2011 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/ast/variables.h"

#include "src/ast/scopes.h"
#include "src/common/globals.h"

namespace v8 {
namespace internal {

// ----------------------------------------------------------------------------
// Implementation Variable.

Variable::Variable(Variable* other)
    : scope_(other->scope_),
      name_(other->name_),
      local_if_not_shadowed_(nullptr),
      next_(nullptr),
      index_(other->index_),
      initializer_position_(other->initializer_position_),
      bit_field_(other->bit_field_) {}

bool Variable::IsGlobalObjectProperty() const {
  // Temporaries are never global, they must always be allocated in the
  // activation frame.
  return (IsDynamicVariableMode(mode()) || mode() == VariableMode::kVar) &&
         scope_ != nullptr && scope_->is_script_scope();
}

bool Variable::IsReplGlobal() const {
  return scope()->is_repl_mode_scope() &&
         (mode() == VariableMode::kLet || mode() == VariableMode::kConst ||
          mode() == VariableMode::kUsing ||
          mode() == VariableMode::kAwaitUsing);
}

void Variable::RewriteLocationForRepl() {
  DCHECK(scope_->is_repl_mode_scope());

  if (mode() == VariableMode::kLet || mode() == VariableMode::kConst ||
      mode() == VariableMode::kUsing || mode() == VariableMode::kAwaitUsing) {
    DCHECK_EQ(location(), VariableLocation::CONTEXT);
    bit_field_ =
        LocationField::update(bit_field_, VariableLocation::REPL_GLOBAL);
  }
}

void Variable::set_is_used(Scope* use_scope) {
  if (is_used()) {
    // Check if |used_by_single_function| requires updating.
    switch (used_by_single_function()) {
      case UsedBySingleFunctionFlag::kUnknown: {
        const DeclarationScope* closure_scope =
            use_scope ? use_scope->GetClosureScope()
                      : scope()->GetClosureScope();

        single_function_use_scope_ = closure_scope;
        bit_field_ = UsedBySingleFunctionFlagField::update(
            bit_field_, UsedBySingleFunctionFlag::kSingle);
        break;
      }
      case UsedBySingleFunctionFlag::kSingle: {
        const DeclarationScope* closure_scope =
            use_scope ? use_scope->GetClosureScope()
                      : scope()->GetClosureScope();
        if (!single_function_use_scope_) {
          // This variable must have been just deserialized and in this case
          // the value of the scope is lost since it's not serialized. So,
          // "recover" it here.
          single_function_use_scope_ = closure_scope;

        } else if (single_function_use_scope_ != closure_scope) {
          bit_field_ = UsedBySingleFunctionFlagField::update(
              bit_field_, UsedBySingleFunctionFlag::kMultiple);
          single_function_use_scope_ = nullptr;
        }
        break;
      }
      case UsedBySingleFunctionFlag::kMultiple:
        break;
    }
  } else {
    bit_field_ = IsUsedField::update(bit_field_, true);

    // if (is_parameter()) {
    //   // This is a parameter declaration, it's not an actual use yet.
    //   bit_field_ = UsedBySingleFunctionFlagField::update(
    //        bit_field_, UsedBySingleFunctionFlag::kUnknown);

    // } else
    if (used_by_single_function() == UsedBySingleFunctionFlag::kUnknown) {
      DCHECK_EQ(used_by_single_function(), UsedBySingleFunctionFlag::kUnknown);
      const DeclarationScope* closure_scope =
          use_scope ? use_scope->GetClosureScope() : scope()->GetClosureScope();

      //       PrintF("=== var '");
      // #ifdef OBJECT_PRINT
      //       raw_name()->Print();
      // #endif
      //       PrintF("' n/a(%p)->single(%p)\n", single_function_use_scope_,
      //               closure_scope);

      single_function_use_scope_ = closure_scope;
      bit_field_ = UsedBySingleFunctionFlagField::update(
          bit_field_, UsedBySingleFunctionFlag::kSingle);

    } else if (used_by_single_function() == UsedBySingleFunctionFlag::kSingle) {
      const DeclarationScope* closure_scope =
          use_scope ? use_scope->GetClosureScope() : scope()->GetClosureScope();

      //       PrintF("=== var '");
      // #ifdef OBJECT_PRINT
      //       raw_name()->Print();
      // #endif
      //       PrintF("' n/a(%p)->single2(%p)\n", single_function_use_scope_,
      //               closure_scope);

      single_function_use_scope_ = closure_scope;
    }
  }
}

void Variable::AssignHoleCheckBitmapIndex(ZoneVector<Variable*>& list,
                                          uint8_t next_index) {
  DCHECK_EQ(next_index, list.size() + 1);
  DCHECK_NE(kUncacheableHoleCheckBitmapIndex, next_index);
  DCHECK_LT(next_index, kHoleCheckBitmapBits);
  hole_check_analysis_bit_field_ = HoleCheckBitmapIndexField::update(
      hole_check_analysis_bit_field_, next_index);
  list.push_back(this);
}

}  // namespace internal
}  // namespace v8
