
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
  virtual antlrcpp::Any visitAssignmentOperator(
      CodeStubAssemblerParser::AssignmentOperatorContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitType(
      CodeStubAssemblerParser::TypeContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitTypeList(
      CodeStubAssemblerParser::TypeListContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitTypeOrVoid(
      CodeStubAssemblerParser::TypeOrVoidContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitNonVoidIgnore(
      CodeStubAssemblerParser::NonVoidIgnoreContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitParameter(
      CodeStubAssemblerParser::ParameterContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitParameterList(
      CodeStubAssemblerParser::ParameterListContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitExpression(
      CodeStubAssemblerParser::ExpressionContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitAssignmentExpression(
      CodeStubAssemblerParser::AssignmentExpressionContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitConditionalExpression(
      CodeStubAssemblerParser::ConditionalExpressionContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitLogicalORExpression(
      CodeStubAssemblerParser::LogicalORExpressionContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitLogicalANDExpression(
      CodeStubAssemblerParser::LogicalANDExpressionContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitBitwiseORExpression(
      CodeStubAssemblerParser::BitwiseORExpressionContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitBitwiseXORExpression(
      CodeStubAssemblerParser::BitwiseXORExpressionContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitBitwiseANDExpression(
      CodeStubAssemblerParser::BitwiseANDExpressionContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitEqualityExpression(
      CodeStubAssemblerParser::EqualityExpressionContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitRelationalExpression(
      CodeStubAssemblerParser::RelationalExpressionContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitShiftExpression(
      CodeStubAssemblerParser::ShiftExpressionContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitAdditiveExpression(
      CodeStubAssemblerParser::AdditiveExpressionContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitMultiplicativeExpression(
      CodeStubAssemblerParser::MultiplicativeExpressionContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitUnaryExpression(
      CodeStubAssemblerParser::UnaryExpressionContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitPrimaryExpression(
      CodeStubAssemblerParser::PrimaryExpressionContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitForInitialization(
      CodeStubAssemblerParser::ForInitializationContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitArgument(
      CodeStubAssemblerParser::ArgumentContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitArgumentList(
      CodeStubAssemblerParser::ArgumentListContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitFunctionCall(
      CodeStubAssemblerParser::FunctionCallContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitVariableDeclaration(
      CodeStubAssemblerParser::VariableDeclarationContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitFunctionCallStatement(
      CodeStubAssemblerParser::FunctionCallStatementContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitAssignment(
      CodeStubAssemblerParser::AssignmentContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitIfStatement(
      CodeStubAssemblerParser::IfStatementContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitForLoop(
      CodeStubAssemblerParser::ForLoopContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitReturnStatement(
      CodeStubAssemblerParser::ReturnStatementContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitStatement(
      CodeStubAssemblerParser::StatementContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitStatementList(
      CodeStubAssemblerParser::StatementListContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitStatementScope(
      CodeStubAssemblerParser::StatementScopeContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitStatementBlock(
      CodeStubAssemblerParser::StatementBlockContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitFunctionBody(
      CodeStubAssemblerParser::FunctionBodyContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitExternalBuiltin(
      CodeStubAssemblerParser::ExternalBuiltinContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitExternalFunction(
      CodeStubAssemblerParser::ExternalFunctionContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitBuiltinDeclaration(
      CodeStubAssemblerParser::BuiltinDeclarationContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitFunctionDeclaration(
      CodeStubAssemblerParser::FunctionDeclarationContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitVerbatimDeclaration(
      CodeStubAssemblerParser::VerbatimDeclarationContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitDeclaration(
      CodeStubAssemblerParser::DeclarationContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitModuleDeclaration(
      CodeStubAssemblerParser::ModuleDeclarationContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitFile(
      CodeStubAssemblerParser::FileContext* ctx) override {
    return visitChildren(ctx);
  }
};
