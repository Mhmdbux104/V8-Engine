// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/torque/file-visitor.h"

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
  Scope* scope = global_context_.GetParserRuleContextScope(context);
  Scope::Activator activator(scope);
  return context->statementList()->accept(this);
}

void FileVisitor::visitSourceFile(SourceFileContext* context) {
  global_context_.SetSourceFileContext(context);
  visitFile(context->file);
}

}  // namespace torque
}  // namespace internal
}  // namespace v8
