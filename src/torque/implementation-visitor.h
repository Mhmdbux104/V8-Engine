// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_TORQUE_IMPLEMENTATION_VISITOR_H_
#define V8_TORQUE_IMPLEMENTATION_VISITOR_H_

#include <string>

#include "src/base/macros.h"
#include "src/torque/ast.h"
#include "src/torque/cfg.h"
#include "src/torque/declarations.h"
#include "src/torque/types.h"
#include "src/torque/utils.h"

namespace v8 {
namespace internal {
namespace torque {

struct LocalDeclarable {
  virtual ~LocalDeclarable() = default;
  virtual struct LocalLabel* DynamicCastToLocalLabel() { return nullptr; }
  virtual struct LocalVariable* DynamicCastToLocalVariable() { return nullptr; }
};

#define LOCAL_DECLARABLE_BOILERPLATE(Name)              \
  Name* DynamicCastTo##Name() override { return this; } \
  static Name* DynamicCast(LocalDeclarable* x) {        \
    return x->DynamicCastTo##Name();                    \
  }                                                     \
  static Name* Cast(LocalDeclarable* x) { return CheckNotNull(DynamicCast(x)); }

struct LocalLabel : LocalDeclarable {
  LOCAL_DECLARABLE_BOILERPLATE(LocalLabel)
  LocalLabel(std::string name, Block* block, BottomOffset base_offset,
             std::vector<const Type*> parameters)
      : block(block), base_offset(base_offset), parameters(parameters) {}

  std::string name;
  Block* block;
  BottomOffset base_offset;
  std::vector<const Type*> parameters;
};

class AbstractValue {
 public:
  static AbstractValue OnStack(BottomOffset stack_slot_begin,
                               BottomOffset stack_slot_end, const Type* type) {
    return AbstractValue{stack_slot_begin, stack_slot_end, {}, type};
  }
  bool IsOnStack() const { return stack_slot_begin_ != base::nullopt; }
  size_t SlotCount() const {
    if (IsOnStack()) return stack_slot_end_->offset - stack_slot_begin_->offset;
    return 0;
  }

  static AbstractValue Constexpr(std::string value, const Type* type) {
    return AbstractValue{{}, {}, value, type};
  }
  bool IsConstexpr() const { return constexpr_value_ != base::nullopt; }

  const BottomOffset& stack_slot_begin() const { return *stack_slot_begin_; }
  const BottomOffset& stack_slot_end() const { return *stack_slot_end_; }
  void MoveTowardsBottom(intptr_t distance) {
    DCHECK(IsOnStack());
    stack_slot_begin_->offset -= distance;
    stack_slot_end_->offset -= distance;
  }
  const std::string& constexpr_value() const { return *constexpr_value_; }
  const Type* type() const { return type_; }
  void set_type(const Type* type) { type_ = type; }

  bool operator==(const AbstractValue& other) const {
    return stack_slot_begin_ == other.stack_slot_begin_ &&
           stack_slot_end_ == other.stack_slot_end_ &&
           constexpr_value_ == other.constexpr_value_ && type_ == other.type_;
  }

 private:
  base::Optional<BottomOffset> stack_slot_begin_;
  base::Optional<BottomOffset> stack_slot_end_;
  base::Optional<std::string> constexpr_value_;
  const Type* type_;

  AbstractValue(base::Optional<BottomOffset> stack_slot_begin,
                base::Optional<BottomOffset> stack_slot_end,
                base::Optional<std::string> constexpr_value, const Type* type)
      : stack_slot_begin_(stack_slot_begin),
        stack_slot_end_(stack_slot_end),
        constexpr_value_(constexpr_value),
        type_(type) {
    DCHECK_EQ(SlotCount(), LowerType(type).size());
  }
};

enum class ConstOrMutable { kConst, kMutable };

struct LocalVariable : LocalDeclarable {
  LOCAL_DECLARABLE_BOILERPLATE(LocalVariable)

  LocalVariable(AbstractValue value, ConstOrMutable is_const)
      : value(std::move(value)), is_const(is_const) {}

