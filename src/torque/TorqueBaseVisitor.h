
// Generated from Torque.g4 by ANTLR 4.7

#pragma once

#include "TorqueVisitor.h"
#include "antlr4-runtime.h"

/**
 * This class provides an empty implementation of TorqueVisitor, which can be
 * extended to create a visitor which only needs to handle a subset of the
 * available methods.
 */
class TorqueBaseVisitor : public TorqueVisitor {
 public:
  virtual antlrcpp::Any visitType(TorqueParser::TypeContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitTypeList(
      TorqueParser::TypeListContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitOptionalType(
      TorqueParser::OptionalTypeContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitOptionalThrows(
      TorqueParser::OptionalThrowsContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitParameter(
      TorqueParser::ParameterContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitParameterList(
      TorqueParser::ParameterListContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitExpression(
      TorqueParser::ExpressionContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitConditionalExpression(
      TorqueParser::ConditionalExpressionContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitLogicalORExpression(
      TorqueParser::LogicalORExpressionContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitLogicalANDExpression(
      TorqueParser::LogicalANDExpressionContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitBitwiseExpression(
      TorqueParser::BitwiseExpressionContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitEqualityExpression(
      TorqueParser::EqualityExpressionContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitRelationalExpression(
      TorqueParser::RelationalExpressionContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitShiftExpression(
      TorqueParser::ShiftExpressionContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitAdditiveExpression(
      TorqueParser::AdditiveExpressionContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitMultiplicativeExpression(
      TorqueParser::MultiplicativeExpressionContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitUnaryExpression(
      TorqueParser::UnaryExpressionContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitLocationExpression(
      TorqueParser::LocationExpressionContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitIncrementDecrement(
      TorqueParser::IncrementDecrementContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitAssignment(
      TorqueParser::AssignmentContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitAssignmentExpression(
      TorqueParser::AssignmentExpressionContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitPrimaryExpression(
      TorqueParser::PrimaryExpressionContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitForInitialization(
      TorqueParser::ForInitializationContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitForLoop(
      TorqueParser::ForLoopContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitRangeSpecifier(
      TorqueParser::RangeSpecifierContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitForOfRange(
      TorqueParser::ForOfRangeContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitForOfLoop(
      TorqueParser::ForOfLoopContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitArgument(
      TorqueParser::ArgumentContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitArgumentList(
      TorqueParser::ArgumentListContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitHelperCall(
      TorqueParser::HelperCallContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitExceptionReference(
      TorqueParser::ExceptionReferenceContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitVariableDeclaration(
      TorqueParser::VariableDeclarationContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitVariableDeclarationWithInitialization(
      TorqueParser::VariableDeclarationWithInitializationContext* ctx)
      override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitHelperCallStatement(
      TorqueParser::HelperCallStatementContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitExpressionStatement(
      TorqueParser::ExpressionStatementContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitIfStatement(
      TorqueParser::IfStatementContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitWhileLoop(
      TorqueParser::WhileLoopContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitReturnStatement(
      TorqueParser::ReturnStatementContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitBreakStatement(
      TorqueParser::BreakStatementContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitContinueStatement(
      TorqueParser::ContinueStatementContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitThrowStatement(
      TorqueParser::ThrowStatementContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitExceptionList(
      TorqueParser::ExceptionListContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitTryCatch(
      TorqueParser::TryCatchContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitStatement(
      TorqueParser::StatementContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitStatementList(
      TorqueParser::StatementListContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitStatementScope(
      TorqueParser::StatementScopeContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitStatementBlock(
      TorqueParser::StatementBlockContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitHelperBody(
      TorqueParser::HelperBodyContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitGeneratesDeclaration(
      TorqueParser::GeneratesDeclarationContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitExtendsDeclaration(
      TorqueParser::ExtendsDeclarationContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitTypeDeclaration(
      TorqueParser::TypeDeclarationContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitExternalBuiltin(
      TorqueParser::ExternalBuiltinContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitExternalMacro(
      TorqueParser::ExternalMacroContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitExternalRuntime(
      TorqueParser::ExternalRuntimeContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitBuiltinDeclaration(
      TorqueParser::BuiltinDeclarationContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitMacroDeclaration(
      TorqueParser::MacroDeclarationContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitConstDeclaration(
      TorqueParser::ConstDeclarationContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitDeclaration(
      TorqueParser::DeclarationContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitModuleDeclaration(
      TorqueParser::ModuleDeclarationContext* ctx) override {
    return visitChildren(ctx);
  }

  virtual antlrcpp::Any visitFile(TorqueParser::FileContext* ctx) override {
    return visitChildren(ctx);
  }
};
