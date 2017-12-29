
// Generated from CodeStubAssembler.g4 by ANTLR 4.7

#pragma once

#include "CodeStubAssemblerParser.h"
#include "antlr4-runtime.h"

/**
 * This interface defines an abstract listener for a parse tree produced by
 * CodeStubAssemblerParser.
 */
class CodeStubAssemblerListener : public antlr4::tree::ParseTreeListener {
 public:
  virtual void enterInit(CodeStubAssemblerParser::InitContext* ctx) = 0;
  virtual void exitInit(CodeStubAssemblerParser::InitContext* ctx) = 0;

  virtual void enterType(CodeStubAssemblerParser::TypeContext* ctx) = 0;
  virtual void exitType(CodeStubAssemblerParser::TypeContext* ctx) = 0;

  virtual void enterType_list(
      CodeStubAssemblerParser::Type_listContext* ctx) = 0;
  virtual void exitType_list(
      CodeStubAssemblerParser::Type_listContext* ctx) = 0;

  virtual void enterType_or_void(
      CodeStubAssemblerParser::Type_or_voidContext* ctx) = 0;
  virtual void exitType_or_void(
      CodeStubAssemblerParser::Type_or_voidContext* ctx) = 0;

  virtual void enterNon_void_ignore(
      CodeStubAssemblerParser::Non_void_ignoreContext* ctx) = 0;
  virtual void exitNon_void_ignore(
      CodeStubAssemblerParser::Non_void_ignoreContext* ctx) = 0;

  virtual void enterParameter(
      CodeStubAssemblerParser::ParameterContext* ctx) = 0;
  virtual void exitParameter(
      CodeStubAssemblerParser::ParameterContext* ctx) = 0;

  virtual void enterParameter_list(
      CodeStubAssemblerParser::Parameter_listContext* ctx) = 0;
  virtual void exitParameter_list(
      CodeStubAssemblerParser::Parameter_listContext* ctx) = 0;

  virtual void enterContext(CodeStubAssemblerParser::ContextContext* ctx) = 0;
  virtual void exitContext(CodeStubAssemblerParser::ContextContext* ctx) = 0;

  virtual void enterValue(CodeStubAssemblerParser::ValueContext* ctx) = 0;
  virtual void exitValue(CodeStubAssemblerParser::ValueContext* ctx) = 0;

  virtual void enterExpression(
      CodeStubAssemblerParser::ExpressionContext* ctx) = 0;
  virtual void exitExpression(
      CodeStubAssemblerParser::ExpressionContext* ctx) = 0;

  virtual void enterArgument(CodeStubAssemblerParser::ArgumentContext* ctx) = 0;
  virtual void exitArgument(CodeStubAssemblerParser::ArgumentContext* ctx) = 0;

  virtual void enterArgument_list(
      CodeStubAssemblerParser::Argument_listContext* ctx) = 0;
  virtual void exitArgument_list(
      CodeStubAssemblerParser::Argument_listContext* ctx) = 0;

  virtual void enterFunction_call(
      CodeStubAssemblerParser::Function_callContext* ctx) = 0;
  virtual void exitFunction_call(
      CodeStubAssemblerParser::Function_callContext* ctx) = 0;

  virtual void enterVariable_declaration(
      CodeStubAssemblerParser::Variable_declarationContext* ctx) = 0;
  virtual void exitVariable_declaration(
      CodeStubAssemblerParser::Variable_declarationContext* ctx) = 0;

  virtual void enterIf_statement(
      CodeStubAssemblerParser::If_statementContext* ctx) = 0;
  virtual void exitIf_statement(
      CodeStubAssemblerParser::If_statementContext* ctx) = 0;

  virtual void enterFunction_call_statement(
      CodeStubAssemblerParser::Function_call_statementContext* ctx) = 0;
  virtual void exitFunction_call_statement(
      CodeStubAssemblerParser::Function_call_statementContext* ctx) = 0;

  virtual void enterAssignment(
      CodeStubAssemblerParser::AssignmentContext* ctx) = 0;
  virtual void exitAssignment(
      CodeStubAssemblerParser::AssignmentContext* ctx) = 0;

  virtual void enterStatement(
      CodeStubAssemblerParser::StatementContext* ctx) = 0;
  virtual void exitStatement(
      CodeStubAssemblerParser::StatementContext* ctx) = 0;

  virtual void enterStatement_list(
      CodeStubAssemblerParser::Statement_listContext* ctx) = 0;
  virtual void exitStatement_list(
      CodeStubAssemblerParser::Statement_listContext* ctx) = 0;

  virtual void enterStatement_scope(
      CodeStubAssemblerParser::Statement_scopeContext* ctx) = 0;
  virtual void exitStatement_scope(
      CodeStubAssemblerParser::Statement_scopeContext* ctx) = 0;

  virtual void enterFunction_body(
      CodeStubAssemblerParser::Function_bodyContext* ctx) = 0;
  virtual void exitFunction_body(
      CodeStubAssemblerParser::Function_bodyContext* ctx) = 0;

  virtual void enterExternal_builtin(
      CodeStubAssemblerParser::External_builtinContext* ctx) = 0;
  virtual void exitExternal_builtin(
      CodeStubAssemblerParser::External_builtinContext* ctx) = 0;

  virtual void enterExternal_function(
      CodeStubAssemblerParser::External_functionContext* ctx) = 0;
  virtual void exitExternal_function(
      CodeStubAssemblerParser::External_functionContext* ctx) = 0;

  virtual void enterBuiltin_declaration(
      CodeStubAssemblerParser::Builtin_declarationContext* ctx) = 0;
  virtual void exitBuiltin_declaration(
      CodeStubAssemblerParser::Builtin_declarationContext* ctx) = 0;

  virtual void enterFunction_declaration(
      CodeStubAssemblerParser::Function_declarationContext* ctx) = 0;
  virtual void exitFunction_declaration(
      CodeStubAssemblerParser::Function_declarationContext* ctx) = 0;

  virtual void enterVerbatim_declaration(
      CodeStubAssemblerParser::Verbatim_declarationContext* ctx) = 0;
  virtual void exitVerbatim_declaration(
      CodeStubAssemblerParser::Verbatim_declarationContext* ctx) = 0;

  virtual void enterDeclaration(
      CodeStubAssemblerParser::DeclarationContext* ctx) = 0;
  virtual void exitDeclaration(
      CodeStubAssemblerParser::DeclarationContext* ctx) = 0;

  virtual void enterModule_declaration(
      CodeStubAssemblerParser::Module_declarationContext* ctx) = 0;
  virtual void exitModule_declaration(
      CodeStubAssemblerParser::Module_declarationContext* ctx) = 0;

  virtual void enterFile(CodeStubAssemblerParser::FileContext* ctx) = 0;
  virtual void exitFile(CodeStubAssemblerParser::FileContext* ctx) = 0;
};
