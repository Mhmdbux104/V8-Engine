
// Generated from CodeStubAssembler.g4 by ANTLR 4.7

#pragma once

#include "antlr4-runtime.h"

class CodeStubAssemblerParser : public antlr4::Parser {
 public:
  enum {
    T__0 = 1,
    T__1 = 2,
    T__2 = 3,
    T__3 = 4,
    T__4 = 5,
    T__5 = 6,
    T__6 = 7,
    T__7 = 8,
    T__8 = 9,
    T__9 = 10,
    T__10 = 11,
    T__11 = 12,
    T__12 = 13,
    T__13 = 14,
    T__14 = 15,
    T__15 = 16,
    T__16 = 17,
    T__17 = 18,
    T__18 = 19,
    T__19 = 20,
    T__20 = 21,
    T__21 = 22,
    T__22 = 23,
    T__23 = 24,
    T__24 = 25,
    T__25 = 26,
    T__26 = 27,
    T__27 = 28,
    T__28 = 29,
    T__29 = 30,
    T__30 = 31,
    T__31 = 32,
    T__32 = 33,
    T__33 = 34,
    T__34 = 35,
    MACRO = 36,
    BUILTIN = 37,
    RUNTIME = 38,
    MODULE = 39,
    JAVASCRIPT = 40,
    IMPLICIT = 41,
    DEFERRED = 42,
    IF = 43,
    CAST_KEYWORD = 44,
    FOR = 45,
    WHILE = 46,
    RETURN = 47,
    PLUS = 48,
    MINUS = 49,
    MULTIPLY = 50,
    DIVIDE = 51,
    MODULO = 52,
    MAX = 53,
    MIN = 54,
    EQUAL = 55,
    NOT_EQUAL = 56,
    LESS_THAN = 57,
    LESS_THAN_EQUAL = 58,
    GREATER_THAN = 59,
    GREATER_THAN_EQUAL = 60,
    SHIFT_LEFT = 61,
    SHIFT_RIGHT = 62,
    SHIFT_RIGHT_ARITHMETIC = 63,
    VARARGS = 64,
    EQUALITY_OPERATOR = 65,
    BLOCK_BEGIN = 66,
    INCREMENT = 67,
    DECREMENT = 68,
    NOT = 69,
    BITWISE_NOT = 70,
    STRING_LITERAL = 71,
    IDENTIFIER = 72,
    WS = 73,
    BLOCK_COMMENT = 74,
    LINE_COMMENT = 75,
    DECIMAL_LITERAL = 76
  };

  enum {
    RuleAssignmentOperator = 0,
    RuleType = 1,
    RuleTypeList = 2,
    RuleOptionalType = 3,
    RuleParameter = 4,
    RuleParameterList = 5,
    RuleExpression = 6,
    RuleAssignmentExpression = 7,
    RuleConditionalExpression = 8,
    RuleLogicalORExpression = 9,
    RuleLogicalANDExpression = 10,
    RuleBitwiseORExpression = 11,
    RuleBitwiseXORExpression = 12,
    RuleBitwiseANDExpression = 13,
    RuleEqualityExpression = 14,
    RuleRelationalExpression = 15,
    RuleShiftExpression = 16,
    RuleAdditiveExpression = 17,
    RuleMultiplicativeExpression = 18,
    RuleUnaryExpression = 19,
    RuleArrayAccess = 20,
    RuleFieldAccess = 21,
    RulePrimaryExpression = 22,
    RuleForInitialization = 23,
    RuleForLoop = 24,
    RuleRangeSpecifier = 25,
    RuleForOfRange = 26,
    RuleForOfLoop = 27,
    RuleArgument = 28,
    RuleArgumentList = 29,
    RuleHelperCall = 30,
    RuleVariableDeclaration = 31,
    RuleVariableDeclarationWithInitialization = 32,
    RuleHelperCallStatement = 33,
    RuleAssignment = 34,
    RuleIfStatement = 35,
    RuleWhileLoop = 36,
    RuleReturnStatement = 37,
    RuleStatement = 38,
    RuleStatementList = 39,
    RuleStatementScope = 40,
    RuleStatementBlock = 41,
    RuleHelperBody = 42,
    RuleGeneratesDeclaration = 43,
    RuleExtendsDeclaration = 44,
    RuleTypeDeclaration = 45,
    RuleExternalBuiltin = 46,
    RuleExternalMacro = 47,
    RuleExternalRuntime = 48,
    RuleBuiltinDeclaration = 49,
    RuleMacroDeclaration = 50,
    RuleVerbatimDeclaration = 51,
    RuleDeclaration = 52,
    RuleModuleDeclaration = 53,
    RuleFile = 54
  };

