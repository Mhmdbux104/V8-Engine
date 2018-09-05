// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_TORQUE_TYPE_ORACLE_H_
#define V8_TORQUE_TYPE_ORACLE_H_

#include "src/torque/contextual.h"
#include "src/torque/declarations.h"
#include "src/torque/types.h"
#include "src/torque/utils.h"

namespace v8 {
namespace internal {
namespace torque {

class TypeOracle : public ContextualClass<TypeOracle> {
 public:
  TypeOracle() {
    uninitialized_type_ = GetAbstractType(nullptr, UNINITIALIZED_TYPE_STRING,
                                          "TNode<Object>", base::nullopt);
  }

  static const AbstractType* GetAbstractType(
      const Type* parent, std::string name, std::string generated,
      base::Optional<const AbstractType*> non_constexpr_version) {
    TypeOracle& self = Get();
    AbstractType* result = new AbstractType(
        parent, std::move(name), std::move(generated), non_constexpr_version);
    self.nominal_types_.push_back(std::unique_ptr<AbstractType>(result));
    return result;
  }

  static const StructType* GetStructType(std::string name,
                                         std::vector<NameAndType> fields) {
    TypeOracle& self = Get();
    StructType* result = new StructType(std::move(name), std::move(fields));
    self.nominal_types_.push_back(std::unique_ptr<StructType>(result));
    return result;
  }

  static const FunctionPointerType* GetFunctionPointerType(
      TypeVector argument_types, const Type* return_type) {
    TypeOracle& self = Get();
    const Type* code_type = Get().GetBuiltinType(CODE_TYPE_STRING);
    return self.function_pointer_types_.Add(
        FunctionPointerType(code_type, argument_types, return_type));
  }

  static const Type* GetUnionType(UnionType type) {
    TypeOracle& self = Get();
    if (base::Optional<const Type*> single = type.GetSingleMember()) {
      return *single;
    }
    return self.union_types_.Add(std::move(type));
  }

  static const Type* GetUnionType(const Type* a, const Type* b) {
    if (a->IsSubtypeOf(b)) return b;
    if (b->IsSubtypeOf(a)) return a;
    UnionType result = UnionType::FromType(a);
    result.Extend(b);
    return GetUnionType(std::move(result));
  }

  static const TypeVariable* FreshTypeVariable(std::string name) {
    TypeOracle& self = Get();
    TypeVariable* result = new TypeVariable(std::move(name));
    self.nominal_types_.push_back(std::unique_ptr<TypeVariable>(result));
    return result;
  }

  static std::vector<const TypeVariable*> FreshTypeVariables(
      std::vector<std::string> names) {
    std::vector<const TypeVariable*> result;
    for (std::string& name : names) {
      result.push_back(FreshTypeVariable(std::move(name)));
    }
    return result;
  }

  static const Type* GetArgumentsType() {
    return GetBuiltinType(ARGUMENTS_TYPE_STRING);
  }

  static const Type* GetBoolType() { return GetBuiltinType(BOOL_TYPE_STRING); }

  static const Type* GetConstexprBoolType() {
    return GetBuiltinType(CONSTEXPR_BOOL_TYPE_STRING);
  }

  static const Type* GetVoidType() { return GetBuiltinType(VOID_TYPE_STRING); }

  static const Type* GetUninitializedType() {
    return Get().uninitialized_type_;
  }

  static const Type* GetObjectType() {
    return GetBuiltinType(OBJECT_TYPE_STRING);
  }

  static const Type* GetConstexprStringType() {
    return GetBuiltinType(CONST_STRING_TYPE_STRING);
  }

  static const Type* GetIntPtrType() {
    return GetBuiltinType(INTPTR_TYPE_STRING);
  }

  static const Type* GetNeverType() {
    return GetBuiltinType(NEVER_TYPE_STRING);
  }

  static const Type* GetConstexprInt31Type() {
    return GetBuiltinType(CONST_INT31_TYPE_STRING);
  }

  static const Type* GetConstexprInt32Type() {
    return GetBuiltinType(CONST_INT32_TYPE_STRING);
  }

  static const Type* GetConstexprFloat64Type() {
    return GetBuiltinType(CONST_FLOAT64_TYPE_STRING);
  }

  static const Type* GetContextType() {
    return GetBuiltinType(CONTEXT_TYPE_STRING);
  }

  static const Type* GetJSReceiverType() {
    return GetBuiltinType(JS_RECEIVER_TYPE_STRING);
  }

  static bool IsImplicitlyConvertableFrom(const Type* to, const Type* from);

  static const Type* LookupRelative(const QualifiedId& current_module,
                                    const RelativeId& relative_path) {
    TypeOracle& self = Get();
    for (QualifiedId path = current_module;; path.DropLast()) {
      QualifiedId id = path.Extend(relative_path);
      if (self.type_bindings_.count(id)) return self.type_bindings_[id];
      if (current_module.path().empty()) break;
    }
    ReportError("reference to undeclared type ", relative_path);
  }

  static const Type* LookupAbsolute(const QualifiedId& id) {
    TypeOracle& self = Get();
    if (self.type_bindings_.count(id) == 0) {
      ReportError("reference to undeclared type ", id);
    }
    return self.type_bindings_[id];
  }

  static void AddTypeBinding(QualifiedId id, const Type* type) {
    TypeOracle& self = Get();
    if (self.type_bindings_.count(id) > 0) {
      ReportError("duplicate declaration of type ", id);
    }
    self.type_bindings_[id] = type;
  }

  static void DeclareAbstractType(
      QualifiedId name, base::Optional<const Type*> extends,
      base::Optional<std::string> generates,
      base::Optional<std::string> constexpr_generates) {}

 private:
  static const Type* GetBuiltinType(const std::string& s) {
    return LookupAbsolute(QualifiedId{{s}});
  }

  Deduplicator<FunctionPointerType> function_pointer_types_;
  Deduplicator<UnionType> union_types_;
  Deduplicator<TypeVariable> type_variables_;
  std::vector<std::unique_ptr<Type>> nominal_types_;
  std::map<QualifiedId, const Type*> type_bindings_;
  const AbstractType* uninitialized_type_;
};

}  // namespace torque
}  // namespace internal
}  // namespace v8

#endif  // V8_TORQUE_TYPE_ORACLE_H_
