
// Generated from CodeStubAssembler.g4 by ANTLR 4.7

#pragma once

#include "CodeStubAssemblerListener.h"
#include "antlr4-runtime.h"

/**
 * This class provides an empty implementation of CodeStubAssemblerListener,
 * which can be extended to create a listener which only needs to handle a
 * subset of the available methods.
 */
class CodeStubAssemblerBaseListener : public CodeStubAssemblerListener {
 public:
  virtual void enterInit(
      CodeStubAssemblerParser::InitContext* /*ctx*/) override {}
  virtual void exitInit(
      CodeStubAssemblerParser::InitContext* /*ctx*/) override {}

  virtual void enterType(
      CodeStubAssemblerParser::TypeContext* /*ctx*/) override {}
  virtual void exitType(
      CodeStubAssemblerParser::TypeContext* /*ctx*/) override {}

  virtual void enterType_list(
      CodeStubAssemblerParser::Type_listContext* /*ctx*/) override {}
  virtual void exitType_list(
      CodeStubAssemblerParser::Type_listContext* /*ctx*/) override {}

  virtual void enterType_or_void(
      CodeStubAssemblerParser::Type_or_voidContext* /*ctx*/) override {}
  virtual void exitType_or_void(
      CodeStubAssemblerParser::Type_or_voidContext* /*ctx*/) override {}

  virtual void enterNon_void_ignore(
      CodeStubAssemblerParser::Non_void_ignoreContext* /*ctx*/) override {}
  virtual void exitNon_void_ignore(
      CodeStubAssemblerParser::Non_void_ignoreContext* /*ctx*/) override {}

  virtual void enterParameter(
      CodeStubAssemblerParser::ParameterContext* /*ctx*/) override {}
  virtual void exitParameter(
      CodeStubAssemblerParser::ParameterContext* /*ctx*/) override {}

  virtual void enterParameter_list(
      CodeStubAssemblerParser::Parameter_listContext* /*ctx*/) override {}
  virtual void exitParameter_list(
      CodeStubAssemblerParser::Parameter_listContext* /*ctx*/) override {}

  virtual void enterContext(
      CodeStubAssemblerParser::ContextContext* /*ctx*/) override {}
  virtual void exitContext(
      CodeStubAssemblerParser::ContextContext* /*ctx*/) override {}

  virtual void enterValue(
      CodeStubAssemblerParser::ValueContext* /*ctx*/) override {}
  virtual void exitValue(
      CodeStubAssemblerParser::ValueContext* /*ctx*/) override {}

  virtual void enterExpression(
      CodeStubAssemblerParser::ExpressionContext* /*ctx*/) override {}
  virtual void exitExpression(
      CodeStubAssemblerParser::ExpressionContext* /*ctx*/) override {}

  virtual void enterArgument(
      CodeStubAssemblerParser::ArgumentContext* /*ctx*/) override {}
  virtual void exitArgument(
      CodeStubAssemblerParser::ArgumentContext* /*ctx*/) override {}

  virtual void enterArgument_list(
      CodeStubAssemblerParser::Argument_listContext* /*ctx*/) override {}
  virtual void exitArgument_list(
      CodeStubAssemblerParser::Argument_listContext* /*ctx*/) override {}

  virtual void enterFunction_call(
      CodeStubAssemblerParser::Function_callContext* /*ctx*/) override {}
  virtual void exitFunction_call(
      CodeStubAssemblerParser::Function_callContext* /*ctx*/) override {}

  virtual void enterVariable_declaration(
      CodeStubAssemblerParser::Variable_declarationContext* /*ctx*/) override {}
  virtual void exitVariable_declaration(
      CodeStubAssemblerParser::Variable_declarationContext* /*ctx*/) override {}

  virtual void enterIf_statement(
      CodeStubAssemblerParser::If_statementContext* /*ctx*/) override {}
  virtual void exitIf_statement(
      CodeStubAssemblerParser::If_statementContext* /*ctx*/) override {}