  CodeStubAssemblerParser(antlr4::TokenStream* input);
  ~CodeStubAssemblerParser();

  virtual std::string getGrammarFileName() const override;
  virtual const antlr4::atn::ATN& getATN() const override { return _atn; };
  virtual const std::vector<std::string>& getTokenNames() const override {
    return _tokenNames;
  };  // deprecated: use vocabulary instead.
  virtual const std::vector<std::string>& getRuleNames() const override;
  virtual antlr4::dfa::Vocabulary& getVocabulary() const override;

  class AssignmentOperatorContext;
  class TypeContext;
  class TypeListContext;
  class OptionalTypeContext;
  class ParameterContext;
  class ParameterListContext;
  class ExpressionContext;
  class AssignmentExpressionContext;
  class ConditionalExpressionContext;
  class LogicalORExpressionContext;
  class LogicalANDExpressionContext;
  class BitwiseORExpressionContext;
  class BitwiseXORExpressionContext;
  class BitwiseANDExpressionContext;
  class EqualityExpressionContext;
  class RelationalExpressionContext;
  class ShiftExpressionContext;
  class AdditiveExpressionContext;
  class MultiplicativeExpressionContext;
  class UnaryExpressionContext;
  class ArrayAccessContext;
  class FieldAccessContext;
  class PrimaryExpressionContext;
  class ForInitializationContext;
  class ForLoopContext;
  class RangeSpecifierContext;
  class ForOfRangeContext;
  class ForOfLoopContext;
  class ArgumentContext;
  class ArgumentListContext;
  class HelperCallContext;
  class VariableDeclarationContext;
  class VariableDeclarationWithInitializationContext;
  class HelperCallStatementContext;
  class AssignmentContext;
  class IfStatementContext;
  class WhileLoopContext;
  class ReturnStatementContext;
  class StatementContext;
  class StatementListContext;
  class StatementScopeContext;
  class StatementBlockContext;
  class HelperBodyContext;
  class GeneratesDeclarationContext;
  class ExtendsDeclarationContext;
  class TypeDeclarationContext;
  class ExternalBuiltinContext;
  class ExternalMacroContext;
  class ExternalRuntimeContext;
  class BuiltinDeclarationContext;
  class MacroDeclarationContext;
  class VerbatimDeclarationContext;
  class DeclarationContext;
  class ModuleDeclarationContext;
  class FileContext;

  class AssignmentOperatorContext : public antlr4::ParserRuleContext {
   public:
    AssignmentOperatorContext(antlr4::ParserRuleContext* parent,
                              size_t invokingState);
    virtual size_t getRuleIndex() const override;

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  AssignmentOperatorContext* assignmentOperator();

