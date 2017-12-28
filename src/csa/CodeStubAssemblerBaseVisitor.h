
// Generated from CodeStubAssembler.g4 by ANTLR 4.7

#pragma once

#include "CodeStubAssemblerVisitor.h"
#include "antlr4-runtime.h"

/**
 * This class provides an empty implementation of CodeStubAssemblerVisitor,
 * which can be extended to create a visitor which only needs to handle a subset
 * of the available methods.
 */
class CodeStubAssemblerBaseVisitor : public CodeStubAssemblerVisitor {
 public:
  virtual antlrcpp::Any visitInit(
      CodeStubAssemblerParser::InitContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitValue(
      CodeStubAssemblerParser::ValueContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitType_or_void(
      CodeStubAssemblerParser::Type_or_voidContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitParameter(
      CodeStubAssemblerParser::ParameterContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitParameter_list(
      CodeStubAssemblerParser::Parameter_listContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitContext(
      CodeStubAssemblerParser::ContextContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitVariable(
      CodeStubAssemblerParser::VariableContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitExpression(
      CodeStubAssemblerParser::ExpressionContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitArgument(
      CodeStubAssemblerParser::ArgumentContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitArgument_list(
      CodeStubAssemblerParser::Argument_listContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitFunction_call(
      CodeStubAssemblerParser::Function_callContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitStatement(
      CodeStubAssemblerParser::StatementContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitFunction_body_elements(
      CodeStubAssemblerParser::Function_body_elementsContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitFunction_body(
      CodeStubAssemblerParser::Function_bodyContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitBuiltin_declaration(
      CodeStubAssemblerParser::Builtin_declarationContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitFunction_declaration(
      CodeStubAssemblerParser::Function_declarationContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitVerbatim_declaration(
      CodeStubAssemblerParser::Verbatim_declarationContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitDeclaration(
      CodeStubAssemblerParser::DeclarationContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitModule_declaration(
      CodeStubAssemblerParser::Module_declarationContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitFile(
      CodeStubAssemblerParser::FileContext* ctx) override {
    return visitChildren(ctx);
  }
};