  AbstractValue value;
  ConstOrMutable is_const;
};

class LocationReference {
 public:
  static LocationReference VariableAccess(AbstractValue variable,
                                          ConstOrMutable is_const) {
    DCHECK(variable.IsOnStack());
    LocationReference result{is_const};
    result.variable_ = variable;
    return result;
  }
  static LocationReference Temporary(AbstractValue temporary) {
    LocationReference result{ConstOrMutable::kConst};
    result.temporary_ = temporary;
    return result;
  }
  static LocationReference ArrayAccess(AbstractValue base,
                                       AbstractValue offset) {
    LocationReference result{ConstOrMutable::kMutable};
    result.base_ = base;
    result.offset_ = offset;
    result.eval_function = RelativeId{"[]"};
    result.assign_function_ = RelativeId{"[]="};
    return result;
  }
  static LocationReference FieldAccess(AbstractValue object,
                                       std::string fieldname) {
    LocationReference result{ConstOrMutable::kMutable};
    result.base_ = object;
    result.eval_function = RelativeId{"." + fieldname};
    result.assign_function_ = RelativeId{"." + fieldname + "="};
    return result;
  }

  ConstOrMutable IsConst() const { return is_const_; }

  bool IsVariableAccess() const { return variable_ != base::nullopt; }
  const AbstractValue& variable() const {
    DCHECK(IsVariableAccess());
    return *variable_;
  }
  bool IsTemporary() const { return temporary_ != base::nullopt; }
  const AbstractValue& temporary() const {
    DCHECK(IsTemporary());
    return *temporary_;
  }

  bool IsArrayAccess() const { return offset_ != base::nullopt; }
  bool IsFieldAccess() const {
    return base_ != base::nullopt && offset_ == base::nullopt;
  }
  const AbstractValue& base() const {
    DCHECK(IsArrayAccess() || IsFieldAccess());
    return *base_;
  }
  const AbstractValue& offset() const {
    DCHECK(IsArrayAccess());
    return *offset_;
  }
  const RelativeId& eval_function() const {
    DCHECK(IsArrayAccess() || IsFieldAccess());
    return *eval_function_;
  }
  const RelativeId& assign_function() const {
    DCHECK(IsArrayAccess() || IsFieldAccess());
    return *assign_function_;
  }

 private:
  ConstOrMutable is_const_;
  base::Optional<AbstractValue> variable_;
  base::Optional<AbstractValue> temporary_;
  base::Optional<AbstractValue> base_;
  base::Optional<AbstractValue> offset_;
  base::Optional<RelativeId> eval_function_;
  base::Optional<RelativeId> assign_function_;

  explicit LocationReference(ConstOrMutable is_const) : is_const_(is_const) {}
};

enum class CanTerminate { kNeverTerminates, kMayTerminate };

CanTerminate operator|(CanTerminate a, CanTerminate b) {
  if (a == CanTerminate::kNeverTerminates &&
      b == CanTerminate::kNeverTerminates)
    return CanTerminate::kNeverTerminates;
  return CanTerminate::kMayTerminate;
}

class ImplementationVisitor : public CfgAssembler {
 private:
  using CfgAssembler::CfgAssembler;
  using CfgAssembler::Emit;

  base::Optional<LocalDeclarable*> LookupLocalName(const std::string& name) {
    if (LocalDeclarable* result = local_names_[name].get()) return result;
    return base::nullopt;
  }

  LocalLabel* LookupLocalLabel(const std::string& name) {
    if (base::Optional<LocalDeclarable*> declarable = LookupLocalName(name)) {
      if (auto* label = LocalLabel::DynamicCast(*declarable)) {
        return label;
      } else if (auto* var = LocalVariable::DynamicCast(*declarable)) {
        ReportError(name, " is not a label, but a variable");
      }
      UNREACHABLE();
    } else {
      ReportError("unknown local identifier \"", name, "\"");
    }
  }

  class LocalNameScope {
   public:
    template <class T>
    LocalNameScope(ImplementationVisitor* visitor, std::string name, T value)
        : visitor_(visitor),
          name_(std::move(name)),
          previous_value_(new T(std::move(value))),
          bound_value_(previous_value_.get()) {
      std::swap(visitor_->local_names_[name_], previous_value_);
    }
    ~LocalNameScope() {
      std::swap(visitor_->local_names_[name_], previous_value_);
    }
    LocalDeclarable* bound_value() { return bound_value_; }

   private:
    ImplementationVisitor* visitor_;
    std::string name_;
    std::unique_ptr<LocalDeclarable> previous_value_;
    LocalDeclarable* bound_value_;
    DISALLOW_COPY_AND_MOVE_AND_ASSIGN(LocalNameScope)
  };

