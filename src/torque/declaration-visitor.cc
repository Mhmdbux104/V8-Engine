// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/torque/declaration-visitor.h"

namespace v8 {
namespace internal {
namespace torque {

antlrcpp::Any DeclarationVisitor::visitBuiltinDeclaration(
    CodeStubAssemblerParser::BuiltinDeclarationContext* context) {
  std::string builtin_name(context->IDENTIFIER()->getSymbol()->getText());
  if (global_context_.verbose()) {
    std::cout << "found declaration of builtin " << builtin_name;
  }
  Scope* enclosing_scope = TopScope();

  FullSignature signature = AcceptFullSignature(
      context->parameterList(), nullptr, context->optionalType(), nullptr);

  Scope* new_scope = new Scope(global_context_);
  Scope::Activator s(new_scope);
  if (signature.GetParameterTypes().size() == 0 ||
      !signature.GetParameterTypes()[0].Is(CONTEXT_TYPE_STRING)) {
    std::stringstream stream;
    stream << "first parameter to builtin " << builtin_name
           << " is not a context but should be at "
           << global_context_.sourceFileAndLineNumber(context);
    ReportError(stream.str());
  }
  if (global_context_.verbose()) {
    std::cout << builtin_name << " with signature " << signature << std::endl;
  }

  bool java_script = context->JAVASCRIPT() != nullptr;
  bool varargs = context->parameterList()->VARARGS() != nullptr;
  if (java_script != varargs) {
    if (java_script) {
      std::stringstream stream;
      stream << "JavaScript builtin " << builtin_name
             << " must have var args at "
             << global_context_.sourceFileAndLineNumber(context);
      ReportError(stream.str());
    } else {
      std::stringstream stream;
      stream << "builtin " << builtin_name
             << " with var args must be a JavaScript builtin at "
             << global_context_.sourceFileAndLineNumber(context);
      ReportError(stream.str());
    }
  }

  Builtin* builtin = enclosing_scope->DeclareBuiltin(
      context, builtin_name, java_script, new_scope, signature);
  defined_builtins_.push_back(builtin);
  DeclareParameterList(context, signature);
  CurrentCallActivator activator(global_context_, builtin);
  context->helperBody()->accept(this);
  return defaultResult();
};

antlrcpp::Any DeclarationVisitor::visitMacroDeclaration(
    CodeStubAssemblerParser::MacroDeclarationContext* context) {
  std::string macro_name(context->IDENTIFIER()->getSymbol()->getText());
  if (global_context_.verbose()) {
    std::cout << "found declaration of macro " << macro_name;
  }
  Scope* enclosing_scope = TopScope();
  Scope* new_scope = new Scope(global_context_);
  Scope::Activator s(new_scope);

  PushControlSplit();

  FullSignature signature =
      AcceptFullSignature(context->parameterList(), nullptr,
                          context->optionalType(), context->optionalThrows());

  if (!signature.GetReturnType().IsVoidOrNever()) {
    TopScope()->DeclareVariable(context, kReturnValueVariable,
                                signature.GetReturnType());
  }

  if (global_context_.verbose()) {
    std::cout << " resulting in signature " << signature << std::endl;
  }

  Macro* macro =
      enclosing_scope->DeclareMacro(context, macro_name, new_scope, signature);
  DeclareParameterList(context, signature);
  CurrentCallActivator activator(global_context_, macro);
  context->helperBody()->accept(this);

  auto changed_vars = PopControlSplit();
  global_context_.AddControlSplitChangedVariables(context, changed_vars);

  return defaultResult();
};

antlrcpp::Any DeclarationVisitor::visitReturnStatement(
    CodeStubAssemblerParser::ReturnStatementContext* context) {
  const Callable* callable = global_context_.GetCurrentCallable();
  if (callable->IsMacro() && callable->HasReturnValue()) {
    MarkVariableModified(context, kReturnValueVariable);
  }
  return defaultResult();
}

antlrcpp::Any DeclarationVisitor::visitForOfLoop(
    CodeStubAssemblerParser::ForOfLoopContext* context) {
  // Scope for for iteration variable
  Scope::Activator s(global_context_, context);
  context->variableDeclaration()->accept(this);
  context->expression()->accept(this);
  context->forOfRange()->accept(this);
  PushControlSplit();
  context->statementBlock()->accept(this);
  auto changed_vars = PopControlSplit();
  global_context_.AddControlSplitChangedVariables(context, changed_vars);
  return GetTypeOracle().GetVoidType();
}

antlrcpp::Any DeclarationVisitor::visitTryCatch(
    CodeStubAssemblerParser::TryCatchContext* context) {
  // Activate a new scope to declare catch handler labels, they should not be
  // visible outside the catch.
  {
    Scope::Activator s(global_context_, context);

    // Declare catch labels
    for (size_t i = 0; i < context->exceptionList().size(); ++i) {
      auto catchClause = context->exceptionList()[i];
      std::string exceptions = "";
      for (size_t j = 0; j < catchClause->IDENTIFIER().size(); ++j) {
        exceptions += catchClause->IDENTIFIER()[j]->getSymbol()->getText();
      }
      Label* shared_label = new Label(GetLabelFromException(exceptions));
      for (size_t j = 0; j < catchClause->IDENTIFIER().size(); ++j) {
        std::string exception =
            catchClause->IDENTIFIER()[j]->getSymbol()->getText();
        TopScope()->DeclareLabel(context, exception, shared_label);
        if (global_context_.verbose()) {
          std::cout << " declaring catch for exception " << exception
                    << std::endl;
        }
      }
    }

    context->statementBlock()[0]->accept(this);
  }

  // Visit each of the catch blocks.
  for (size_t i = 1; i < context->statementBlock().size(); ++i) {
    context->statementBlock()[i]->accept(this);
  }

  return defaultResult();
}

}  // namespace torque
}  // namespace internal
}  // namespace v8
