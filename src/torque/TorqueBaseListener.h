
// Generated from Torque.g4 by ANTLR 4.7

#pragma once

#include "TorqueListener.h"
#include "antlr4-runtime.h"

/**
 * This class provides an empty implementation of TorqueListener,
 * which can be extended to create a listener which only needs to handle a
 * subset of the available methods.
 */
class TorqueBaseListener : public TorqueListener {
 public:
  virtual void enterType(TorqueParser::TypeContext* /*ctx*/) override {}
  virtual void exitType(TorqueParser::TypeContext* /*ctx*/) override {}

  virtual void enterTypeList(TorqueParser::TypeListContext* /*ctx*/) override {}
  virtual void exitTypeList(TorqueParser::TypeListContext* /*ctx*/) override {}

  virtual void enterOptionalType(
      TorqueParser::OptionalTypeContext* /*ctx*/) override {}
  virtual void exitOptionalType(
      TorqueParser::OptionalTypeContext* /*ctx*/) override {}

  virtual void enterOptionalThrows(
      TorqueParser::OptionalThrowsContext* /*ctx*/) override {}
  virtual void exitOptionalThrows(
      TorqueParser::OptionalThrowsContext* /*ctx*/) override {}

  virtual void enterParameter(
      TorqueParser::ParameterContext* /*ctx*/) override {}
  virtual void exitParameter(TorqueParser::ParameterContext* /*ctx*/) override {
  }

  virtual void enterParameterList(
      TorqueParser::ParameterListContext* /*ctx*/) override {}
  virtual void exitParameterList(
      TorqueParser::ParameterListContext* /*ctx*/) override {}

  virtual void enterExpression(
      TorqueParser::ExpressionContext* /*ctx*/) override {}
  virtual void exitExpression(
      TorqueParser::ExpressionContext* /*ctx*/) override {}

  virtual void enterConditionalExpression(
      TorqueParser::ConditionalExpressionContext* /*ctx*/) override {}
  virtual void exitConditionalExpression(
      TorqueParser::ConditionalExpressionContext* /*ctx*/) override {}

  virtual void enterLogicalORExpression(
      TorqueParser::LogicalORExpressionContext* /*ctx*/) override {}
  virtual void exitLogicalORExpression(
      TorqueParser::LogicalORExpressionContext* /*ctx*/) override {}

  virtual void enterLogicalANDExpression(
      TorqueParser::LogicalANDExpressionContext* /*ctx*/) override {}
  virtual void exitLogicalANDExpression(
      TorqueParser::LogicalANDExpressionContext* /*ctx*/) override {}

  virtual void enterBitwiseExpression(
      TorqueParser::BitwiseExpressionContext* /*ctx*/) override {}
  virtual void exitBitwiseExpression(
      TorqueParser::BitwiseExpressionContext* /*ctx*/) override {}

  virtual void enterEqualityExpression(
      TorqueParser::EqualityExpressionContext* /*ctx*/) override {}
  virtual void exitEqualityExpression(
      TorqueParser::EqualityExpressionContext* /*ctx*/) override {}

  virtual void enterRelationalExpression(
      TorqueParser::RelationalExpressionContext* /*ctx*/) override {}
  virtual void exitRelationalExpression(
      TorqueParser::RelationalExpressionContext* /*ctx*/) override {}

  virtual void enterShiftExpression(
      TorqueParser::ShiftExpressionContext* /*ctx*/) override {}
  virtual void exitShiftExpression(
      TorqueParser::ShiftExpressionContext* /*ctx*/) override {}

  virtual void enterAdditiveExpression(
      TorqueParser::AdditiveExpressionContext* /*ctx*/) override {}
  virtual void exitAdditiveExpression(
      TorqueParser::AdditiveExpressionContext* /*ctx*/) override {}

  virtual void enterMultiplicativeExpression(
      TorqueParser::MultiplicativeExpressionContext* /*ctx*/) override {}
  virtual void exitMultiplicativeExpression(
      TorqueParser::MultiplicativeExpressionContext* /*ctx*/) override {}

  virtual void enterUnaryExpression(
      TorqueParser::UnaryExpressionContext* /*ctx*/) override {}
  virtual void exitUnaryExpression(
      TorqueParser::UnaryExpressionContext* /*ctx*/) override {}

  virtual void enterLocationExpression(
      TorqueParser::LocationExpressionContext* /*ctx*/) override {}
  virtual void exitLocationExpression(
      TorqueParser::LocationExpressionContext* /*ctx*/) override {}

  virtual void enterIncrementDecrement(
      TorqueParser::IncrementDecrementContext* /*ctx*/) override {}
  virtual void exitIncrementDecrement(
      TorqueParser::IncrementDecrementContext* /*ctx*/) override {}

