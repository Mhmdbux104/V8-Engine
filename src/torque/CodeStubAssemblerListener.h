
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
  virtual void enterAssignmentOperator(
      CodeStubAssemblerParser::AssignmentOperatorContext* ctx) = 0;
  virtual void exitAssignmentOperator(
      CodeStubAssemblerParser::AssignmentOperatorContext* ctx) = 0;

  virtual void enterType(CodeStubAssemblerParser::TypeContext* ctx) = 0;
  virtual void exitType(CodeStubAssemblerParser::TypeContext* ctx) = 0;

  virtual void enterTypeList(CodeStubAssemblerParser::TypeListContext* ctx) = 0;
  virtual void exitTypeList(CodeStubAssemblerParser::TypeListContext* ctx) = 0;

  virtual void enterOptionalType(
      CodeStubAssemblerParser::OptionalTypeContext* ctx) = 0;
  virtual void exitOptionalType(
      CodeStubAssemblerParser::OptionalTypeContext* ctx) = 0;

  virtual void enterOptionalThrows(
      CodeStubAssemblerParser::OptionalThrowsContext* ctx) = 0;
  virtual void exitOptionalThrows(
      CodeStubAssemblerParser::OptionalThrowsContext* ctx) = 0;

  virtual void enterParameter(
      CodeStubAssemblerParser::ParameterContext* ctx) = 0;
  virtual void exitParameter(
      CodeStubAssemblerParser::ParameterContext* ctx) = 0;

  virtual void enterParameterList(
      CodeStubAssemblerParser::ParameterListContext* ctx) = 0;
  virtual void exitParameterList(
      CodeStubAssemblerParser::ParameterListContext* ctx) = 0;

  virtual void enterExpression(
      CodeStubAssemblerParser::ExpressionContext* ctx) = 0;
  virtual void exitExpression(
      CodeStubAssemblerParser::ExpressionContext* ctx) = 0;

  virtual void enterAssignmentExpression(
      CodeStubAssemblerParser::AssignmentExpressionContext* ctx) = 0;
  virtual void exitAssignmentExpression(
      CodeStubAssemblerParser::AssignmentExpressionContext* ctx) = 0;

  virtual void enterConditionalExpression(
      CodeStubAssemblerParser::ConditionalExpressionContext* ctx) = 0;
  virtual void exitConditionalExpression(
      CodeStubAssemblerParser::ConditionalExpressionContext* ctx) = 0;

  virtual void enterLogicalORExpression(
      CodeStubAssemblerParser::LogicalORExpressionContext* ctx) = 0;
  virtual void exitLogicalORExpression(
      CodeStubAssemblerParser::LogicalORExpressionContext* ctx) = 0;

  virtual void enterLogicalANDExpression(
      CodeStubAssemblerParser::LogicalANDExpressionContext* ctx) = 0;
  virtual void exitLogicalANDExpression(
      CodeStubAssemblerParser::LogicalANDExpressionContext* ctx) = 0;

  virtual void enterBitwiseORExpression(
      CodeStubAssemblerParser::BitwiseORExpressionContext* ctx) = 0;
  virtual void exitBitwiseORExpression(
      CodeStubAssemblerParser::BitwiseORExpressionContext* ctx) = 0;

  virtual void enterBitwiseXORExpression(
      CodeStubAssemblerParser::BitwiseXORExpressionContext* ctx) = 0;
  virtual void exitBitwiseXORExpression(
      CodeStubAssemblerParser::BitwiseXORExpressionContext* ctx) = 0;

  virtual void enterBitwiseANDExpression(
      CodeStubAssemblerParser::BitwiseANDExpressionContext* ctx) = 0;
  virtual void exitBitwiseANDExpression(
      CodeStubAssemblerParser::BitwiseANDExpressionContext* ctx) = 0;

  virtual void enterEqualityExpression(
      CodeStubAssemblerParser::EqualityExpressionContext* ctx) = 0;
  virtual void exitEqualityExpression(
      CodeStubAssemblerParser::EqualityExpressionContext* ctx) = 0;

  virtual void enterRelationalExpression(
      CodeStubAssemblerParser::RelationalExpressionContext* ctx) = 0;
  virtual void exitRelationalExpression(
      CodeStubAssemblerParser::RelationalExpressionContext* ctx) = 0;

  virtual void enterShiftExpression(
      CodeStubAssemblerParser::ShiftExpressionContext* ctx) = 0;
  virtual void exitShiftExpression(
      CodeStubAssemblerParser::ShiftExpressionContext* ctx) = 0;

  virtual void enterAdditiveExpression(
      CodeStubAssemblerParser::AdditiveExpressionContext* ctx) = 0;
  virtual void exitAdditiveExpression(
      CodeStubAssemblerParser::AdditiveExpressionContext* ctx) = 0;

  virtual void enterMultiplicativeExpression(
      CodeStubAssemblerParser::MultiplicativeExpressionContext* ctx) = 0;
  virtual void exitMultiplicativeExpression(
      CodeStubAssemblerParser::MultiplicativeExpressionContext* ctx) = 0;

  virtual void enterUnaryExpression(
      CodeStubAssemblerParser::UnaryExpressionContext* ctx) = 0;
  virtual void exitUnaryExpression(
      CodeStubAssemblerParser::UnaryExpressionContext* ctx) = 0;

  virtual void enterArrayAccess(
      CodeStubAssemblerParser::ArrayAccessContext* ctx) = 0;
  virtual void exitArrayAccess(
      CodeStubAssemblerParser::ArrayAccessContext* ctx) = 0;

  virtual void enterFieldAccess(
      CodeStubAssemblerParser::FieldAccessContext* ctx) = 0;
  virtual void exitFieldAccess(
      CodeStubAssemblerParser::FieldAccessContext* ctx) = 0;

  virtual void enterPrimaryExpression(
      CodeStubAssemblerParser::PrimaryExpressionContext* ctx) = 0;
  virtual void exitPrimaryExpression(
      CodeStubAssemblerParser::PrimaryExpressionContext* ctx) = 0;

  virtual void enterForInitialization(
      CodeStubAssemblerParser::ForInitializationContext* ctx) = 0;
  virtual void exitForInitialization(
      CodeStubAssemblerParser::ForInitializationContext* ctx) = 0;

  virtual void enterForLoop(CodeStubAssemblerParser::ForLoopContext* ctx) = 0;
  virtual void exitForLoop(CodeStubAssemblerParser::ForLoopContext* ctx) = 0;

  virtual void enterRangeSpecifier(
      CodeStubAssemblerParser::RangeSpecifierContext* ctx) = 0;
  virtual void exitRangeSpecifier(
      CodeStubAssemblerParser::RangeSpecifierContext* ctx) = 0;

  virtual void enterForOfRange(
      CodeStubAssemblerParser::ForOfRangeContext* ctx) = 0;
  virtual void exitForOfRange(
      CodeStubAssemblerParser::ForOfRangeContext* ctx) = 0;

  virtual void enterForOfLoop(
      CodeStubAssemblerParser::ForOfLoopContext* ctx) = 0;
  virtual void exitForOfLoop(
      CodeStubAssemblerParser::ForOfLoopContext* ctx) = 0;

  virtual void enterArgument(CodeStubAssemblerParser::ArgumentContext* ctx) = 0;
  virtual void exitArgument(CodeStubAssemblerParser::ArgumentContext* ctx) = 0;

  virtual void enterArgumentList(
      CodeStubAssemblerParser::ArgumentListContext* ctx) = 0;
  virtual void exitArgumentList(
      CodeStubAssemblerParser::ArgumentListContext* ctx) = 0;

  virtual void enterHelperCall(
      CodeStubAssemblerParser::HelperCallContext* ctx) = 0;
  virtual void exitHelperCall(
      CodeStubAssemblerParser::HelperCallContext* ctx) = 0;

  virtual void enterExceptionReference(
      CodeStubAssemblerParser::ExceptionReferenceContext* ctx) = 0;
  virtual void exitExceptionReference(
      CodeStubAssemblerParser::ExceptionReferenceContext* ctx) = 0;

  virtual void enterVariableDeclaration(
      CodeStubAssemblerParser::VariableDeclarationContext* ctx) = 0;
  virtual void exitVariableDeclaration(
      CodeStubAssemblerParser::VariableDeclarationContext* ctx) = 0;

  virtual void enterVariableDeclarationWithInitialization(
      CodeStubAssemblerParser::VariableDeclarationWithInitializationContext*
          ctx) = 0;
  virtual void exitVariableDeclarationWithInitialization(
      CodeStubAssemblerParser::VariableDeclarationWithInitializationContext*
          ctx) = 0;

  virtual void enterHelperCallStatement(
      CodeStubAssemblerParser::HelperCallStatementContext* ctx) = 0;
  virtual void exitHelperCallStatement(
      CodeStubAssemblerParser::HelperCallStatementContext* ctx) = 0;

  virtual void enterAssignment(
      CodeStubAssemblerParser::AssignmentContext* ctx) = 0;
  virtual void exitAssignment(
      CodeStubAssemblerParser::AssignmentContext* ctx) = 0;

  virtual void enterIfStatement(
      CodeStubAssemblerParser::IfStatementContext* ctx) = 0;
  virtual void exitIfStatement(
      CodeStubAssemblerParser::IfStatementContext* ctx) = 0;

  virtual void enterWhileLoop(
      CodeStubAssemblerParser::WhileLoopContext* ctx) = 0;
  virtual void exitWhileLoop(
      CodeStubAssemblerParser::WhileLoopContext* ctx) = 0;

  virtual void enterReturnStatement(
      CodeStubAssemblerParser::ReturnStatementContext* ctx) = 0;
  virtual void exitReturnStatement(
      CodeStubAssemblerParser::ReturnStatementContext* ctx) = 0;

  virtual void enterBreakStatement(
      CodeStubAssemblerParser::BreakStatementContext* ctx) = 0;
  virtual void exitBreakStatement(
      CodeStubAssemblerParser::BreakStatementContext* ctx) = 0;

  virtual void enterContinueStatement(
      CodeStubAssemblerParser::ContinueStatementContext* ctx) = 0;
  virtual void exitContinueStatement(
      CodeStubAssemblerParser::ContinueStatementContext* ctx) = 0;

  virtual void enterThrowStatement(
      CodeStubAssemblerParser::ThrowStatementContext* ctx) = 0;
  virtual void exitThrowStatement(
      CodeStubAssemblerParser::ThrowStatementContext* ctx) = 0;

  virtual void enterTryCatch(CodeStubAssemblerParser::TryCatchContext* ctx) = 0;
  virtual void exitTryCatch(CodeStubAssemblerParser::TryCatchContext* ctx) = 0;

  virtual void enterStatement(
      CodeStubAssemblerParser::StatementContext* ctx) = 0;
  virtual void exitStatement(
      CodeStubAssemblerParser::StatementContext* ctx) = 0;

  virtual void enterStatementList(
      CodeStubAssemblerParser::StatementListContext* ctx) = 0;
  virtual void exitStatementList(
      CodeStubAssemblerParser::StatementListContext* ctx) = 0;

  virtual void enterStatementScope(
      CodeStubAssemblerParser::StatementScopeContext* ctx) = 0;
  virtual void exitStatementScope(
      CodeStubAssemblerParser::StatementScopeContext* ctx) = 0;

  virtual void enterStatementBlock(
      CodeStubAssemblerParser::StatementBlockContext* ctx) = 0;
  virtual void exitStatementBlock(
      CodeStubAssemblerParser::StatementBlockContext* ctx) = 0;

  virtual void enterHelperBody(
      CodeStubAssemblerParser::HelperBodyContext* ctx) = 0;
  virtual void exitHelperBody(
      CodeStubAssemblerParser::HelperBodyContext* ctx) = 0;

  virtual void enterGeneratesDeclaration(
      CodeStubAssemblerParser::GeneratesDeclarationContext* ctx) = 0;
  virtual void exitGeneratesDeclaration(
      CodeStubAssemblerParser::GeneratesDeclarationContext* ctx) = 0;

  virtual void enterExtendsDeclaration(
      CodeStubAssemblerParser::ExtendsDeclarationContext* ctx) = 0;
  virtual void exitExtendsDeclaration(
      CodeStubAssemblerParser::ExtendsDeclarationContext* ctx) = 0;

  virtual void enterTypeDeclaration(
      CodeStubAssemblerParser::TypeDeclarationContext* ctx) = 0;
  virtual void exitTypeDeclaration(
      CodeStubAssemblerParser::TypeDeclarationContext* ctx) = 0;

  virtual void enterExternalBuiltin(
      CodeStubAssemblerParser::ExternalBuiltinContext* ctx) = 0;
  virtual void exitExternalBuiltin(
      CodeStubAssemblerParser::ExternalBuiltinContext* ctx) = 0;

  virtual void enterExternalMacro(
      CodeStubAssemblerParser::ExternalMacroContext* ctx) = 0;
  virtual void exitExternalMacro(
      CodeStubAssemblerParser::ExternalMacroContext* ctx) = 0;

  virtual void enterExternalRuntime(
      CodeStubAssemblerParser::ExternalRuntimeContext* ctx) = 0;
  virtual void exitExternalRuntime(
      CodeStubAssemblerParser::ExternalRuntimeContext* ctx) = 0;

  virtual void enterBuiltinDeclaration(
      CodeStubAssemblerParser::BuiltinDeclarationContext* ctx) = 0;
  virtual void exitBuiltinDeclaration(
      CodeStubAssemblerParser::BuiltinDeclarationContext* ctx) = 0;

  virtual void enterMacroDeclaration(
      CodeStubAssemblerParser::MacroDeclarationContext* ctx) = 0;
  virtual void exitMacroDeclaration(
      CodeStubAssemblerParser::MacroDeclarationContext* ctx) = 0;

  virtual void enterConstDeclaration(
      CodeStubAssemblerParser::ConstDeclarationContext* ctx) = 0;
  virtual void exitConstDeclaration(
      CodeStubAssemblerParser::ConstDeclarationContext* ctx) = 0;

  virtual void enterDeclaration(
      CodeStubAssemblerParser::DeclarationContext* ctx) = 0;
  virtual void exitDeclaration(
      CodeStubAssemblerParser::DeclarationContext* ctx) = 0;

  virtual void enterModuleDeclaration(
      CodeStubAssemblerParser::ModuleDeclarationContext* ctx) = 0;
  virtual void exitModuleDeclaration(
      CodeStubAssemblerParser::ModuleDeclarationContext* ctx) = 0;

  virtual void enterFile(CodeStubAssemblerParser::FileContext* ctx) = 0;
  virtual void exitFile(CodeStubAssemblerParser::FileContext* ctx) = 0;
};
