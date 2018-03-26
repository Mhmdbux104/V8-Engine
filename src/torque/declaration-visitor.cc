// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/torque/declaration-visitor.h"

namespace v8 {
namespace internal {
namespace torque {

void DeclarationVisitor::Visit(BuiltinDeclaration* decl) {
  if (global_context_.verbose()) {
    std::cout << "found declaration of builtin " << decl->name;
  }
  Scope* enclosing_scope = TopScope();

  Signature signature = MakeSignature(decl->parameters, decl->return_type, {});

  Scope* new_scope = new Scope(global_context_);
  Scope::Activator s(new_scope);
  if (signature.parameter_types.size() == 0 ||
      !signature.parameter_types[0].Is(CONTEXT_TYPE_STRING)) {
    std::stringstream stream;
    stream << "first parameter to builtin " << decl->name
           << " is not a context but should be at "
           << PositionAsString(decl->pos);
    ReportError(stream.str());
  }
  if (global_context_.verbose()) {
    std::cout << decl->name << " with signature " << signature << std::endl;
  }

  bool java_script = decl->javascript_linkage;
  bool varargs = decl->parameters.has_varargs;
  if (java_script != varargs) {
    if (java_script) {
      std::stringstream stream;
      stream << "JavaScript builtin " << decl->name << " must have var args at "
             << PositionAsString(decl->pos);
      ReportError(stream.str());
    } else {
      std::stringstream stream;
      stream << "builtin " << decl->name
             << " with var args must be a JavaScript builtin at "
             << PositionAsString(decl->pos);
      ReportError(stream.str());
    }
  }

  Builtin* builtin = enclosing_scope->DeclareBuiltin(
      decl->pos, decl->name, java_script, new_scope, signature);
  defined_builtins_.push_back(builtin);
  DeclareParameterList(decl->pos, signature);
  CurrentCallActivator activator(global_context_, builtin);
  Visit(decl->body);
}

void DeclarationVisitor::Visit(MacroDeclaration* decl) {
  if (global_context_.verbose()) {
    std::cout << "found declaration of macro " << decl->name;
  }
  Scope* enclosing_scope = TopScope();
  Scope* new_scope = new Scope(global_context_);
  Scope::Activator s(new_scope);

  PushControlSplit();

  Signature signature =
      MakeSignature(decl->parameters, decl->return_type, decl->throwing);

  if (!signature.return_type.IsVoidOrNever()) {
    TopScope()->DeclareVariable(decl->pos, kReturnValueVariable,
                                signature.return_type);
  }

  if (global_context_.verbose()) {
    std::cout << " resulting in signature " << signature << "\n";
  }

  Macro* macro = enclosing_scope->DeclareMacro(decl->pos, decl->name, new_scope,
                                               signature);
  DeclareParameterList(decl->pos, signature);
  CurrentCallActivator activator(global_context_, macro);
  Visit(decl->body);

  auto changed_vars = PopControlSplit();
  global_context_.AddControlSplitChangedVariables(decl, changed_vars);
}

void DeclarationVisitor::Visit(ReturnStatement* stmt) {
  const Callable* callable = global_context_.GetCurrentCallable();
  if (callable->IsMacro() && callable->HasReturnValue()) {
    MarkVariableModified(
        Variable::cast(LookupValue(stmt->pos, kReturnValueVariable)));
  }
}

void DeclarationVisitor::Visit(ForOfLoopStatement* stmt) {
  // Scope for for iteration variable
  Scope::Activator s(global_context_, stmt);
  Visit(stmt->var_declaration);
  Visit(stmt->iterable);
  if (stmt->begin) Visit(*stmt->begin);
  if (stmt->end) Visit(*stmt->end);
  PushControlSplit();
  Visit(stmt->body);
  auto changed_vars = PopControlSplit();
  global_context_.AddControlSplitChangedVariables(stmt, changed_vars);
}

void DeclarationVisitor::Visit(TryCatchStatement* stmt) {
  // Activate a new scope to declare catch handler labels, they should not be
  // visible outside the catch.
  {
    Scope::Activator s(global_context_, stmt);

    // Declare catch labels
    for (CatchBlock* block : stmt->catch_blocks) {
      std::string exceptions = "";
      for (const std::string& exception : block->caught) {
        exceptions += exception;
      }
      Label* shared_label = new Label(GetLabelFromException(exceptions));
      for (const std::string& exception : block->caught) {
        TopScope()->DeclareLabel(stmt->pos, exception, shared_label);
        if (global_context_.verbose()) {
          std::cout << " declaring catch for exception " << exception << "\n";
        }
      }
    }

    Visit(stmt->try_block);
  }

  for (CatchBlock* block : stmt->catch_blocks) {
    Visit(block->body);
  }
}

}  // namespace torque
}  // namespace internal
}  // namespace v8
