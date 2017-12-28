
// Generated from CodeStubAssembler.g4 by ANTLR 4.7

#include "CodeStubAssemblerListener.h"
#include "CodeStubAssemblerVisitor.h"

#include "CodeStubAssemblerParser.h"

using namespace antlrcpp;
using namespace antlr4;

CodeStubAssemblerParser::CodeStubAssemblerParser(TokenStream* input)
    : Parser(input) {
  _interpreter = new atn::ParserATNSimulator(this, _atn, _decisionToDFA,
                                             _sharedContextCache);
}

CodeStubAssemblerParser::~CodeStubAssemblerParser() { delete _interpreter; }

std::string CodeStubAssemblerParser::getGrammarFileName() const {
  return "CodeStubAssembler.g4";
}

const std::vector<std::string>& CodeStubAssemblerParser::getRuleNames() const {
  return _ruleNames;
}

dfa::Vocabulary& CodeStubAssemblerParser::getVocabulary() const {
  return _vocabulary;
}

//----------------- InitContext
//------------------------------------------------------------------

CodeStubAssemblerParser::InitContext::InitContext(ParserRuleContext* parent,
                                                  size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

std::vector<CodeStubAssemblerParser::ValueContext*>
CodeStubAssemblerParser::InitContext::value() {
  return getRuleContexts<CodeStubAssemblerParser::ValueContext>();
}

CodeStubAssemblerParser::ValueContext*
CodeStubAssemblerParser::InitContext::value(size_t i) {
  return getRuleContext<CodeStubAssemblerParser::ValueContext>(i);
}

size_t CodeStubAssemblerParser::InitContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleInit;
}

void CodeStubAssemblerParser::InitContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterInit(this);
}

void CodeStubAssemblerParser::InitContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitInit(this);
}

antlrcpp::Any CodeStubAssemblerParser::InitContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitInit(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::InitContext* CodeStubAssemblerParser::init() {
  InitContext* _localctx =
      _tracker.createInstance<InitContext>(_ctx, getState());
  enterRule(_localctx, 0, CodeStubAssemblerParser::RuleInit);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(40);
    match(CodeStubAssemblerParser::T__0);
    setState(41);
    value();
    setState(46);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (_la == CodeStubAssemblerParser::T__1) {
      setState(42);
      match(CodeStubAssemblerParser::T__1);
      setState(43);
      value();
      setState(48);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(49);
    match(CodeStubAssemblerParser::T__2);

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- ValueContext
//------------------------------------------------------------------

CodeStubAssemblerParser::ValueContext::ValueContext(ParserRuleContext* parent,
                                                    size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::InitContext*
CodeStubAssemblerParser::ValueContext::init() {
  return getRuleContext<CodeStubAssemblerParser::InitContext>(0);
}

tree::TerminalNode* CodeStubAssemblerParser::ValueContext::INT() {
  return getToken(CodeStubAssemblerParser::INT, 0);
}

size_t CodeStubAssemblerParser::ValueContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleValue;
}

void CodeStubAssemblerParser::ValueContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterValue(this);
}

void CodeStubAssemblerParser::ValueContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitValue(this);
}

antlrcpp::Any CodeStubAssemblerParser::ValueContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitValue(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::ValueContext* CodeStubAssemblerParser::value() {
  ValueContext* _localctx =
      _tracker.createInstance<ValueContext>(_ctx, getState());
  enterRule(_localctx, 2, CodeStubAssemblerParser::RuleValue);

  auto onExit = finally([=] { exitRule(); });
  try {
    setState(53);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case CodeStubAssemblerParser::T__0: {
        enterOuterAlt(_localctx, 1);
        setState(51);
        init();
        break;
      }

      case CodeStubAssemblerParser::INT: {
        enterOuterAlt(_localctx, 2);
        setState(52);
        match(CodeStubAssemblerParser::INT);
        break;
      }

      default:
        throw NoViableAltException(this);
    }

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- Type_or_voidContext
//------------------------------------------------------------------

CodeStubAssemblerParser::Type_or_voidContext::Type_or_voidContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

tree::TerminalNode* CodeStubAssemblerParser::Type_or_voidContext::TYPE() {
  return getToken(CodeStubAssemblerParser::TYPE, 0);
}

size_t CodeStubAssemblerParser::Type_or_voidContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleType_or_void;
}

void CodeStubAssemblerParser::Type_or_voidContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterType_or_void(this);
}

void CodeStubAssemblerParser::Type_or_voidContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitType_or_void(this);
}

antlrcpp::Any CodeStubAssemblerParser::Type_or_voidContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitType_or_void(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::Type_or_voidContext*
CodeStubAssemblerParser::type_or_void() {
  Type_or_voidContext* _localctx =
      _tracker.createInstance<Type_or_voidContext>(_ctx, getState());
  enterRule(_localctx, 4, CodeStubAssemblerParser::RuleType_or_void);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(55);
    _la = _input->LA(1);
    if (!(_la == CodeStubAssemblerParser::T__3

          || _la == CodeStubAssemblerParser::TYPE)) {
      _errHandler->recoverInline(this);
    } else {
      _errHandler->reportMatch(this);
      consume();
    }

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- ParameterContext
//------------------------------------------------------------------

CodeStubAssemblerParser::ParameterContext::ParameterContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

tree::TerminalNode* CodeStubAssemblerParser::ParameterContext::ID() {
  return getToken(CodeStubAssemblerParser::ID, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::ParameterContext::TYPE() {
  return getToken(CodeStubAssemblerParser::TYPE, 0);
}

size_t CodeStubAssemblerParser::ParameterContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleParameter;
}

void CodeStubAssemblerParser::ParameterContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterParameter(this);
}

void CodeStubAssemblerParser::ParameterContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitParameter(this);
}

antlrcpp::Any CodeStubAssemblerParser::ParameterContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitParameter(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::ParameterContext*
CodeStubAssemblerParser::parameter() {
  ParameterContext* _localctx =
      _tracker.createInstance<ParameterContext>(_ctx, getState());
  enterRule(_localctx, 6, CodeStubAssemblerParser::RuleParameter);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(57);
    match(CodeStubAssemblerParser::ID);
    setState(60);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CodeStubAssemblerParser::T__4) {
      setState(58);
      match(CodeStubAssemblerParser::T__4);
      setState(59);
      match(CodeStubAssemblerParser::TYPE);
    }

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- Parameter_listContext
//------------------------------------------------------------------

CodeStubAssemblerParser::Parameter_listContext::Parameter_listContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

std::vector<CodeStubAssemblerParser::ParameterContext*>
CodeStubAssemblerParser::Parameter_listContext::parameter() {
  return getRuleContexts<CodeStubAssemblerParser::ParameterContext>();
}

CodeStubAssemblerParser::ParameterContext*
CodeStubAssemblerParser::Parameter_listContext::parameter(size_t i) {
  return getRuleContext<CodeStubAssemblerParser::ParameterContext>(i);
}

size_t CodeStubAssemblerParser::Parameter_listContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleParameter_list;
}

void CodeStubAssemblerParser::Parameter_listContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterParameter_list(this);
}

