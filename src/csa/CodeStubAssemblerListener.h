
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

  virtual void enterValue(CodeStubAssemblerParser::ValueContext* ctx) = 0;
  virtual void exitValue(CodeStubAssemblerParser::ValueContext* ctx) = 0;

  virtual void enterType_or_void(
      CodeStubAssemblerParser::Type_or_voidContext* ctx) = 0;
  virtual void exitType_or_void(
      CodeStubAssemblerParser::Type_or_voidContext* ctx) = 0;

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

  virtual void enterVariable(CodeStubAssemblerParser::VariableContext* ctx) = 0;
  virtual void exitVariable(CodeStubAssemblerParser::VariableContext* ctx) = 0;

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

  virtual void enterStatement(
      CodeStubAssemblerParser::StatementContext* ctx) = 0;
  virtual void exitStatement(
      CodeStubAssemblerParser::StatementContext* ctx) = 0;

  virtual void enterFunction_body_elements(
      CodeStubAssemblerParser::Function_body_elementsContext* ctx) = 0;
  virtual void exitFunction_body_elements(
      CodeStubAssemblerParser::Function_body_elementsContext* ctx) = 0;

  virtual void enterFunction_body(
      CodeStubAssemblerParser::Function_bodyContext* ctx) = 0;
  virtual void exitFunction_body(
      CodeStubAssemblerParser::Function_bodyContext* ctx) = 0;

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