  virtual void enterAssignment(
      TorqueParser::AssignmentContext* /*ctx*/) override {}
  virtual void exitAssignment(
      TorqueParser::AssignmentContext* /*ctx*/) override {}

  virtual void enterAssignmentExpression(
      TorqueParser::AssignmentExpressionContext* /*ctx*/) override {}
  virtual void exitAssignmentExpression(
      TorqueParser::AssignmentExpressionContext* /*ctx*/) override {}

  virtual void enterPrimaryExpression(
      TorqueParser::PrimaryExpressionContext* /*ctx*/) override {}
  virtual void exitPrimaryExpression(
      TorqueParser::PrimaryExpressionContext* /*ctx*/) override {}

  virtual void enterForInitialization(
      TorqueParser::ForInitializationContext* /*ctx*/) override {}
  virtual void exitForInitialization(
      TorqueParser::ForInitializationContext* /*ctx*/) override {}

  virtual void enterForLoop(TorqueParser::ForLoopContext* /*ctx*/) override {}
  virtual void exitForLoop(TorqueParser::ForLoopContext* /*ctx*/) override {}

  virtual void enterRangeSpecifier(
      TorqueParser::RangeSpecifierContext* /*ctx*/) override {}
  virtual void exitRangeSpecifier(
      TorqueParser::RangeSpecifierContext* /*ctx*/) override {}

  virtual void enterForOfRange(
      TorqueParser::ForOfRangeContext* /*ctx*/) override {}
  virtual void exitForOfRange(
      TorqueParser::ForOfRangeContext* /*ctx*/) override {}

  virtual void enterForOfLoop(
      TorqueParser::ForOfLoopContext* /*ctx*/) override {}
  virtual void exitForOfLoop(TorqueParser::ForOfLoopContext* /*ctx*/) override {
  }

  virtual void enterArgument(TorqueParser::ArgumentContext* /*ctx*/) override {}
  virtual void exitArgument(TorqueParser::ArgumentContext* /*ctx*/) override {}

  virtual void enterArgumentList(
      TorqueParser::ArgumentListContext* /*ctx*/) override {}
  virtual void exitArgumentList(
      TorqueParser::ArgumentListContext* /*ctx*/) override {}

  virtual void enterHelperCall(
      TorqueParser::HelperCallContext* /*ctx*/) override {}
  virtual void exitHelperCall(
      TorqueParser::HelperCallContext* /*ctx*/) override {}

  virtual void enterExceptionReference(
      TorqueParser::ExceptionReferenceContext* /*ctx*/) override {}
  virtual void exitExceptionReference(
      TorqueParser::ExceptionReferenceContext* /*ctx*/) override {}

  virtual void enterVariableDeclaration(
      TorqueParser::VariableDeclarationContext* /*ctx*/) override {}
  virtual void exitVariableDeclaration(
      TorqueParser::VariableDeclarationContext* /*ctx*/) override {}

  virtual void enterVariableDeclarationWithInitialization(
      TorqueParser::VariableDeclarationWithInitializationContext* /*ctx*/)
      override {}
  virtual void exitVariableDeclarationWithInitialization(
      TorqueParser::VariableDeclarationWithInitializationContext* /*ctx*/)
      override {}

  virtual void enterHelperCallStatement(
      TorqueParser::HelperCallStatementContext* /*ctx*/) override {}
  virtual void exitHelperCallStatement(
      TorqueParser::HelperCallStatementContext* /*ctx*/) override {}

  virtual void enterExpressionStatement(
      TorqueParser::ExpressionStatementContext* /*ctx*/) override {}
  virtual void exitExpressionStatement(
      TorqueParser::ExpressionStatementContext* /*ctx*/) override {}

  virtual void enterIfStatement(
      TorqueParser::IfStatementContext* /*ctx*/) override {}
  virtual void exitIfStatement(
      TorqueParser::IfStatementContext* /*ctx*/) override {}

  virtual void enterWhileLoop(
      TorqueParser::WhileLoopContext* /*ctx*/) override {}
  virtual void exitWhileLoop(TorqueParser::WhileLoopContext* /*ctx*/) override {
  }

  virtual void enterReturnStatement(
      TorqueParser::ReturnStatementContext* /*ctx*/) override {}
  virtual void exitReturnStatement(
      TorqueParser::ReturnStatementContext* /*ctx*/) override {}

  virtual void enterBreakStatement(
      TorqueParser::BreakStatementContext* /*ctx*/) override {}
  virtual void exitBreakStatement(
      TorqueParser::BreakStatementContext* /*ctx*/) override {}

  virtual void enterContinueStatement(
      TorqueParser::ContinueStatementContext* /*ctx*/) override {}
  virtual void exitContinueStatement(
      TorqueParser::ContinueStatementContext* /*ctx*/) override {}