void CodeStubAssemblerParser::Parameter_listContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitParameter_list(this);
}

antlrcpp::Any CodeStubAssemblerParser::Parameter_listContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitParameter_list(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::Parameter_listContext*
CodeStubAssemblerParser::parameter_list() {
  Parameter_listContext* _localctx =
      _tracker.createInstance<Parameter_listContext>(_ctx, getState());
  enterRule(_localctx, 8, CodeStubAssemblerParser::RuleParameter_list);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(62);
    match(CodeStubAssemblerParser::T__5);
    setState(64);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CodeStubAssemblerParser::ID) {
      setState(63);
      parameter();
    }
    setState(70);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (_la == CodeStubAssemblerParser::T__1) {
      setState(66);
      match(CodeStubAssemblerParser::T__1);
      setState(67);
      parameter();
      setState(72);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(73);
    match(CodeStubAssemblerParser::T__6);

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- ContextContext
//------------------------------------------------------------------

CodeStubAssemblerParser::ContextContext::ContextContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

tree::TerminalNode* CodeStubAssemblerParser::ContextContext::CONTEXT() {
  return getToken(CodeStubAssemblerParser::CONTEXT, 0);
}

size_t CodeStubAssemblerParser::ContextContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleContext;
}

void CodeStubAssemblerParser::ContextContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterContext(this);
}

void CodeStubAssemblerParser::ContextContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitContext(this);
}

antlrcpp::Any CodeStubAssemblerParser::ContextContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitContext(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::ContextContext* CodeStubAssemblerParser::context() {
  ContextContext* _localctx =
      _tracker.createInstance<ContextContext>(_ctx, getState());
  enterRule(_localctx, 10, CodeStubAssemblerParser::RuleContext);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(75);
    match(CodeStubAssemblerParser::CONTEXT);

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- VariableContext
//------------------------------------------------------------------

CodeStubAssemblerParser::VariableContext::VariableContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

tree::TerminalNode* CodeStubAssemblerParser::VariableContext::ID() {
  return getToken(CodeStubAssemblerParser::ID, 0);
}

size_t CodeStubAssemblerParser::VariableContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleVariable;
}

void CodeStubAssemblerParser::VariableContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterVariable(this);
}

void CodeStubAssemblerParser::VariableContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitVariable(this);
}

antlrcpp::Any CodeStubAssemblerParser::VariableContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitVariable(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::VariableContext* CodeStubAssemblerParser::variable() {
  VariableContext* _localctx =
      _tracker.createInstance<VariableContext>(_ctx, getState());
  enterRule(_localctx, 12, CodeStubAssemblerParser::RuleVariable);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(77);
    match(CodeStubAssemblerParser::ID);

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- ExpressionContext
//------------------------------------------------------------------

CodeStubAssemblerParser::ExpressionContext::ExpressionContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::VariableContext*
CodeStubAssemblerParser::ExpressionContext::variable() {
  return getRuleContext<CodeStubAssemblerParser::VariableContext>(0);
}

CodeStubAssemblerParser::ContextContext*
CodeStubAssemblerParser::ExpressionContext::context() {
  return getRuleContext<CodeStubAssemblerParser::ContextContext>(0);
}

size_t CodeStubAssemblerParser::ExpressionContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleExpression;
}

void CodeStubAssemblerParser::ExpressionContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterExpression(this);
}

void CodeStubAssemblerParser::ExpressionContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitExpression(this);
}

antlrcpp::Any CodeStubAssemblerParser::ExpressionContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitExpression(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::ExpressionContext*
CodeStubAssemblerParser::expression() {
  ExpressionContext* _localctx =
      _tracker.createInstance<ExpressionContext>(_ctx, getState());
  enterRule(_localctx, 14, CodeStubAssemblerParser::RuleExpression);

  auto onExit = finally([=] { exitRule(); });
  try {
    setState(81);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case CodeStubAssemblerParser::ID: {
        enterOuterAlt(_localctx, 1);
        setState(79);
        variable();
        break;
      }

      case CodeStubAssemblerParser::CONTEXT: {
        enterOuterAlt(_localctx, 2);
        setState(80);
        context();
        break;
      }

      default:
        throw NoViableAltException(this);
    }

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- ArgumentContext
//------------------------------------------------------------------

CodeStubAssemblerParser::ArgumentContext::ArgumentContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::ExpressionContext*
CodeStubAssemblerParser::ArgumentContext::expression() {
  return getRuleContext<CodeStubAssemblerParser::ExpressionContext>(0);
}

size_t CodeStubAssemblerParser::ArgumentContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleArgument;
}

void CodeStubAssemblerParser::ArgumentContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterArgument(this);
}

void CodeStubAssemblerParser::ArgumentContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitArgument(this);
}

antlrcpp::Any CodeStubAssemblerParser::ArgumentContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitArgument(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::ArgumentContext* CodeStubAssemblerParser::argument() {
  ArgumentContext* _localctx =
      _tracker.createInstance<ArgumentContext>(_ctx, getState());
  enterRule(_localctx, 16, CodeStubAssemblerParser::RuleArgument);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(83);
    expression();

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- Argument_listContext
//------------------------------------------------------------------

CodeStubAssemblerParser::Argument_listContext::Argument_listContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

std::vector<CodeStubAssemblerParser::ArgumentContext*>
CodeStubAssemblerParser::Argument_listContext::argument() {
  return getRuleContexts<CodeStubAssemblerParser::ArgumentContext>();
}

CodeStubAssemblerParser::ArgumentContext*
CodeStubAssemblerParser::Argument_listContext::argument(size_t i) {
  return getRuleContext<CodeStubAssemblerParser::ArgumentContext>(i);
}

size_t CodeStubAssemblerParser::Argument_listContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleArgument_list;
}

void CodeStubAssemblerParser::Argument_listContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterArgument_list(this);
}

