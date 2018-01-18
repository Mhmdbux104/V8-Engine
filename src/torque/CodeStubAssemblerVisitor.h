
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
  virtual antlrcpp::Any visitAssignmentOperator(
      CodeStubAssemblerParser::AssignmentOperatorContext* context) = 0;

  virtual antlrcpp::Any visitType(
      CodeStubAssemblerParser::TypeContext* context) = 0;

  virtual antlrcpp::Any visitTypeList(
      CodeStubAssemblerParser::TypeListContext* context) = 0;

  virtual antlrcpp::Any visitOptionalType(
      CodeStubAssemblerParser::OptionalTypeContext* context) = 0;

  virtual antlrcpp::Any visitOptionalThrows(
      CodeStubAssemblerParser::OptionalThrowsContext* context) = 0;

  virtual antlrcpp::Any visitParameter(
      CodeStubAssemblerParser::ParameterContext* context) = 0;

  virtual antlrcpp::Any visitParameterList(
      CodeStubAssemblerParser::ParameterListContext* context) = 0;

  virtual antlrcpp::Any visitExpression(
      CodeStubAssemblerParser::ExpressionContext* context) = 0;

  virtual antlrcpp::Any visitAssignmentExpression(
      CodeStubAssemblerParser::AssignmentExpressionContext* context) = 0;

  virtual antlrcpp::Any visitConditionalExpression(
      CodeStubAssemblerParser::ConditionalExpressionContext* context) = 0;

  virtual antlrcpp::Any visitLogicalORExpression(
      CodeStubAssemblerParser::LogicalORExpressionContext* context) = 0;

  virtual antlrcpp::Any visitLogicalANDExpression(
      CodeStubAssemblerParser::LogicalANDExpressionContext* context) = 0;

  virtual antlrcpp::Any visitBitwiseORExpression(
      CodeStubAssemblerParser::BitwiseORExpressionContext* context) = 0;

  virtual antlrcpp::Any visitBitwiseXORExpression(
      CodeStubAssemblerParser::BitwiseXORExpressionContext* context) = 0;

  virtual antlrcpp::Any visitBitwiseANDExpression(
      CodeStubAssemblerParser::BitwiseANDExpressionContext* context) = 0;

  virtual antlrcpp::Any visitEqualityExpression(
      CodeStubAssemblerParser::EqualityExpressionContext* context) = 0;

  virtual antlrcpp::Any visitRelationalExpression(
      CodeStubAssemblerParser::RelationalExpressionContext* context) = 0;

  virtual antlrcpp::Any visitShiftExpression(
      CodeStubAssemblerParser::ShiftExpressionContext* context) = 0;

  virtual antlrcpp::Any visitAdditiveExpression(
      CodeStubAssemblerParser::AdditiveExpressionContext* context) = 0;

  virtual antlrcpp::Any visitMultiplicativeExpression(
      CodeStubAssemblerParser::MultiplicativeExpressionContext* context) = 0;

  virtual antlrcpp::Any visitUnaryExpression(
      CodeStubAssemblerParser::UnaryExpressionContext* context) = 0;

  virtual antlrcpp::Any visitArrayAccess(
      CodeStubAssemblerParser::ArrayAccessContext* context) = 0;

  virtual antlrcpp::Any visitFieldAccess(
      CodeStubAssemblerParser::FieldAccessContext* context) = 0;

  virtual antlrcpp::Any visitPrimaryExpression(
      CodeStubAssemblerParser::PrimaryExpressionContext* context) = 0;

  virtual antlrcpp::Any visitForInitialization(
      CodeStubAssemblerParser::ForInitializationContext* context) = 0;

  virtual antlrcpp::Any visitForLoop(
      CodeStubAssemblerParser::ForLoopContext* context) = 0;

  virtual antlrcpp::Any visitRangeSpecifier(
      CodeStubAssemblerParser::RangeSpecifierContext* context) = 0;

  virtual antlrcpp::Any visitForOfRange(
      CodeStubAssemblerParser::ForOfRangeContext* context) = 0;

  virtual antlrcpp::Any visitForOfLoop(
      CodeStubAssemblerParser::ForOfLoopContext* context) = 0;

  virtual antlrcpp::Any visitArgument(
      CodeStubAssemblerParser::ArgumentContext* context) = 0;

  virtual antlrcpp::Any visitArgumentList(
      CodeStubAssemblerParser::ArgumentListContext* context) = 0;

  virtual antlrcpp::Any visitHelperCall(
      CodeStubAssemblerParser::HelperCallContext* context) = 0;

  virtual antlrcpp::Any visitExceptionReference(
      CodeStubAssemblerParser::ExceptionReferenceContext* context) = 0;

  virtual antlrcpp::Any visitVariableDeclaration(
      CodeStubAssemblerParser::VariableDeclarationContext* context) = 0;

  virtual antlrcpp::Any visitVariableDeclarationWithInitialization(
      CodeStubAssemblerParser::VariableDeclarationWithInitializationContext*
          context) = 0;

  virtual antlrcpp::Any visitHelperCallStatement(
      CodeStubAssemblerParser::HelperCallStatementContext* context) = 0;

  virtual antlrcpp::Any visitAssignment(
      CodeStubAssemblerParser::AssignmentContext* context) = 0;

  virtual antlrcpp::Any visitIfStatement(
      CodeStubAssemblerParser::IfStatementContext* context) = 0;

  virtual antlrcpp::Any visitWhileLoop(
      CodeStubAssemblerParser::WhileLoopContext* context) = 0;

  virtual antlrcpp::Any visitReturnStatement(
      CodeStubAssemblerParser::ReturnStatementContext* context) = 0;

  virtual antlrcpp::Any visitBreakStatement(
      CodeStubAssemblerParser::BreakStatementContext* context) = 0;

  virtual antlrcpp::Any visitContinueStatement(
      CodeStubAssemblerParser::ContinueStatementContext* context) = 0;

  virtual antlrcpp::Any visitThrowStatement(
      CodeStubAssemblerParser::ThrowStatementContext* context) = 0;

  virtual antlrcpp::Any visitTryCatch(
      CodeStubAssemblerParser::TryCatchContext* context) = 0;

  virtual antlrcpp::Any visitStatement(
      CodeStubAssemblerParser::StatementContext* context) = 0;

  virtual antlrcpp::Any visitStatementList(
      CodeStubAssemblerParser::StatementListContext* context) = 0;

  virtual antlrcpp::Any visitStatementScope(
      CodeStubAssemblerParser::StatementScopeContext* context) = 0;

  virtual antlrcpp::Any visitStatementBlock(
      CodeStubAssemblerParser::StatementBlockContext* context) = 0;

  virtual antlrcpp::Any visitHelperBody(
      CodeStubAssemblerParser::HelperBodyContext* context) = 0;

  virtual antlrcpp::Any visitGeneratesDeclaration(
      CodeStubAssemblerParser::GeneratesDeclarationContext* context) = 0;

  virtual antlrcpp::Any visitExtendsDeclaration(
      CodeStubAssemblerParser::ExtendsDeclarationContext* context) = 0;

  virtual antlrcpp::Any visitTypeDeclaration(
      CodeStubAssemblerParser::TypeDeclarationContext* context) = 0;

  virtual antlrcpp::Any visitExternalBuiltin(
      CodeStubAssemblerParser::ExternalBuiltinContext* context) = 0;

  virtual antlrcpp::Any visitExternalMacro(
      CodeStubAssemblerParser::ExternalMacroContext* context) = 0;

  virtual antlrcpp::Any visitExternalRuntime(
      CodeStubAssemblerParser::ExternalRuntimeContext* context) = 0;

  virtual antlrcpp::Any visitBuiltinDeclaration(
      CodeStubAssemblerParser::BuiltinDeclarationContext* context) = 0;

  virtual antlrcpp::Any visitMacroDeclaration(
      CodeStubAssemblerParser::MacroDeclarationContext* context) = 0;

  virtual antlrcpp::Any visitConstDeclaration(
      CodeStubAssemblerParser::ConstDeclarationContext* context) = 0;

  virtual antlrcpp::Any visitDeclaration(
      CodeStubAssemblerParser::DeclarationContext* context) = 0;

  virtual antlrcpp::Any visitModuleDeclaration(
      CodeStubAssemblerParser::ModuleDeclarationContext* context) = 0;

  virtual antlrcpp::Any visitFile(
      CodeStubAssemblerParser::FileContext* context) = 0;
};