  virtual void enterFunction_call_statement(
      CodeStubAssemblerParser::Function_call_statementContext* /*ctx*/)
      override {}
  virtual void exitFunction_call_statement(
      CodeStubAssemblerParser::Function_call_statementContext* /*ctx*/)
      override {}

  virtual void enterAssignment(
      CodeStubAssemblerParser::AssignmentContext* /*ctx*/) override {}
  virtual void exitAssignment(
      CodeStubAssemblerParser::AssignmentContext* /*ctx*/) override {}

  virtual void enterStatement(
      CodeStubAssemblerParser::StatementContext* /*ctx*/) override {}
  virtual void exitStatement(
      CodeStubAssemblerParser::StatementContext* /*ctx*/) override {}

  virtual void enterStatement_list(
      CodeStubAssemblerParser::Statement_listContext* /*ctx*/) override {}
  virtual void exitStatement_list(
      CodeStubAssemblerParser::Statement_listContext* /*ctx*/) override {}

  virtual void enterStatement_scope(
      CodeStubAssemblerParser::Statement_scopeContext* /*ctx*/) override {}
  virtual void exitStatement_scope(
      CodeStubAssemblerParser::Statement_scopeContext* /*ctx*/) override {}

  virtual void enterFunction_body(
      CodeStubAssemblerParser::Function_bodyContext* /*ctx*/) override {}
  virtual void exitFunction_body(
      CodeStubAssemblerParser::Function_bodyContext* /*ctx*/) override {}

  virtual void enterExternal_builtin(
      CodeStubAssemblerParser::External_builtinContext* /*ctx*/) override {}
  virtual void exitExternal_builtin(
      CodeStubAssemblerParser::External_builtinContext* /*ctx*/) override {}

  virtual void enterExternal_function(
      CodeStubAssemblerParser::External_functionContext* /*ctx*/) override {}
  virtual void exitExternal_function(
      CodeStubAssemblerParser::External_functionContext* /*ctx*/) override {}

  virtual void enterBuiltin_declaration(
      CodeStubAssemblerParser::Builtin_declarationContext* /*ctx*/) override {}
  virtual void exitBuiltin_declaration(
      CodeStubAssemblerParser::Builtin_declarationContext* /*ctx*/) override {}

  virtual void enterFunction_declaration(
      CodeStubAssemblerParser::Function_declarationContext* /*ctx*/) override {}
  virtual void exitFunction_declaration(
      CodeStubAssemblerParser::Function_declarationContext* /*ctx*/) override {}

  virtual void enterVerbatim_declaration(
      CodeStubAssemblerParser::Verbatim_declarationContext* /*ctx*/) override {}
  virtual void exitVerbatim_declaration(
      CodeStubAssemblerParser::Verbatim_declarationContext* /*ctx*/) override {}

  virtual void enterDeclaration(
      CodeStubAssemblerParser::DeclarationContext* /*ctx*/) override {}
  virtual void exitDeclaration(
      CodeStubAssemblerParser::DeclarationContext* /*ctx*/) override {}

  virtual void enterModule_declaration(
      CodeStubAssemblerParser::Module_declarationContext* /*ctx*/) override {}
  virtual void exitModule_declaration(
      CodeStubAssemblerParser::Module_declarationContext* /*ctx*/) override {}

  virtual void enterFile(
      CodeStubAssemblerParser::FileContext* /*ctx*/) override {}
  virtual void exitFile(
      CodeStubAssemblerParser::FileContext* /*ctx*/) override {}

  virtual void enterEveryRule(antlr4::ParserRuleContext* /*ctx*/) override {}
  virtual void exitEveryRule(antlr4::ParserRuleContext* /*ctx*/) override {}
  virtual void visitTerminal(antlr4::tree::TerminalNode* /*node*/) override {}
  virtual void visitErrorNode(antlr4::tree::ErrorNode* /*node*/) override {}
};
