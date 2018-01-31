// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/torque/file-visitor.h"

#include "src/torque/declarable.h"

namespace v8 {
namespace internal {
namespace torque {

antlrcpp::Any FileVisitor::visitModuleDeclaration(
    CodeStubAssemblerParser::ModuleDeclarationContext* context) {
  std::string module_name = context->IDENTIFIER()->getSymbol()->getText();
  Module* saved_module = module_;
  module_ = global_context_.GetModule(module_name);
  Scope::Activator activator(module_->scope());
  auto result = visitChildren(context);
  module_ = saved_module;
  return result;
}

antlrcpp::Any FileVisitor::visitType(
    CodeStubAssemblerParser::TypeContext* context) {
  assert(antlrcpp::is<antlr4::tree::TerminalNode*>(context->children[0]));
  antlr4::tree::TerminalNode* tnode =
      dynamic_cast<antlr4::tree::TerminalNode*>(context->children[0]);
  antlr4::Token* symbol = tnode->getSymbol();
  return GetTypeOracle().GetType(symbol->getText());
}

antlrcpp::Any FileVisitor::visitStatementScope(
    CodeStubAssemblerParser::StatementScopeContext* context) {
  Scope::Activator s(global_context_, context);
  return context->statementList()->accept(this);
}

void FileVisitor::visitSourceFile(SourceFileContext* context) {
  global_context_.SetSourceFileContext(context);
  visitFile(context->file);
}

antlrcpp::Any FileVisitor::visitMacroDeclaration(
    CodeStubAssemblerParser::MacroDeclarationContext* context) {
  return AcceptFullSignature(context->parameterList(), nullptr,
                             context->optionalType(),
                             context->optionalThrows());
}

FullSignature FileVisitor::AcceptFullSignature(
    CodeStubAssemblerParser::ParameterListContext* parameters,
    CodeStubAssemblerParser::TypeListContext* types,
    CodeStubAssemblerParser::OptionalTypeContext* optional_return,
    CodeStubAssemblerParser::OptionalThrowsContext* exceptions) {
  assert((parameters == nullptr) != (types == nullptr));
  auto return_type = (optional_return->type() == nullptr)
                         ? GetTypeOracle().GetVoidType()
                         : optional_return->accept(this).as<Type>();
  ParameterList parameter_list =
      (parameters != nullptr)
          ? parameters->accept(this).as<ParameterList>()
          : ParameterList(types->accept(this).as<TypeVector>());
  NameVector exceptions_vector;
  std::vector<Label*> exception_labels;
  if (exceptions != nullptr) {
    for (auto terminal : exceptions->IDENTIFIER()) {
      std::string exception_string = terminal->getSymbol()->getText();
      exceptions_vector.push_back(exception_string);
      exception_labels.push_back(
          new Label(GetLabelFromException(exception_string)));
    }
  }
  return FullSignature(
      {{{return_type, parameter_list.types()}, parameter_list.names_},
       exceptions_vector,
       exception_labels});
}

}  // namespace torque
}  // namespace internal
}  // namespace v8
