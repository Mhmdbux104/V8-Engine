// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <string>

#include "src/torque/ast-generator.h"

namespace v8 {
namespace internal {
namespace torque {

namespace {

std::string GetOptionalType(TorqueParser::OptionalTypeContext* context) {
  if (!context->type()) return "void";
  return context->type()->IDENTIFIER()->getSymbol()->getText();
}

std::vector<std::string> GetOptionalThrows(
    TorqueParser::OptionalThrowsContext* context) {
  std::vector<std::string> exceptions;
  for (auto terminal : context->IDENTIFIER()) {
    exceptions.push_back(terminal->getSymbol()->getText());
  }
  return exceptions;
}

std::string StringLiteralUnquote(const std::string& s) {
  assert('"' == s.front());
  assert('"' == s.back());
  std::stringstream result;
  for (size_t i = 1; i < s.length() - 1; ++i) {
    if (s[i] == '\\') {
      switch (s[++i]) {
        case 'n':
          result << '\n';
          break;
        case 'r':
          result << '\r';
          break;
        case 't':
          result << '\t';
          break;
        case '\'':
        case '"':
        case '\\':
          result << s[i];
          break;
        default:
          UNREACHABLE();
      }
    } else {
      result << s[i];
    }
  }
  return result.str();
}

}  // namespace

antlrcpp::Any AstGenerator::visitParameterList(
    TorqueParser::ParameterListContext* context) {
  ParameterList result{{}, {}, context->VARARGS()};
  for (auto* parameter : context->parameter()) {
    result.names.push_back(parameter->IDENTIFIER()->getSymbol()->getText());
    result.types.push_back(
        parameter->type()->IDENTIFIER()->getSymbol()->getText());
  }
  return std::move(result);
}

antlrcpp::Any AstGenerator::visitTypeList(
    TorqueParser::TypeListContext* context) {
  ParameterList result{{}, {}, context->VARARGS()};
  result.types.reserve(context->type().size());
  for (auto* type : context->type()) {
    result.types.push_back(type->IDENTIFIER()->getSymbol()->getText());
  }
  return std::move(result);
}

antlrcpp::Any AstGenerator::visitModuleDeclaration(
    TorqueParser::ModuleDeclarationContext* context) {
  ModuleDeclaration result{
      Pos(context), context->IDENTIFIER()->getSymbol()->getText(), {}};
  for (auto* declaration : context->declaration()) {
    result.declarations.push_back(
        std::move(declaration->accept(this).as<Declaration>()));
  }
  return Declaration{std::move(result)};
}

antlrcpp::Any AstGenerator::visitMacroDeclaration(
    TorqueParser::MacroDeclarationContext* context) {
  return Declaration{MacroDeclaration{
      Pos(context), context->IDENTIFIER()->getSymbol()->getText(),
      std::move(context->parameterList()->accept(this).as<ParameterList>()),
      GetOptionalType(context->optionalType()),
      GetOptionalThrows(context->optionalThrows()),
      std::move(context->helperBody()->accept(this).as<Statement>())}};
}

antlrcpp::Any AstGenerator::visitBuiltinDeclaration(
    TorqueParser::BuiltinDeclarationContext* context) {
  return Declaration{BuiltinDeclaration{
      Pos(context), context->JAVASCRIPT(),
      context->IDENTIFIER()->getSymbol()->getText(),
      std::move(context->parameterList()->accept(this).as<ParameterList>()),
      GetOptionalType(context->optionalType()),
      std::move(context->helperBody()->accept(this).as<Statement>())}};
}

antlrcpp::Any AstGenerator::visitExternalMacro(
    TorqueParser::ExternalMacroContext* context) {
  ExternalMacroDeclaration result{
      Pos(context),
      context->IDENTIFIER()->getSymbol()->getText(),
      context->IMPLICIT(),
      {},
      std::move(context->typeList()->accept(this).as<ParameterList>()),
      GetOptionalType(context->optionalType()),
      GetOptionalThrows(context->optionalThrows())};
  if (auto* op = context->STRING_LITERAL())
    result.op = StringLiteralUnquote(op->getSymbol()->getText());
  return Declaration{std::move(result)};
}

antlrcpp::Any AstGenerator::visitExternalBuiltin(
    TorqueParser::ExternalBuiltinContext* context) {
  return Declaration{ExternalBuiltinDeclaration{
      Pos(context), context->JAVASCRIPT(),
      context->IDENTIFIER()->getSymbol()->getText(),
      std::move(context->typeList()->accept(this).as<ParameterList>()),
      GetOptionalType(context->optionalType())}};
}

antlrcpp::Any AstGenerator::visitExternalRuntime(
    TorqueParser::ExternalRuntimeContext* context) {
  return Declaration{ExternalRuntimeDeclaration{
      Pos(context), context->IDENTIFIER()->getSymbol()->getText(),
      std::move(context->typeList()->accept(this).as<ParameterList>()),
      GetOptionalType(context->optionalType())}};
}

antlrcpp::Any AstGenerator::visitConstDeclaration(
    TorqueParser::ConstDeclarationContext* context) {
  return Declaration{ConstDeclaration{
      Pos(context), context->IDENTIFIER()->getSymbol()->getText(),
      context->type()->IDENTIFIER()->getSymbol()->getText(),
      StringLiteralUnquote(context->STRING_LITERAL()->getSymbol()->getText())}};
}

antlrcpp::Any AstGenerator::visitTypeDeclaration(
    TorqueParser::TypeDeclarationContext* context) {
  TypeDeclaration result{
      Pos(context), context->IDENTIFIER()->getSymbol()->getText(), {}, {}};
  if (context->extendsDeclaration())
    result.extends =
        context->extendsDeclaration()->IDENTIFIER()->getSymbol()->getText();
  if (context->generatesDeclaration()) {
    result.generates = StringLiteralUnquote(context->generatesDeclaration()
                                                ->STRING_LITERAL()
                                                ->getSymbol()
                                                ->getText());
  }
  return Declaration{std::move(result)};
}

antlrcpp::Any AstGenerator::visitVariableDeclaration(
    TorqueParser::VariableDeclarationContext* context) {
  VarDeclarationStatement result{
      Pos(context),
      context->IDENTIFIER()->getSymbol()->getText(),
      context->type()->IDENTIFIER()->getSymbol()->getText(),
      {}};
  return Statement{std::move(result)};
}

antlrcpp::Any AstGenerator::visitVariableDeclarationWithInitialization(
    TorqueParser::VariableDeclarationWithInitializationContext* context) {
  VarDeclarationStatement result =
      std::move(context->variableDeclaration()
                    ->accept(this)
                    .as<Statement>()
                    .As<VarDeclarationStatement>());
  result.pos = Pos(context);
  if (context->expression())
    result.initializer =
        std::move(context->expression()->accept(this).as<Expression>());
  return Statement{std::move(result)};
}

antlrcpp::Any AstGenerator::visitHelperCall(
    TorqueParser::HelperCallContext* context) {
  antlr4::tree::TerminalNode* callee;
  bool is_operator = context->MIN() || context->MAX();
  (callee = context->MIN()) || (callee = context->MAX()) ||
      (callee = context->IDENTIFIER());
  CallExpression result{
      Pos(context), callee->getSymbol()->getText(), is_operator, {}};
  for (auto* arg : context->argumentList()->argument()) {
    result.arguments.push_back(std::move(arg->accept(this).as<Expression>()));
  }
  return Expression{std::move(result)};
}

antlrcpp::Any AstGenerator::visitHelperCallStatement(
    TorqueParser::HelperCallStatementContext* context) {
  if (context->TAIL()) {
    return Statement{
        TailCallStatement{Pos(context), std::move(context->helperCall()
                                                      ->accept(this)
                                                      .as<Expression>()
                                                      .As<CallExpression>())}};
  } else {
    return Statement{ExpressionStatement{
        Pos(context),
        std::move(context->helperCall()->accept(this).as<Expression>())}};
  }
}

antlrcpp::Any AstGenerator::visitStatementScope(
    TorqueParser::StatementScopeContext* context) {
  BlockStatement result = {Pos(context), context->DEFERRED(), {}};
  for (auto* child : context->statementList()->statement()) {
    result.statements.push_back(std::move(child->accept(this).as<Statement>()));
  }
  return Statement{std::move(result)};
}

antlrcpp::Any AstGenerator::visitExpressionStatement(
    TorqueParser::ExpressionStatementContext* context) {
  return Statement{ExpressionStatement{
      Pos(context),
      std::move(context->assignment()->accept(this).as<Expression>())}};
}

antlrcpp::Any AstGenerator::visitReturnStatement(
    TorqueParser::ReturnStatementContext* context) {
  return Statement{ReturnStatement{
      Pos(context),
      std::move(context->expression()->accept(this).as<Expression>())}};
}

antlrcpp::Any AstGenerator::visitBreakStatement(
    TorqueParser::BreakStatementContext* context) {
  return Statement{BreakStatement{Pos(context)}};
}

antlrcpp::Any AstGenerator::visitContinueStatement(
    TorqueParser::ContinueStatementContext* context) {
  return Statement{ContinueStatement{Pos(context)}};
}

antlrcpp::Any AstGenerator::visitThrowStatement(
    TorqueParser::ThrowStatementContext* context) {
  ThrowStatement result{Pos(context), {}};
  if (context->exceptionReference())
    result.exception =
        context->exceptionReference()->IDENTIFIER()->getSymbol()->getText();
  return Statement{std::move(result)};
}

antlrcpp::Any AstGenerator::visitIfStatement(
    TorqueParser::IfStatementContext* context) {
  IfStatement result{
      Pos(context),
      std::move(context->expression()->accept(this).as<Expression>()),
      std::move(context->statementBlock(0)->accept(this).as<Statement>()),
      {}};
  if (context->statementBlock(1))
    result.if_false =
        std::move(context->statementBlock(1)->accept(this).as<Statement>());
  return Statement{std::move(result)};
}

antlrcpp::Any AstGenerator::visitWhileLoop(
    TorqueParser::WhileLoopContext* context) {
  return Statement{WhileStatement{
      Pos(context),
      std::move(context->expression()->accept(this).as<Expression>()),
      std::move(context->statementBlock()->accept(this).as<Statement>())}};
}

antlrcpp::Any AstGenerator::visitForLoop(
    TorqueParser::ForLoopContext* context) {
  ForLoopStatement result{
      Pos(context),
      {},
      std::move(context->expression()->accept(this).as<Expression>()),
      std::move(context->assignment()->accept(this).as<Expression>()),
      std::move(context->statementBlock()->accept(this).as<Statement>())};
  if (auto* init = context->forInitialization()
                       ->variableDeclarationWithInitialization()) {
    result.var_declaration = std::move(
        init->accept(this).as<Statement>().As<VarDeclarationStatement>());
  }
  return Statement{std::move(result)};
}

antlrcpp::Any AstGenerator::visitForOfLoop(
    TorqueParser::ForOfLoopContext* context) {
  ForOfLoopStatement result{
      Pos(context),
      std::move(context->variableDeclaration()
                    ->accept(this)
                    .as<Statement>()
                    .As<VarDeclarationStatement>()),
      std::move(context->expression()->accept(this).as<Expression>()),
      {},
      {},
      std::move(context->statementBlock()->accept(this).as<Statement>())};
  if (auto* range = context->forOfRange()->rangeSpecifier()) {
    if (auto* begin = range->begin) {
      result.begin = std::move(begin->accept(this).as<Expression>());
    }
    if (auto* end = range->end) {
      result.end = std::move(end->accept(this).as<Expression>());
    }
  }
  return Statement{std::move(result)};
}

antlrcpp::Any AstGenerator::visitTryCatch(
    TorqueParser::TryCatchContext* context) {
  TryCatchStatement result{
      Pos(context),
      std::move(context->statementBlock(0)->accept(this).as<Statement>()),
      {}};
  size_t i = 1;
  for (auto* exceptions : context->exceptionList()) {
    CatchBlock catch_block{
        Pos(exceptions),
        {},
        std::move(context->statementBlock(i)->accept(this).as<Statement>())};
    for (auto* id : exceptions->IDENTIFIER()) {
      catch_block.caught.push_back(id->getSymbol()->getText());
    }
    result.catch_blocks.push_back(std::move(catch_block));
    ++i;
  }
  return Statement{std::move(result)};
}

antlrcpp::Any AstGenerator::visitPrimaryExpression(
    TorqueParser::PrimaryExpressionContext* context) {
  if (auto* e = context->helperCall()) return e->accept(this);
  if (auto* e = context->DECIMAL_LITERAL())
    return Expression{
        NumberLiteralExpression{Pos(context), e->getSymbol()->getText()}};
  if (auto* e = context->STRING_LITERAL())
    return Expression{
        StringLiteralExpression{Pos(context), e->getSymbol()->getText()}};
  if (context->CAST_KEYWORD())
    return Expression{CastExpression{
        Pos(context), context->type()->IDENTIFIER()->getSymbol()->getText(),
        std::move(context->expression()->accept(this).as<Expression>())}};
  return context->expression()->accept(this);
}

antlrcpp::Any AstGenerator::visitAssignment(
    TorqueParser::AssignmentContext* context) {
  if (auto* e = context->incrementDecrement()) return e->accept(this);
  LocationExpression location = std::move(
      context->locationExpression()->accept(this).as<LocationExpression>());
  if (auto* e = context->expression()) {
    AssignmentExpression result{Pos(context),
                                std::move(location),
                                {},
                                std::move(e->accept(this).as<Expression>())};
    if (auto* op_node = context->ASSIGNMENT_OPERATOR()) {
      std::string op = op_node->getSymbol()->getText();
      result.op = op.substr(0, op.length() - 1);
    }
    return Expression{std::move(result)};
  }
  return Expression{std::move(location)};
}

antlrcpp::Any AstGenerator::visitIncrementDecrement(
    TorqueParser::IncrementDecrementContext* context) {
  bool postfix = context->op;
  return Expression{IncrementDecrementExpression{
      Pos(context),
      std::move(
          context->locationExpression()->accept(this).as<LocationExpression>()),
      context->INCREMENT() ? IncrementDecrementOperator::kIncrement
                           : IncrementDecrementOperator::kDecrement,
      postfix}};
}

antlrcpp::Any AstGenerator::visitLocationExpression(
    TorqueParser::LocationExpressionContext* context) {
  if (auto* l = context->locationExpression()) {
    LocationExpression location =
        std::move(l->accept(this).as<LocationExpression>());
    if (auto* e = context->expression()) {
      return LocationExpression{
          ElementAccessExpression{Pos(context), std::move(location),
                                  std::move(e->accept(this).as<Expression>())}};
    }
    return LocationExpression{
        FieldAccessExpression{Pos(context), std::move(location),
                              context->IDENTIFIER()->getSymbol()->getText()}};
  }
  return LocationExpression{IdentifierExpression{
      Pos(context), context->IDENTIFIER()->getSymbol()->getText()}};
}

antlrcpp::Any AstGenerator::visitUnaryExpression(
    TorqueParser::UnaryExpressionContext* context) {
  if (auto* e = context->assignmentExpression()) return e->accept(this);
  std::vector<Expression> args;
  args.push_back(
      std::move(context->unaryExpression()->accept(this).as<Expression>()));
  return Expression{CallExpression{Pos(context), context->op->getText(), true,
                                   std::move(args)}};
}

antlrcpp::Any AstGenerator::visitMultiplicativeExpression(
    TorqueParser::MultiplicativeExpressionContext* context) {
  auto* right = context->unaryExpression();
  if (auto* left = context->multiplicativeExpression()) {
    std::vector<Expression> args;
    args.push_back(std::move(left->accept(this).as<Expression>()));
    args.push_back(std::move(right->accept(this).as<Expression>()));
    return Expression{CallExpression{Pos(context), context->op->getText(), true,
                                     std::move(args)}};
  }
  return right->accept(this);
}

antlrcpp::Any AstGenerator::visitAdditiveExpression(
    TorqueParser::AdditiveExpressionContext* context) {
  auto* right = context->multiplicativeExpression();
  if (auto* left = context->additiveExpression()) {
    std::vector<Expression> args;
    args.push_back(std::move(left->accept(this).as<Expression>()));
    args.push_back(std::move(right->accept(this).as<Expression>()));
    return Expression{CallExpression{Pos(context), context->op->getText(), true,
                                     std::move(args)}};
  }
  return right->accept(this);
}

antlrcpp::Any AstGenerator::visitShiftExpression(
    TorqueParser::ShiftExpressionContext* context) {
  auto* right = context->additiveExpression();
  if (auto* left = context->shiftExpression()) {
    std::vector<Expression> args;
    args.push_back(std::move(left->accept(this).as<Expression>()));
    args.push_back(std::move(right->accept(this).as<Expression>()));
    return Expression{CallExpression{Pos(context), context->op->getText(), true,
                                     std::move(args)}};
  }
  return right->accept(this);
}

antlrcpp::Any AstGenerator::visitRelationalExpression(
    TorqueParser::RelationalExpressionContext* context) {
  auto* right = context->shiftExpression();
  if (auto* left = context->relationalExpression()) {
    std::vector<Expression> args;
    args.push_back(std::move(left->accept(this).as<Expression>()));
    args.push_back(std::move(right->accept(this).as<Expression>()));
    return Expression{CallExpression{Pos(context), context->op->getText(), true,
                                     std::move(args)}};
  }
  return right->accept(this);
}

antlrcpp::Any AstGenerator::visitEqualityExpression(
    TorqueParser::EqualityExpressionContext* context) {
  auto* right = context->relationalExpression();
  if (auto* left = context->equalityExpression()) {
    std::vector<Expression> args;
    args.push_back(std::move(left->accept(this).as<Expression>()));
    args.push_back(std::move(right->accept(this).as<Expression>()));
    return Expression{CallExpression{Pos(context), context->op->getText(), true,
                                     std::move(args)}};
  }
  return right->accept(this);
}

antlrcpp::Any AstGenerator::visitBitwiseExpression(
    TorqueParser::BitwiseExpressionContext* context) {
  auto* right = context->equalityExpression();
  if (auto* left = context->bitwiseExpression()) {
    std::vector<Expression> args;
    args.push_back(std::move(left->accept(this).as<Expression>()));
    args.push_back(std::move(right->accept(this).as<Expression>()));
    return Expression{CallExpression{Pos(context), context->op->getText(), true,
                                     std::move(args)}};
  }
  return right->accept(this);
}

antlrcpp::Any AstGenerator::visitLogicalANDExpression(
    TorqueParser::LogicalANDExpressionContext* context) {
  auto* right = context->bitwiseExpression();
  if (auto* left = context->logicalANDExpression()) {
    return Expression{LogicalAndExpression{
        Pos(context), std::move(left->accept(this).as<Expression>()),
        std::move(right->accept(this).as<Expression>())}};
  }
  return right->accept(this);
}

antlrcpp::Any AstGenerator::visitLogicalORExpression(
    TorqueParser::LogicalORExpressionContext* context) {
  auto* right = context->logicalANDExpression();
  if (auto* left = context->logicalORExpression()) {
    return Expression{LogicalOrExpression{
        Pos(context), std::move(left->accept(this).as<Expression>()),
        std::move(right->accept(this).as<Expression>())}};
  }
  return right->accept(this);
}

antlrcpp::Any AstGenerator::visitConditionalExpression(
    TorqueParser::ConditionalExpressionContext* context) {
  if (auto* condition = context->conditionalExpression()) {
    return Expression{ConditionalExpression{
        Pos(context), std::move(condition->accept(this).as<Expression>()),
        std::move(
            context->logicalORExpression(0)->accept(this).as<Expression>()),
        std::move(
            context->logicalORExpression(1)->accept(this).as<Expression>())}};
  }
  return context->logicalORExpression(0)->accept(this);
}

void AstGenerator::visitSourceFile(SourceFileContext* context) {
  source_file_context_ = context;
  current_source_file_ = ast_.AddSource(context->name);
  for (auto* declaration : context->file->children) {
    ast_.declarations().push_back(
        std::move(declaration->accept(this).as<Declaration>()));
  }
  source_file_context_ = nullptr;
}

SourcePosition AstGenerator::Pos(antlr4::ParserRuleContext* context) {
  antlr4::misc::Interval i = context->getSourceInterval();
  auto token = source_file_context_->tokens->get(i.a);
  int line = static_cast<int>(token->getLine());
  int column = static_cast<int>(token->getCharPositionInLine());
  return SourcePosition{current_source_file_, line, column};
}

}  // namespace torque
}  // namespace internal
}  // namespace v8
