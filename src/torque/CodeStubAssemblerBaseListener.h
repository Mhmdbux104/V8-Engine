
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
  virtual void enterAssignmentOperator(
      CodeStubAssemblerParser::AssignmentOperatorContext* /*ctx*/) override {}
  virtual void exitAssignmentOperator(
      CodeStubAssemblerParser::AssignmentOperatorContext* /*ctx*/) override {}

  virtual void enterType(
      CodeStubAssemblerParser::TypeContext* /*ctx*/) override {}
  virtual void exitType(
      CodeStubAssemblerParser::TypeContext* /*ctx*/) override {}

  virtual void enterTypeList(
      CodeStubAssemblerParser::TypeListContext* /*ctx*/) override {}
  virtual void exitTypeList(
      CodeStubAssemblerParser::TypeListContext* /*ctx*/) override {}

  virtual void enterOptionalType(
      CodeStubAssemblerParser::OptionalTypeContext* /*ctx*/) override {}
  virtual void exitOptionalType(
      CodeStubAssemblerParser::OptionalTypeContext* /*ctx*/) override {}

  virtual void enterOptionalThrows(
      CodeStubAssemblerParser::OptionalThrowsContext* /*ctx*/) override {}
  virtual void exitOptionalThrows(
      CodeStubAssemblerParser::OptionalThrowsContext* /*ctx*/) override {}

  virtual void enterParameter(
      CodeStubAssemblerParser::ParameterContext* /*ctx*/) override {}
  virtual void exitParameter(
      CodeStubAssemblerParser::ParameterContext* /*ctx*/) override {}

  virtual void enterParameterList(
      CodeStubAssemblerParser::ParameterListContext* /*ctx*/) override {}
  virtual void exitParameterList(
      CodeStubAssemblerParser::ParameterListContext* /*ctx*/) override {}

  virtual void enterExpression(
      CodeStubAssemblerParser::ExpressionContext* /*ctx*/) override {}
  virtual void exitExpression(
      CodeStubAssemblerParser::ExpressionContext* /*ctx*/) override {}

  virtual void enterAssignmentExpression(
      CodeStubAssemblerParser::AssignmentExpressionContext* /*ctx*/) override {}
  virtual void exitAssignmentExpression(
      CodeStubAssemblerParser::AssignmentExpressionContext* /*ctx*/) override {}

  virtual void enterConditionalExpression(
      CodeStubAssemblerParser::ConditionalExpressionContext* /*ctx*/) override {
  }
  virtual void exitConditionalExpression(
      CodeStubAssemblerParser::ConditionalExpressionContext* /*ctx*/) override {
  }

  virtual void enterLogicalORExpression(
      CodeStubAssemblerParser::LogicalORExpressionContext* /*ctx*/) override {}
  virtual void exitLogicalORExpression(
      CodeStubAssemblerParser::LogicalORExpressionContext* /*ctx*/) override {}

  virtual void enterLogicalANDExpression(
      CodeStubAssemblerParser::LogicalANDExpressionContext* /*ctx*/) override {}
  virtual void exitLogicalANDExpression(
      CodeStubAssemblerParser::LogicalANDExpressionContext* /*ctx*/) override {}

  virtual void enterBitwiseORExpression(
      CodeStubAssemblerParser::BitwiseORExpressionContext* /*ctx*/) override {}
  virtual void exitBitwiseORExpression(
      CodeStubAssemblerParser::BitwiseORExpressionContext* /*ctx*/) override {}

  virtual void enterBitwiseXORExpression(
      CodeStubAssemblerParser::BitwiseXORExpressionContext* /*ctx*/) override {}
  virtual void exitBitwiseXORExpression(
      CodeStubAssemblerParser::BitwiseXORExpressionContext* /*ctx*/) override {}

  virtual void enterBitwiseANDExpression(
      CodeStubAssemblerParser::BitwiseANDExpressionContext* /*ctx*/) override {}
  virtual void exitBitwiseANDExpression(
      CodeStubAssemblerParser::BitwiseANDExpressionContext* /*ctx*/) override {}

  virtual void enterEqualityExpression(
      CodeStubAssemblerParser::EqualityExpressionContext* /*ctx*/) override {}
  virtual void exitEqualityExpression(
      CodeStubAssemblerParser::EqualityExpressionContext* /*ctx*/) override {}

  virtual void enterRelationalExpression(
      CodeStubAssemblerParser::RelationalExpressionContext* /*ctx*/) override {}
  virtual void exitRelationalExpression(
      CodeStubAssemblerParser::RelationalExpressionContext* /*ctx*/) override {}

  virtual void enterShiftExpression(
      CodeStubAssemblerParser::ShiftExpressionContext* /*ctx*/) override {}
  virtual void exitShiftExpression(
      CodeStubAssemblerParser::ShiftExpressionContext* /*ctx*/) override {}

  virtual void enterAdditiveExpression(
      CodeStubAssemblerParser::AdditiveExpressionContext* /*ctx*/) override {}
  virtual void exitAdditiveExpression(
      CodeStubAssemblerParser::AdditiveExpressionContext* /*ctx*/) override {}

  virtual void enterMultiplicativeExpression(
      CodeStubAssemblerParser::MultiplicativeExpressionContext* /*ctx*/)
      override {}
  virtual void exitMultiplicativeExpression(
      CodeStubAssemblerParser::MultiplicativeExpressionContext* /*ctx*/)
      override {}

  virtual void enterUnaryExpression(
      CodeStubAssemblerParser::UnaryExpressionContext* /*ctx*/) override {}
  virtual void exitUnaryExpression(
      CodeStubAssemblerParser::UnaryExpressionContext* /*ctx*/) override {}

  virtual void enterArrayAccess(
      CodeStubAssemblerParser::ArrayAccessContext* /*ctx*/) override {}
  virtual void exitArrayAccess(
      CodeStubAssemblerParser::ArrayAccessContext* /*ctx*/) override {}

  virtual void enterFieldAccess(
      CodeStubAssemblerParser::FieldAccessContext* /*ctx*/) override {}
  virtual void exitFieldAccess(
      CodeStubAssemblerParser::FieldAccessContext* /*ctx*/) override {}

  virtual void enterPrimaryExpression(
      CodeStubAssemblerParser::PrimaryExpressionContext* /*ctx*/) override {}
  virtual void exitPrimaryExpression(
      CodeStubAssemblerParser::PrimaryExpressionContext* /*ctx*/) override {}

  virtual void enterForInitialization(
      CodeStubAssemblerParser::ForInitializationContext* /*ctx*/) override {}
  virtual void exitForInitialization(
      CodeStubAssemblerParser::ForInitializationContext* /*ctx*/) override {}

  virtual void enterForLoop(
      CodeStubAssemblerParser::ForLoopContext* /*ctx*/) override {}
  virtual void exitForLoop(
      CodeStubAssemblerParser::ForLoopContext* /*ctx*/) override {}

  virtual void enterRangeSpecifier(
      CodeStubAssemblerParser::RangeSpecifierContext* /*ctx*/) override {}
  virtual void exitRangeSpecifier(
      CodeStubAssemblerParser::RangeSpecifierContext* /*ctx*/) override {}

  virtual void enterForOfRange(
      CodeStubAssemblerParser::ForOfRangeContext* /*ctx*/) override {}
  virtual void exitForOfRange(
      CodeStubAssemblerParser::ForOfRangeContext* /*ctx*/) override {}

  virtual void enterForOfLoop(
      CodeStubAssemblerParser::ForOfLoopContext* /*ctx*/) override {}
  virtual void exitForOfLoop(
      CodeStubAssemblerParser::ForOfLoopContext* /*ctx*/) override {}

  virtual void enterArgument(
      CodeStubAssemblerParser::ArgumentContext* /*ctx*/) override {}
  virtual void exitArgument(
      CodeStubAssemblerParser::ArgumentContext* /*ctx*/) override {}

  virtual void enterArgumentList(
      CodeStubAssemblerParser::ArgumentListContext* /*ctx*/) override {}
  virtual void exitArgumentList(
      CodeStubAssemblerParser::ArgumentListContext* /*ctx*/) override {}

  virtual void enterHelperCall(
      CodeStubAssemblerParser::HelperCallContext* /*ctx*/) override {}
  virtual void exitHelperCall(
      CodeStubAssemblerParser::HelperCallContext* /*ctx*/) override {}

  virtual void enterExceptionReference(
      CodeStubAssemblerParser::ExceptionReferenceContext* /*ctx*/) override {}
  virtual void exitExceptionReference(
      CodeStubAssemblerParser::ExceptionReferenceContext* /*ctx*/) override {}

  virtual void enterVariableDeclaration(
      CodeStubAssemblerParser::VariableDeclarationContext* /*ctx*/) override {}
  virtual void exitVariableDeclaration(
      CodeStubAssemblerParser::VariableDeclarationContext* /*ctx*/) override {}

  virtual void enterVariableDeclarationWithInitialization(
      CodeStubAssemblerParser::
          VariableDeclarationWithInitializationContext* /*ctx*/) override {}
  virtual void exitVariableDeclarationWithInitialization(
      CodeStubAssemblerParser::
          VariableDeclarationWithInitializationContext* /*ctx*/) override {}

  virtual void enterHelperCallStatement(
      CodeStubAssemblerParser::HelperCallStatementContext* /*ctx*/) override {}
  virtual void exitHelperCallStatement(
      CodeStubAssemblerParser::HelperCallStatementContext* /*ctx*/) override {}

  virtual void enterAssignment(
      CodeStubAssemblerParser::AssignmentContext* /*ctx*/) override {}
  virtual void exitAssignment(
      CodeStubAssemblerParser::AssignmentContext* /*ctx*/) override {}

  virtual void enterIfStatement(
      CodeStubAssemblerParser::IfStatementContext* /*ctx*/) override {}
  virtual void exitIfStatement(
      CodeStubAssemblerParser::IfStatementContext* /*ctx*/) override {}

  virtual void enterWhileLoop(
      CodeStubAssemblerParser::WhileLoopContext* /*ctx*/) override {}
  virtual void exitWhileLoop(
      CodeStubAssemblerParser::WhileLoopContext* /*ctx*/) override {}

  virtual void enterReturnStatement(
      CodeStubAssemblerParser::ReturnStatementContext* /*ctx*/) override {}
  virtual void exitReturnStatement(
      CodeStubAssemblerParser::ReturnStatementContext* /*ctx*/) override {}

  virtual void enterBreakStatement(
      CodeStubAssemblerParser::BreakStatementContext* /*ctx*/) override {}
  virtual void exitBreakStatement(
      CodeStubAssemblerParser::BreakStatementContext* /*ctx*/) override {}

  virtual void enterContinueStatement(
      CodeStubAssemblerParser::ContinueStatementContext* /*ctx*/) override {}
  virtual void exitContinueStatement(
      CodeStubAssemblerParser::ContinueStatementContext* /*ctx*/) override {}

  virtual void enterThrowStatement(
      CodeStubAssemblerParser::ThrowStatementContext* /*ctx*/) override {}
  virtual void exitThrowStatement(
      CodeStubAssemblerParser::ThrowStatementContext* /*ctx*/) override {}

  virtual void enterTryCatch(
      CodeStubAssemblerParser::TryCatchContext* /*ctx*/) override {}
  virtual void exitTryCatch(
      CodeStubAssemblerParser::TryCatchContext* /*ctx*/) override {}

  virtual void enterStatement(
      CodeStubAssemblerParser::StatementContext* /*ctx*/) override {}
  virtual void exitStatement(
      CodeStubAssemblerParser::StatementContext* /*ctx*/) override {}

  virtual void enterStatementList(
      CodeStubAssemblerParser::StatementListContext* /*ctx*/) override {}
  virtual void exitStatementList(
      CodeStubAssemblerParser::StatementListContext* /*ctx*/) override {}

  virtual void enterStatementScope(
      CodeStubAssemblerParser::StatementScopeContext* /*ctx*/) override {}
  virtual void exitStatementScope(
      CodeStubAssemblerParser::StatementScopeContext* /*ctx*/) override {}

  virtual void enterStatementBlock(
      CodeStubAssemblerParser::StatementBlockContext* /*ctx*/) override {}
  virtual void exitStatementBlock(
      CodeStubAssemblerParser::StatementBlockContext* /*ctx*/) override {}

  virtual void enterHelperBody(
      CodeStubAssemblerParser::HelperBodyContext* /*ctx*/) override {}
  virtual void exitHelperBody(
      CodeStubAssemblerParser::HelperBodyContext* /*ctx*/) override {}

  virtual void enterGeneratesDeclaration(
      CodeStubAssemblerParser::GeneratesDeclarationContext* /*ctx*/) override {}
  virtual void exitGeneratesDeclaration(
      CodeStubAssemblerParser::GeneratesDeclarationContext* /*ctx*/) override {}

  virtual void enterExtendsDeclaration(
      CodeStubAssemblerParser::ExtendsDeclarationContext* /*ctx*/) override {}
  virtual void exitExtendsDeclaration(
      CodeStubAssemblerParser::ExtendsDeclarationContext* /*ctx*/) override {}

  virtual void enterTypeDeclaration(
      CodeStubAssemblerParser::TypeDeclarationContext* /*ctx*/) override {}
  virtual void exitTypeDeclaration(
      CodeStubAssemblerParser::TypeDeclarationContext* /*ctx*/) override {}

  virtual void enterExternalBuiltin(
      CodeStubAssemblerParser::ExternalBuiltinContext* /*ctx*/) override {}
  virtual void exitExternalBuiltin(
      CodeStubAssemblerParser::ExternalBuiltinContext* /*ctx*/) override {}

  virtual void enterExternalMacro(
      CodeStubAssemblerParser::ExternalMacroContext* /*ctx*/) override {}
  virtual void exitExternalMacro(
      CodeStubAssemblerParser::ExternalMacroContext* /*ctx*/) override {}

  virtual void enterExternalRuntime(
      CodeStubAssemblerParser::ExternalRuntimeContext* /*ctx*/) override {}
  virtual void exitExternalRuntime(
      CodeStubAssemblerParser::ExternalRuntimeContext* /*ctx*/) override {}

  virtual void enterBuiltinDeclaration(
      CodeStubAssemblerParser::BuiltinDeclarationContext* /*ctx*/) override {}
  virtual void exitBuiltinDeclaration(
      CodeStubAssemblerParser::BuiltinDeclarationContext* /*ctx*/) override {}

  virtual void enterMacroDeclaration(
      CodeStubAssemblerParser::MacroDeclarationContext* /*ctx*/) override {}
  virtual void exitMacroDeclaration(
      CodeStubAssemblerParser::MacroDeclarationContext* /*ctx*/) override {}

  virtual void enterConstDeclaration(
      CodeStubAssemblerParser::ConstDeclarationContext* /*ctx*/) override {}
  virtual void exitConstDeclaration(
      CodeStubAssemblerParser::ConstDeclarationContext* /*ctx*/) override {}

  virtual void enterDeclaration(
      CodeStubAssemblerParser::DeclarationContext* /*ctx*/) override {}
  virtual void exitDeclaration(
      CodeStubAssemblerParser::DeclarationContext* /*ctx*/) override {}

  virtual void enterModuleDeclaration(
      CodeStubAssemblerParser::ModuleDeclarationContext* /*ctx*/) override {}
  virtual void exitModuleDeclaration(
      CodeStubAssemblerParser::ModuleDeclarationContext* /*ctx*/) override {}

  virtual void enterFile(
      CodeStubAssemblerParser::FileContext* /*ctx*/) override {}
  virtual void exitFile(
      CodeStubAssemblerParser::FileContext* /*ctx*/) override {}

  virtual void enterEveryRule(antlr4::ParserRuleContext* /*ctx*/) override {}
  virtual void exitEveryRule(antlr4::ParserRuleContext* /*ctx*/) override {}
  virtual void visitTerminal(antlr4::tree::TerminalNode* /*node*/) override {}
  virtual void visitErrorNode(antlr4::tree::ErrorNode* /*node*/) override {}
};
