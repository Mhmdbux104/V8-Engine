// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <fstream>
#include <iostream>
#include <string>

#include "src/torque/global-context.h"

#include "src/torque/scope.h"

namespace v8 {
namespace internal {
namespace torque {

Scope::Scope(GlobalContext& global_context)
    : global_context_(global_context),
      scope_number_(global_context.GetNextScopeNumber()) {}

Macro* Scope::DeclareMacro(antlr4::ParserRuleContext* context,
                           const std::string& name, Scope* scope,
                           const FullSignature& signature) {
  auto i = lookup_.find(name);
  if (i == lookup_.end()) {
    lookup_[name] = new MacroList();
    i = lookup_.find(name);
  } else if (i->second->kind() != Declarable::kMacroList) {
    std::stringstream s;
    s << "cannot redeclare " << name << " as a non-macro at "
      << global_context_.sourceFileAndLineNumber(context);
    ReportError(s.str());
  }
  MacroList* macro_list = MacroList::cast(i->second);
  for (auto macro : macro_list->list()) {
    if (signature.GetParameterTypes() ==
        macro->full_signature().GetParameterTypes()) {
      std::stringstream s;
      s << "cannot redeclare " << name
        << " as a macro with identical parameter list "
        << signature.GetParameterTypes()
        << global_context_.sourceFileAndLineNumber(context);
      ReportError(s.str());
    }
  }
  Macro* result = new Macro(name, scope, signature);
  macro_list->AddMacro(result);
  if (global_context_.verbose()) {
    std::cout << "declared " << *result << std::endl;
  }
  return result;
}

Builtin* Scope::DeclareBuiltin(antlr4::ParserRuleContext* context,
                               const std::string& name, bool java_script,
                               Scope* scope, const FullSignature& signature) {
  CheckAlreadyDeclared(context, name, "builtin");
  Builtin* result = new Builtin(name, java_script, scope, signature);
  lookup_[name] = result;
  if (global_context_.verbose()) {
    std::cout << "declared " << *result << std::endl;
  }
  return result;
}

Runtime* Scope::DeclareRuntime(antlr4::ParserRuleContext* context,
                               const std::string& name, Scope* scope,
                               const FullSignature& signature) {
  CheckAlreadyDeclared(context, name, "runtime");
  Runtime* result = new Runtime(name, scope, signature);
  lookup_[name] = result;
  if (global_context_.verbose()) {
    std::cout << "declared " << *result << std::endl;
  }
  return result;
}

Variable* Scope::DeclareVariable(antlr4::ParserRuleContext* context,
                                 const std::string& var, Type type) {
  std::string name(std::string("v") + "_" + var +
                   std::to_string(scope_number_));
  CheckAlreadyDeclared(context, var, "variable");
  Variable* result = new Variable(var, name, type);
  lookup_[var] = result;
  if (global_context_.verbose()) {
    std::cout << "declared " << var << " (type " << type << ")" << std::endl;
  }
  return result;
}

Parameter* Scope::DeclareParameter(antlr4::ParserRuleContext* context,
                                   const std::string& name,
                                   const std::string& mangled_name, Type type) {
  CheckAlreadyDeclared(context, name, "parameter");
  Parameter* result = new Parameter(mangled_name, type);
  lookup_[name] = result;
  return result;
}

Label* Scope::DeclareLabel(antlr4::ParserRuleContext* context,
                           const std::string& name,
                           const std::string& mangled_name, Type type) {
  CheckAlreadyDeclared(context, name, "label");
  Label* result = new Label(mangled_name, type);
  lookup_[name] = result;
  return result;
}

void Scope::DeclareConstant(const std::string& name, Type type,
                            const std::string& value) {
  if (lookup_.find(name) != lookup_.end()) {
    ReportError(name + " declared multiple times");
  }
  lookup_[name] = new Class(type, value);
}

void Scope::AddLiveVariables(std::set<const Variable*>& set) {
  for (auto current : lookup_) {
    if (current.second->IsVariable()) {
      set.insert(Variable::cast(current.second));
    }
  }
}

void Scope::CheckAlreadyDeclared(antlr4::ParserRuleContext* context,
                                 const std::string& name,
                                 const char* new_type) {
  auto i = lookup_.find(name);
  if (i != lookup_.end()) {
    std::stringstream s;
    s << "cannot redeclare " << name << " (type " << new_type << ") at "
      << global_context_.sourceFileAndLineNumber(context)
      << " (it's already declared as a " << i->second->type_name() << ")"
      << std::endl;
    ReportError(s.str());
  }
}

void Scope::Print() {
  std::cout << "scope #" << std::to_string(scope_number_) << std::endl;
  for (auto i : lookup_) {
    std::cout << i.first << ": " << i.second << std::endl;
  }
}

Scope::Activator::Activator(Scope* scope) : scope_(scope) {
  scope->global_context().PushScope(scope);
}

Scope::Activator::Activator(GlobalContext& global_context,
                            antlr4::ParserRuleContext* context)
    : Activator(global_context.GetParserRuleContextScope(context)) {}

Scope::Activator::~Activator() { scope_->global_context().PopScope(); }

}  // namespace torque
}  // namespace internal
}  // namespace v8