  class VariadicLocalNameScope {
   public:
    explicit VariadicLocalNameScope(ImplementationVisitor* visitor)
        : visitor_(visitor) {}
    ~VariadicLocalNameScope() {
      while (!scopes_.empty()) scopes_.pop_back();
    }
    template <class T>
    T* AddBinding(std::string name, T x) {
      scopes_.push_back(base::make_unique<LocalNameScope>(
          visitor_, std::move(name), std::move(x)));
      return static_cast<T*>(scopes_.back()->bound_value());
    }

   private:
    ImplementationVisitor* visitor_;
    std::vector<std::unique_ptr<LocalNameScope>> scopes_;
  };

  class HideLocalNamesScope {
   public:
    HideLocalNamesScope(ImplementationVisitor* visitor,
                        QualifiedId new_module_name)
        : visitor_(visitor), current_module_name_(new_module_name) {
      std::swap(stored_local_names_, visitor_->local_names_);
    }
    ~HideLocalNamesScope() {
      std::swap(stored_local_names_, visitor_->local_names_);
    }

   private:
    ImplementationVisitor* visitor_;
    std::unordered_map<std::string, std::unique_ptr<LocalDeclarable>>
        stored_local_names_;
    CurrentModuleName::Scope current_module_name_;
  };

  AbstractValue CopyToTopOfStack(AbstractValue value);
  void MoveFromTopOfStack(const AbstractValue& destination,
                          AbstractValue origin);
  AbstractValue ChangeType(AbstractValue value, const Type* to);
  void MoveValues(std::vector<AbstractValue>* values,
                  BottomOffset destination_base);

  // Assert that the arguments are consecutive and form the top of the stack.
  // Return the starting position of this range.
  BottomOffset TopOfStackRange(
      const std::vector<AbstractValue>& top_of_stack_values);
  AbstractValue CombineTopOfStack(
      const std::vector<AbstractValue>& top_of_stack_values, const Type* type);

  void GotoLabel(LocalLabel* label, const std::vector<Expression*> arguments);
  void DoReturn(base::Optional<Expression*> value = base::nullopt);

  AbstractValue Visit(Expression* expr);
#define VISIT_EXPRESSION(T) AbstractValue Visit(T* expr);
  AST_EXPRESSION_NODE_KIND_LIST(VISIT_EXPRESSION)
#undef VISIT_EXPRESSION

  CanTerminate Visit(Statement* stmt);
#define VISIT_STATEMENT(T) CanTerminate Visit(T* stmt);
  AST_STATEMENT_NODE_KIND_LIST(VISIT_STATEMENT)
#undef VISIT_STATEMENT

  CanTerminate Visit(VarDeclarationStatement* stmt,
                     VariadicLocalNameScope* scope);

  void Visit(TorqueBuiltinDeclaration* decl);
  AbstractValue InlineConstant(ConstDeclaration* decl);

  LocationReference GetLocationReference(LocationExpression* location);
  LocationReference GetLocationReference(IdentifierExpression* location);
  LocationReference GetLocationReference(FieldAccessExpression* location);
  LocationReference GetLocationReference(ElementAccessExpression* location);

  AbstractValue GenerateFetchFromLocation(const LocationReference& location,
                                          bool preserve_reference);
  AbstractValue GenerateAssignToLocation(const LocationReference& reference,
                                         AbstractValue assignment_value);

  AbstractValue GetBuiltinCode(TorqueBuiltinDeclaration* builtin);

  AbstractValue InlineMacro(TorqueMacroDeclaration* decl,
                            const std::vector<AbstractValue>& arguments,
                            const std::vector<LocalLabel*>& labels,
                            BottomOffset return_offset);

  const Type* GetCommonType(const Type* left, const Type* right);

  AbstractValue GenerateCall(const RelativeId& callable_name,
                             const std::vector<const Type*>& generic_arguments,
                             std::vector<AbstractValue> arguments,
                             const std::vector<LocalLabel*>& labels = {});
  void GenerateVariableDeclaration(const std::string& name,
                                   ConstOrMutable is_const,
                                   AbstractValue intial_value,
                                   VariadicLocalNameScope* scope);

 private:
  std::unordered_map<std::string, std::unique_ptr<LocalDeclarable>>
      local_names_;
};

}  // namespace torque
}  // namespace internal
}  // namespace v8

#endif  // V8_TORQUE_IMPLEMENTATION_VISITOR_H_
