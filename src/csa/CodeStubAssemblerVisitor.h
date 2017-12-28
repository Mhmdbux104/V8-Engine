
// Generated from CodeStubAssembler.g4 by ANTLR 4.7

#pragma once

#include "CodeStubAssemblerParser.h"
#include "antlr4-runtime.h"

/**
 * This class defines an abstract visitor for a parse tree
 * produced by CodeStubAssemblerParser.
 */
class CodeStubAssemblerVisitor : public antlr4::tree::AbstractParseTreeVisitor {
 public:
  /**
   * Visit parse trees produced by CodeStubAssemblerParser.
   */
  virtual antlrcpp::Any visitInit(
      CodeStubAssemblerParser::InitContext* context) = 0;

  virtual antlrcpp::Any visitValue(
      CodeStubAssemblerParser::ValueContext* context) = 0;

  virtual antlrcpp::Any visitType_or_void(
      CodeStubAssemblerParser::Type_or_voidContext* context) = 0;

  virtual antlrcpp::Any visitParameter(
      CodeStubAssemblerParser::ParameterContext* context) = 0;

  virtual antlrcpp::Any visitParameter_list(
      CodeStubAssemblerParser::Parameter_listContext* context) = 0;

  virtual antlrcpp::Any visitContext(
      CodeStubAssemblerParser::ContextContext* context) = 0;

  virtual antlrcpp::Any visitVariable(
      CodeStubAssemblerParser::VariableContext* context) = 0;

  virtual antlrcpp::Any visitExpression(
      CodeStubAssemblerParser::ExpressionContext* context) = 0;

  virtual antlrcpp::Any visitArgument(
      CodeStubAssemblerParser::ArgumentContext* context) = 0;

  virtual antlrcpp::Any visitArgument_list(
      CodeStubAssemblerParser::Argument_listContext* context) = 0;

  virtual antlrcpp::Any visitFunction_call(
      CodeStubAssemblerParser::Function_callContext* context) = 0;

  virtual antlrcpp::Any visitStatement(
      CodeStubAssemblerParser::StatementContext* context) = 0;

  virtual antlrcpp::Any visitFunction_body_elements(
      CodeStubAssemblerParser::Function_body_elementsContext* context) = 0;

  virtual antlrcpp::Any visitFunction_body(
      CodeStubAssemblerParser::Function_bodyContext* context) = 0;

  virtual antlrcpp::Any visitBuiltin_declaration(
      CodeStubAssemblerParser::Builtin_declarationContext* context) = 0;

  virtual antlrcpp::Any visitFunction_declaration(
      CodeStubAssemblerParser::Function_declarationContext* context) = 0;

  virtual antlrcpp::Any visitVerbatim_declaration(
      CodeStubAssemblerParser::Verbatim_declarationContext* context) = 0;

  virtual antlrcpp::Any visitDeclaration(
      CodeStubAssemblerParser::DeclarationContext* context) = 0;

  virtual antlrcpp::Any visitModule_declaration(
      CodeStubAssemblerParser::Module_declarationContext* context) = 0;

  virtual antlrcpp::Any visitFile(
      CodeStubAssemblerParser::FileContext* context) = 0;
};
