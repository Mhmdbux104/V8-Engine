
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
    BUILTIN = 10,
    FUNCTION = 11,
    VERBATIM = 12,
    MODULE = 13,
    CONTEXT = 14,
    TYPE = 15,
    STRING = 16,
    ID = 17,
    INT = 18,
    WS = 19
  };

  enum {
    RuleInit = 0,
    RuleValue = 1,
    RuleType_or_void = 2,
    RuleParameter = 3,
    RuleParameter_list = 4,
    RuleContext = 5,
    RuleVariable = 6,
    RuleExpression = 7,
    RuleArgument = 8,
    RuleArgument_list = 9,
    RuleFunction_call = 10,
    RuleStatement = 11,
    RuleFunction_body_elements = 12,
    RuleFunction_body = 13,
    RuleBuiltin_declaration = 14,
    RuleFunction_declaration = 15,
    RuleVerbatim_declaration = 16,
    RuleDeclaration = 17,
    RuleModule_declaration = 18,
    RuleFile = 19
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
  class ValueContext;
  class Type_or_voidContext;
  class ParameterContext;
  class Parameter_listContext;
  class ContextContext;
  class VariableContext;
  class ExpressionContext;
  class ArgumentContext;
  class Argument_listContext;
  class Function_callContext;
  class StatementContext;
  class Function_body_elementsContext;
  class Function_bodyContext;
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

  class ValueContext : public antlr4::ParserRuleContext {
   public:
    ValueContext(antlr4::ParserRuleContext* parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    InitContext* init();
    antlr4::tree::TerminalNode* INT();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  ValueContext* value();

  class Type_or_voidContext : public antlr4::ParserRuleContext {
   public:
    Type_or_voidContext(antlr4::ParserRuleContext* parent,
                        size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode* TYPE();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  Type_or_voidContext* type_or_void();

  class ParameterContext : public antlr4::ParserRuleContext {
   public:
    ParameterContext(antlr4::ParserRuleContext* parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode* ID();
    antlr4::tree::TerminalNode* TYPE();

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

  class VariableContext : public antlr4::ParserRuleContext {
   public:
    VariableContext(antlr4::ParserRuleContext* parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    antlr4::tree::TerminalNode* ID();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  VariableContext* variable();

  class ExpressionContext : public antlr4::ParserRuleContext {
   public:
    ExpressionContext(antlr4::ParserRuleContext* parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    VariableContext* variable();
    ContextContext* context();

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

  class StatementContext : public antlr4::ParserRuleContext {
   public:
    StatementContext(antlr4::ParserRuleContext* parent, size_t invokingState);
    virtual size_t getRuleIndex() const override;
    Function_callContext* function_call();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  StatementContext* statement();

  class Function_body_elementsContext : public antlr4::ParserRuleContext {
   public:
    Function_body_elementsContext(antlr4::ParserRuleContext* parent,
                                  size_t invokingState);
    virtual size_t getRuleIndex() const override;
    StatementContext* statement();

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  Function_body_elementsContext* function_body_elements();

  class Function_bodyContext : public antlr4::ParserRuleContext {
   public:
    Function_bodyContext(antlr4::ParserRuleContext* parent,
                         size_t invokingState);
    virtual size_t getRuleIndex() const override;
    std::vector<Function_body_elementsContext*> function_body_elements();
    Function_body_elementsContext* function_body_elements(size_t i);

    virtual void enterRule(antlr4::tree::ParseTreeListener* listener) override;
    virtual void exitRule(antlr4::tree::ParseTreeListener* listener) override;

    virtual antlrcpp::Any accept(
        antlr4::tree::ParseTreeVisitor* visitor) override;
  };

  Function_bodyContext* function_body();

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
    antlr4::tree::TerminalNode* VERBATIM();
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
