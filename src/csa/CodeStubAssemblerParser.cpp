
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
    setState(58);
    match(CodeStubAssemblerParser::T__0);
    setState(59);
    value();
    setState(64);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (_la == CodeStubAssemblerParser::T__1) {
      setState(60);
      match(CodeStubAssemblerParser::T__1);
      setState(61);
      value();
      setState(66);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(67);
    match(CodeStubAssemblerParser::T__2);

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- TypeContext
//------------------------------------------------------------------

CodeStubAssemblerParser::TypeContext::TypeContext(ParserRuleContext* parent,
                                                  size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

tree::TerminalNode* CodeStubAssemblerParser::TypeContext::TAGGED_TYPE() {
  return getToken(CodeStubAssemblerParser::TAGGED_TYPE, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::TypeContext::OBJECT_TYPE() {
  return getToken(CodeStubAssemblerParser::OBJECT_TYPE, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::TypeContext::CONTEXT_TYPE() {
  return getToken(CodeStubAssemblerParser::CONTEXT_TYPE, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::TypeContext::BOOL_TYPE() {
  return getToken(CodeStubAssemblerParser::BOOL_TYPE, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::TypeContext::VERBATIM_TYPE() {
  return getToken(CodeStubAssemblerParser::VERBATIM_TYPE, 0);
}

size_t CodeStubAssemblerParser::TypeContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleType;
}

void CodeStubAssemblerParser::TypeContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterType(this);
}

void CodeStubAssemblerParser::TypeContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitType(this);
}

antlrcpp::Any CodeStubAssemblerParser::TypeContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitType(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::TypeContext* CodeStubAssemblerParser::type() {
  TypeContext* _localctx =
      _tracker.createInstance<TypeContext>(_ctx, getState());
  enterRule(_localctx, 2, CodeStubAssemblerParser::RuleType);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(69);
    _la = _input->LA(1);
    if (!((((_la & ~0x3fULL) == 0) &&
           ((1ULL << _la) & ((1ULL << CodeStubAssemblerParser::VERBATIM_TYPE) |
                             (1ULL << CodeStubAssemblerParser::TAGGED_TYPE) |
                             (1ULL << CodeStubAssemblerParser::CONTEXT_TYPE) |
                             (1ULL << CodeStubAssemblerParser::OBJECT_TYPE) |
                             (1ULL << CodeStubAssemblerParser::BOOL_TYPE))) !=
               0))) {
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

//----------------- Type_listContext
//------------------------------------------------------------------

CodeStubAssemblerParser::Type_listContext::Type_listContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

std::vector<CodeStubAssemblerParser::TypeContext*>
CodeStubAssemblerParser::Type_listContext::type() {
  return getRuleContexts<CodeStubAssemblerParser::TypeContext>();
}

CodeStubAssemblerParser::TypeContext*
CodeStubAssemblerParser::Type_listContext::type(size_t i) {
  return getRuleContext<CodeStubAssemblerParser::TypeContext>(i);
}

size_t CodeStubAssemblerParser::Type_listContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleType_list;
}

void CodeStubAssemblerParser::Type_listContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterType_list(this);
}

void CodeStubAssemblerParser::Type_listContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitType_list(this);
}

antlrcpp::Any CodeStubAssemblerParser::Type_listContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitType_list(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::Type_listContext*
CodeStubAssemblerParser::type_list() {
  Type_listContext* _localctx =
      _tracker.createInstance<Type_listContext>(_ctx, getState());
  enterRule(_localctx, 4, CodeStubAssemblerParser::RuleType_list);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(71);
    match(CodeStubAssemblerParser::T__3);
    setState(73);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if ((((_la & ~0x3fULL) == 0) &&
         ((1ULL << _la) & ((1ULL << CodeStubAssemblerParser::VERBATIM_TYPE) |
                           (1ULL << CodeStubAssemblerParser::TAGGED_TYPE) |
                           (1ULL << CodeStubAssemblerParser::CONTEXT_TYPE) |
                           (1ULL << CodeStubAssemblerParser::OBJECT_TYPE) |
                           (1ULL << CodeStubAssemblerParser::BOOL_TYPE))) !=
             0)) {
      setState(72);
      type();
    }
    setState(79);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (_la == CodeStubAssemblerParser::T__1) {
      setState(75);
      match(CodeStubAssemblerParser::T__1);
      setState(76);
      type();
      setState(81);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(82);
    match(CodeStubAssemblerParser::T__4);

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

CodeStubAssemblerParser::TypeContext*
CodeStubAssemblerParser::Type_or_voidContext::type() {
  return getRuleContext<CodeStubAssemblerParser::TypeContext>(0);
}

tree::TerminalNode* CodeStubAssemblerParser::Type_or_voidContext::VOID_TYPE() {
  return getToken(CodeStubAssemblerParser::VOID_TYPE, 0);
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
  enterRule(_localctx, 6, CodeStubAssemblerParser::RuleType_or_void);

  auto onExit = finally([=] { exitRule(); });
  try {
    setState(86);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case CodeStubAssemblerParser::VERBATIM_TYPE:
      case CodeStubAssemblerParser::TAGGED_TYPE:
      case CodeStubAssemblerParser::CONTEXT_TYPE:
      case CodeStubAssemblerParser::OBJECT_TYPE:
      case CodeStubAssemblerParser::BOOL_TYPE: {
        enterOuterAlt(_localctx, 1);
        setState(84);
        type();
        break;
      }

      case CodeStubAssemblerParser::VOID_TYPE: {
        enterOuterAlt(_localctx, 2);
        setState(85);
        match(CodeStubAssemblerParser::VOID_TYPE);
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

//----------------- Non_void_ignoreContext
//------------------------------------------------------------------

CodeStubAssemblerParser::Non_void_ignoreContext::Non_void_ignoreContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

tree::TerminalNode*
CodeStubAssemblerParser::Non_void_ignoreContext::VOID_TYPE() {
  return getToken(CodeStubAssemblerParser::VOID_TYPE, 0);
}

size_t CodeStubAssemblerParser::Non_void_ignoreContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleNon_void_ignore;
}

void CodeStubAssemblerParser::Non_void_ignoreContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterNon_void_ignore(this);
}

void CodeStubAssemblerParser::Non_void_ignoreContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitNon_void_ignore(this);
}

antlrcpp::Any CodeStubAssemblerParser::Non_void_ignoreContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitNon_void_ignore(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::Non_void_ignoreContext*
CodeStubAssemblerParser::non_void_ignore() {
  Non_void_ignoreContext* _localctx =
      _tracker.createInstance<Non_void_ignoreContext>(_ctx, getState());
  enterRule(_localctx, 8, CodeStubAssemblerParser::RuleNon_void_ignore);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(88);
    match(CodeStubAssemblerParser::T__3);
    setState(89);
    match(CodeStubAssemblerParser::VOID_TYPE);
    setState(90);
    match(CodeStubAssemblerParser::T__4);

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

CodeStubAssemblerParser::TypeContext*
CodeStubAssemblerParser::ParameterContext::type() {
  return getRuleContext<CodeStubAssemblerParser::TypeContext>(0);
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
  enterRule(_localctx, 10, CodeStubAssemblerParser::RuleParameter);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(92);
    match(CodeStubAssemblerParser::ID);
    setState(95);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CodeStubAssemblerParser::T__5) {
      setState(93);
      match(CodeStubAssemblerParser::T__5);
      setState(94);
      type();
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
  enterRule(_localctx, 12, CodeStubAssemblerParser::RuleParameter_list);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(97);
    match(CodeStubAssemblerParser::T__3);
    setState(99);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CodeStubAssemblerParser::ID) {
      setState(98);
      parameter();
    }
    setState(105);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (_la == CodeStubAssemblerParser::T__1) {
      setState(101);
      match(CodeStubAssemblerParser::T__1);
      setState(102);
      parameter();
      setState(107);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(108);
    match(CodeStubAssemblerParser::T__4);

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
  enterRule(_localctx, 14, CodeStubAssemblerParser::RuleContext);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(110);
    match(CodeStubAssemblerParser::CONTEXT);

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

tree::TerminalNode* CodeStubAssemblerParser::ValueContext::ID() {
  return getToken(CodeStubAssemblerParser::ID, 0);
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
  enterRule(_localctx, 16, CodeStubAssemblerParser::RuleValue);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(112);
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

CodeStubAssemblerParser::ValueContext*
CodeStubAssemblerParser::ExpressionContext::value() {
  return getRuleContext<CodeStubAssemblerParser::ValueContext>(0);
}

CodeStubAssemblerParser::ContextContext*
CodeStubAssemblerParser::ExpressionContext::context() {
  return getRuleContext<CodeStubAssemblerParser::ContextContext>(0);
}

CodeStubAssemblerParser::Function_callContext*
CodeStubAssemblerParser::ExpressionContext::function_call() {
  return getRuleContext<CodeStubAssemblerParser::Function_callContext>(0);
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
  enterRule(_localctx, 18, CodeStubAssemblerParser::RuleExpression);

  auto onExit = finally([=] { exitRule(); });
  try {
    setState(117);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
        _input, 7, _ctx)) {
      case 1: {
        enterOuterAlt(_localctx, 1);
        setState(114);
        value();
        break;
      }

      case 2: {
        enterOuterAlt(_localctx, 2);
        setState(115);
        context();
        break;
      }

      case 3: {
        enterOuterAlt(_localctx, 3);
        setState(116);
        function_call();
        break;
      }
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
  enterRule(_localctx, 20, CodeStubAssemblerParser::RuleArgument);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(119);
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
  enterRule(_localctx, 22, CodeStubAssemblerParser::RuleArgument_list);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(121);
    match(CodeStubAssemblerParser::T__3);
    setState(123);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CodeStubAssemblerParser::CONTEXT

        || _la == CodeStubAssemblerParser::ID) {
      setState(122);
      argument();
    }
    setState(129);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (_la == CodeStubAssemblerParser::T__1) {
      setState(125);
      match(CodeStubAssemblerParser::T__1);
      setState(126);
      argument();
      setState(131);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(132);
    match(CodeStubAssemblerParser::T__4);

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
  enterRule(_localctx, 24, CodeStubAssemblerParser::RuleFunction_call);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(134);
    match(CodeStubAssemblerParser::ID);
    setState(135);
    argument_list();

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- Variable_declarationContext
//------------------------------------------------------------------

CodeStubAssemblerParser::Variable_declarationContext::
    Variable_declarationContext(ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::TypeContext*
CodeStubAssemblerParser::Variable_declarationContext::type() {
  return getRuleContext<CodeStubAssemblerParser::TypeContext>(0);
}

tree::TerminalNode* CodeStubAssemblerParser::Variable_declarationContext::ID() {
  return getToken(CodeStubAssemblerParser::ID, 0);
}

CodeStubAssemblerParser::ExpressionContext*
CodeStubAssemblerParser::Variable_declarationContext::expression() {
  return getRuleContext<CodeStubAssemblerParser::ExpressionContext>(0);
}

size_t CodeStubAssemblerParser::Variable_declarationContext::getRuleIndex()
    const {
  return CodeStubAssemblerParser::RuleVariable_declaration;
}

void CodeStubAssemblerParser::Variable_declarationContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr)
    parserListener->enterVariable_declaration(this);
}

void CodeStubAssemblerParser::Variable_declarationContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitVariable_declaration(this);
}

antlrcpp::Any CodeStubAssemblerParser::Variable_declarationContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitVariable_declaration(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::Variable_declarationContext*
CodeStubAssemblerParser::variable_declaration() {
  Variable_declarationContext* _localctx =
      _tracker.createInstance<Variable_declarationContext>(_ctx, getState());
  enterRule(_localctx, 26, CodeStubAssemblerParser::RuleVariable_declaration);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(137);
    type();
    setState(138);
    match(CodeStubAssemblerParser::ID);
    setState(141);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CodeStubAssemblerParser::T__6) {
      setState(139);
      match(CodeStubAssemblerParser::T__6);
      setState(140);
      expression();
    }

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- If_statementContext
//------------------------------------------------------------------

CodeStubAssemblerParser::If_statementContext::If_statementContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::ExpressionContext*
CodeStubAssemblerParser::If_statementContext::expression() {
  return getRuleContext<CodeStubAssemblerParser::ExpressionContext>(0);
}

std::vector<CodeStubAssemblerParser::Statement_scopeContext*>
CodeStubAssemblerParser::If_statementContext::statement_scope() {
  return getRuleContexts<CodeStubAssemblerParser::Statement_scopeContext>();
}

CodeStubAssemblerParser::Statement_scopeContext*
CodeStubAssemblerParser::If_statementContext::statement_scope(size_t i) {
  return getRuleContext<CodeStubAssemblerParser::Statement_scopeContext>(i);
}

size_t CodeStubAssemblerParser::If_statementContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleIf_statement;
}

void CodeStubAssemblerParser::If_statementContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterIf_statement(this);
}

void CodeStubAssemblerParser::If_statementContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitIf_statement(this);
}

antlrcpp::Any CodeStubAssemblerParser::If_statementContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitIf_statement(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::If_statementContext*
CodeStubAssemblerParser::if_statement() {
  If_statementContext* _localctx =
      _tracker.createInstance<If_statementContext>(_ctx, getState());
  enterRule(_localctx, 28, CodeStubAssemblerParser::RuleIf_statement);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(143);
    match(CodeStubAssemblerParser::T__7);
    setState(144);
    match(CodeStubAssemblerParser::T__3);
    setState(145);
    expression();
    setState(146);
    match(CodeStubAssemblerParser::T__4);
    setState(147);
    statement_scope();
    setState(150);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CodeStubAssemblerParser::T__8) {
      setState(148);
      match(CodeStubAssemblerParser::T__8);
      setState(149);
      statement_scope();
    }

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- Function_call_statementContext
//------------------------------------------------------------------

CodeStubAssemblerParser::Function_call_statementContext::
    Function_call_statementContext(ParserRuleContext* parent,
                                   size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::Function_callContext*
CodeStubAssemblerParser::Function_call_statementContext::function_call() {
  return getRuleContext<CodeStubAssemblerParser::Function_callContext>(0);
}

CodeStubAssemblerParser::Non_void_ignoreContext*
CodeStubAssemblerParser::Function_call_statementContext::non_void_ignore() {
  return getRuleContext<CodeStubAssemblerParser::Non_void_ignoreContext>(0);
}

size_t CodeStubAssemblerParser::Function_call_statementContext::getRuleIndex()
    const {
  return CodeStubAssemblerParser::RuleFunction_call_statement;
}

void CodeStubAssemblerParser::Function_call_statementContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr)
    parserListener->enterFunction_call_statement(this);
}

void CodeStubAssemblerParser::Function_call_statementContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr)
    parserListener->exitFunction_call_statement(this);
}

antlrcpp::Any CodeStubAssemblerParser::Function_call_statementContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitFunction_call_statement(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::Function_call_statementContext*
CodeStubAssemblerParser::function_call_statement() {
  Function_call_statementContext* _localctx =
      _tracker.createInstance<Function_call_statementContext>(_ctx, getState());
  enterRule(_localctx, 30,
            CodeStubAssemblerParser::RuleFunction_call_statement);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(153);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CodeStubAssemblerParser::T__3) {
      setState(152);
      non_void_ignore();
    }
    setState(155);
    function_call();

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- AssignmentContext
//------------------------------------------------------------------

CodeStubAssemblerParser::AssignmentContext::AssignmentContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

tree::TerminalNode* CodeStubAssemblerParser::AssignmentContext::ID() {
  return getToken(CodeStubAssemblerParser::ID, 0);
}

CodeStubAssemblerParser::ExpressionContext*
CodeStubAssemblerParser::AssignmentContext::expression() {
  return getRuleContext<CodeStubAssemblerParser::ExpressionContext>(0);
}

size_t CodeStubAssemblerParser::AssignmentContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleAssignment;
}

void CodeStubAssemblerParser::AssignmentContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterAssignment(this);
}

void CodeStubAssemblerParser::AssignmentContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitAssignment(this);
}

antlrcpp::Any CodeStubAssemblerParser::AssignmentContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitAssignment(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::AssignmentContext*
CodeStubAssemblerParser::assignment() {
  AssignmentContext* _localctx =
      _tracker.createInstance<AssignmentContext>(_ctx, getState());
  enterRule(_localctx, 32, CodeStubAssemblerParser::RuleAssignment);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(157);
    match(CodeStubAssemblerParser::ID);
    setState(158);
    match(CodeStubAssemblerParser::T__6);
    setState(159);
    expression();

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

CodeStubAssemblerParser::Function_call_statementContext*
CodeStubAssemblerParser::StatementContext::function_call_statement() {
  return getRuleContext<
      CodeStubAssemblerParser::Function_call_statementContext>(0);
}

CodeStubAssemblerParser::Variable_declarationContext*
CodeStubAssemblerParser::StatementContext::variable_declaration() {
  return getRuleContext<CodeStubAssemblerParser::Variable_declarationContext>(
      0);
}

CodeStubAssemblerParser::AssignmentContext*
CodeStubAssemblerParser::StatementContext::assignment() {
  return getRuleContext<CodeStubAssemblerParser::AssignmentContext>(0);
}

CodeStubAssemblerParser::If_statementContext*
CodeStubAssemblerParser::StatementContext::if_statement() {
  return getRuleContext<CodeStubAssemblerParser::If_statementContext>(0);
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
  enterRule(_localctx, 34, CodeStubAssemblerParser::RuleStatement);

  auto onExit = finally([=] { exitRule(); });
  try {
    setState(171);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
        _input, 13, _ctx)) {
      case 1: {
        enterOuterAlt(_localctx, 1);
        setState(161);
        function_call_statement();
        setState(162);
        match(CodeStubAssemblerParser::T__9);
        break;
      }

      case 2: {
        enterOuterAlt(_localctx, 2);
        setState(164);
        variable_declaration();
        setState(165);
        match(CodeStubAssemblerParser::T__9);
        break;
      }

      case 3: {
        enterOuterAlt(_localctx, 3);
        setState(167);
        assignment();
        setState(168);
        match(CodeStubAssemblerParser::T__9);
        break;
      }

      case 4: {
        enterOuterAlt(_localctx, 4);
        setState(170);
        if_statement();
        break;
      }
    }

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- Statement_listContext
//------------------------------------------------------------------

CodeStubAssemblerParser::Statement_listContext::Statement_listContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

std::vector<CodeStubAssemblerParser::StatementContext*>
CodeStubAssemblerParser::Statement_listContext::statement() {
  return getRuleContexts<CodeStubAssemblerParser::StatementContext>();
}

CodeStubAssemblerParser::StatementContext*
CodeStubAssemblerParser::Statement_listContext::statement(size_t i) {
  return getRuleContext<CodeStubAssemblerParser::StatementContext>(i);
}

size_t CodeStubAssemblerParser::Statement_listContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleStatement_list;
}

void CodeStubAssemblerParser::Statement_listContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterStatement_list(this);
}

void CodeStubAssemblerParser::Statement_listContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitStatement_list(this);
}

antlrcpp::Any CodeStubAssemblerParser::Statement_listContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitStatement_list(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::Statement_listContext*
CodeStubAssemblerParser::statement_list() {
  Statement_listContext* _localctx =
      _tracker.createInstance<Statement_listContext>(_ctx, getState());
  enterRule(_localctx, 36, CodeStubAssemblerParser::RuleStatement_list);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(176);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while ((((_la & ~0x3fULL) == 0) &&
            ((1ULL << _la) & ((1ULL << CodeStubAssemblerParser::T__3) |
                              (1ULL << CodeStubAssemblerParser::T__7) |
                              (1ULL << CodeStubAssemblerParser::VERBATIM_TYPE) |
                              (1ULL << CodeStubAssemblerParser::TAGGED_TYPE) |
                              (1ULL << CodeStubAssemblerParser::CONTEXT_TYPE) |
                              (1ULL << CodeStubAssemblerParser::OBJECT_TYPE) |
                              (1ULL << CodeStubAssemblerParser::BOOL_TYPE) |
                              (1ULL << CodeStubAssemblerParser::ID))) != 0)) {
      setState(173);
      statement();
      setState(178);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- Statement_scopeContext
//------------------------------------------------------------------

CodeStubAssemblerParser::Statement_scopeContext::Statement_scopeContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::Statement_listContext*
CodeStubAssemblerParser::Statement_scopeContext::statement_list() {
  return getRuleContext<CodeStubAssemblerParser::Statement_listContext>(0);
}

size_t CodeStubAssemblerParser::Statement_scopeContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleStatement_scope;
}

void CodeStubAssemblerParser::Statement_scopeContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterStatement_scope(this);
}

void CodeStubAssemblerParser::Statement_scopeContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitStatement_scope(this);
}

antlrcpp::Any CodeStubAssemblerParser::Statement_scopeContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitStatement_scope(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::Statement_scopeContext*
CodeStubAssemblerParser::statement_scope() {
  Statement_scopeContext* _localctx =
      _tracker.createInstance<Statement_scopeContext>(_ctx, getState());
  enterRule(_localctx, 38, CodeStubAssemblerParser::RuleStatement_scope);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(179);
    match(CodeStubAssemblerParser::T__0);
    setState(180);
    statement_list();
    setState(181);
    match(CodeStubAssemblerParser::T__2);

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

CodeStubAssemblerParser::Statement_scopeContext*
CodeStubAssemblerParser::Function_bodyContext::statement_scope() {
  return getRuleContext<CodeStubAssemblerParser::Statement_scopeContext>(0);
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
  enterRule(_localctx, 40, CodeStubAssemblerParser::RuleFunction_body);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(183);
    statement_scope();

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- External_builtinContext
//------------------------------------------------------------------

CodeStubAssemblerParser::External_builtinContext::External_builtinContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

tree::TerminalNode*
CodeStubAssemblerParser::External_builtinContext::BUILTIN() {
  return getToken(CodeStubAssemblerParser::BUILTIN, 0);
}

CodeStubAssemblerParser::Type_or_voidContext*
CodeStubAssemblerParser::External_builtinContext::type_or_void() {
  return getRuleContext<CodeStubAssemblerParser::Type_or_voidContext>(0);
}

tree::TerminalNode* CodeStubAssemblerParser::External_builtinContext::ID() {
  return getToken(CodeStubAssemblerParser::ID, 0);
}

CodeStubAssemblerParser::Type_listContext*
CodeStubAssemblerParser::External_builtinContext::type_list() {
  return getRuleContext<CodeStubAssemblerParser::Type_listContext>(0);
}

size_t CodeStubAssemblerParser::External_builtinContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleExternal_builtin;
}

void CodeStubAssemblerParser::External_builtinContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterExternal_builtin(this);
}

void CodeStubAssemblerParser::External_builtinContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitExternal_builtin(this);
}

antlrcpp::Any CodeStubAssemblerParser::External_builtinContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitExternal_builtin(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::External_builtinContext*
CodeStubAssemblerParser::external_builtin() {
  External_builtinContext* _localctx =
      _tracker.createInstance<External_builtinContext>(_ctx, getState());
  enterRule(_localctx, 42, CodeStubAssemblerParser::RuleExternal_builtin);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(185);
    match(CodeStubAssemblerParser::T__10);
    setState(186);
    match(CodeStubAssemblerParser::BUILTIN);
    setState(187);
    type_or_void();
    setState(188);
    match(CodeStubAssemblerParser::ID);
    setState(189);
    type_list();
    setState(190);
    match(CodeStubAssemblerParser::T__9);

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- External_functionContext
//------------------------------------------------------------------

CodeStubAssemblerParser::External_functionContext::External_functionContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

tree::TerminalNode*
CodeStubAssemblerParser::External_functionContext::FUNCTION() {
  return getToken(CodeStubAssemblerParser::FUNCTION, 0);
}

CodeStubAssemblerParser::Type_or_voidContext*
CodeStubAssemblerParser::External_functionContext::type_or_void() {
  return getRuleContext<CodeStubAssemblerParser::Type_or_voidContext>(0);
}

tree::TerminalNode* CodeStubAssemblerParser::External_functionContext::ID() {
  return getToken(CodeStubAssemblerParser::ID, 0);
}

CodeStubAssemblerParser::Type_listContext*
CodeStubAssemblerParser::External_functionContext::type_list() {
  return getRuleContext<CodeStubAssemblerParser::Type_listContext>(0);
}

size_t CodeStubAssemblerParser::External_functionContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleExternal_function;
}

void CodeStubAssemblerParser::External_functionContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterExternal_function(this);
}

void CodeStubAssemblerParser::External_functionContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitExternal_function(this);
}

antlrcpp::Any CodeStubAssemblerParser::External_functionContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitExternal_function(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::External_functionContext*
CodeStubAssemblerParser::external_function() {
  External_functionContext* _localctx =
      _tracker.createInstance<External_functionContext>(_ctx, getState());
  enterRule(_localctx, 44, CodeStubAssemblerParser::RuleExternal_function);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(192);
    match(CodeStubAssemblerParser::T__10);
    setState(193);
    match(CodeStubAssemblerParser::FUNCTION);
    setState(194);
    type_or_void();
    setState(195);
    match(CodeStubAssemblerParser::ID);
    setState(196);
    type_list();
    setState(197);
    match(CodeStubAssemblerParser::T__9);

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
  enterRule(_localctx, 46, CodeStubAssemblerParser::RuleBuiltin_declaration);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(199);
    match(CodeStubAssemblerParser::BUILTIN);
    setState(200);
    type_or_void();
    setState(201);
    match(CodeStubAssemblerParser::ID);
    setState(202);
    parameter_list();
    setState(203);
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
  enterRule(_localctx, 48, CodeStubAssemblerParser::RuleFunction_declaration);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(205);
    match(CodeStubAssemblerParser::FUNCTION);
    setState(206);
    type_or_void();
    setState(207);
    match(CodeStubAssemblerParser::ID);
    setState(208);
    parameter_list();
    setState(209);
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
CodeStubAssemblerParser::Verbatim_declarationContext::VERBATIM_TYPE() {
  return getToken(CodeStubAssemblerParser::VERBATIM_TYPE, 0);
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
  enterRule(_localctx, 50, CodeStubAssemblerParser::RuleVerbatim_declaration);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(211);
    match(CodeStubAssemblerParser::VERBATIM_TYPE);
    setState(212);
    match(CodeStubAssemblerParser::ID);
    setState(213);
    match(CodeStubAssemblerParser::T__6);
    setState(214);
    match(CodeStubAssemblerParser::STRING);
    setState(215);
    match(CodeStubAssemblerParser::T__9);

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

CodeStubAssemblerParser::External_functionContext*
CodeStubAssemblerParser::DeclarationContext::external_function() {
  return getRuleContext<CodeStubAssemblerParser::External_functionContext>(0);
}

CodeStubAssemblerParser::External_builtinContext*
CodeStubAssemblerParser::DeclarationContext::external_builtin() {
  return getRuleContext<CodeStubAssemblerParser::External_builtinContext>(0);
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
  enterRule(_localctx, 52, CodeStubAssemblerParser::RuleDeclaration);

  auto onExit = finally([=] { exitRule(); });
  try {
    setState(222);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
        _input, 15, _ctx)) {
      case 1: {
        enterOuterAlt(_localctx, 1);
        setState(217);
        builtin_declaration();
        break;
      }

      case 2: {
        enterOuterAlt(_localctx, 2);
        setState(218);
        function_declaration();
        break;
      }

      case 3: {
        enterOuterAlt(_localctx, 3);
        setState(219);
        external_function();
        break;
      }

      case 4: {
        enterOuterAlt(_localctx, 4);
        setState(220);
        external_builtin();
        break;
      }

      case 5: {
        enterOuterAlt(_localctx, 5);
        setState(221);
        verbatim_declaration();
        break;
      }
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
  enterRule(_localctx, 54, CodeStubAssemblerParser::RuleModule_declaration);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(224);
    match(CodeStubAssemblerParser::MODULE);
    setState(225);
    match(CodeStubAssemblerParser::ID);
    setState(226);
    match(CodeStubAssemblerParser::T__0);
    setState(228);
    _errHandler->sync(this);
    _la = _input->LA(1);
    do {
      setState(227);
      declaration();
      setState(230);
      _errHandler->sync(this);
      _la = _input->LA(1);
    } while ((((_la & ~0x3fULL) == 0) &&
              ((1ULL << _la) &
               ((1ULL << CodeStubAssemblerParser::T__10) |
                (1ULL << CodeStubAssemblerParser::BUILTIN) |
                (1ULL << CodeStubAssemblerParser::FUNCTION) |
                (1ULL << CodeStubAssemblerParser::VERBATIM_TYPE))) != 0));
    setState(232);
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
  enterRule(_localctx, 56, CodeStubAssemblerParser::RuleFile);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    setState(240);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case CodeStubAssemblerParser::MODULE: {
        enterOuterAlt(_localctx, 1);
        setState(234);
        module_declaration();
        break;
      }

      case CodeStubAssemblerParser::T__10:
      case CodeStubAssemblerParser::BUILTIN:
      case CodeStubAssemblerParser::FUNCTION:
      case CodeStubAssemblerParser::VERBATIM_TYPE: {
        enterOuterAlt(_localctx, 2);
        setState(236);
        _errHandler->sync(this);
        _la = _input->LA(1);
        do {
          setState(235);
          declaration();
          setState(238);
          _errHandler->sync(this);
          _la = _input->LA(1);
        } while ((((_la & ~0x3fULL) == 0) &&
                  ((1ULL << _la) &
                   ((1ULL << CodeStubAssemblerParser::T__10) |
                    (1ULL << CodeStubAssemblerParser::BUILTIN) |
                    (1ULL << CodeStubAssemblerParser::FUNCTION) |
                    (1ULL << CodeStubAssemblerParser::VERBATIM_TYPE))) != 0));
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
    "type",
    "type_list",
    "type_or_void",
    "non_void_ignore",
    "parameter",
    "parameter_list",
    "context",
    "value",
    "expression",
    "argument",
    "argument_list",
    "function_call",
    "variable_declaration",
    "if_statement",
    "function_call_statement",
    "assignment",
    "statement",
    "statement_list",
    "statement_scope",
    "function_body",
    "external_builtin",
    "external_function",
    "builtin_declaration",
    "function_declaration",
    "verbatim_declaration",
    "declaration",
    "module_declaration",
    "file"};

std::vector<std::string> CodeStubAssemblerParser::_literalNames = {
    "",          "'{'",        "','",      "'}'",       "'('",    "')'",
    "':'",       "'='",        "'if'",     "'else'",    "';'",    "'extern'",
    "'builtin'", "'function'", "'module'", "'context'", "'void'", "'verbatim'",
    "'tagged'",  "'Context'",  "'Object'", "'bool'"};

std::vector<std::string> CodeStubAssemblerParser::_symbolicNames = {
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "BUILTIN",
    "FUNCTION",
    "MODULE",
    "CONTEXT",
    "VOID_TYPE",
    "VERBATIM_TYPE",
    "TAGGED_TYPE",
    "CONTEXT_TYPE",
    "OBJECT_TYPE",
    "BOOL_TYPE",
    "TYPE",
    "STRING",
    "ID",
    "INT",
    "WS"};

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
      0x3,  0x1c,   0xf5,   0x4,    0x2,    0x9,    0x2,    0x4,    0x3,
      0x9,  0x3,    0x4,    0x4,    0x9,    0x4,    0x4,    0x5,    0x9,
      0x5,  0x4,    0x6,    0x9,    0x6,    0x4,    0x7,    0x9,    0x7,
      0x4,  0x8,    0x9,    0x8,    0x4,    0x9,    0x9,    0x9,    0x4,
      0xa,  0x9,    0xa,    0x4,    0xb,    0x9,    0xb,    0x4,    0xc,
      0x9,  0xc,    0x4,    0xd,    0x9,    0xd,    0x4,    0xe,    0x9,
      0xe,  0x4,    0xf,    0x9,    0xf,    0x4,    0x10,   0x9,    0x10,
      0x4,  0x11,   0x9,    0x11,   0x4,    0x12,   0x9,    0x12,   0x4,
      0x13, 0x9,    0x13,   0x4,    0x14,   0x9,    0x14,   0x4,    0x15,
      0x9,  0x15,   0x4,    0x16,   0x9,    0x16,   0x4,    0x17,   0x9,
      0x17, 0x4,    0x18,   0x9,    0x18,   0x4,    0x19,   0x9,    0x19,
      0x4,  0x1a,   0x9,    0x1a,   0x4,    0x1b,   0x9,    0x1b,   0x4,
      0x1c, 0x9,    0x1c,   0x4,    0x1d,   0x9,    0x1d,   0x4,    0x1e,
      0x9,  0x1e,   0x3,    0x2,    0x3,    0x2,    0x3,    0x2,    0x3,
      0x2,  0x7,    0x2,    0x41,   0xa,    0x2,    0xc,    0x2,    0xe,
      0x2,  0x44,   0xb,    0x2,    0x3,    0x2,    0x3,    0x2,    0x3,
      0x3,  0x3,    0x3,    0x3,    0x4,    0x3,    0x4,    0x5,    0x4,
      0x4c, 0xa,    0x4,    0x3,    0x4,    0x3,    0x4,    0x7,    0x4,
      0x50, 0xa,    0x4,    0xc,    0x4,    0xe,    0x4,    0x53,   0xb,
      0x4,  0x3,    0x4,    0x3,    0x4,    0x3,    0x5,    0x3,    0x5,
      0x5,  0x5,    0x59,   0xa,    0x5,    0x3,    0x6,    0x3,    0x6,
      0x3,  0x6,    0x3,    0x6,    0x3,    0x7,    0x3,    0x7,    0x3,
      0x7,  0x5,    0x7,    0x62,   0xa,    0x7,    0x3,    0x8,    0x3,
      0x8,  0x5,    0x8,    0x66,   0xa,    0x8,    0x3,    0x8,    0x3,
      0x8,  0x7,    0x8,    0x6a,   0xa,    0x8,    0xc,    0x8,    0xe,
      0x8,  0x6d,   0xb,    0x8,    0x3,    0x8,    0x3,    0x8,    0x3,
      0x9,  0x3,    0x9,    0x3,    0xa,    0x3,    0xa,    0x3,    0xb,
      0x3,  0xb,    0x3,    0xb,    0x5,    0xb,    0x78,   0xa,    0xb,
      0x3,  0xc,    0x3,    0xc,    0x3,    0xd,    0x3,    0xd,    0x5,
      0xd,  0x7e,   0xa,    0xd,    0x3,    0xd,    0x3,    0xd,    0x7,
      0xd,  0x82,   0xa,    0xd,    0xc,    0xd,    0xe,    0xd,    0x85,
      0xb,  0xd,    0x3,    0xd,    0x3,    0xd,    0x3,    0xe,    0x3,
      0xe,  0x3,    0xe,    0x3,    0xf,    0x3,    0xf,    0x3,    0xf,
      0x3,  0xf,    0x5,    0xf,    0x90,   0xa,    0xf,    0x3,    0x10,
      0x3,  0x10,   0x3,    0x10,   0x3,    0x10,   0x3,    0x10,   0x3,
      0x10, 0x3,    0x10,   0x5,    0x10,   0x99,   0xa,    0x10,   0x3,
      0x11, 0x5,    0x11,   0x9c,   0xa,    0x11,   0x3,    0x11,   0x3,
      0x11, 0x3,    0x12,   0x3,    0x12,   0x3,    0x12,   0x3,    0x12,
      0x3,  0x13,   0x3,    0x13,   0x3,    0x13,   0x3,    0x13,   0x3,
      0x13, 0x3,    0x13,   0x3,    0x13,   0x3,    0x13,   0x3,    0x13,
      0x3,  0x13,   0x5,    0x13,   0xae,   0xa,    0x13,   0x3,    0x14,
      0x7,  0x14,   0xb1,   0xa,    0x14,   0xc,    0x14,   0xe,    0x14,
      0xb4, 0xb,    0x14,   0x3,    0x15,   0x3,    0x15,   0x3,    0x15,
      0x3,  0x15,   0x3,    0x16,   0x3,    0x16,   0x3,    0x17,   0x3,
      0x17, 0x3,    0x17,   0x3,    0x17,   0x3,    0x17,   0x3,    0x17,
      0x3,  0x17,   0x3,    0x18,   0x3,    0x18,   0x3,    0x18,   0x3,
      0x18, 0x3,    0x18,   0x3,    0x18,   0x3,    0x18,   0x3,    0x19,
      0x3,  0x19,   0x3,    0x19,   0x3,    0x19,   0x3,    0x19,   0x3,
      0x19, 0x3,    0x1a,   0x3,    0x1a,   0x3,    0x1a,   0x3,    0x1a,
      0x3,  0x1a,   0x3,    0x1a,   0x3,    0x1b,   0x3,    0x1b,   0x3,
      0x1b, 0x3,    0x1b,   0x3,    0x1b,   0x3,    0x1b,   0x3,    0x1c,
      0x3,  0x1c,   0x3,    0x1c,   0x3,    0x1c,   0x3,    0x1c,   0x5,
      0x1c, 0xe1,   0xa,    0x1c,   0x3,    0x1d,   0x3,    0x1d,   0x3,
      0x1d, 0x3,    0x1d,   0x6,    0x1d,   0xe7,   0xa,    0x1d,   0xd,
      0x1d, 0xe,    0x1d,   0xe8,   0x3,    0x1d,   0x3,    0x1d,   0x3,
      0x1e, 0x3,    0x1e,   0x6,    0x1e,   0xef,   0xa,    0x1e,   0xd,
      0x1e, 0xe,    0x1e,   0xf0,   0x5,    0x1e,   0xf3,   0xa,    0x1e,
      0x3,  0x1e,   0x2,    0x2,    0x1f,   0x2,    0x4,    0x6,    0x8,
      0xa,  0xc,    0xe,    0x10,   0x12,   0x14,   0x16,   0x18,   0x1a,
      0x1c, 0x1e,   0x20,   0x22,   0x24,   0x26,   0x28,   0x2a,   0x2c,
      0x2e, 0x30,   0x32,   0x34,   0x36,   0x38,   0x3a,   0x2,    0x3,
      0x3,  0x2,    0x13,   0x17,   0x2,    0xf0,   0x2,    0x3c,   0x3,
      0x2,  0x2,    0x2,    0x4,    0x47,   0x3,    0x2,    0x2,    0x2,
      0x6,  0x49,   0x3,    0x2,    0x2,    0x2,    0x8,    0x58,   0x3,
      0x2,  0x2,    0x2,    0xa,    0x5a,   0x3,    0x2,    0x2,    0x2,
      0xc,  0x5e,   0x3,    0x2,    0x2,    0x2,    0xe,    0x63,   0x3,
      0x2,  0x2,    0x2,    0x10,   0x70,   0x3,    0x2,    0x2,    0x2,
      0x12, 0x72,   0x3,    0x2,    0x2,    0x2,    0x14,   0x77,   0x3,
      0x2,  0x2,    0x2,    0x16,   0x79,   0x3,    0x2,    0x2,    0x2,
      0x18, 0x7b,   0x3,    0x2,    0x2,    0x2,    0x1a,   0x88,   0x3,
      0x2,  0x2,    0x2,    0x1c,   0x8b,   0x3,    0x2,    0x2,    0x2,
      0x1e, 0x91,   0x3,    0x2,    0x2,    0x2,    0x20,   0x9b,   0x3,
      0x2,  0x2,    0x2,    0x22,   0x9f,   0x3,    0x2,    0x2,    0x2,
      0x24, 0xad,   0x3,    0x2,    0x2,    0x2,    0x26,   0xb2,   0x3,
      0x2,  0x2,    0x2,    0x28,   0xb5,   0x3,    0x2,    0x2,    0x2,
      0x2a, 0xb9,   0x3,    0x2,    0x2,    0x2,    0x2c,   0xbb,   0x3,
      0x2,  0x2,    0x2,    0x2e,   0xc2,   0x3,    0x2,    0x2,    0x2,
      0x30, 0xc9,   0x3,    0x2,    0x2,    0x2,    0x32,   0xcf,   0x3,
      0x2,  0x2,    0x2,    0x34,   0xd5,   0x3,    0x2,    0x2,    0x2,
      0x36, 0xe0,   0x3,    0x2,    0x2,    0x2,    0x38,   0xe2,   0x3,
      0x2,  0x2,    0x2,    0x3a,   0xf2,   0x3,    0x2,    0x2,    0x2,
      0x3c, 0x3d,   0x7,    0x3,    0x2,    0x2,    0x3d,   0x42,   0x5,
      0x12, 0xa,    0x2,    0x3e,   0x3f,   0x7,    0x4,    0x2,    0x2,
      0x3f, 0x41,   0x5,    0x12,   0xa,    0x2,    0x40,   0x3e,   0x3,
      0x2,  0x2,    0x2,    0x41,   0x44,   0x3,    0x2,    0x2,    0x2,
      0x42, 0x40,   0x3,    0x2,    0x2,    0x2,    0x42,   0x43,   0x3,
      0x2,  0x2,    0x2,    0x43,   0x45,   0x3,    0x2,    0x2,    0x2,
      0x44, 0x42,   0x3,    0x2,    0x2,    0x2,    0x45,   0x46,   0x7,
      0x5,  0x2,    0x2,    0x46,   0x3,    0x3,    0x2,    0x2,    0x2,
      0x47, 0x48,   0x9,    0x2,    0x2,    0x2,    0x48,   0x5,    0x3,
      0x2,  0x2,    0x2,    0x49,   0x4b,   0x7,    0x6,    0x2,    0x2,
      0x4a, 0x4c,   0x5,    0x4,    0x3,    0x2,    0x4b,   0x4a,   0x3,
      0x2,  0x2,    0x2,    0x4b,   0x4c,   0x3,    0x2,    0x2,    0x2,
      0x4c, 0x51,   0x3,    0x2,    0x2,    0x2,    0x4d,   0x4e,   0x7,
      0x4,  0x2,    0x2,    0x4e,   0x50,   0x5,    0x4,    0x3,    0x2,
      0x4f, 0x4d,   0x3,    0x2,    0x2,    0x2,    0x50,   0x53,   0x3,
      0x2,  0x2,    0x2,    0x51,   0x4f,   0x3,    0x2,    0x2,    0x2,
      0x51, 0x52,   0x3,    0x2,    0x2,    0x2,    0x52,   0x54,   0x3,
      0x2,  0x2,    0x2,    0x53,   0x51,   0x3,    0x2,    0x2,    0x2,
      0x54, 0x55,   0x7,    0x7,    0x2,    0x2,    0x55,   0x7,    0x3,
      0x2,  0x2,    0x2,    0x56,   0x59,   0x5,    0x4,    0x3,    0x2,
      0x57, 0x59,   0x7,    0x12,   0x2,    0x2,    0x58,   0x56,   0x3,
      0x2,  0x2,    0x2,    0x58,   0x57,   0x3,    0x2,    0x2,    0x2,
      0x59, 0x9,    0x3,    0x2,    0x2,    0x2,    0x5a,   0x5b,   0x7,
      0x6,  0x2,    0x2,    0x5b,   0x5c,   0x7,    0x12,   0x2,    0x2,
      0x5c, 0x5d,   0x7,    0x7,    0x2,    0x2,    0x5d,   0xb,    0x3,
      0x2,  0x2,    0x2,    0x5e,   0x61,   0x7,    0x1a,   0x2,    0x2,
      0x5f, 0x60,   0x7,    0x8,    0x2,    0x2,    0x60,   0x62,   0x5,
      0x4,  0x3,    0x2,    0x61,   0x5f,   0x3,    0x2,    0x2,    0x2,
      0x61, 0x62,   0x3,    0x2,    0x2,    0x2,    0x62,   0xd,    0x3,
      0x2,  0x2,    0x2,    0x63,   0x65,   0x7,    0x6,    0x2,    0x2,
      0x64, 0x66,   0x5,    0xc,    0x7,    0x2,    0x65,   0x64,   0x3,
      0x2,  0x2,    0x2,    0x65,   0x66,   0x3,    0x2,    0x2,    0x2,
      0x66, 0x6b,   0x3,    0x2,    0x2,    0x2,    0x67,   0x68,   0x7,
      0x4,  0x2,    0x2,    0x68,   0x6a,   0x5,    0xc,    0x7,    0x2,
      0x69, 0x67,   0x3,    0x2,    0x2,    0x2,    0x6a,   0x6d,   0x3,
      0x2,  0x2,    0x2,    0x6b,   0x69,   0x3,    0x2,    0x2,    0x2,
      0x6b, 0x6c,   0x3,    0x2,    0x2,    0x2,    0x6c,   0x6e,   0x3,
      0x2,  0x2,    0x2,    0x6d,   0x6b,   0x3,    0x2,    0x2,    0x2,
      0x6e, 0x6f,   0x7,    0x7,    0x2,    0x2,    0x6f,   0xf,    0x3,
      0x2,  0x2,    0x2,    0x70,   0x71,   0x7,    0x11,   0x2,    0x2,
      0x71, 0x11,   0x3,    0x2,    0x2,    0x2,    0x72,   0x73,   0x7,
      0x1a, 0x2,    0x2,    0x73,   0x13,   0x3,    0x2,    0x2,    0x2,
      0x74, 0x78,   0x5,    0x12,   0xa,    0x2,    0x75,   0x78,   0x5,
      0x10, 0x9,    0x2,    0x76,   0x78,   0x5,    0x1a,   0xe,    0x2,
      0x77, 0x74,   0x3,    0x2,    0x2,    0x2,    0x77,   0x75,   0x3,
      0x2,  0x2,    0x2,    0x77,   0x76,   0x3,    0x2,    0x2,    0x2,
      0x78, 0x15,   0x3,    0x2,    0x2,    0x2,    0x79,   0x7a,   0x5,
      0x14, 0xb,    0x2,    0x7a,   0x17,   0x3,    0x2,    0x2,    0x2,
      0x7b, 0x7d,   0x7,    0x6,    0x2,    0x2,    0x7c,   0x7e,   0x5,
      0x16, 0xc,    0x2,    0x7d,   0x7c,   0x3,    0x2,    0x2,    0x2,
      0x7d, 0x7e,   0x3,    0x2,    0x2,    0x2,    0x7e,   0x83,   0x3,
      0x2,  0x2,    0x2,    0x7f,   0x80,   0x7,    0x4,    0x2,    0x2,
      0x80, 0x82,   0x5,    0x16,   0xc,    0x2,    0x81,   0x7f,   0x3,
      0x2,  0x2,    0x2,    0x82,   0x85,   0x3,    0x2,    0x2,    0x2,
      0x83, 0x81,   0x3,    0x2,    0x2,    0x2,    0x83,   0x84,   0x3,
      0x2,  0x2,    0x2,    0x84,   0x86,   0x3,    0x2,    0x2,    0x2,
      0x85, 0x83,   0x3,    0x2,    0x2,    0x2,    0x86,   0x87,   0x7,
      0x7,  0x2,    0x2,    0x87,   0x19,   0x3,    0x2,    0x2,    0x2,
      0x88, 0x89,   0x7,    0x1a,   0x2,    0x2,    0x89,   0x8a,   0x5,
      0x18, 0xd,    0x2,    0x8a,   0x1b,   0x3,    0x2,    0x2,    0x2,
      0x8b, 0x8c,   0x5,    0x4,    0x3,    0x2,    0x8c,   0x8f,   0x7,
      0x1a, 0x2,    0x2,    0x8d,   0x8e,   0x7,    0x9,    0x2,    0x2,
      0x8e, 0x90,   0x5,    0x14,   0xb,    0x2,    0x8f,   0x8d,   0x3,
      0x2,  0x2,    0x2,    0x8f,   0x90,   0x3,    0x2,    0x2,    0x2,
      0x90, 0x1d,   0x3,    0x2,    0x2,    0x2,    0x91,   0x92,   0x7,
      0xa,  0x2,    0x2,    0x92,   0x93,   0x7,    0x6,    0x2,    0x2,
      0x93, 0x94,   0x5,    0x14,   0xb,    0x2,    0x94,   0x95,   0x7,
      0x7,  0x2,    0x2,    0x95,   0x98,   0x5,    0x28,   0x15,   0x2,
      0x96, 0x97,   0x7,    0xb,    0x2,    0x2,    0x97,   0x99,   0x5,
      0x28, 0x15,   0x2,    0x98,   0x96,   0x3,    0x2,    0x2,    0x2,
      0x98, 0x99,   0x3,    0x2,    0x2,    0x2,    0x99,   0x1f,   0x3,
      0x2,  0x2,    0x2,    0x9a,   0x9c,   0x5,    0xa,    0x6,    0x2,
      0x9b, 0x9a,   0x3,    0x2,    0x2,    0x2,    0x9b,   0x9c,   0x3,
      0x2,  0x2,    0x2,    0x9c,   0x9d,   0x3,    0x2,    0x2,    0x2,
      0x9d, 0x9e,   0x5,    0x1a,   0xe,    0x2,    0x9e,   0x21,   0x3,
      0x2,  0x2,    0x2,    0x9f,   0xa0,   0x7,    0x1a,   0x2,    0x2,
      0xa0, 0xa1,   0x7,    0x9,    0x2,    0x2,    0xa1,   0xa2,   0x5,
      0x14, 0xb,    0x2,    0xa2,   0x23,   0x3,    0x2,    0x2,    0x2,
      0xa3, 0xa4,   0x5,    0x20,   0x11,   0x2,    0xa4,   0xa5,   0x7,
      0xc,  0x2,    0x2,    0xa5,   0xae,   0x3,    0x2,    0x2,    0x2,
      0xa6, 0xa7,   0x5,    0x1c,   0xf,    0x2,    0xa7,   0xa8,   0x7,
      0xc,  0x2,    0x2,    0xa8,   0xae,   0x3,    0x2,    0x2,    0x2,
      0xa9, 0xaa,   0x5,    0x22,   0x12,   0x2,    0xaa,   0xab,   0x7,
      0xc,  0x2,    0x2,    0xab,   0xae,   0x3,    0x2,    0x2,    0x2,
      0xac, 0xae,   0x5,    0x1e,   0x10,   0x2,    0xad,   0xa3,   0x3,
      0x2,  0x2,    0x2,    0xad,   0xa6,   0x3,    0x2,    0x2,    0x2,
      0xad, 0xa9,   0x3,    0x2,    0x2,    0x2,    0xad,   0xac,   0x3,
      0x2,  0x2,    0x2,    0xae,   0x25,   0x3,    0x2,    0x2,    0x2,
      0xaf, 0xb1,   0x5,    0x24,   0x13,   0x2,    0xb0,   0xaf,   0x3,
      0x2,  0x2,    0x2,    0xb1,   0xb4,   0x3,    0x2,    0x2,    0x2,
      0xb2, 0xb0,   0x3,    0x2,    0x2,    0x2,    0xb2,   0xb3,   0x3,
      0x2,  0x2,    0x2,    0xb3,   0x27,   0x3,    0x2,    0x2,    0x2,
      0xb4, 0xb2,   0x3,    0x2,    0x2,    0x2,    0xb5,   0xb6,   0x7,
      0x3,  0x2,    0x2,    0xb6,   0xb7,   0x5,    0x26,   0x14,   0x2,
      0xb7, 0xb8,   0x7,    0x5,    0x2,    0x2,    0xb8,   0x29,   0x3,
      0x2,  0x2,    0x2,    0xb9,   0xba,   0x5,    0x28,   0x15,   0x2,
      0xba, 0x2b,   0x3,    0x2,    0x2,    0x2,    0xbb,   0xbc,   0x7,
      0xd,  0x2,    0x2,    0xbc,   0xbd,   0x7,    0xe,    0x2,    0x2,
      0xbd, 0xbe,   0x5,    0x8,    0x5,    0x2,    0xbe,   0xbf,   0x7,
      0x1a, 0x2,    0x2,    0xbf,   0xc0,   0x5,    0x6,    0x4,    0x2,
      0xc0, 0xc1,   0x7,    0xc,    0x2,    0x2,    0xc1,   0x2d,   0x3,
      0x2,  0x2,    0x2,    0xc2,   0xc3,   0x7,    0xd,    0x2,    0x2,
      0xc3, 0xc4,   0x7,    0xf,    0x2,    0x2,    0xc4,   0xc5,   0x5,
      0x8,  0x5,    0x2,    0xc5,   0xc6,   0x7,    0x1a,   0x2,    0x2,
      0xc6, 0xc7,   0x5,    0x6,    0x4,    0x2,    0xc7,   0xc8,   0x7,
      0xc,  0x2,    0x2,    0xc8,   0x2f,   0x3,    0x2,    0x2,    0x2,
      0xc9, 0xca,   0x7,    0xe,    0x2,    0x2,    0xca,   0xcb,   0x5,
      0x8,  0x5,    0x2,    0xcb,   0xcc,   0x7,    0x1a,   0x2,    0x2,
      0xcc, 0xcd,   0x5,    0xe,    0x8,    0x2,    0xcd,   0xce,   0x5,
      0x2a, 0x16,   0x2,    0xce,   0x31,   0x3,    0x2,    0x2,    0x2,
      0xcf, 0xd0,   0x7,    0xf,    0x2,    0x2,    0xd0,   0xd1,   0x5,
      0x8,  0x5,    0x2,    0xd1,   0xd2,   0x7,    0x1a,   0x2,    0x2,
      0xd2, 0xd3,   0x5,    0xe,    0x8,    0x2,    0xd3,   0xd4,   0x5,
      0x2a, 0x16,   0x2,    0xd4,   0x33,   0x3,    0x2,    0x2,    0x2,
      0xd5, 0xd6,   0x7,    0x13,   0x2,    0x2,    0xd6,   0xd7,   0x7,
      0x1a, 0x2,    0x2,    0xd7,   0xd8,   0x7,    0x9,    0x2,    0x2,
      0xd8, 0xd9,   0x7,    0x19,   0x2,    0x2,    0xd9,   0xda,   0x7,
      0xc,  0x2,    0x2,    0xda,   0x35,   0x3,    0x2,    0x2,    0x2,
      0xdb, 0xe1,   0x5,    0x30,   0x19,   0x2,    0xdc,   0xe1,   0x5,
      0x32, 0x1a,   0x2,    0xdd,   0xe1,   0x5,    0x2e,   0x18,   0x2,
      0xde, 0xe1,   0x5,    0x2c,   0x17,   0x2,    0xdf,   0xe1,   0x5,
      0x34, 0x1b,   0x2,    0xe0,   0xdb,   0x3,    0x2,    0x2,    0x2,
      0xe0, 0xdc,   0x3,    0x2,    0x2,    0x2,    0xe0,   0xdd,   0x3,
      0x2,  0x2,    0x2,    0xe0,   0xde,   0x3,    0x2,    0x2,    0x2,
      0xe0, 0xdf,   0x3,    0x2,    0x2,    0x2,    0xe1,   0x37,   0x3,
      0x2,  0x2,    0x2,    0xe2,   0xe3,   0x7,    0x10,   0x2,    0x2,
      0xe3, 0xe4,   0x7,    0x1a,   0x2,    0x2,    0xe4,   0xe6,   0x7,
      0x3,  0x2,    0x2,    0xe5,   0xe7,   0x5,    0x36,   0x1c,   0x2,
      0xe6, 0xe5,   0x3,    0x2,    0x2,    0x2,    0xe7,   0xe8,   0x3,
      0x2,  0x2,    0x2,    0xe8,   0xe6,   0x3,    0x2,    0x2,    0x2,
      0xe8, 0xe9,   0x3,    0x2,    0x2,    0x2,    0xe9,   0xea,   0x3,
      0x2,  0x2,    0x2,    0xea,   0xeb,   0x7,    0x5,    0x2,    0x2,
      0xeb, 0x39,   0x3,    0x2,    0x2,    0x2,    0xec,   0xf3,   0x5,
      0x38, 0x1d,   0x2,    0xed,   0xef,   0x5,    0x36,   0x1c,   0x2,
      0xee, 0xed,   0x3,    0x2,    0x2,    0x2,    0xef,   0xf0,   0x3,
      0x2,  0x2,    0x2,    0xf0,   0xee,   0x3,    0x2,    0x2,    0x2,
      0xf0, 0xf1,   0x3,    0x2,    0x2,    0x2,    0xf1,   0xf3,   0x3,
      0x2,  0x2,    0x2,    0xf2,   0xec,   0x3,    0x2,    0x2,    0x2,
      0xf2, 0xee,   0x3,    0x2,    0x2,    0x2,    0xf3,   0x3b,   0x3,
      0x2,  0x2,    0x2,    0x15,   0x42,   0x4b,   0x51,   0x58,   0x61,
      0x65, 0x6b,   0x77,   0x7d,   0x83,   0x8f,   0x98,   0x9b,   0xad,
      0xb2, 0xe0,   0xe8,   0xf0,   0xf2,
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