  virtual void enterThrowStatement(
      TorqueParser::ThrowStatementContext* /*ctx*/) override {}
  virtual void exitThrowStatement(
      TorqueParser::ThrowStatementContext* /*ctx*/) override {}

  virtual void enterExceptionList(
      TorqueParser::ExceptionListContext* /*ctx*/) override {}
  virtual void exitExceptionList(
      TorqueParser::ExceptionListContext* /*ctx*/) override {}

  virtual void enterTryCatch(TorqueParser::TryCatchContext* /*ctx*/) override {}
  virtual void exitTryCatch(TorqueParser::TryCatchContext* /*ctx*/) override {}

  virtual void enterStatement(
      TorqueParser::StatementContext* /*ctx*/) override {}
  virtual void exitStatement(TorqueParser::StatementContext* /*ctx*/) override {
  }

  virtual void enterStatementList(
      TorqueParser::StatementListContext* /*ctx*/) override {}
  virtual void exitStatementList(
      TorqueParser::StatementListContext* /*ctx*/) override {}

  virtual void enterStatementScope(
      TorqueParser::StatementScopeContext* /*ctx*/) override {}
  virtual void exitStatementScope(
      TorqueParser::StatementScopeContext* /*ctx*/) override {}

  virtual void enterStatementBlock(
      TorqueParser::StatementBlockContext* /*ctx*/) override {}
  virtual void exitStatementBlock(
      TorqueParser::StatementBlockContext* /*ctx*/) override {}

  virtual void enterHelperBody(
      TorqueParser::HelperBodyContext* /*ctx*/) override {}
  virtual void exitHelperBody(
      TorqueParser::HelperBodyContext* /*ctx*/) override {}

  virtual void enterGeneratesDeclaration(
      TorqueParser::GeneratesDeclarationContext* /*ctx*/) override {}
  virtual void exitGeneratesDeclaration(
      TorqueParser::GeneratesDeclarationContext* /*ctx*/) override {}

  virtual void enterExtendsDeclaration(
      TorqueParser::ExtendsDeclarationContext* /*ctx*/) override {}
  virtual void exitExtendsDeclaration(
      TorqueParser::ExtendsDeclarationContext* /*ctx*/) override {}

  virtual void enterTypeDeclaration(
      TorqueParser::TypeDeclarationContext* /*ctx*/) override {}
  virtual void exitTypeDeclaration(
      TorqueParser::TypeDeclarationContext* /*ctx*/) override {}

  virtual void enterExternalBuiltin(
      TorqueParser::ExternalBuiltinContext* /*ctx*/) override {}
  virtual void exitExternalBuiltin(
      TorqueParser::ExternalBuiltinContext* /*ctx*/) override {}

  virtual void enterExternalMacro(
      TorqueParser::ExternalMacroContext* /*ctx*/) override {}
  virtual void exitExternalMacro(
      TorqueParser::ExternalMacroContext* /*ctx*/) override {}

  virtual void enterExternalRuntime(
      TorqueParser::ExternalRuntimeContext* /*ctx*/) override {}
  virtual void exitExternalRuntime(
      TorqueParser::ExternalRuntimeContext* /*ctx*/) override {}

  virtual void enterBuiltinDeclaration(
      TorqueParser::BuiltinDeclarationContext* /*ctx*/) override {}
  virtual void exitBuiltinDeclaration(
      TorqueParser::BuiltinDeclarationContext* /*ctx*/) override {}

  virtual void enterMacroDeclaration(
      TorqueParser::MacroDeclarationContext* /*ctx*/) override {}
  virtual void exitMacroDeclaration(
      TorqueParser::MacroDeclarationContext* /*ctx*/) override {}

  virtual void enterConstDeclaration(
      TorqueParser::ConstDeclarationContext* /*ctx*/) override {}
  virtual void exitConstDeclaration(
      TorqueParser::ConstDeclarationContext* /*ctx*/) override {}

  virtual void enterDeclaration(
      TorqueParser::DeclarationContext* /*ctx*/) override {}
  virtual void exitDeclaration(
      TorqueParser::DeclarationContext* /*ctx*/) override {}

  virtual void enterModuleDeclaration(
      TorqueParser::ModuleDeclarationContext* /*ctx*/) override {}
  virtual void exitModuleDeclaration(
      TorqueParser::ModuleDeclarationContext* /*ctx*/) override {}

  virtual void enterFile(TorqueParser::FileContext* /*ctx*/) override {}
  virtual void exitFile(TorqueParser::FileContext* /*ctx*/) override {}

  virtual void enterEveryRule(antlr4::ParserRuleContext* /*ctx*/) override {}
  virtual void exitEveryRule(antlr4::ParserRuleContext* /*ctx*/) override {}
  virtual void visitTerminal(antlr4::tree::TerminalNode* /*node*/) override {}
  virtual void visitErrorNode(antlr4::tree::ErrorNode* /*node*/) override {}
};
