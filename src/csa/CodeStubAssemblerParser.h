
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
    BUILTIN = 12,
    FUNCTION = 13,
    MODULE = 14,
    CONTEXT = 15,
    VOID_TYPE = 16,
    VERBATIM_TYPE = 17,
    TAGGED_TYPE = 18,
    CONTEXT_TYPE = 19,
    OBJECT_TYPE = 20,
    BOOL_TYPE = 21,
    TYPE = 22,
    STRING = 23,
    ID = 24,
    INT = 25,
    WS = 26
  };

  enum {
    RuleInit = 0,
    RuleType = 1,
    RuleType_list = 2,
    RuleType_or_void = 3,
    RuleNon_void_ignore = 4,
    RuleParameter = 5,
    RuleParameter_list = 6,
    RuleContext = 7,
    RuleValue = 8,
    RuleExpression = 9,
    RuleArgument = 10,
    RuleArgument_list = 11,
    RuleFunction_call = 12,
    RuleVariable_declaration = 13,
    RuleIf_statement = 14,
    RuleFunction_call_statement = 15,
    RuleAssignment = 16,
    RuleStatement = 17,
    RuleStatement_list = 18,
    RuleStatement_scope = 19,
    RuleFunction_body = 20,
    RuleExternal_builtin = 21,
    RuleExternal_function = 22,
    RuleBuiltin_declaration = 23,
    RuleFunction_declaration = 24,
    RuleVerbatim_declaration = 25,
    RuleDeclaration = 26,
    RuleModule_declaration = 27,
    RuleFile = 28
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

  class InitContext;
  class TypeContext;
  class Type_listContext;
  class Type_or_voidContext;
  class Non_void_ignoreContext;
  class ParameterContext;
  class Parameter_listContext;
  class ContextContext;
  class ValueContext;
  class ExpressionContext;
  class ArgumentContext;
  class Argument_listContext;
  class Function_callContext;
  class Variable_declarationContext;
  class If_statementContext;
  class Function_call_statementContext;
  class AssignmentContext;
  class StatementContext;
  class Statement_listContext;
  class Statement_scopeContext;
  class Function_bodyContext;
  class External_builtinContext;
  class External_functionContext;
  class Builtin_declarationContext;
  class Function_declarationContext;
  class Verbatim_declarationContext;
  class DeclarationContext;
  class Module_declarationContext;
  class FileContext;

  class InitContext : public antlr4::ParserRuleContext {
   public:
    InitContext(antlr4::ParserRuleContext* parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    std::vector<ValueContext*> value();
    ValueContext* value(size_t i);

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  InitContext* init();

  class TypeContext : public antlr4::ParserRuleContext {
   public:
    TypeContext(antlr4::ParserRuleContext* parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode* TAGGED_TYPE();
    antlr4::tree::TerminalNode* OBJECT_TYPE();
    antlr4::tree::TerminalNode* CONTEXT_TYPE();
    antlr4::tree::TerminalNode* BOOL_TYPE();
    antlr4::tree::TerminalNode* VERBATIM_TYPE();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  TypeContext* type();

  class Type_listContext : public antlr4::ParserRuleContext {
   public:
    Type_listContext(antlr4::ParserRuleContext* parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    std::vector<TypeContext*> type();
    TypeContext* type(size_t i);

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  Type_listContext* type_list();

  class Type_or_voidContext : public antlr4::ParserRuleContext {
   public:
    Type_or_voidContext(antlr4::ParserRuleContext* parent,
                        size_t invokingState);
    virtual size_t getRuleIndex() const override;
    TypeContext* type();
    antlr4::tree::TerminalNode* VOID_TYPE();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  Type_or_voidContext* type_or_void();

  class Non_void_ignoreContext : public antlr4::ParserRuleContext {
   public:
    Non_void_ignoreContext(antlr4::ParserRuleContext* parent,
                           size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode* VOID_TYPE();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  Non_void_ignoreContext* non_void_ignore();

  class ParameterContext : public antlr4::ParserRuleContext {
   public:
    ParameterContext(antlr4::ParserRuleContext* parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode* ID();
    TypeContext* type();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  ParameterContext* parameter();

  class Parameter_listContext : public antlr4::ParserRuleContext {
   public:
    Parameter_listContext(antlr4::ParserRuleContext* parent,
                          size_t invokingState);
    virtual size_t getRuleIndex() const override;
    std::vector<ParameterContext*> parameter();
    ParameterContext* parameter(size_t i);

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  Parameter_listContext* parameter_list();

  class ContextContext : public antlr4::ParserRuleContext {
   public:
    ContextContext(antlr4::ParserRuleContext* parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode* CONTEXT();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  ContextContext* context();

  class ValueContext : public antlr4::ParserRuleContext {
   public:
    ValueContext(antlr4::ParserRuleContext* parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode* ID();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  ValueContext* value();

  class ExpressionContext : public antlr4::ParserRuleContext {
   public:
    ExpressionContext(antlr4::ParserRuleContext* parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    ValueContext* value();
    ContextContext* context();
    Function_callContext* function_call();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  ExpressionContext* expression();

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

  class Argument_listContext : public antlr4::ParserRuleContext {
   public:
    Argument_listContext(antlr4::ParserRuleContext* parent,
                         size_t invokingState);
    virtual size_t getRuleIndex() const override;
    std::vector<ArgumentContext*> argument();
    ArgumentContext* argument(size_t i);

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  Argument_listContext* argument_list();

  class Function_callContext : public antlr4::ParserRuleContext {
   public:
    Function_callContext(antlr4::ParserRuleContext* parent,
                         size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode* ID();
    Argument_listContext* argument_list();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  Function_callContext* function_call();

  class Variable_declarationContext : public antlr4::ParserRuleContext {
   public:
    Variable_declarationContext(antlr4::ParserRuleContext* parent,
                                size_t invokingState);
    virtual size_t getRuleIndex() const override;
    TypeContext* type();
    antlr4::tree::TerminalNode* ID();
    ExpressionContext* expression();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  Variable_declarationContext* variable_declaration();

  class If_statementContext : public antlr4::ParserRuleContext {
   public:
    If_statementContext(antlr4::ParserRuleContext* parent,
                        size_t invokingState);
    virtual size_t getRuleIndex() const override;
    ExpressionContext* expression();
    std::vector<Statement_scopeContext*> statement_scope();
    Statement_scopeContext* statement_scope(size_t i);

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  If_statementContext* if_statement();

  class Function_call_statementContext : public antlr4::ParserRuleContext {
   public:
    Function_call_statementContext(antlr4::ParserRuleContext* parent,
                                   size_t invokingState);
    virtual size_t getRuleIndex() const override;
    Function_callContext* function_call();
    Non_void_ignoreContext* non_void_ignore();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  Function_call_statementContext* function_call_statement();

  class AssignmentContext : public antlr4::ParserRuleContext {
   public:
    AssignmentContext(antlr4::ParserRuleContext* parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode* ID();
    ExpressionContext* expression();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  AssignmentContext* assignment();

  class StatementContext : public antlr4::ParserRuleContext {
   public:
    StatementContext(antlr4::ParserRuleContext* parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    Function_call_statementContext* function_call_statement();
    Variable_declarationContext* variable_declaration();
    AssignmentContext* assignment();
    If_statementContext* if_statement();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  StatementContext* statement();

  class Statement_listContext : public antlr4::ParserRuleContext {
   public:
    Statement_listContext(antlr4::ParserRuleContext* parent,
                          size_t invokingState);
    virtual size_t getRuleIndex() const override;
    std::vector<StatementContext*> statement();
    StatementContext* statement(size_t i);

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  Statement_listContext* statement_list();

  class Statement_scopeContext : public antlr4::ParserRuleContext {
   public:
    Statement_scopeContext(antlr4::ParserRuleContext* parent,
                           size_t invokingState);
    virtual size_t getRuleIndex() const override;
    Statement_listContext* statement_list();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  Statement_scopeContext* statement_scope();

  class Function_bodyContext : public antlr4::ParserRuleContext {
   public:
    Function_bodyContext(antlr4::ParserRuleContext* parent,
                         size_t invokingState);
    virtual size_t getRuleIndex() const override;
    Statement_scopeContext* statement_scope();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  Function_bodyContext* function_body();

  class External_builtinContext : public antlr4::ParserRuleContext {
   public:
    External_builtinContext(antlr4::ParserRuleContext* parent,
                            size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode* BUILTIN();
    Type_or_voidContext* type_or_void();
    antlr4::tree::TerminalNode* ID();
    Type_listContext* type_list();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  External_builtinContext* external_builtin();

  class External_functionContext : public antlr4::ParserRuleContext {
   public:
    External_functionContext(antlr4::ParserRuleContext* parent,
                             size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode* FUNCTION();
    Type_or_voidContext* type_or_void();
    antlr4::tree::TerminalNode* ID();
    Type_listContext* type_list();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  External_functionContext* external_function();

  class Builtin_declarationContext : public antlr4::ParserRuleContext {
   public:
    Builtin_declarationContext(antlr4::ParserRuleContext* parent,
                               size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode* BUILTIN();
    Type_or_voidContext* type_or_void();
    antlr4::tree::TerminalNode* ID();
    Parameter_listContext* parameter_list();
    Function_bodyContext* function_body();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  Builtin_declarationContext* builtin_declaration();

  class Function_declarationContext : public antlr4::ParserRuleContext {
   public:
    Function_declarationContext(antlr4::ParserRuleContext* parent,
                                size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode* FUNCTION();
    Type_or_voidContext* type_or_void();
    antlr4::tree::TerminalNode* ID();
    Parameter_listContext* parameter_list();
    Function_bodyContext* function_body();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  Function_declarationContext* function_declaration();

  class Verbatim_declarationContext : public antlr4::ParserRuleContext {
   public:
    Verbatim_declarationContext(antlr4::ParserRuleContext* parent,
                                size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode* VERBATIM_TYPE();
    antlr4::tree::TerminalNode* ID();
    antlr4::tree::TerminalNode* STRING();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  Verbatim_declarationContext* verbatim_declaration();

  class DeclarationContext : public antlr4::ParserRuleContext {
   public:
    DeclarationContext(antlr4::ParserRuleContext* parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    Builtin_declarationContext* builtin_declaration();
    Function_declarationContext* function_declaration();
    External_functionContext* external_function();
    External_builtinContext* external_builtin();
    Verbatim_declarationContext* verbatim_declaration();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  DeclarationContext* declaration();

  class Module_declarationContext : public antlr4::ParserRuleContext {
   public:
    Module_declarationContext(antlr4::ParserRuleContext* parent,
                              size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode* MODULE();
    antlr4::tree::TerminalNode* ID();
    std::vector<DeclarationContext*> declaration();
    DeclarationContext* declaration(size_t i);

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  Module_declarationContext* module_declaration();

  class FileContext : public antlr4::ParserRuleContext {
   public:
    FileContext(antlr4::ParserRuleContext* parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    Module_declarationContext* module_declaration();
    std::vector<DeclarationContext*> declaration();
    DeclarationContext* declaration(size_t i);

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  FileContext* file();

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