void CodeStubAssemblerParser::Argument_listContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitArgument_list(this);
}

antlrcpp::Any CodeStubAssemblerParser::Argument_listContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitArgument_list(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::Argument_listContext*
CodeStubAssemblerParser::argument_list() {
  Argument_listContext* _localctx =
      _tracker.createInstance<Argument_listContext>(_ctx, getState());
  enterRule(_localctx, 18, CodeStubAssemblerParser::RuleArgument_list);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(85);
    match(CodeStubAssemblerParser::T__5);
    setState(87);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CodeStubAssemblerParser::CONTEXT

        || _la == CodeStubAssemblerParser::ID) {
      setState(86);
      argument();
    }
    setState(93);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (_la == CodeStubAssemblerParser::T__1) {
      setState(89);
      match(CodeStubAssemblerParser::T__1);
      setState(90);
      argument();
      setState(95);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(96);
    match(CodeStubAssemblerParser::T__6);

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- Function_callContext
//------------------------------------------------------------------

CodeStubAssemblerParser::Function_callContext::Function_callContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

tree::TerminalNode* CodeStubAssemblerParser::Function_callContext::ID() {
  return getToken(CodeStubAssemblerParser::ID, 0);
}

CodeStubAssemblerParser::Argument_listContext*
CodeStubAssemblerParser::Function_callContext::argument_list() {
  return getRuleContext<CodeStubAssemblerParser::Argument_listContext>(0);
}

size_t CodeStubAssemblerParser::Function_callContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleFunction_call;
}

void CodeStubAssemblerParser::Function_callContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterFunction_call(this);
}

void CodeStubAssemblerParser::Function_callContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitFunction_call(this);
}

antlrcpp::Any CodeStubAssemblerParser::Function_callContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitFunction_call(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::Function_callContext*
CodeStubAssemblerParser::function_call() {
  Function_callContext* _localctx =
      _tracker.createInstance<Function_callContext>(_ctx, getState());
  enterRule(_localctx, 20, CodeStubAssemblerParser::RuleFunction_call);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(98);
    match(CodeStubAssemblerParser::ID);
    setState(99);
    argument_list();

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- StatementContext
//------------------------------------------------------------------

CodeStubAssemblerParser::StatementContext::StatementContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::Function_callContext*
CodeStubAssemblerParser::StatementContext::function_call() {
  return getRuleContext<CodeStubAssemblerParser::Function_callContext>(0);
}

size_t CodeStubAssemblerParser::StatementContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleStatement;
}

void CodeStubAssemblerParser::StatementContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterStatement(this);
}

void CodeStubAssemblerParser::StatementContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitStatement(this);
}

antlrcpp::Any CodeStubAssemblerParser::StatementContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitStatement(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::StatementContext*
CodeStubAssemblerParser::statement() {
  StatementContext* _localctx =
      _tracker.createInstance<StatementContext>(_ctx, getState());
  enterRule(_localctx, 22, CodeStubAssemblerParser::RuleStatement);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(101);
    function_call();

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- Function_body_elementsContext
//------------------------------------------------------------------

CodeStubAssemblerParser::Function_body_elementsContext::
    Function_body_elementsContext(ParserRuleContext* parent,
                                  size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::StatementContext*
CodeStubAssemblerParser::Function_body_elementsContext::statement() {
  return getRuleContext<CodeStubAssemblerParser::StatementContext>(0);
}

size_t CodeStubAssemblerParser::Function_body_elementsContext::getRuleIndex()
    const {
  return CodeStubAssemblerParser::RuleFunction_body_elements;
}

void CodeStubAssemblerParser::Function_body_elementsContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr)
    parserListener->enterFunction_body_elements(this);
}

void CodeStubAssemblerParser::Function_body_elementsContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr)
    parserListener->exitFunction_body_elements(this);
}

antlrcpp::Any CodeStubAssemblerParser::Function_body_elementsContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitFunction_body_elements(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::Function_body_elementsContext*
CodeStubAssemblerParser::function_body_elements() {
  Function_body_elementsContext* _localctx =
      _tracker.createInstance<Function_body_elementsContext>(_ctx, getState());
  enterRule(_localctx, 24, CodeStubAssemblerParser::RuleFunction_body_elements);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(103);
    statement();
    setState(104);
    match(CodeStubAssemblerParser::T__7);

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- Function_bodyContext
//------------------------------------------------------------------

CodeStubAssemblerParser::Function_bodyContext::Function_bodyContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

std::vector<CodeStubAssemblerParser::Function_body_elementsContext*>
CodeStubAssemblerParser::Function_bodyContext::function_body_elements() {
  return getRuleContexts<
      CodeStubAssemblerParser::Function_body_elementsContext>();
}

CodeStubAssemblerParser::Function_body_elementsContext*
CodeStubAssemblerParser::Function_bodyContext::function_body_elements(
    size_t i) {
  return getRuleContext<CodeStubAssemblerParser::Function_body_elementsContext>(
      i);
}

size_t CodeStubAssemblerParser::Function_bodyContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleFunction_body;
}

void CodeStubAssemblerParser::Function_bodyContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterFunction_body(this);
}

void CodeStubAssemblerParser::Function_bodyContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitFunction_body(this);
}