  class TypeContext : public antlr4::ParserRuleContext {
   public:
    TypeContext(antlr4::ParserRuleContext* parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode* IDENTIFIER();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  TypeContext* type();

  class TypeListContext : public antlr4::ParserRuleContext {
   public:
    TypeListContext(antlr4::ParserRuleContext* parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    std::vector<TypeContext*> type();
    TypeContext* type(size_t i);
    antlr4::tree::TerminalNode* VARARGS();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  TypeListContext* typeList();

  class OptionalTypeContext : public antlr4::ParserRuleContext {
   public:
    OptionalTypeContext(antlr4::ParserRuleContext* parent,
                        size_t invokingState);
    virtual size_t getRuleIndex() const override;
    TypeContext* type();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  OptionalTypeContext* optionalType();

  class ParameterContext : public antlr4::ParserRuleContext {
   public:
    ParameterContext(antlr4::ParserRuleContext* parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode* IDENTIFIER();
    TypeContext* type();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  ParameterContext* parameter();

  class ParameterListContext : public antlr4::ParserRuleContext {
   public:
    ParameterListContext(antlr4::ParserRuleContext* parent,
                         size_t invokingState);
    virtual size_t getRuleIndex() const override;
    std::vector<ParameterContext*> parameter();
    ParameterContext* parameter(size_t i);
    antlr4::tree::TerminalNode* VARARGS();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  ParameterListContext* parameterList();

  class ExpressionContext : public antlr4::ParserRuleContext {
   public:
    ExpressionContext(antlr4::ParserRuleContext* parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    AssignmentExpressionContext* assignmentExpression();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  ExpressionContext* expression();

  class AssignmentExpressionContext : public antlr4::ParserRuleContext {
   public:
    AssignmentExpressionContext(antlr4::ParserRuleContext* parent,
                                size_t invokingState);
    virtual size_t getRuleIndex() const override;
    ConditionalExpressionContext* conditionalExpression();
    antlr4::tree::TerminalNode* IDENTIFIER();
    AssignmentExpressionContext* assignmentExpression();
    AssignmentOperatorContext* assignmentOperator();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  AssignmentExpressionContext* assignmentExpression();

  class ConditionalExpressionContext : public antlr4::ParserRuleContext {
   public:
    ConditionalExpressionContext(antlr4::ParserRuleContext* parent,
                                 size_t invokingState);
    virtual size_t getRuleIndex() const override;
    LogicalORExpressionContext* logicalORExpression();
    std::vector<AssignmentExpressionContext*> assignmentExpression();
    AssignmentExpressionContext* assignmentExpression(size_t i);

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  ConditionalExpressionContext* conditionalExpression();

  class LogicalORExpressionContext : public antlr4::ParserRuleContext {
   public:
    LogicalORExpressionContext(antlr4::ParserRuleContext* parent,
                               size_t invokingState);
    virtual size_t getRuleIndex() const override;
    LogicalANDExpressionContext* logicalANDExpression();
    LogicalORExpressionContext* logicalORExpression();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  LogicalORExpressionContext* logicalORExpression();
  LogicalORExpressionContext* logicalORExpression(int precedence);
  class LogicalANDExpressionContext : public antlr4::ParserRuleContext {
   public:
    LogicalANDExpressionContext(antlr4::ParserRuleContext* parent,
                                size_t invokingState);
    virtual size_t getRuleIndex() const override;
    BitwiseORExpressionContext* bitwiseORExpression();
    LogicalANDExpressionContext* logicalANDExpression();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  LogicalANDExpressionContext* logicalANDExpression();
  LogicalANDExpressionContext* logicalANDExpression(int precedence);
  class BitwiseORExpressionContext : public antlr4::ParserRuleContext {
   public:
    BitwiseORExpressionContext(antlr4::ParserRuleContext* parent,
                               size_t invokingState);
    virtual size_t getRuleIndex() const override;
    BitwiseXORExpressionContext* bitwiseXORExpression();
    BitwiseORExpressionContext* bitwiseORExpression();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  BitwiseORExpressionContext* bitwiseORExpression();
  BitwiseORExpressionContext* bitwiseORExpression(int precedence);
  class BitwiseXORExpressionContext : public antlr4::ParserRuleContext {
   public:
    BitwiseXORExpressionContext(antlr4::ParserRuleContext* parent,
                                size_t invokingState);
    virtual size_t getRuleIndex() const override;
    BitwiseANDExpressionContext* bitwiseANDExpression();
    BitwiseXORExpressionContext* bitwiseXORExpression();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  BitwiseXORExpressionContext* bitwiseXORExpression();
  BitwiseXORExpressionContext* bitwiseXORExpression(int precedence);
  class BitwiseANDExpressionContext : public antlr4::ParserRuleContext {
   public:
    BitwiseANDExpressionContext(antlr4::ParserRuleContext* parent,
                                size_t invokingState);
    virtual size_t getRuleIndex() const override;
    EqualityExpressionContext* equalityExpression();
    BitwiseANDExpressionContext* bitwiseANDExpression();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  BitwiseANDExpressionContext* bitwiseANDExpression();
  BitwiseANDExpressionContext* bitwiseANDExpression(int precedence);
  class EqualityExpressionContext : public antlr4::ParserRuleContext {
   public:
    antlr4::Token* op = nullptr;
    ;
    EqualityExpressionContext(antlr4::ParserRuleContext* parent,
                              size_t invokingState);
    virtual size_t getRuleIndex() const override;
    RelationalExpressionContext* relationalExpression();
    EqualityExpressionContext* equalityExpression();
    antlr4::tree::TerminalNode* EQUAL();
    antlr4::tree::TerminalNode* NOT_EQUAL();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  EqualityExpressionContext* equalityExpression();
  EqualityExpressionContext* equalityExpression(int precedence);
  class RelationalExpressionContext : public antlr4::ParserRuleContext {
   public:
    antlr4::Token* op = nullptr;
    ;
    RelationalExpressionContext(antlr4::ParserRuleContext* parent,
                                size_t invokingState);
    virtual size_t getRuleIndex() const override;
    ShiftExpressionContext* shiftExpression();
    RelationalExpressionContext* relationalExpression();
    antlr4::tree::TerminalNode* LESS_THAN();
    antlr4::tree::TerminalNode* LESS_THAN_EQUAL();
    antlr4::tree::TerminalNode* GREATER_THAN();
    antlr4::tree::TerminalNode* GREATER_THAN_EQUAL();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  RelationalExpressionContext* relationalExpression();
  RelationalExpressionContext* relationalExpression(int precedence);
  class ShiftExpressionContext : public antlr4::ParserRuleContext {
   public:
    ShiftExpressionContext(antlr4::ParserRuleContext* parent,
                           size_t invokingState);
    virtual size_t getRuleIndex() const override;
    AdditiveExpressionContext* additiveExpression();
    ShiftExpressionContext* shiftExpression();
    antlr4::tree::TerminalNode* SHIFT_RIGHT();
    antlr4::tree::TerminalNode* SHIFT_LEFT();
    antlr4::tree::TerminalNode* SHIFT_RIGHT_ARITHMETIC();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  ShiftExpressionContext* shiftExpression();
  ShiftExpressionContext* shiftExpression(int precedence);
  class AdditiveExpressionContext : public antlr4::ParserRuleContext {
   public:
    antlr4::Token* op = nullptr;
    ;
    AdditiveExpressionContext(antlr4::ParserRuleContext* parent,
                              size_t invokingState);
    virtual size_t getRuleIndex() const override;
    MultiplicativeExpressionContext* multiplicativeExpression();
    AdditiveExpressionContext* additiveExpression();
    antlr4::tree::TerminalNode* PLUS();
    antlr4::tree::TerminalNode* MINUS();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  AdditiveExpressionContext* additiveExpression();
  AdditiveExpressionContext* additiveExpression(int precedence);
  class MultiplicativeExpressionContext : public antlr4::ParserRuleContext {
   public:
    MultiplicativeExpressionContext(antlr4::ParserRuleContext* parent,
                                    size_t invokingState);
    virtual size_t getRuleIndex() const override;
    UnaryExpressionContext* unaryExpression();
    MultiplicativeExpressionContext* multiplicativeExpression();
    antlr4::tree::TerminalNode* MULTIPLY();
    antlr4::tree::TerminalNode* DIVIDE();
    antlr4::tree::TerminalNode* MODULO();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  MultiplicativeExpressionContext* multiplicativeExpression();
  MultiplicativeExpressionContext* multiplicativeExpression(int precedence);
  class UnaryExpressionContext : public antlr4::ParserRuleContext {
   public:
    UnaryExpressionContext(antlr4::ParserRuleContext* parent,
                           size_t invokingState);
    virtual size_t getRuleIndex() const override;
    ArrayAccessContext* arrayAccess();
    antlr4::tree::TerminalNode* INCREMENT();
    UnaryExpressionContext* unaryExpression();
    antlr4::tree::TerminalNode* DECREMENT();
    antlr4::tree::TerminalNode* PLUS();
    antlr4::tree::TerminalNode* MINUS();
    antlr4::tree::TerminalNode* BITWISE_NOT();
    antlr4::tree::TerminalNode* NOT();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  UnaryExpressionContext* unaryExpression();

  class ArrayAccessContext : public antlr4::ParserRuleContext {
   public:
    ArrayAccessContext(antlr4::ParserRuleContext* parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    FieldAccessContext* fieldAccess();
    ArrayAccessContext* arrayAccess();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  ArrayAccessContext* arrayAccess();
  ArrayAccessContext* arrayAccess(int precedence);
  class FieldAccessContext : public antlr4::ParserRuleContext {
   public:
    FieldAccessContext(antlr4::ParserRuleContext* parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    PrimaryExpressionContext* primaryExpression();
    antlr4::tree::TerminalNode* IDENTIFIER();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  FieldAccessContext* fieldAccess();

  class PrimaryExpressionContext : public antlr4::ParserRuleContext {
   public:
    PrimaryExpressionContext(antlr4::ParserRuleContext* parent,
                             size_t invokingState);
    virtual size_t getRuleIndex() const override;
    HelperCallContext* helperCall();
    antlr4::tree::TerminalNode* IDENTIFIER();
    antlr4::tree::TerminalNode* DECIMAL_LITERAL();
    antlr4::tree::TerminalNode* STRING_LITERAL();
    antlr4::tree::TerminalNode* CAST_KEYWORD();
    TypeContext* type();
    ExpressionContext* expression();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  PrimaryExpressionContext* primaryExpression();

  class ForInitializationContext : public antlr4::ParserRuleContext {
   public:
    ForInitializationContext(antlr4::ParserRuleContext* parent,
                             size_t invokingState);
    virtual size_t getRuleIndex() const override;
    VariableDeclarationContext* variableDeclaration();
    ExpressionContext* expression();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  ForInitializationContext* forInitialization();

  class ForLoopContext : public antlr4::ParserRuleContext {
   public:
    ForLoopContext(antlr4::ParserRuleContext* parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode* FOR();
    ForInitializationContext* forInitialization();
    ExpressionContext* expression();
    AssignmentContext* assignment();
    StatementBlockContext* statementBlock();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  ForLoopContext* forLoop();

  class RangeSpecifierContext : public antlr4::ParserRuleContext {
   public:
    CodeStubAssemblerParser::ExpressionContext* begin = nullptr;
    ;
    CodeStubAssemblerParser::ExpressionContext* end = nullptr;
    ;
    RangeSpecifierContext(antlr4::ParserRuleContext* parent,
                          size_t invokingState);
    virtual size_t getRuleIndex() const override;
    std::vector<ExpressionContext*> expression();
    ExpressionContext* expression(size_t i);

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  RangeSpecifierContext* rangeSpecifier();

  class ForOfRangeContext : public antlr4::ParserRuleContext {
   public:
    ForOfRangeContext(antlr4::ParserRuleContext* parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    RangeSpecifierContext* rangeSpecifier();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  ForOfRangeContext* forOfRange();

  class ForOfLoopContext : public antlr4::ParserRuleContext {
   public:
    ForOfLoopContext(antlr4::ParserRuleContext* parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode* FOR();
    VariableDeclarationContext* variableDeclaration();
    ExpressionContext* expression();
    ForOfRangeContext* forOfRange();
    StatementBlockContext* statementBlock();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  ForOfLoopContext* forOfLoop();

  class ArgumentContext : public antlr4::ParserRuleContext {
   public:
    ArgumentContext(antlr4::ParserRuleContext* parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    ExpressionContext* expression();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  ArgumentContext* argument();

  class ArgumentListContext : public antlr4::ParserRuleContext {
   public:
    ArgumentListContext(antlr4::ParserRuleContext* parent,
                        size_t invokingState);
    virtual size_t getRuleIndex() const override;
    std::vector<ArgumentContext*> argument();
    ArgumentContext* argument(size_t i);

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  ArgumentListContext* argumentList();

  class HelperCallContext : public antlr4::ParserRuleContext {
   public:
    HelperCallContext(antlr4::ParserRuleContext* parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    ArgumentListContext* argumentList();
    antlr4::tree::TerminalNode* MIN();
    antlr4::tree::TerminalNode* MAX();
    antlr4::tree::TerminalNode* IDENTIFIER();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  HelperCallContext* helperCall();

  class VariableDeclarationContext : public antlr4::ParserRuleContext {
   public:
    VariableDeclarationContext(antlr4::ParserRuleContext* parent,
                               size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode* IDENTIFIER();
    TypeContext* type();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  VariableDeclarationContext* variableDeclaration();

  class VariableDeclarationWithInitializationContext
      : public antlr4::ParserRuleContext {
   public:
    VariableDeclarationWithInitializationContext(
        antlr4::ParserRuleContext* parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    VariableDeclarationContext* variableDeclaration();
    ExpressionContext* expression();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  VariableDeclarationWithInitializationContext*
  variableDeclarationWithInitialization();

  class HelperCallStatementContext : public antlr4::ParserRuleContext {
   public:
    HelperCallStatementContext(antlr4::ParserRuleContext* parent,
                               size_t invokingState);
    virtual size_t getRuleIndex() const override;
    HelperCallContext* helperCall();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  HelperCallStatementContext* helperCallStatement();

  class AssignmentContext : public antlr4::ParserRuleContext {
   public:
    AssignmentContext(antlr4::ParserRuleContext* parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode* IDENTIFIER();
    ExpressionContext* expression();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  AssignmentContext* assignment();

  class IfStatementContext : public antlr4::ParserRuleContext {
   public:
    IfStatementContext(antlr4::ParserRuleContext* parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode* IF();
    ExpressionContext* expression();
    std::vector<StatementBlockContext*> statementBlock();
    StatementBlockContext* statementBlock(size_t i);

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  IfStatementContext* ifStatement();

  class WhileLoopContext : public antlr4::ParserRuleContext {
   public:
    WhileLoopContext(antlr4::ParserRuleContext* parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode* WHILE();
    ExpressionContext* expression();
    StatementBlockContext* statementBlock();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  WhileLoopContext* whileLoop();

  class ReturnStatementContext : public antlr4::ParserRuleContext {
   public:
    ReturnStatementContext(antlr4::ParserRuleContext* parent,
                           size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode* RETURN();
    ExpressionContext* expression();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  ReturnStatementContext* returnStatement();

  class StatementContext : public antlr4::ParserRuleContext {
   public:
    StatementContext(antlr4::ParserRuleContext* parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    VariableDeclarationWithInitializationContext*
    variableDeclarationWithInitialization();
    HelperCallStatementContext* helperCallStatement();
    AssignmentContext* assignment();
    ReturnStatementContext* returnStatement();
    IfStatementContext* ifStatement();
    WhileLoopContext* whileLoop();
    ForOfLoopContext* forOfLoop();
    ForLoopContext* forLoop();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  StatementContext* statement();

  class StatementListContext : public antlr4::ParserRuleContext {
   public:
    StatementListContext(antlr4::ParserRuleContext* parent,
                         size_t invokingState);
    virtual size_t getRuleIndex() const override;
    std::vector<StatementContext*> statement();
    StatementContext* statement(size_t i);

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  StatementListContext* statementList();

  class StatementScopeContext : public antlr4::ParserRuleContext {
   public:
    StatementScopeContext(antlr4::ParserRuleContext* parent,
                          size_t invokingState);
    virtual size_t getRuleIndex() const override;
    StatementListContext* statementList();
    antlr4::tree::TerminalNode* DEFERRED();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  StatementScopeContext* statementScope();

  class StatementBlockContext : public antlr4::ParserRuleContext {
   public:
    StatementBlockContext(antlr4::ParserRuleContext* parent,
                          size_t invokingState);
    virtual size_t getRuleIndex() const override;
    StatementContext* statement();
    StatementScopeContext* statementScope();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  StatementBlockContext* statementBlock();

  class HelperBodyContext : public antlr4::ParserRuleContext {
   public:
    HelperBodyContext(antlr4::ParserRuleContext* parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    StatementScopeContext* statementScope();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  HelperBodyContext* helperBody();

  class GeneratesDeclarationContext : public antlr4::ParserRuleContext {
   public:
    GeneratesDeclarationContext(antlr4::ParserRuleContext* parent,
                                size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode* STRING_LITERAL();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  GeneratesDeclarationContext* generatesDeclaration();

  class ExtendsDeclarationContext : public antlr4::ParserRuleContext {
   public:
    ExtendsDeclarationContext(antlr4::ParserRuleContext* parent,
                              size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode* IDENTIFIER();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  ExtendsDeclarationContext* extendsDeclaration();

  class TypeDeclarationContext : public antlr4::ParserRuleContext {
   public:
    TypeDeclarationContext(antlr4::ParserRuleContext* parent,
                           size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode* IDENTIFIER();
    ExtendsDeclarationContext* extendsDeclaration();
    GeneratesDeclarationContext* generatesDeclaration();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  TypeDeclarationContext* typeDeclaration();

  class ExternalBuiltinContext : public antlr4::ParserRuleContext {
   public:
    ExternalBuiltinContext(antlr4::ParserRuleContext* parent,
                           size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode* BUILTIN();
    antlr4::tree::TerminalNode* IDENTIFIER();
    TypeListContext* typeList();
    OptionalTypeContext* optionalType();
    antlr4::tree::TerminalNode* JAVASCRIPT();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  ExternalBuiltinContext* externalBuiltin();

  class ExternalMacroContext : public antlr4::ParserRuleContext {
   public:
    ExternalMacroContext(antlr4::ParserRuleContext* parent,
                         size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode* MACRO();
    antlr4::tree::TerminalNode* IDENTIFIER();
    TypeListContext* typeList();
    OptionalTypeContext* optionalType();
    antlr4::tree::TerminalNode* STRING_LITERAL();
    antlr4::tree::TerminalNode* IMPLICIT();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  ExternalMacroContext* externalMacro();

  class ExternalRuntimeContext : public antlr4::ParserRuleContext {
   public:
    ExternalRuntimeContext(antlr4::ParserRuleContext* parent,
                           size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode* RUNTIME();
    antlr4::tree::TerminalNode* IDENTIFIER();
    TypeListContext* typeList();
    OptionalTypeContext* optionalType();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  ExternalRuntimeContext* externalRuntime();

  class BuiltinDeclarationContext : public antlr4::ParserRuleContext {
   public:
    BuiltinDeclarationContext(antlr4::ParserRuleContext* parent,
                              size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode* BUILTIN();
    antlr4::tree::TerminalNode* IDENTIFIER();
    ParameterListContext* parameterList();
    OptionalTypeContext* optionalType();
    HelperBodyContext* helperBody();
    antlr4::tree::TerminalNode* JAVASCRIPT();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  BuiltinDeclarationContext* builtinDeclaration();

  class MacroDeclarationContext : public antlr4::ParserRuleContext {
   public:
    MacroDeclarationContext(antlr4::ParserRuleContext* parent,
                            size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode* MACRO();
    antlr4::tree::TerminalNode* IDENTIFIER();
    ParameterListContext* parameterList();
    OptionalTypeContext* optionalType();
    HelperBodyContext* helperBody();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  MacroDeclarationContext* macroDeclaration();

  class VerbatimDeclarationContext : public antlr4::ParserRuleContext {
   public:
    VerbatimDeclarationContext(antlr4::ParserRuleContext* parent,
                               size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode* IDENTIFIER();
    TypeContext* type();
    antlr4::tree::TerminalNode* STRING_LITERAL();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  VerbatimDeclarationContext* verbatimDeclaration();

  class DeclarationContext : public antlr4::ParserRuleContext {
   public:
    DeclarationContext(antlr4::ParserRuleContext* parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    TypeDeclarationContext* typeDeclaration();
    BuiltinDeclarationContext* builtinDeclaration();
    MacroDeclarationContext* macroDeclaration();
    ExternalMacroContext* externalMacro();
    ExternalBuiltinContext* externalBuiltin();
    ExternalRuntimeContext* externalRuntime();
    VerbatimDeclarationContext* verbatimDeclaration();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  DeclarationContext* declaration();

  class ModuleDeclarationContext : public antlr4::ParserRuleContext {
   public:
    ModuleDeclarationContext(antlr4::ParserRuleContext* parent,
                             size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode* MODULE();
    antlr4::tree::TerminalNode* IDENTIFIER();
    std::vector<DeclarationContext*> declaration();
    DeclarationContext* declaration(size_t i);

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  ModuleDeclarationContext* moduleDeclaration();

  class FileContext : public antlr4::ParserRuleContext {
   public:
    FileContext(antlr4::ParserRuleContext* parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    std::vector<ModuleDeclarationContext*> moduleDeclaration();
    ModuleDeclarationContext* moduleDeclaration(size_t i);
    std::vector<DeclarationContext*> declaration();
    DeclarationContext* declaration(size_t i);

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  FileContext* file();

  virtual bool sempred(antlr4::RuleContext* _localctx, size_t ruleIndex,
                       size_t predicateIndex) override;
  bool logicalORExpressionSempred(LogicalORExpressionContext* _localctx,
                                  size_t predicateIndex);
  bool logicalANDExpressionSempred(LogicalANDExpressionContext* _localctx,
                                   size_t predicateIndex);
  bool bitwiseORExpressionSempred(BitwiseORExpressionContext* _localctx,
                                  size_t predicateIndex);
  bool bitwiseXORExpressionSempred(BitwiseXORExpressionContext* _localctx,
                                   size_t predicateIndex);
  bool bitwiseANDExpressionSempred(BitwiseANDExpressionContext* _localctx,
                                   size_t predicateIndex);
  bool equalityExpressionSempred(EqualityExpressionContext* _localctx,
                                 size_t predicateIndex);
  bool relationalExpressionSempred(RelationalExpressionContext* _localctx,
                                   size_t predicateIndex);
  bool shiftExpressionSempred(ShiftExpressionContext* _localctx,
                              size_t predicateIndex);
  bool additiveExpressionSempred(AdditiveExpressionContext* _localctx,
                                 size_t predicateIndex);
  bool multiplicativeExpressionSempred(
      MultiplicativeExpressionContext* _localctx, size_t predicateIndex);
  bool arrayAccessSempred(ArrayAccessContext* _localctx, size_t predicateIndex);

 private:
  static std::vector<antlr4::dfa::DFA> _decisionToDFA;
  static antlr4::atn::PredictionContextCache _sharedContextCache;
  static std::vector<std::string> _ruleNames;
  static std::vector<std::string> _tokenNames;

  static std::vector<std::string> _literalNames;
  static std::vector<std::string> _symbolicNames;
  static antlr4::dfa::Vocabulary _vocabulary;
  static antlr4::atn::ATN _atn;
  static std::vector<uint16_t> _serializedATN;

  struct Initializer {
    Initializer();
  };
  static Initializer _init;
};
