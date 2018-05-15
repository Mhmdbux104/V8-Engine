// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_TORQUE_DECLARATIONS_H_
#define V8_TORQUE_DECLARATIONS_H_

#include <string>
#include <unordered_set>

#include "src/torque/declarable.h"
#include "src/torque/scope.h"

namespace v8 {
namespace internal {
namespace torque {

template <class T>
class Deduplicator {
 public:
  const T* Add(T x) { return &*(storage_.insert(std::move(x)).first); }

 private:
  std::unordered_set<T, base::hash<T>> storage_;
};

class Declarations {
 public:
  explicit Declarations(SourceFileMap* source_file_map)
      : source_file_map_(source_file_map), unique_declaration_number_(0) {}

  Declarable* Lookup(const std::string& name) { return chain_.Lookup(name); }

  Declarable* Lookup(SourcePosition pos, const std::string& name) {
    Declarable* d = Lookup(name);
    if (d == nullptr) {
      std::stringstream s;
      s << "cannot find \"" << name << "\" at " << PositionAsString(pos);
      ReportError(s.str());
    }
    return d;
  }

  Declarable* LookupGlobalScope(const std::string& name) {
    return chain_.LookupGlobalScope(name);
  }

  Declarable* LookupGlobalScope(SourcePosition pos, const std::string& name) {
    Declarable* d = chain_.LookupGlobalScope(name);
    if (d == nullptr) {
      std::stringstream s;
      s << "cannot find \"" << name << "\" in global scope at "
        << PositionAsString(pos);
      ReportError(s.str());
    }
    return d;
  }

  const Type* LookupType(SourcePosition pos, const std::string& name);
  const Type* LookupGlobalType(const std::string& name);
  const Type* LookupGlobalType(SourcePosition pos, const std::string& name);
  const Type* GetType(SourcePosition pos, TypeExpression* type_expression);

  const Type* GetFunctionPointerType(TypeVector argument_types,
                                     const Type* return_type);

  Builtin* FindSomeInternalBuiltinWithType(const FunctionPointerType* type) {
    for (auto& declarable : declarables_) {
      if (Builtin* builtin = Builtin::DynamicCast(declarable.get())) {
        if (!builtin->IsExternal() && builtin->kind() == Builtin::kStub &&
            builtin->signature().return_type == type->return_type() &&
            builtin->signature().parameter_types.types ==
                type->parameter_types()) {
          return builtin;
        }
      }
    }
    return nullptr;
  }

  Value* LookupValue(SourcePosition pos, const std::string& name);

  Macro* LookupMacro(SourcePosition pos, const std::string& name,
                     const TypeVector& types);

  Builtin* LookupBuiltin(SourcePosition pos, const std::string& name);

  Label* LookupLabel(SourcePosition pos, const std::string& name);

  const AbstractType* DeclareAbstractType(SourcePosition pos,
                                          const std::string& name,
                                          const std::string& generated,
                                          const std::string* parent = nullptr);

  Label* DeclareLabel(SourcePosition pos, const std::string& name);

  Macro* DeclareMacro(SourcePosition pos, const std::string& name,
                      const Signature& signature);

  Builtin* DeclareBuiltin(SourcePosition pos, const std::string& name,
                          Builtin::Kind kind, bool external,
                          const Signature& signature);

  RuntimeFunction* DeclareRuntimeFunction(SourcePosition pos,
                                          const std::string& name,
                                          const Signature& signature);

  Variable* DeclareVariable(SourcePosition pos, const std::string& var,
                            const Type* type);

  Parameter* DeclareParameter(SourcePosition pos, const std::string& name,
                              const std::string& mangled_name,
                              const Type* type);

  Label* DeclarePrivateLabel(SourcePosition pos, const std::string& name);

  void DeclareConstant(SourcePosition pos, const std::string& name,
                       const Type* type, const std::string& value);

  std::set<const Variable*> GetLiveVariables() {
    return chain_.GetLiveVariables();
  }

  std::string PositionAsString(SourcePosition pos) {
    return source_file_map_->PositionAsString(pos);
  }

  void PrintScopeChain() { chain_.Print(); }

  class NodeScopeActivator;

 private:
  Scope* GetNodeScope(const AstNode* node);

  template <class T>
  T* RegisterDeclarable(std::unique_ptr<T> d) {
    T* ptr = d.get();
    declarables_.push_back(std::move(d));
    return ptr;
  }

  void Declare(const std::string& name, std::unique_ptr<Declarable> d) {
    chain_.Declare(name, RegisterDeclarable(std::move(d)));
  }

  int GetNextUniqueDeclarationNumber() { return unique_declaration_number_++; }

  void CheckAlreadyDeclared(SourcePosition pos, const std::string& name,
                            const char* new_type);

  SourceFileMap* source_file_map_;
  int unique_declaration_number_;
  ScopeChain chain_;
  std::vector<std::unique_ptr<Declarable>> declarables_;
  Deduplicator<FunctionPointerType> function_pointer_types_;
  std::map<const AstNode*, Scope*> node_scopes_;
};

class Declarations::NodeScopeActivator {
 public:
  NodeScopeActivator(Declarations* declarations, AstNode* node)
      : activator_(declarations->GetNodeScope(node)) {}

 private:
  Scope::Activator activator_;
};

}  // namespace torque
}  // namespace internal
}  // namespace v8

#endif  // V8_TORQUE_DECLARATIONS_H_