antlrcpp::Any CodeStubAssemblerParser::Function_bodyContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitFunction_body(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::Function_bodyContext*
CodeStubAssemblerParser::function_body() {
  Function_bodyContext* _localctx =
      _tracker.createInstance<Function_bodyContext>(_ctx, getState());
  enterRule(_localctx, 26, CodeStubAssemblerParser::RuleFunction_body);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(106);
    match(CodeStubAssemblerParser::T__0);
    setState(110);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (_la == CodeStubAssemblerParser::ID) {
      setState(107);
      function_body_elements();
      setState(112);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(113);
    match(CodeStubAssemblerParser::T__2);

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- Builtin_declarationContext
//------------------------------------------------------------------

CodeStubAssemblerParser::Builtin_declarationContext::Builtin_declarationContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

tree::TerminalNode*
CodeStubAssemblerParser::Builtin_declarationContext::BUILTIN() {
  return getToken(CodeStubAssemblerParser::BUILTIN, 0);
}

CodeStubAssemblerParser::Type_or_voidContext*
CodeStubAssemblerParser::Builtin_declarationContext::type_or_void() {
  return getRuleContext<CodeStubAssemblerParser::Type_or_voidContext>(0);
}

tree::TerminalNode* CodeStubAssemblerParser::Builtin_declarationContext::ID() {
  return getToken(CodeStubAssemblerParser::ID, 0);
}

CodeStubAssemblerParser::Parameter_listContext*
CodeStubAssemblerParser::Builtin_declarationContext::parameter_list() {
  return getRuleContext<CodeStubAssemblerParser::Parameter_listContext>(0);
}

CodeStubAssemblerParser::Function_bodyContext*
CodeStubAssemblerParser::Builtin_declarationContext::function_body() {
  return getRuleContext<CodeStubAssemblerParser::Function_bodyContext>(0);
}

size_t CodeStubAssemblerParser::Builtin_declarationContext::getRuleIndex()
    const {
  return CodeStubAssemblerParser::RuleBuiltin_declaration;
}

void CodeStubAssemblerParser::Builtin_declarationContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterBuiltin_declaration(this);
}

void CodeStubAssemblerParser::Builtin_declarationContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitBuiltin_declaration(this);
}

antlrcpp::Any CodeStubAssemblerParser::Builtin_declarationContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitBuiltin_declaration(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::Builtin_declarationContext*
CodeStubAssemblerParser::builtin_declaration() {
  Builtin_declarationContext* _localctx =
      _tracker.createInstance<Builtin_declarationContext>(_ctx, getState());
  enterRule(_localctx, 28, CodeStubAssemblerParser::RuleBuiltin_declaration);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(115);
    match(CodeStubAssemblerParser::BUILTIN);
    setState(116);
    type_or_void();
    setState(117);
    match(CodeStubAssemblerParser::ID);
    setState(118);
    parameter_list();
    setState(119);
    function_body();

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- Function_declarationContext
//------------------------------------------------------------------

CodeStubAssemblerParser::Function_declarationContext::
    Function_declarationContext(ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

tree::TerminalNode*
CodeStubAssemblerParser::Function_declarationContext::FUNCTION() {
  return getToken(CodeStubAssemblerParser::FUNCTION, 0);
}

CodeStubAssemblerParser::Type_or_voidContext*
CodeStubAssemblerParser::Function_declarationContext::type_or_void() {
  return getRuleContext<CodeStubAssemblerParser::Type_or_voidContext>(0);
}

tree::TerminalNode* CodeStubAssemblerParser::Function_declarationContext::ID() {
  return getToken(CodeStubAssemblerParser::ID, 0);
}

CodeStubAssemblerParser::Parameter_listContext*
CodeStubAssemblerParser::Function_declarationContext::parameter_list() {
  return getRuleContext<CodeStubAssemblerParser::Parameter_listContext>(0);
}

CodeStubAssemblerParser::Function_bodyContext*
CodeStubAssemblerParser::Function_declarationContext::function_body() {
  return getRuleContext<CodeStubAssemblerParser::Function_bodyContext>(0);
}

size_t CodeStubAssemblerParser::Function_declarationContext::getRuleIndex()
    const {
  return CodeStubAssemblerParser::RuleFunction_declaration;
}

void CodeStubAssemblerParser::Function_declarationContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr)
    parserListener->enterFunction_declaration(this);
}

void CodeStubAssemblerParser::Function_declarationContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitFunction_declaration(this);
}

antlrcpp::Any CodeStubAssemblerParser::Function_declarationContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitFunction_declaration(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::Function_declarationContext*
CodeStubAssemblerParser::function_declaration() {
  Function_declarationContext* _localctx =
      _tracker.createInstance<Function_declarationContext>(_ctx, getState());
  enterRule(_localctx, 30, CodeStubAssemblerParser::RuleFunction_declaration);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(121);
    match(CodeStubAssemblerParser::FUNCTION);
    setState(122);
    type_or_void();
    setState(123);
    match(CodeStubAssemblerParser::ID);
    setState(124);
    parameter_list();
    setState(125);
    function_body();

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- Verbatim_declarationContext
//------------------------------------------------------------------

CodeStubAssemblerParser::Verbatim_declarationContext::
    Verbatim_declarationContext(ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

tree::TerminalNode*
CodeStubAssemblerParser::Verbatim_declarationContext::VERBATIM() {
  return getToken(CodeStubAssemblerParser::VERBATIM, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::Verbatim_declarationContext::ID() {
  return getToken(CodeStubAssemblerParser::ID, 0);
}

tree::TerminalNode*
CodeStubAssemblerParser::Verbatim_declarationContext::STRING() {
  return getToken(CodeStubAssemblerParser::STRING, 0);
}

size_t CodeStubAssemblerParser::Verbatim_declarationContext::getRuleIndex()
    const {
  return CodeStubAssemblerParser::RuleVerbatim_declaration;
}

void CodeStubAssemblerParser::Verbatim_declarationContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr)
    parserListener->enterVerbatim_declaration(this);
}

void CodeStubAssemblerParser::Verbatim_declarationContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitVerbatim_declaration(this);
}

antlrcpp::Any CodeStubAssemblerParser::Verbatim_declarationContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitVerbatim_declaration(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::Verbatim_declarationContext*
CodeStubAssemblerParser::verbatim_declaration() {
  Verbatim_declarationContext* _localctx =
      _tracker.createInstance<Verbatim_declarationContext>(_ctx, getState());
  enterRule(_localctx, 32, CodeStubAssemblerParser::RuleVerbatim_declaration);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(127);
    match(CodeStubAssemblerParser::VERBATIM);
    setState(128);
    match(CodeStubAssemblerParser::ID);
    setState(129);
    match(CodeStubAssemblerParser::T__8);
    setState(130);
    match(CodeStubAssemblerParser::STRING);
    setState(131);
    match(CodeStubAssemblerParser::T__7);

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- DeclarationContext
//------------------------------------------------------------------

CodeStubAssemblerParser::DeclarationContext::DeclarationContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::Builtin_declarationContext*
CodeStubAssemblerParser::DeclarationContext::builtin_declaration() {
  return getRuleContext<CodeStubAssemblerParser::Builtin_declarationContext>(0);
}

CodeStubAssemblerParser::Function_declarationContext*
CodeStubAssemblerParser::DeclarationContext::function_declaration() {
  return getRuleContext<CodeStubAssemblerParser::Function_declarationContext>(
      0);
}

CodeStubAssemblerParser::Verbatim_declarationContext*
CodeStubAssemblerParser::DeclarationContext::verbatim_declaration() {
  return getRuleContext<CodeStubAssemblerParser::Verbatim_declarationContext>(
      0);
}

size_t CodeStubAssemblerParser::DeclarationContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleDeclaration;
}

void CodeStubAssemblerParser::DeclarationContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterDeclaration(this);
}

void CodeStubAssemblerParser::DeclarationContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitDeclaration(this);
}

antlrcpp::Any CodeStubAssemblerParser::DeclarationContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitDeclaration(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::DeclarationContext*
CodeStubAssemblerParser::declaration() {
  DeclarationContext* _localctx =
      _tracker.createInstance<DeclarationContext>(_ctx, getState());
  enterRule(_localctx, 34, CodeStubAssemblerParser::RuleDeclaration);

  auto onExit = finally([=] { exitRule(); });
  try {
    setState(136);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case CodeStubAssemblerParser::BUILTIN: {
        enterOuterAlt(_localctx, 1);
        setState(133);
        builtin_declaration();
        break;
      }

      case CodeStubAssemblerParser::FUNCTION: {
        enterOuterAlt(_localctx, 2);
        setState(134);
        function_declaration();
        break;
      }

      case CodeStubAssemblerParser::VERBATIM: {
        enterOuterAlt(_localctx, 3);
        setState(135);
        verbatim_declaration();
        break;
      }

      default:
        throw NoViableAltException(this);
    }

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- Module_declarationContext
//------------------------------------------------------------------

CodeStubAssemblerParser::Module_declarationContext::Module_declarationContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

tree::TerminalNode*
CodeStubAssemblerParser::Module_declarationContext::MODULE() {
  return getToken(CodeStubAssemblerParser::MODULE, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::Module_declarationContext::ID() {
  return getToken(CodeStubAssemblerParser::ID, 0);
}

std::vector<CodeStubAssemblerParser::DeclarationContext*>
CodeStubAssemblerParser::Module_declarationContext::declaration() {
  return getRuleContexts<CodeStubAssemblerParser::DeclarationContext>();
}

CodeStubAssemblerParser::DeclarationContext*
CodeStubAssemblerParser::Module_declarationContext::declaration(size_t i) {
  return getRuleContext<CodeStubAssemblerParser::DeclarationContext>(i);
}

size_t CodeStubAssemblerParser::Module_declarationContext::getRuleIndex()
    const {
  return CodeStubAssemblerParser::RuleModule_declaration;
}

void CodeStubAssemblerParser::Module_declarationContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterModule_declaration(this);
}

void CodeStubAssemblerParser::Module_declarationContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitModule_declaration(this);
}

antlrcpp::Any CodeStubAssemblerParser::Module_declarationContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitModule_declaration(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::Module_declarationContext*
CodeStubAssemblerParser::module_declaration() {
  Module_declarationContext* _localctx =
      _tracker.createInstance<Module_declarationContext>(_ctx, getState());
  enterRule(_localctx, 36, CodeStubAssemblerParser::RuleModule_declaration);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(138);
    match(CodeStubAssemblerParser::MODULE);
    setState(139);
    match(CodeStubAssemblerParser::ID);
    setState(140);
    match(CodeStubAssemblerParser::T__0);
    setState(142);
    _errHandler->sync(this);
    _la = _input->LA(1);
    do {
      setState(141);
      declaration();
      setState(144);
      _errHandler->sync(this);
      _la = _input->LA(1);
    } while (
        (((_la & ~0x3fULL) == 0) &&
         ((1ULL << _la) & ((1ULL << CodeStubAssemblerParser::BUILTIN) |
                           (1ULL << CodeStubAssemblerParser::FUNCTION) |
                           (1ULL << CodeStubAssemblerParser::VERBATIM))) != 0));
    setState(146);
    match(CodeStubAssemblerParser::T__2);

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- FileContext
//------------------------------------------------------------------

CodeStubAssemblerParser::FileContext::FileContext(ParserRuleContext* parent,
                                                  size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::Module_declarationContext*
CodeStubAssemblerParser::FileContext::module_declaration() {
  return getRuleContext<CodeStubAssemblerParser::Module_declarationContext>(0);
}

std::vector<CodeStubAssemblerParser::DeclarationContext*>
CodeStubAssemblerParser::FileContext::declaration() {
  return getRuleContexts<CodeStubAssemblerParser::DeclarationContext>();
}

CodeStubAssemblerParser::DeclarationContext*
CodeStubAssemblerParser::FileContext::declaration(size_t i) {
  return getRuleContext<CodeStubAssemblerParser::DeclarationContext>(i);
}

size_t CodeStubAssemblerParser::FileContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleFile;
}

void CodeStubAssemblerParser::FileContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterFile(this);
}

void CodeStubAssemblerParser::FileContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitFile(this);
}

antlrcpp::Any CodeStubAssemblerParser::FileContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitFile(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::FileContext* CodeStubAssemblerParser::file() {
  FileContext* _localctx =
      _tracker.createInstance<FileContext>(_ctx, getState());
  enterRule(_localctx, 38, CodeStubAssemblerParser::RuleFile);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    setState(154);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case CodeStubAssemblerParser::MODULE: {
        enterOuterAlt(_localctx, 1);
        setState(148);
        module_declaration();
        break;
      }

      case CodeStubAssemblerParser::BUILTIN:
      case CodeStubAssemblerParser::FUNCTION:
      case CodeStubAssemblerParser::VERBATIM: {
        enterOuterAlt(_localctx, 2);
        setState(150);
        _errHandler->sync(this);
        _la = _input->LA(1);
        do {
          setState(149);
          declaration();
          setState(152);
          _errHandler->sync(this);
          _la = _input->LA(1);
        } while ((((_la & ~0x3fULL) == 0) &&
                  ((1ULL << _la) &
                   ((1ULL << CodeStubAssemblerParser::BUILTIN) |
                    (1ULL << CodeStubAssemblerParser::FUNCTION) |
                    (1ULL << CodeStubAssemblerParser::VERBATIM))) != 0));
        break;
      }

      default:
        throw NoViableAltException(this);
    }

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

// Static vars and initialization.
std::vector<dfa::DFA> CodeStubAssemblerParser::_decisionToDFA;
atn::PredictionContextCache CodeStubAssemblerParser::_sharedContextCache;

// We own the ATN which in turn owns the ATN states.
atn::ATN CodeStubAssemblerParser::_atn;
std::vector<uint16_t> CodeStubAssemblerParser::_serializedATN;

std::vector<std::string> CodeStubAssemblerParser::_ruleNames = {
    "init",
    "value",
    "type_or_void",
    "parameter",
    "parameter_list",
    "context",
    "variable",
    "expression",
    "argument",
    "argument_list",
    "function_call",
    "statement",
    "function_body_elements",
    "function_body",
    "builtin_declaration",
    "function_declaration",
    "verbatim_declaration",
    "declaration",
    "module_declaration",
    "file"};

std::vector<std::string> CodeStubAssemblerParser::_literalNames = {
    "",          "'{'",        "','",        "'}'",      "'void'",
    "':'",       "'('",        "')'",        "';'",      "'='",
    "'builtin'", "'function'", "'verbatim'", "'module'", "'context'"};

std::vector<std::string> CodeStubAssemblerParser::_symbolicNames = {
    "",        "",     "",       "",        "",         "",         "",
    "",        "",     "",       "BUILTIN", "FUNCTION", "VERBATIM", "MODULE",
    "CONTEXT", "TYPE", "STRING", "ID",      "INT",      "WS"};

dfa::Vocabulary CodeStubAssemblerParser::_vocabulary(_literalNames,
                                                     _symbolicNames);

std::vector<std::string> CodeStubAssemblerParser::_tokenNames;

CodeStubAssemblerParser::Initializer::Initializer() {
  for (size_t i = 0; i < _symbolicNames.size(); ++i) {
    std::string name = _vocabulary.getLiteralName(i);
    if (name.empty()) {
      name = _vocabulary.getSymbolicName(i);
    }

    if (name.empty()) {
      _tokenNames.push_back("<INVALID>");
    } else {
      _tokenNames.push_back(name);
    }
  }

  _serializedATN = {
      0x3,  0x608b, 0xa72a, 0x8133, 0xb9ed, 0x417c, 0x3be7, 0x7786, 0x5964,
      0x3,  0x15,   0x9f,   0x4,    0x2,    0x9,    0x2,    0x4,    0x3,
      0x9,  0x3,    0x4,    0x4,    0x9,    0x4,    0x4,    0x5,    0x9,
      0x5,  0x4,    0x6,    0x9,    0x6,    0x4,    0x7,    0x9,    0x7,
      0x4,  0x8,    0x9,    0x8,    0x4,    0x9,    0x9,    0x9,    0x4,
      0xa,  0x9,    0xa,    0x4,    0xb,    0x9,    0xb,    0x4,    0xc,
      0x9,  0xc,    0x4,    0xd,    0x9,    0xd,    0x4,    0xe,    0x9,
      0xe,  0x4,    0xf,    0x9,    0xf,    0x4,    0x10,   0x9,    0x10,
      0x4,  0x11,   0x9,    0x11,   0x4,    0x12,   0x9,    0x12,   0x4,
      0x13, 0x9,    0x13,   0x4,    0x14,   0x9,    0x14,   0x4,    0x15,
      0x9,  0x15,   0x3,    0x2,    0x3,    0x2,    0x3,    0x2,    0x3,
      0x2,  0x7,    0x2,    0x2f,   0xa,    0x2,    0xc,    0x2,    0xe,
      0x2,  0x32,   0xb,    0x2,    0x3,    0x2,    0x3,    0x2,    0x3,
      0x3,  0x3,    0x3,    0x5,    0x3,    0x38,   0xa,    0x3,    0x3,
      0x4,  0x3,    0x4,    0x3,    0x5,    0x3,    0x5,    0x3,    0x5,
      0x5,  0x5,    0x3f,   0xa,    0x5,    0x3,    0x6,    0x3,    0x6,
      0x5,  0x6,    0x43,   0xa,    0x6,    0x3,    0x6,    0x3,    0x6,
      0x7,  0x6,    0x47,   0xa,    0x6,    0xc,    0x6,    0xe,    0x6,
      0x4a, 0xb,    0x6,    0x3,    0x6,    0x3,    0x6,    0x3,    0x7,
      0x3,  0x7,    0x3,    0x8,    0x3,    0x8,    0x3,    0x9,    0x3,
      0x9,  0x5,    0x9,    0x54,   0xa,    0x9,    0x3,    0xa,    0x3,
      0xa,  0x3,    0xb,    0x3,    0xb,    0x5,    0xb,    0x5a,   0xa,
      0xb,  0x3,    0xb,    0x3,    0xb,    0x7,    0xb,    0x5e,   0xa,
      0xb,  0xc,    0xb,    0xe,    0xb,    0x61,   0xb,    0xb,    0x3,
      0xb,  0x3,    0xb,    0x3,    0xc,    0x3,    0xc,    0x3,    0xc,
      0x3,  0xd,    0x3,    0xd,    0x3,    0xe,    0x3,    0xe,    0x3,
      0xe,  0x3,    0xf,    0x3,    0xf,    0x7,    0xf,    0x6f,   0xa,
      0xf,  0xc,    0xf,    0xe,    0xf,    0x72,   0xb,    0xf,    0x3,
      0xf,  0x3,    0xf,    0x3,    0x10,   0x3,    0x10,   0x3,    0x10,
      0x3,  0x10,   0x3,    0x10,   0x3,    0x10,   0x3,    0x11,   0x3,
      0x11, 0x3,    0x11,   0x3,    0x11,   0x3,    0x11,   0x3,    0x11,
      0x3,  0x12,   0x3,    0x12,   0x3,    0x12,   0x3,    0x12,   0x3,
      0x12, 0x3,    0x12,   0x3,    0x13,   0x3,    0x13,   0x3,    0x13,
      0x5,  0x13,   0x8b,   0xa,    0x13,   0x3,    0x14,   0x3,    0x14,
      0x3,  0x14,   0x3,    0x14,   0x6,    0x14,   0x91,   0xa,    0x14,
      0xd,  0x14,   0xe,    0x14,   0x92,   0x3,    0x14,   0x3,    0x14,
      0x3,  0x15,   0x3,    0x15,   0x6,    0x15,   0x99,   0xa,    0x15,
      0xd,  0x15,   0xe,    0x15,   0x9a,   0x5,    0x15,   0x9d,   0xa,
      0x15, 0x3,    0x15,   0x2,    0x2,    0x16,   0x2,    0x4,    0x6,
      0x8,  0xa,    0xc,    0xe,    0x10,   0x12,   0x14,   0x16,   0x18,
      0x1a, 0x1c,   0x1e,   0x20,   0x22,   0x24,   0x26,   0x28,   0x2,
      0x3,  0x4,    0x2,    0x6,    0x6,    0x11,   0x11,   0x2,    0x98,
      0x2,  0x2a,   0x3,    0x2,    0x2,    0x2,    0x4,    0x37,   0x3,
      0x2,  0x2,    0x2,    0x6,    0x39,   0x3,    0x2,    0x2,    0x2,
      0x8,  0x3b,   0x3,    0x2,    0x2,    0x2,    0xa,    0x40,   0x3,
      0x2,  0x2,    0x2,    0xc,    0x4d,   0x3,    0x2,    0x2,    0x2,
      0xe,  0x4f,   0x3,    0x2,    0x2,    0x2,    0x10,   0x53,   0x3,
      0x2,  0x2,    0x2,    0x12,   0x55,   0x3,    0x2,    0x2,    0x2,
      0x14, 0x57,   0x3,    0x2,    0x2,    0x2,    0x16,   0x64,   0x3,
      0x2,  0x2,    0x2,    0x18,   0x67,   0x3,    0x2,    0x2,    0x2,
      0x1a, 0x69,   0x3,    0x2,    0x2,    0x2,    0x1c,   0x6c,   0x3,
      0x2,  0x2,    0x2,    0x1e,   0x75,   0x3,    0x2,    0x2,    0x2,
      0x20, 0x7b,   0x3,    0x2,    0x2,    0x2,    0x22,   0x81,   0x3,
      0x2,  0x2,    0x2,    0x24,   0x8a,   0x3,    0x2,    0x2,    0x2,
      0x26, 0x8c,   0x3,    0x2,    0x2,    0x2,    0x28,   0x9c,   0x3,
      0x2,  0x2,    0x2,    0x2a,   0x2b,   0x7,    0x3,    0x2,    0x2,
      0x2b, 0x30,   0x5,    0x4,    0x3,    0x2,    0x2c,   0x2d,   0x7,
      0x4,  0x2,    0x2,    0x2d,   0x2f,   0x5,    0x4,    0x3,    0x2,
      0x2e, 0x2c,   0x3,    0x2,    0x2,    0x2,    0x2f,   0x32,   0x3,
      0x2,  0x2,    0x2,    0x30,   0x2e,   0x3,    0x2,    0x2,    0x2,
      0x30, 0x31,   0x3,    0x2,    0x2,    0x2,    0x31,   0x33,   0x3,
      0x2,  0x2,    0x2,    0x32,   0x30,   0x3,    0x2,    0x2,    0x2,
      0x33, 0x34,   0x7,    0x5,    0x2,    0x2,    0x34,   0x3,    0x3,
      0x2,  0x2,    0x2,    0x35,   0x38,   0x5,    0x2,    0x2,    0x2,
      0x36, 0x38,   0x7,    0x14,   0x2,    0x2,    0x37,   0x35,   0x3,
      0x2,  0x2,    0x2,    0x37,   0x36,   0x3,    0x2,    0x2,    0x2,
      0x38, 0x5,    0x3,    0x2,    0x2,    0x2,    0x39,   0x3a,   0x9,
      0x2,  0x2,    0x2,    0x3a,   0x7,    0x3,    0x2,    0x2,    0x2,
      0x3b, 0x3e,   0x7,    0x13,   0x2,    0x2,    0x3c,   0x3d,   0x7,
      0x7,  0x2,    0x2,    0x3d,   0x3f,   0x7,    0x11,   0x2,    0x2,
      0x3e, 0x3c,   0x3,    0x2,    0x2,    0x2,    0x3e,   0x3f,   0x3,
      0x2,  0x2,    0x2,    0x3f,   0x9,    0x3,    0x2,    0x2,    0x2,
      0x40, 0x42,   0x7,    0x8,    0x2,    0x2,    0x41,   0x43,   0x5,
      0x8,  0x5,    0x2,    0x42,   0x41,   0x3,    0x2,    0x2,    0x2,
      0x42, 0x43,   0x3,    0x2,    0x2,    0x2,    0x43,   0x48,   0x3,
      0x2,  0x2,    0x2,    0x44,   0x45,   0x7,    0x4,    0x2,    0x2,
      0x45, 0x47,   0x5,    0x8,    0x5,    0x2,    0x46,   0x44,   0x3,
      0x2,  0x2,    0x2,    0x47,   0x4a,   0x3,    0x2,    0x2,    0x2,
      0x48, 0x46,   0x3,    0x2,    0x2,    0x2,    0x48,   0x49,   0x3,
      0x2,  0x2,    0x2,    0x49,   0x4b,   0x3,    0x2,    0x2,    0x2,
      0x4a, 0x48,   0x3,    0x2,    0x2,    0x2,    0x4b,   0x4c,   0x7,
      0x9,  0x2,    0x2,    0x4c,   0xb,    0x3,    0x2,    0x2,    0x2,
      0x4d, 0x4e,   0x7,    0x10,   0x2,    0x2,    0x4e,   0xd,    0x3,
      0x2,  0x2,    0x2,    0x4f,   0x50,   0x7,    0x13,   0x2,    0x2,
      0x50, 0xf,    0x3,    0x2,    0x2,    0x2,    0x51,   0x54,   0x5,
      0xe,  0x8,    0x2,    0x52,   0x54,   0x5,    0xc,    0x7,    0x2,
      0x53, 0x51,   0x3,    0x2,    0x2,    0x2,    0x53,   0x52,   0x3,
      0x2,  0x2,    0x2,    0x54,   0x11,   0x3,    0x2,    0x2,    0x2,
      0x55, 0x56,   0x5,    0x10,   0x9,    0x2,    0x56,   0x13,   0x3,
      0x2,  0x2,    0x2,    0x57,   0x59,   0x7,    0x8,    0x2,    0x2,
      0x58, 0x5a,   0x5,    0x12,   0xa,    0x2,    0x59,   0x58,   0x3,
      0x2,  0x2,    0x2,    0x59,   0x5a,   0x3,    0x2,    0x2,    0x2,
      0x5a, 0x5f,   0x3,    0x2,    0x2,    0x2,    0x5b,   0x5c,   0x7,
      0x4,  0x2,    0x2,    0x5c,   0x5e,   0x5,    0x12,   0xa,    0x2,
      0x5d, 0x5b,   0x3,    0x2,    0x2,    0x2,    0x5e,   0x61,   0x3,
      0x2,  0x2,    0x2,    0x5f,   0x5d,   0x3,    0x2,    0x2,    0x2,
      0x5f, 0x60,   0x3,    0x2,    0x2,    0x2,    0x60,   0x62,   0x3,
      0x2,  0x2,    0x2,    0x61,   0x5f,   0x3,    0x2,    0x2,    0x2,
      0x62, 0x63,   0x7,    0x9,    0x2,    0x2,    0x63,   0x15,   0x3,
      0x2,  0x2,    0x2,    0x64,   0x65,   0x7,    0x13,   0x2,    0x2,
      0x65, 0x66,   0x5,    0x14,   0xb,    0x2,    0x66,   0x17,   0x3,
      0x2,  0x2,    0x2,    0x67,   0x68,   0x5,    0x16,   0xc,    0x2,
      0x68, 0x19,   0x3,    0x2,    0x2,    0x2,    0x69,   0x6a,   0x5,
      0x18, 0xd,    0x2,    0x6a,   0x6b,   0x7,    0xa,    0x2,    0x2,
      0x6b, 0x1b,   0x3,    0x2,    0x2,    0x2,    0x6c,   0x70,   0x7,
      0x3,  0x2,    0x2,    0x6d,   0x6f,   0x5,    0x1a,   0xe,    0x2,
      0x6e, 0x6d,   0x3,    0x2,    0x2,    0x2,    0x6f,   0x72,   0x3,
      0x2,  0x2,    0x2,    0x70,   0x6e,   0x3,    0x2,    0x2,    0x2,
      0x70, 0x71,   0x3,    0x2,    0x2,    0x2,    0x71,   0x73,   0x3,
      0x2,  0x2,    0x2,    0x72,   0x70,   0x3,    0x2,    0x2,    0x2,
      0x73, 0x74,   0x7,    0x5,    0x2,    0x2,    0x74,   0x1d,   0x3,
      0x2,  0x2,    0x2,    0x75,   0x76,   0x7,    0xc,    0x2,    0x2,
      0x76, 0x77,   0x5,    0x6,    0x4,    0x2,    0x77,   0x78,   0x7,
      0x13, 0x2,    0x2,    0x78,   0x79,   0x5,    0xa,    0x6,    0x2,
      0x79, 0x7a,   0x5,    0x1c,   0xf,    0x2,    0x7a,   0x1f,   0x3,
      0x2,  0x2,    0x2,    0x7b,   0x7c,   0x7,    0xd,    0x2,    0x2,
      0x7c, 0x7d,   0x5,    0x6,    0x4,    0x2,    0x7d,   0x7e,   0x7,
      0x13, 0x2,    0x2,    0x7e,   0x7f,   0x5,    0xa,    0x6,    0x2,
      0x7f, 0x80,   0x5,    0x1c,   0xf,    0x2,    0x80,   0x21,   0x3,
      0x2,  0x2,    0x2,    0x81,   0x82,   0x7,    0xe,    0x2,    0x2,
      0x82, 0x83,   0x7,    0x13,   0x2,    0x2,    0x83,   0x84,   0x7,
      0xb,  0x2,    0x2,    0x84,   0x85,   0x7,    0x12,   0x2,    0x2,
      0x85, 0x86,   0x7,    0xa,    0x2,    0x2,    0x86,   0x23,   0x3,
      0x2,  0x2,    0x2,    0x87,   0x8b,   0x5,    0x1e,   0x10,   0x2,
      0x88, 0x8b,   0x5,    0x20,   0x11,   0x2,    0x89,   0x8b,   0x5,
      0x22, 0x12,   0x2,    0x8a,   0x87,   0x3,    0x2,    0x2,    0x2,
      0x8a, 0x88,   0x3,    0x2,    0x2,    0x2,    0x8a,   0x89,   0x3,
      0x2,  0x2,    0x2,    0x8b,   0x25,   0x3,    0x2,    0x2,    0x2,
      0x8c, 0x8d,   0x7,    0xf,    0x2,    0x2,    0x8d,   0x8e,   0x7,
      0x13, 0x2,    0x2,    0x8e,   0x90,   0x7,    0x3,    0x2,    0x2,
      0x8f, 0x91,   0x5,    0x24,   0x13,   0x2,    0x90,   0x8f,   0x3,
      0x2,  0x2,    0x2,    0x91,   0x92,   0x3,    0x2,    0x2,    0x2,
      0x92, 0x90,   0x3,    0x2,    0x2,    0x2,    0x92,   0x93,   0x3,
      0x2,  0x2,    0x2,    0x93,   0x94,   0x3,    0x2,    0x2,    0x2,
      0x94, 0x95,   0x7,    0x5,    0x2,    0x2,    0x95,   0x27,   0x3,
      0x2,  0x2,    0x2,    0x96,   0x9d,   0x5,    0x26,   0x14,   0x2,
      0x97, 0x99,   0x5,    0x24,   0x13,   0x2,    0x98,   0x97,   0x3,
      0x2,  0x2,    0x2,    0x99,   0x9a,   0x3,    0x2,    0x2,    0x2,
      0x9a, 0x98,   0x3,    0x2,    0x2,    0x2,    0x9a,   0x9b,   0x3,
      0x2,  0x2,    0x2,    0x9b,   0x9d,   0x3,    0x2,    0x2,    0x2,
      0x9c, 0x96,   0x3,    0x2,    0x2,    0x2,    0x9c,   0x98,   0x3,
      0x2,  0x2,    0x2,    0x9d,   0x29,   0x3,    0x2,    0x2,    0x2,
      0xf,  0x30,   0x37,   0x3e,   0x42,   0x48,   0x53,   0x59,   0x5f,
      0x70, 0x8a,   0x92,   0x9a,   0x9c,
  };

  atn::ATNDeserializer deserializer;
  _atn = deserializer.deserialize(_serializedATN);

  size_t count = _atn.getNumberOfDecisions();
  _decisionToDFA.reserve(count);
  for (size_t i = 0; i < count; i++) {
    _decisionToDFA.emplace_back(_atn.getDecisionState(i), i);
  }
}

CodeStubAssemblerParser::Initializer CodeStubAssemblerParser::_init;
