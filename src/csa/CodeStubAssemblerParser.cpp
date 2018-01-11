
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

//----------------- AssignmentOperatorContext
//------------------------------------------------------------------

CodeStubAssemblerParser::AssignmentOperatorContext::AssignmentOperatorContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

size_t CodeStubAssemblerParser::AssignmentOperatorContext::getRuleIndex()
    const {
  return CodeStubAssemblerParser::RuleAssignmentOperator;
}

void CodeStubAssemblerParser::AssignmentOperatorContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterAssignmentOperator(this);
}

void CodeStubAssemblerParser::AssignmentOperatorContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitAssignmentOperator(this);
}

antlrcpp::Any CodeStubAssemblerParser::AssignmentOperatorContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitAssignmentOperator(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::AssignmentOperatorContext*
CodeStubAssemblerParser::assignmentOperator() {
  AssignmentOperatorContext* _localctx =
      _tracker.createInstance<AssignmentOperatorContext>(_ctx, getState());
  enterRule(_localctx, 0, CodeStubAssemblerParser::RuleAssignmentOperator);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(108);
    _la = _input->LA(1);
    if (!((((_la & ~0x3fULL) == 0) &&
           ((1ULL << _la) & ((1ULL << CodeStubAssemblerParser::T__0) |
                             (1ULL << CodeStubAssemblerParser::T__1) |
                             (1ULL << CodeStubAssemblerParser::T__2) |
                             (1ULL << CodeStubAssemblerParser::T__3) |
                             (1ULL << CodeStubAssemblerParser::T__4) |
                             (1ULL << CodeStubAssemblerParser::T__5) |
                             (1ULL << CodeStubAssemblerParser::T__6) |
                             (1ULL << CodeStubAssemblerParser::T__7) |
                             (1ULL << CodeStubAssemblerParser::T__8) |
                             (1ULL << CodeStubAssemblerParser::T__9) |
                             (1ULL << CodeStubAssemblerParser::T__10))) !=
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

//----------------- TypeContext
//------------------------------------------------------------------

CodeStubAssemblerParser::TypeContext::TypeContext(ParserRuleContext* parent,
                                                  size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

tree::TerminalNode* CodeStubAssemblerParser::TypeContext::IDENTIFIER() {
  return getToken(CodeStubAssemblerParser::IDENTIFIER, 0);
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

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(110);
    match(CodeStubAssemblerParser::IDENTIFIER);

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- TypeListContext
//------------------------------------------------------------------

CodeStubAssemblerParser::TypeListContext::TypeListContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

std::vector<CodeStubAssemblerParser::TypeContext*>
CodeStubAssemblerParser::TypeListContext::type() {
  return getRuleContexts<CodeStubAssemblerParser::TypeContext>();
}

CodeStubAssemblerParser::TypeContext*
CodeStubAssemblerParser::TypeListContext::type(size_t i) {
  return getRuleContext<CodeStubAssemblerParser::TypeContext>(i);
}

tree::TerminalNode* CodeStubAssemblerParser::TypeListContext::VARARGS() {
  return getToken(CodeStubAssemblerParser::VARARGS, 0);
}

size_t CodeStubAssemblerParser::TypeListContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleTypeList;
}

void CodeStubAssemblerParser::TypeListContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterTypeList(this);
}

void CodeStubAssemblerParser::TypeListContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitTypeList(this);
}

antlrcpp::Any CodeStubAssemblerParser::TypeListContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitTypeList(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::TypeListContext* CodeStubAssemblerParser::typeList() {
  TypeListContext* _localctx =
      _tracker.createInstance<TypeListContext>(_ctx, getState());
  enterRule(_localctx, 4, CodeStubAssemblerParser::RuleTypeList);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    setState(130);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
        _input, 2, _ctx)) {
      case 1: {
        enterOuterAlt(_localctx, 1);
        setState(112);
        match(CodeStubAssemblerParser::T__11);
        setState(114);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if (_la == CodeStubAssemblerParser::IDENTIFIER) {
          setState(113);
          type();
        }
        setState(120);
        _errHandler->sync(this);
        _la = _input->LA(1);
        while (_la == CodeStubAssemblerParser::T__12) {
          setState(116);
          match(CodeStubAssemblerParser::T__12);
          setState(117);
          type();
          setState(122);
          _errHandler->sync(this);
          _la = _input->LA(1);
        }
        setState(123);
        match(CodeStubAssemblerParser::T__13);
        break;
      }

      case 2: {
        enterOuterAlt(_localctx, 2);
        setState(124);
        match(CodeStubAssemblerParser::T__11);
        setState(125);
        type();
        setState(126);
        match(CodeStubAssemblerParser::T__12);
        setState(127);
        match(CodeStubAssemblerParser::VARARGS);
        setState(128);
        match(CodeStubAssemblerParser::T__13);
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

//----------------- OptionalTypeContext
//------------------------------------------------------------------

CodeStubAssemblerParser::OptionalTypeContext::OptionalTypeContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::TypeContext*
CodeStubAssemblerParser::OptionalTypeContext::type() {
  return getRuleContext<CodeStubAssemblerParser::TypeContext>(0);
}

size_t CodeStubAssemblerParser::OptionalTypeContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleOptionalType;
}

void CodeStubAssemblerParser::OptionalTypeContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterOptionalType(this);
}

void CodeStubAssemblerParser::OptionalTypeContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitOptionalType(this);
}

antlrcpp::Any CodeStubAssemblerParser::OptionalTypeContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitOptionalType(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::OptionalTypeContext*
CodeStubAssemblerParser::optionalType() {
  OptionalTypeContext* _localctx =
      _tracker.createInstance<OptionalTypeContext>(_ctx, getState());
  enterRule(_localctx, 6, CodeStubAssemblerParser::RuleOptionalType);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(134);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CodeStubAssemblerParser::T__14) {
      setState(132);
      match(CodeStubAssemblerParser::T__14);
      setState(133);
      type();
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

tree::TerminalNode* CodeStubAssemblerParser::ParameterContext::IDENTIFIER() {
  return getToken(CodeStubAssemblerParser::IDENTIFIER, 0);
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
  enterRule(_localctx, 8, CodeStubAssemblerParser::RuleParameter);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(136);
    match(CodeStubAssemblerParser::IDENTIFIER);
    setState(139);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CodeStubAssemblerParser::T__14) {
      setState(137);
      match(CodeStubAssemblerParser::T__14);
      setState(138);
      type();
    }

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- ParameterListContext
//------------------------------------------------------------------

CodeStubAssemblerParser::ParameterListContext::ParameterListContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

std::vector<CodeStubAssemblerParser::ParameterContext*>
CodeStubAssemblerParser::ParameterListContext::parameter() {
  return getRuleContexts<CodeStubAssemblerParser::ParameterContext>();
}

CodeStubAssemblerParser::ParameterContext*
CodeStubAssemblerParser::ParameterListContext::parameter(size_t i) {
  return getRuleContext<CodeStubAssemblerParser::ParameterContext>(i);
}

tree::TerminalNode* CodeStubAssemblerParser::ParameterListContext::VARARGS() {
  return getToken(CodeStubAssemblerParser::VARARGS, 0);
}

size_t CodeStubAssemblerParser::ParameterListContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleParameterList;
}

void CodeStubAssemblerParser::ParameterListContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterParameterList(this);
}

void CodeStubAssemblerParser::ParameterListContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitParameterList(this);
}

antlrcpp::Any CodeStubAssemblerParser::ParameterListContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitParameterList(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::ParameterListContext*
CodeStubAssemblerParser::parameterList() {
  ParameterListContext* _localctx =
      _tracker.createInstance<ParameterListContext>(_ctx, getState());
  enterRule(_localctx, 10, CodeStubAssemblerParser::RuleParameterList);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    setState(159);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
        _input, 7, _ctx)) {
      case 1: {
        enterOuterAlt(_localctx, 1);
        setState(141);
        match(CodeStubAssemblerParser::T__11);
        setState(143);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if (_la == CodeStubAssemblerParser::IDENTIFIER) {
          setState(142);
          parameter();
        }
        setState(149);
        _errHandler->sync(this);
        _la = _input->LA(1);
        while (_la == CodeStubAssemblerParser::T__12) {
          setState(145);
          match(CodeStubAssemblerParser::T__12);
          setState(146);
          parameter();
          setState(151);
          _errHandler->sync(this);
          _la = _input->LA(1);
        }
        setState(152);
        match(CodeStubAssemblerParser::T__13);
        break;
      }

      case 2: {
        enterOuterAlt(_localctx, 2);
        setState(153);
        match(CodeStubAssemblerParser::T__11);
        setState(154);
        parameter();
        setState(155);
        match(CodeStubAssemblerParser::T__12);
        setState(156);
        match(CodeStubAssemblerParser::VARARGS);
        setState(157);
        match(CodeStubAssemblerParser::T__13);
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

//----------------- ExpressionContext
//------------------------------------------------------------------

CodeStubAssemblerParser::ExpressionContext::ExpressionContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::AssignmentExpressionContext*
CodeStubAssemblerParser::ExpressionContext::assignmentExpression() {
  return getRuleContext<CodeStubAssemblerParser::AssignmentExpressionContext>(
      0);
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
  enterRule(_localctx, 12, CodeStubAssemblerParser::RuleExpression);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(161);
    assignmentExpression();

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- AssignmentExpressionContext
//------------------------------------------------------------------

CodeStubAssemblerParser::AssignmentExpressionContext::
    AssignmentExpressionContext(ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::ConditionalExpressionContext*
CodeStubAssemblerParser::AssignmentExpressionContext::conditionalExpression() {
  return getRuleContext<CodeStubAssemblerParser::ConditionalExpressionContext>(
      0);
}

tree::TerminalNode*
CodeStubAssemblerParser::AssignmentExpressionContext::IDENTIFIER() {
  return getToken(CodeStubAssemblerParser::IDENTIFIER, 0);
}

CodeStubAssemblerParser::AssignmentExpressionContext*
CodeStubAssemblerParser::AssignmentExpressionContext::assignmentExpression() {
  return getRuleContext<CodeStubAssemblerParser::AssignmentExpressionContext>(
      0);
}

CodeStubAssemblerParser::AssignmentOperatorContext*
CodeStubAssemblerParser::AssignmentExpressionContext::assignmentOperator() {
  return getRuleContext<CodeStubAssemblerParser::AssignmentOperatorContext>(0);
}

size_t CodeStubAssemblerParser::AssignmentExpressionContext::getRuleIndex()
    const {
  return CodeStubAssemblerParser::RuleAssignmentExpression;
}

void CodeStubAssemblerParser::AssignmentExpressionContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr)
    parserListener->enterAssignmentExpression(this);
}

void CodeStubAssemblerParser::AssignmentExpressionContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitAssignmentExpression(this);
}

antlrcpp::Any CodeStubAssemblerParser::AssignmentExpressionContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitAssignmentExpression(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::AssignmentExpressionContext*
CodeStubAssemblerParser::assignmentExpression() {
  AssignmentExpressionContext* _localctx =
      _tracker.createInstance<AssignmentExpressionContext>(_ctx, getState());
  enterRule(_localctx, 14, CodeStubAssemblerParser::RuleAssignmentExpression);

  auto onExit = finally([=] { exitRule(); });
  try {
    setState(171);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
        _input, 8, _ctx)) {
      case 1: {
        enterOuterAlt(_localctx, 1);
        setState(163);
        conditionalExpression();
        break;
      }

      case 2: {
        enterOuterAlt(_localctx, 2);
        setState(164);
        match(CodeStubAssemblerParser::IDENTIFIER);
        setState(165);
        match(CodeStubAssemblerParser::T__15);
        setState(166);
        assignmentExpression();
        break;
      }

      case 3: {
        enterOuterAlt(_localctx, 3);
        setState(167);
        match(CodeStubAssemblerParser::IDENTIFIER);
        setState(168);
        assignmentOperator();
        setState(169);
        assignmentExpression();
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

//----------------- ConditionalExpressionContext
//------------------------------------------------------------------

CodeStubAssemblerParser::ConditionalExpressionContext::
    ConditionalExpressionContext(ParserRuleContext* parent,
                                 size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::LogicalORExpressionContext*
CodeStubAssemblerParser::ConditionalExpressionContext::logicalORExpression() {
  return getRuleContext<CodeStubAssemblerParser::LogicalORExpressionContext>(0);
}

std::vector<CodeStubAssemblerParser::AssignmentExpressionContext*>
CodeStubAssemblerParser::ConditionalExpressionContext::assignmentExpression() {
  return getRuleContexts<
      CodeStubAssemblerParser::AssignmentExpressionContext>();
}

CodeStubAssemblerParser::AssignmentExpressionContext*
CodeStubAssemblerParser::ConditionalExpressionContext::assignmentExpression(
    size_t i) {
  return getRuleContext<CodeStubAssemblerParser::AssignmentExpressionContext>(
      i);
}

size_t CodeStubAssemblerParser::ConditionalExpressionContext::getRuleIndex()
    const {
  return CodeStubAssemblerParser::RuleConditionalExpression;
}

void CodeStubAssemblerParser::ConditionalExpressionContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr)
    parserListener->enterConditionalExpression(this);
}

void CodeStubAssemblerParser::ConditionalExpressionContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr)
    parserListener->exitConditionalExpression(this);
}

antlrcpp::Any CodeStubAssemblerParser::ConditionalExpressionContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitConditionalExpression(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::ConditionalExpressionContext*
CodeStubAssemblerParser::conditionalExpression() {
  ConditionalExpressionContext* _localctx =
      _tracker.createInstance<ConditionalExpressionContext>(_ctx, getState());
  enterRule(_localctx, 16, CodeStubAssemblerParser::RuleConditionalExpression);

  auto onExit = finally([=] { exitRule(); });
  try {
    setState(180);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
        _input, 9, _ctx)) {
      case 1: {
        enterOuterAlt(_localctx, 1);
        setState(173);
        logicalORExpression(0);
        break;
      }

      case 2: {
        enterOuterAlt(_localctx, 2);
        setState(174);
        logicalORExpression(0);
        setState(175);
        match(CodeStubAssemblerParser::T__16);
        setState(176);
        assignmentExpression();
        setState(177);
        match(CodeStubAssemblerParser::T__14);
        setState(178);
        assignmentExpression();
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

//----------------- LogicalORExpressionContext
//------------------------------------------------------------------

CodeStubAssemblerParser::LogicalORExpressionContext::LogicalORExpressionContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::LogicalANDExpressionContext*
CodeStubAssemblerParser::LogicalORExpressionContext::logicalANDExpression() {
  return getRuleContext<CodeStubAssemblerParser::LogicalANDExpressionContext>(
      0);
}

CodeStubAssemblerParser::LogicalORExpressionContext*
CodeStubAssemblerParser::LogicalORExpressionContext::logicalORExpression() {
  return getRuleContext<CodeStubAssemblerParser::LogicalORExpressionContext>(0);
}

size_t CodeStubAssemblerParser::LogicalORExpressionContext::getRuleIndex()
    const {
  return CodeStubAssemblerParser::RuleLogicalORExpression;
}

void CodeStubAssemblerParser::LogicalORExpressionContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterLogicalORExpression(this);
}

void CodeStubAssemblerParser::LogicalORExpressionContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitLogicalORExpression(this);
}

antlrcpp::Any CodeStubAssemblerParser::LogicalORExpressionContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitLogicalORExpression(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::LogicalORExpressionContext*
CodeStubAssemblerParser::logicalORExpression() {
  return logicalORExpression(0);
}

CodeStubAssemblerParser::LogicalORExpressionContext*
CodeStubAssemblerParser::logicalORExpression(int precedence) {
  ParserRuleContext* parentContext = _ctx;
  size_t parentState = getState();
  CodeStubAssemblerParser::LogicalORExpressionContext* _localctx =
      _tracker.createInstance<LogicalORExpressionContext>(_ctx, parentState);
  CodeStubAssemblerParser::LogicalORExpressionContext* previousContext =
      _localctx;
  size_t startState = 18;
  enterRecursionRule(_localctx, 18,
                     CodeStubAssemblerParser::RuleLogicalORExpression,
                     precedence);

  auto onExit = finally([=] { unrollRecursionContexts(parentContext); });
  try {
    size_t alt;
    enterOuterAlt(_localctx, 1);
    setState(183);
    logicalANDExpression(0);
    _ctx->stop = _input->LT(-1);
    setState(190);
    _errHandler->sync(this);
    alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 10,
                                                                     _ctx);
    while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER) {
      if (alt == 1) {
        if (!_parseListeners.empty()) triggerExitRuleEvent();
        previousContext = _localctx;
        _localctx = _tracker.createInstance<LogicalORExpressionContext>(
            parentContext, parentState);
        pushNewRecursionContext(_localctx, startState, RuleLogicalORExpression);
        setState(185);

        if (!(precpred(_ctx, 1)))
          throw FailedPredicateException(this, "precpred(_ctx, 1)");
        setState(186);
        match(CodeStubAssemblerParser::T__17);
        setState(187);
        logicalANDExpression(0);
      }
      setState(192);
      _errHandler->sync(this);
      alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
          _input, 10, _ctx);
    }
  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }
  return _localctx;
}

//----------------- LogicalANDExpressionContext
//------------------------------------------------------------------

CodeStubAssemblerParser::LogicalANDExpressionContext::
    LogicalANDExpressionContext(ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::BitwiseORExpressionContext*
CodeStubAssemblerParser::LogicalANDExpressionContext::bitwiseORExpression() {
  return getRuleContext<CodeStubAssemblerParser::BitwiseORExpressionContext>(0);
}

CodeStubAssemblerParser::LogicalANDExpressionContext*
CodeStubAssemblerParser::LogicalANDExpressionContext::logicalANDExpression() {
  return getRuleContext<CodeStubAssemblerParser::LogicalANDExpressionContext>(
      0);
}

size_t CodeStubAssemblerParser::LogicalANDExpressionContext::getRuleIndex()
    const {
  return CodeStubAssemblerParser::RuleLogicalANDExpression;
}

void CodeStubAssemblerParser::LogicalANDExpressionContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr)
    parserListener->enterLogicalANDExpression(this);
}

void CodeStubAssemblerParser::LogicalANDExpressionContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitLogicalANDExpression(this);
}

antlrcpp::Any CodeStubAssemblerParser::LogicalANDExpressionContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitLogicalANDExpression(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::LogicalANDExpressionContext*
CodeStubAssemblerParser::logicalANDExpression() {
  return logicalANDExpression(0);
}

CodeStubAssemblerParser::LogicalANDExpressionContext*
CodeStubAssemblerParser::logicalANDExpression(int precedence) {
  ParserRuleContext* parentContext = _ctx;
  size_t parentState = getState();
  CodeStubAssemblerParser::LogicalANDExpressionContext* _localctx =
      _tracker.createInstance<LogicalANDExpressionContext>(_ctx, parentState);
  CodeStubAssemblerParser::LogicalANDExpressionContext* previousContext =
      _localctx;
  size_t startState = 20;
  enterRecursionRule(_localctx, 20,
                     CodeStubAssemblerParser::RuleLogicalANDExpression,
                     precedence);

  auto onExit = finally([=] { unrollRecursionContexts(parentContext); });
  try {
    size_t alt;
    enterOuterAlt(_localctx, 1);
    setState(194);
    bitwiseORExpression(0);
    _ctx->stop = _input->LT(-1);
    setState(201);
    _errHandler->sync(this);
    alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 11,
                                                                     _ctx);
    while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER) {
      if (alt == 1) {
        if (!_parseListeners.empty()) triggerExitRuleEvent();
        previousContext = _localctx;
        _localctx = _tracker.createInstance<LogicalANDExpressionContext>(
            parentContext, parentState);
        pushNewRecursionContext(_localctx, startState,
                                RuleLogicalANDExpression);
        setState(196);

        if (!(precpred(_ctx, 1)))
          throw FailedPredicateException(this, "precpred(_ctx, 1)");
        setState(197);
        match(CodeStubAssemblerParser::T__18);
        setState(198);
        bitwiseORExpression(0);
      }
      setState(203);
      _errHandler->sync(this);
      alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
          _input, 11, _ctx);
    }
  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }
  return _localctx;
}

//----------------- BitwiseORExpressionContext
//------------------------------------------------------------------

CodeStubAssemblerParser::BitwiseORExpressionContext::BitwiseORExpressionContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::BitwiseXORExpressionContext*
CodeStubAssemblerParser::BitwiseORExpressionContext::bitwiseXORExpression() {
  return getRuleContext<CodeStubAssemblerParser::BitwiseXORExpressionContext>(
      0);
}

CodeStubAssemblerParser::BitwiseORExpressionContext*
CodeStubAssemblerParser::BitwiseORExpressionContext::bitwiseORExpression() {
  return getRuleContext<CodeStubAssemblerParser::BitwiseORExpressionContext>(0);
}

size_t CodeStubAssemblerParser::BitwiseORExpressionContext::getRuleIndex()
    const {
  return CodeStubAssemblerParser::RuleBitwiseORExpression;
}

void CodeStubAssemblerParser::BitwiseORExpressionContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterBitwiseORExpression(this);
}

void CodeStubAssemblerParser::BitwiseORExpressionContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitBitwiseORExpression(this);
}

antlrcpp::Any CodeStubAssemblerParser::BitwiseORExpressionContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitBitwiseORExpression(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::BitwiseORExpressionContext*
CodeStubAssemblerParser::bitwiseORExpression() {
  return bitwiseORExpression(0);
}

CodeStubAssemblerParser::BitwiseORExpressionContext*
CodeStubAssemblerParser::bitwiseORExpression(int precedence) {
  ParserRuleContext* parentContext = _ctx;
  size_t parentState = getState();
  CodeStubAssemblerParser::BitwiseORExpressionContext* _localctx =
      _tracker.createInstance<BitwiseORExpressionContext>(_ctx, parentState);
  CodeStubAssemblerParser::BitwiseORExpressionContext* previousContext =
      _localctx;
  size_t startState = 22;
  enterRecursionRule(_localctx, 22,
                     CodeStubAssemblerParser::RuleBitwiseORExpression,
                     precedence);

  auto onExit = finally([=] { unrollRecursionContexts(parentContext); });
  try {
    size_t alt;
    enterOuterAlt(_localctx, 1);
    setState(205);
    bitwiseXORExpression(0);
    _ctx->stop = _input->LT(-1);
    setState(212);
    _errHandler->sync(this);
    alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 12,
                                                                     _ctx);
    while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER) {
      if (alt == 1) {
        if (!_parseListeners.empty()) triggerExitRuleEvent();
        previousContext = _localctx;
        _localctx = _tracker.createInstance<BitwiseORExpressionContext>(
            parentContext, parentState);
        pushNewRecursionContext(_localctx, startState, RuleBitwiseORExpression);
        setState(207);

        if (!(precpred(_ctx, 1)))
          throw FailedPredicateException(this, "precpred(_ctx, 1)");
        setState(208);
        match(CodeStubAssemblerParser::T__19);
        setState(209);
        bitwiseXORExpression(0);
      }
      setState(214);
      _errHandler->sync(this);
      alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
          _input, 12, _ctx);
    }
  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }
  return _localctx;
}

//----------------- BitwiseXORExpressionContext
//------------------------------------------------------------------

CodeStubAssemblerParser::BitwiseXORExpressionContext::
    BitwiseXORExpressionContext(ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::BitwiseANDExpressionContext*
CodeStubAssemblerParser::BitwiseXORExpressionContext::bitwiseANDExpression() {
  return getRuleContext<CodeStubAssemblerParser::BitwiseANDExpressionContext>(
      0);
}

CodeStubAssemblerParser::BitwiseXORExpressionContext*
CodeStubAssemblerParser::BitwiseXORExpressionContext::bitwiseXORExpression() {
  return getRuleContext<CodeStubAssemblerParser::BitwiseXORExpressionContext>(
      0);
}

size_t CodeStubAssemblerParser::BitwiseXORExpressionContext::getRuleIndex()
    const {
  return CodeStubAssemblerParser::RuleBitwiseXORExpression;
}

void CodeStubAssemblerParser::BitwiseXORExpressionContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr)
    parserListener->enterBitwiseXORExpression(this);
}

void CodeStubAssemblerParser::BitwiseXORExpressionContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitBitwiseXORExpression(this);
}

antlrcpp::Any CodeStubAssemblerParser::BitwiseXORExpressionContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitBitwiseXORExpression(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::BitwiseXORExpressionContext*
CodeStubAssemblerParser::bitwiseXORExpression() {
  return bitwiseXORExpression(0);
}

CodeStubAssemblerParser::BitwiseXORExpressionContext*
CodeStubAssemblerParser::bitwiseXORExpression(int precedence) {
  ParserRuleContext* parentContext = _ctx;
  size_t parentState = getState();
  CodeStubAssemblerParser::BitwiseXORExpressionContext* _localctx =
      _tracker.createInstance<BitwiseXORExpressionContext>(_ctx, parentState);
  CodeStubAssemblerParser::BitwiseXORExpressionContext* previousContext =
      _localctx;
  size_t startState = 24;
  enterRecursionRule(_localctx, 24,
                     CodeStubAssemblerParser::RuleBitwiseXORExpression,
                     precedence);

  auto onExit = finally([=] { unrollRecursionContexts(parentContext); });
  try {
    size_t alt;
    enterOuterAlt(_localctx, 1);
    setState(216);
    bitwiseANDExpression(0);
    _ctx->stop = _input->LT(-1);
    setState(223);
    _errHandler->sync(this);
    alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 13,
                                                                     _ctx);
    while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER) {
      if (alt == 1) {
        if (!_parseListeners.empty()) triggerExitRuleEvent();
        previousContext = _localctx;
        _localctx = _tracker.createInstance<BitwiseXORExpressionContext>(
            parentContext, parentState);
        pushNewRecursionContext(_localctx, startState,
                                RuleBitwiseXORExpression);
        setState(218);

        if (!(precpred(_ctx, 1)))
          throw FailedPredicateException(this, "precpred(_ctx, 1)");
        setState(219);
        match(CodeStubAssemblerParser::T__20);
        setState(220);
        bitwiseANDExpression(0);
      }
      setState(225);
      _errHandler->sync(this);
      alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
          _input, 13, _ctx);
    }
  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }
  return _localctx;
}

//----------------- BitwiseANDExpressionContext
//------------------------------------------------------------------

CodeStubAssemblerParser::BitwiseANDExpressionContext::
    BitwiseANDExpressionContext(ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::EqualityExpressionContext*
CodeStubAssemblerParser::BitwiseANDExpressionContext::equalityExpression() {
  return getRuleContext<CodeStubAssemblerParser::EqualityExpressionContext>(0);
}

CodeStubAssemblerParser::BitwiseANDExpressionContext*
CodeStubAssemblerParser::BitwiseANDExpressionContext::bitwiseANDExpression() {
  return getRuleContext<CodeStubAssemblerParser::BitwiseANDExpressionContext>(
      0);
}

size_t CodeStubAssemblerParser::BitwiseANDExpressionContext::getRuleIndex()
    const {
  return CodeStubAssemblerParser::RuleBitwiseANDExpression;
}

void CodeStubAssemblerParser::BitwiseANDExpressionContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr)
    parserListener->enterBitwiseANDExpression(this);
}

void CodeStubAssemblerParser::BitwiseANDExpressionContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitBitwiseANDExpression(this);
}

antlrcpp::Any CodeStubAssemblerParser::BitwiseANDExpressionContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitBitwiseANDExpression(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::BitwiseANDExpressionContext*
CodeStubAssemblerParser::bitwiseANDExpression() {
  return bitwiseANDExpression(0);
}

CodeStubAssemblerParser::BitwiseANDExpressionContext*
CodeStubAssemblerParser::bitwiseANDExpression(int precedence) {
  ParserRuleContext* parentContext = _ctx;
  size_t parentState = getState();
  CodeStubAssemblerParser::BitwiseANDExpressionContext* _localctx =
      _tracker.createInstance<BitwiseANDExpressionContext>(_ctx, parentState);
  CodeStubAssemblerParser::BitwiseANDExpressionContext* previousContext =
      _localctx;
  size_t startState = 26;
  enterRecursionRule(_localctx, 26,
                     CodeStubAssemblerParser::RuleBitwiseANDExpression,
                     precedence);

  auto onExit = finally([=] { unrollRecursionContexts(parentContext); });
  try {
    size_t alt;
    enterOuterAlt(_localctx, 1);
    setState(227);
    equalityExpression(0);
    _ctx->stop = _input->LT(-1);
    setState(234);
    _errHandler->sync(this);
    alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 14,
                                                                     _ctx);
    while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER) {
      if (alt == 1) {
        if (!_parseListeners.empty()) triggerExitRuleEvent();
        previousContext = _localctx;
        _localctx = _tracker.createInstance<BitwiseANDExpressionContext>(
            parentContext, parentState);
        pushNewRecursionContext(_localctx, startState,
                                RuleBitwiseANDExpression);
        setState(229);

        if (!(precpred(_ctx, 1)))
          throw FailedPredicateException(this, "precpred(_ctx, 1)");
        setState(230);
        match(CodeStubAssemblerParser::T__21);
        setState(231);
        equalityExpression(0);
      }
      setState(236);
      _errHandler->sync(this);
      alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
          _input, 14, _ctx);
    }
  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }
  return _localctx;
}

//----------------- EqualityExpressionContext
//------------------------------------------------------------------

CodeStubAssemblerParser::EqualityExpressionContext::EqualityExpressionContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::RelationalExpressionContext*
CodeStubAssemblerParser::EqualityExpressionContext::relationalExpression() {
  return getRuleContext<CodeStubAssemblerParser::RelationalExpressionContext>(
      0);
}

CodeStubAssemblerParser::EqualityExpressionContext*
CodeStubAssemblerParser::EqualityExpressionContext::equalityExpression() {
  return getRuleContext<CodeStubAssemblerParser::EqualityExpressionContext>(0);
}

tree::TerminalNode*
CodeStubAssemblerParser::EqualityExpressionContext::EQUAL() {
  return getToken(CodeStubAssemblerParser::EQUAL, 0);
}

tree::TerminalNode*
CodeStubAssemblerParser::EqualityExpressionContext::NOT_EQUAL() {
  return getToken(CodeStubAssemblerParser::NOT_EQUAL, 0);
}

size_t CodeStubAssemblerParser::EqualityExpressionContext::getRuleIndex()
    const {
  return CodeStubAssemblerParser::RuleEqualityExpression;
}

void CodeStubAssemblerParser::EqualityExpressionContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterEqualityExpression(this);
}

void CodeStubAssemblerParser::EqualityExpressionContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitEqualityExpression(this);
}

antlrcpp::Any CodeStubAssemblerParser::EqualityExpressionContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitEqualityExpression(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::EqualityExpressionContext*
CodeStubAssemblerParser::equalityExpression() {
  return equalityExpression(0);
}

CodeStubAssemblerParser::EqualityExpressionContext*
CodeStubAssemblerParser::equalityExpression(int precedence) {
  ParserRuleContext* parentContext = _ctx;
  size_t parentState = getState();
  CodeStubAssemblerParser::EqualityExpressionContext* _localctx =
      _tracker.createInstance<EqualityExpressionContext>(_ctx, parentState);
  CodeStubAssemblerParser::EqualityExpressionContext* previousContext =
      _localctx;
  size_t startState = 28;
  enterRecursionRule(_localctx, 28,
                     CodeStubAssemblerParser::RuleEqualityExpression,
                     precedence);

  size_t _la = 0;

  auto onExit = finally([=] { unrollRecursionContexts(parentContext); });
  try {
    size_t alt;
    enterOuterAlt(_localctx, 1);
    setState(238);
    relationalExpression(0);
    _ctx->stop = _input->LT(-1);
    setState(245);
    _errHandler->sync(this);
    alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 15,
                                                                     _ctx);
    while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER) {
      if (alt == 1) {
        if (!_parseListeners.empty()) triggerExitRuleEvent();
        previousContext = _localctx;
        _localctx = _tracker.createInstance<EqualityExpressionContext>(
            parentContext, parentState);
        pushNewRecursionContext(_localctx, startState, RuleEqualityExpression);
        setState(240);

        if (!(precpred(_ctx, 1)))
          throw FailedPredicateException(this, "precpred(_ctx, 1)");
        setState(241);
        dynamic_cast<EqualityExpressionContext*>(_localctx)->op = _input->LT(1);
        _la = _input->LA(1);
        if (!(_la == CodeStubAssemblerParser::EQUAL

              || _la == CodeStubAssemblerParser::NOT_EQUAL)) {
          dynamic_cast<EqualityExpressionContext*>(_localctx)->op =
              _errHandler->recoverInline(this);
        } else {
          _errHandler->reportMatch(this);
          consume();
        }
        setState(242);
        relationalExpression(0);
      }
      setState(247);
      _errHandler->sync(this);
      alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
          _input, 15, _ctx);
    }
  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }
  return _localctx;
}

//----------------- RelationalExpressionContext
//------------------------------------------------------------------

CodeStubAssemblerParser::RelationalExpressionContext::
    RelationalExpressionContext(ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::ShiftExpressionContext*
CodeStubAssemblerParser::RelationalExpressionContext::shiftExpression() {
  return getRuleContext<CodeStubAssemblerParser::ShiftExpressionContext>(0);
}

CodeStubAssemblerParser::RelationalExpressionContext*
CodeStubAssemblerParser::RelationalExpressionContext::relationalExpression() {
  return getRuleContext<CodeStubAssemblerParser::RelationalExpressionContext>(
      0);
}

tree::TerminalNode*
CodeStubAssemblerParser::RelationalExpressionContext::LESS_THAN() {
  return getToken(CodeStubAssemblerParser::LESS_THAN, 0);
}

tree::TerminalNode*
CodeStubAssemblerParser::RelationalExpressionContext::LESS_THAN_EQUAL() {
  return getToken(CodeStubAssemblerParser::LESS_THAN_EQUAL, 0);
}

tree::TerminalNode*
CodeStubAssemblerParser::RelationalExpressionContext::GREATER_THAN() {
  return getToken(CodeStubAssemblerParser::GREATER_THAN, 0);
}

tree::TerminalNode*
CodeStubAssemblerParser::RelationalExpressionContext::GREATER_THAN_EQUAL() {
  return getToken(CodeStubAssemblerParser::GREATER_THAN_EQUAL, 0);
}

size_t CodeStubAssemblerParser::RelationalExpressionContext::getRuleIndex()
    const {
  return CodeStubAssemblerParser::RuleRelationalExpression;
}

void CodeStubAssemblerParser::RelationalExpressionContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr)
    parserListener->enterRelationalExpression(this);
}

void CodeStubAssemblerParser::RelationalExpressionContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitRelationalExpression(this);
}

antlrcpp::Any CodeStubAssemblerParser::RelationalExpressionContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitRelationalExpression(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::RelationalExpressionContext*
CodeStubAssemblerParser::relationalExpression() {
  return relationalExpression(0);
}

CodeStubAssemblerParser::RelationalExpressionContext*
CodeStubAssemblerParser::relationalExpression(int precedence) {
  ParserRuleContext* parentContext = _ctx;
  size_t parentState = getState();
  CodeStubAssemblerParser::RelationalExpressionContext* _localctx =
      _tracker.createInstance<RelationalExpressionContext>(_ctx, parentState);
  CodeStubAssemblerParser::RelationalExpressionContext* previousContext =
      _localctx;
  size_t startState = 30;
  enterRecursionRule(_localctx, 30,
                     CodeStubAssemblerParser::RuleRelationalExpression,
                     precedence);

  size_t _la = 0;

  auto onExit = finally([=] { unrollRecursionContexts(parentContext); });
  try {
    size_t alt;
    enterOuterAlt(_localctx, 1);
    setState(249);
    shiftExpression(0);
    _ctx->stop = _input->LT(-1);
    setState(256);
    _errHandler->sync(this);
    alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 16,
                                                                     _ctx);
    while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER) {
      if (alt == 1) {
        if (!_parseListeners.empty()) triggerExitRuleEvent();
        previousContext = _localctx;
        _localctx = _tracker.createInstance<RelationalExpressionContext>(
            parentContext, parentState);
        pushNewRecursionContext(_localctx, startState,
                                RuleRelationalExpression);
        setState(251);

        if (!(precpred(_ctx, 1)))
          throw FailedPredicateException(this, "precpred(_ctx, 1)");
        setState(252);
        dynamic_cast<RelationalExpressionContext*>(_localctx)->op =
            _input->LT(1);
        _la = _input->LA(1);
        if (!((((_la & ~0x3fULL) == 0) &&
               ((1ULL << _la) &
                ((1ULL << CodeStubAssemblerParser::LESS_THAN) |
                 (1ULL << CodeStubAssemblerParser::LESS_THAN_EQUAL) |
                 (1ULL << CodeStubAssemblerParser::GREATER_THAN) |
                 (1ULL << CodeStubAssemblerParser::GREATER_THAN_EQUAL))) !=
                   0))) {
          dynamic_cast<RelationalExpressionContext*>(_localctx)->op =
              _errHandler->recoverInline(this);
        } else {
          _errHandler->reportMatch(this);
          consume();
        }
        setState(253);
        shiftExpression(0);
      }
      setState(258);
      _errHandler->sync(this);
      alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
          _input, 16, _ctx);
    }
  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }
  return _localctx;
}

//----------------- ShiftExpressionContext
//------------------------------------------------------------------

CodeStubAssemblerParser::ShiftExpressionContext::ShiftExpressionContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::AdditiveExpressionContext*
CodeStubAssemblerParser::ShiftExpressionContext::additiveExpression() {
  return getRuleContext<CodeStubAssemblerParser::AdditiveExpressionContext>(0);
}

CodeStubAssemblerParser::ShiftExpressionContext*
CodeStubAssemblerParser::ShiftExpressionContext::shiftExpression() {
  return getRuleContext<CodeStubAssemblerParser::ShiftExpressionContext>(0);
}

tree::TerminalNode*
CodeStubAssemblerParser::ShiftExpressionContext::SHIFT_RIGHT() {
  return getToken(CodeStubAssemblerParser::SHIFT_RIGHT, 0);
}

tree::TerminalNode*
CodeStubAssemblerParser::ShiftExpressionContext::SHIFT_LEFT() {
  return getToken(CodeStubAssemblerParser::SHIFT_LEFT, 0);
}

tree::TerminalNode*
CodeStubAssemblerParser::ShiftExpressionContext::SHIFT_RIGHT_ARITHMETIC() {
  return getToken(CodeStubAssemblerParser::SHIFT_RIGHT_ARITHMETIC, 0);
}

size_t CodeStubAssemblerParser::ShiftExpressionContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleShiftExpression;
}

void CodeStubAssemblerParser::ShiftExpressionContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterShiftExpression(this);
}

void CodeStubAssemblerParser::ShiftExpressionContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitShiftExpression(this);
}

antlrcpp::Any CodeStubAssemblerParser::ShiftExpressionContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitShiftExpression(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::ShiftExpressionContext*
CodeStubAssemblerParser::shiftExpression() {
  return shiftExpression(0);
}

CodeStubAssemblerParser::ShiftExpressionContext*
CodeStubAssemblerParser::shiftExpression(int precedence) {
  ParserRuleContext* parentContext = _ctx;
  size_t parentState = getState();
  CodeStubAssemblerParser::ShiftExpressionContext* _localctx =
      _tracker.createInstance<ShiftExpressionContext>(_ctx, parentState);
  CodeStubAssemblerParser::ShiftExpressionContext* previousContext = _localctx;
  size_t startState = 32;
  enterRecursionRule(_localctx, 32,
                     CodeStubAssemblerParser::RuleShiftExpression, precedence);

  auto onExit = finally([=] { unrollRecursionContexts(parentContext); });
  try {
    size_t alt;
    enterOuterAlt(_localctx, 1);
    setState(260);
    additiveExpression(0);
    _ctx->stop = _input->LT(-1);
    setState(273);
    _errHandler->sync(this);
    alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 18,
                                                                     _ctx);
    while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER) {
      if (alt == 1) {
        if (!_parseListeners.empty()) triggerExitRuleEvent();
        previousContext = _localctx;
        setState(271);
        _errHandler->sync(this);
        switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
            _input, 17, _ctx)) {
          case 1: {
            _localctx = _tracker.createInstance<ShiftExpressionContext>(
                parentContext, parentState);
            pushNewRecursionContext(_localctx, startState, RuleShiftExpression);
            setState(262);

            if (!(precpred(_ctx, 3)))
              throw FailedPredicateException(this, "precpred(_ctx, 3)");
            setState(263);
            match(CodeStubAssemblerParser::SHIFT_RIGHT);
            setState(264);
            additiveExpression(0);
            break;
          }

          case 2: {
            _localctx = _tracker.createInstance<ShiftExpressionContext>(
                parentContext, parentState);
            pushNewRecursionContext(_localctx, startState, RuleShiftExpression);
            setState(265);

            if (!(precpred(_ctx, 2)))
              throw FailedPredicateException(this, "precpred(_ctx, 2)");
            setState(266);
            match(CodeStubAssemblerParser::SHIFT_LEFT);
            setState(267);
            additiveExpression(0);
            break;
          }

          case 3: {
            _localctx = _tracker.createInstance<ShiftExpressionContext>(
                parentContext, parentState);
            pushNewRecursionContext(_localctx, startState, RuleShiftExpression);
            setState(268);

            if (!(precpred(_ctx, 1)))
              throw FailedPredicateException(this, "precpred(_ctx, 1)");
            setState(269);
            match(CodeStubAssemblerParser::SHIFT_RIGHT_ARITHMETIC);
            setState(270);
            additiveExpression(0);
            break;
          }
        }
      }
      setState(275);
      _errHandler->sync(this);
      alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
          _input, 18, _ctx);
    }
  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }
  return _localctx;
}

//----------------- AdditiveExpressionContext
//------------------------------------------------------------------

CodeStubAssemblerParser::AdditiveExpressionContext::AdditiveExpressionContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::MultiplicativeExpressionContext*
CodeStubAssemblerParser::AdditiveExpressionContext::multiplicativeExpression() {
  return getRuleContext<
      CodeStubAssemblerParser::MultiplicativeExpressionContext>(0);
}

CodeStubAssemblerParser::AdditiveExpressionContext*
CodeStubAssemblerParser::AdditiveExpressionContext::additiveExpression() {
  return getRuleContext<CodeStubAssemblerParser::AdditiveExpressionContext>(0);
}

tree::TerminalNode* CodeStubAssemblerParser::AdditiveExpressionContext::PLUS() {
  return getToken(CodeStubAssemblerParser::PLUS, 0);
}

tree::TerminalNode*
CodeStubAssemblerParser::AdditiveExpressionContext::MINUS() {
  return getToken(CodeStubAssemblerParser::MINUS, 0);
}

size_t CodeStubAssemblerParser::AdditiveExpressionContext::getRuleIndex()
    const {
  return CodeStubAssemblerParser::RuleAdditiveExpression;
}

void CodeStubAssemblerParser::AdditiveExpressionContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterAdditiveExpression(this);
}

void CodeStubAssemblerParser::AdditiveExpressionContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitAdditiveExpression(this);
}

antlrcpp::Any CodeStubAssemblerParser::AdditiveExpressionContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitAdditiveExpression(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::AdditiveExpressionContext*
CodeStubAssemblerParser::additiveExpression() {
  return additiveExpression(0);
}

CodeStubAssemblerParser::AdditiveExpressionContext*
CodeStubAssemblerParser::additiveExpression(int precedence) {
  ParserRuleContext* parentContext = _ctx;
  size_t parentState = getState();
  CodeStubAssemblerParser::AdditiveExpressionContext* _localctx =
      _tracker.createInstance<AdditiveExpressionContext>(_ctx, parentState);
  CodeStubAssemblerParser::AdditiveExpressionContext* previousContext =
      _localctx;
  size_t startState = 34;
  enterRecursionRule(_localctx, 34,
                     CodeStubAssemblerParser::RuleAdditiveExpression,
                     precedence);

  size_t _la = 0;

  auto onExit = finally([=] { unrollRecursionContexts(parentContext); });
  try {
    size_t alt;
    enterOuterAlt(_localctx, 1);
    setState(277);
    multiplicativeExpression(0);
    _ctx->stop = _input->LT(-1);
    setState(284);
    _errHandler->sync(this);
    alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 19,
                                                                     _ctx);
    while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER) {
      if (alt == 1) {
        if (!_parseListeners.empty()) triggerExitRuleEvent();
        previousContext = _localctx;
        _localctx = _tracker.createInstance<AdditiveExpressionContext>(
            parentContext, parentState);
        pushNewRecursionContext(_localctx, startState, RuleAdditiveExpression);
        setState(279);

        if (!(precpred(_ctx, 1)))
          throw FailedPredicateException(this, "precpred(_ctx, 1)");
        setState(280);
        dynamic_cast<AdditiveExpressionContext*>(_localctx)->op = _input->LT(1);
        _la = _input->LA(1);
        if (!(_la == CodeStubAssemblerParser::PLUS

              || _la == CodeStubAssemblerParser::MINUS)) {
          dynamic_cast<AdditiveExpressionContext*>(_localctx)->op =
              _errHandler->recoverInline(this);
        } else {
          _errHandler->reportMatch(this);
          consume();
        }
        setState(281);
        multiplicativeExpression(0);
      }
      setState(286);
      _errHandler->sync(this);
      alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
          _input, 19, _ctx);
    }
  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }
  return _localctx;
}

//----------------- MultiplicativeExpressionContext
//------------------------------------------------------------------

CodeStubAssemblerParser::MultiplicativeExpressionContext::
    MultiplicativeExpressionContext(ParserRuleContext* parent,
                                    size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::UnaryExpressionContext*
CodeStubAssemblerParser::MultiplicativeExpressionContext::unaryExpression() {
  return getRuleContext<CodeStubAssemblerParser::UnaryExpressionContext>(0);
}

CodeStubAssemblerParser::MultiplicativeExpressionContext*
CodeStubAssemblerParser::MultiplicativeExpressionContext::
    multiplicativeExpression() {
  return getRuleContext<
      CodeStubAssemblerParser::MultiplicativeExpressionContext>(0);
}

tree::TerminalNode*
CodeStubAssemblerParser::MultiplicativeExpressionContext::MULTIPLY() {
  return getToken(CodeStubAssemblerParser::MULTIPLY, 0);
}

tree::TerminalNode*
CodeStubAssemblerParser::MultiplicativeExpressionContext::DIVIDE() {
  return getToken(CodeStubAssemblerParser::DIVIDE, 0);
}

tree::TerminalNode*
CodeStubAssemblerParser::MultiplicativeExpressionContext::MODULO() {
  return getToken(CodeStubAssemblerParser::MODULO, 0);
}

size_t CodeStubAssemblerParser::MultiplicativeExpressionContext::getRuleIndex()
    const {
  return CodeStubAssemblerParser::RuleMultiplicativeExpression;
}

void CodeStubAssemblerParser::MultiplicativeExpressionContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr)
    parserListener->enterMultiplicativeExpression(this);
}

void CodeStubAssemblerParser::MultiplicativeExpressionContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr)
    parserListener->exitMultiplicativeExpression(this);
}

antlrcpp::Any CodeStubAssemblerParser::MultiplicativeExpressionContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitMultiplicativeExpression(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::MultiplicativeExpressionContext*
CodeStubAssemblerParser::multiplicativeExpression() {
  return multiplicativeExpression(0);
}

CodeStubAssemblerParser::MultiplicativeExpressionContext*
CodeStubAssemblerParser::multiplicativeExpression(int precedence) {
  ParserRuleContext* parentContext = _ctx;
  size_t parentState = getState();
  CodeStubAssemblerParser::MultiplicativeExpressionContext* _localctx =
      _tracker.createInstance<MultiplicativeExpressionContext>(_ctx,
                                                               parentState);
  CodeStubAssemblerParser::MultiplicativeExpressionContext* previousContext =
      _localctx;
  size_t startState = 36;
  enterRecursionRule(_localctx, 36,
                     CodeStubAssemblerParser::RuleMultiplicativeExpression,
                     precedence);

  auto onExit = finally([=] { unrollRecursionContexts(parentContext); });
  try {
    size_t alt;
    enterOuterAlt(_localctx, 1);
    setState(288);
    unaryExpression();
    _ctx->stop = _input->LT(-1);
    setState(301);
    _errHandler->sync(this);
    alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 21,
                                                                     _ctx);
    while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER) {
      if (alt == 1) {
        if (!_parseListeners.empty()) triggerExitRuleEvent();
        previousContext = _localctx;
        setState(299);
        _errHandler->sync(this);
        switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
            _input, 20, _ctx)) {
          case 1: {
            _localctx =
                _tracker.createInstance<MultiplicativeExpressionContext>(
                    parentContext, parentState);
            pushNewRecursionContext(_localctx, startState,
                                    RuleMultiplicativeExpression);
            setState(290);

            if (!(precpred(_ctx, 3)))
              throw FailedPredicateException(this, "precpred(_ctx, 3)");
            setState(291);
            match(CodeStubAssemblerParser::MULTIPLY);
            setState(292);
            unaryExpression();
            break;
          }

          case 2: {
            _localctx =
                _tracker.createInstance<MultiplicativeExpressionContext>(
                    parentContext, parentState);
            pushNewRecursionContext(_localctx, startState,
                                    RuleMultiplicativeExpression);
            setState(293);

            if (!(precpred(_ctx, 2)))
              throw FailedPredicateException(this, "precpred(_ctx, 2)");
            setState(294);
            match(CodeStubAssemblerParser::DIVIDE);
            setState(295);
            unaryExpression();
            break;
          }

          case 3: {
            _localctx =
                _tracker.createInstance<MultiplicativeExpressionContext>(
                    parentContext, parentState);
            pushNewRecursionContext(_localctx, startState,
                                    RuleMultiplicativeExpression);
            setState(296);

            if (!(precpred(_ctx, 1)))
              throw FailedPredicateException(this, "precpred(_ctx, 1)");
            setState(297);
            match(CodeStubAssemblerParser::MODULO);
            setState(298);
            unaryExpression();
            break;
          }
        }
      }
      setState(303);
      _errHandler->sync(this);
      alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
          _input, 21, _ctx);
    }
  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }
  return _localctx;
}

//----------------- UnaryExpressionContext
//------------------------------------------------------------------

CodeStubAssemblerParser::UnaryExpressionContext::UnaryExpressionContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::ArrayAccessContext*
CodeStubAssemblerParser::UnaryExpressionContext::arrayAccess() {
  return getRuleContext<CodeStubAssemblerParser::ArrayAccessContext>(0);
}

tree::TerminalNode*
CodeStubAssemblerParser::UnaryExpressionContext::INCREMENT() {
  return getToken(CodeStubAssemblerParser::INCREMENT, 0);
}

CodeStubAssemblerParser::UnaryExpressionContext*
CodeStubAssemblerParser::UnaryExpressionContext::unaryExpression() {
  return getRuleContext<CodeStubAssemblerParser::UnaryExpressionContext>(0);
}

tree::TerminalNode*
CodeStubAssemblerParser::UnaryExpressionContext::DECREMENT() {
  return getToken(CodeStubAssemblerParser::DECREMENT, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::UnaryExpressionContext::PLUS() {
  return getToken(CodeStubAssemblerParser::PLUS, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::UnaryExpressionContext::MINUS() {
  return getToken(CodeStubAssemblerParser::MINUS, 0);
}

tree::TerminalNode*
CodeStubAssemblerParser::UnaryExpressionContext::BITWISE_NOT() {
  return getToken(CodeStubAssemblerParser::BITWISE_NOT, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::UnaryExpressionContext::NOT() {
  return getToken(CodeStubAssemblerParser::NOT, 0);
}

size_t CodeStubAssemblerParser::UnaryExpressionContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleUnaryExpression;
}

void CodeStubAssemblerParser::UnaryExpressionContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterUnaryExpression(this);
}

void CodeStubAssemblerParser::UnaryExpressionContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitUnaryExpression(this);
}

antlrcpp::Any CodeStubAssemblerParser::UnaryExpressionContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitUnaryExpression(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::UnaryExpressionContext*
CodeStubAssemblerParser::unaryExpression() {
  UnaryExpressionContext* _localctx =
      _tracker.createInstance<UnaryExpressionContext>(_ctx, getState());
  enterRule(_localctx, 38, CodeStubAssemblerParser::RuleUnaryExpression);

  auto onExit = finally([=] { exitRule(); });
  try {
    setState(317);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case CodeStubAssemblerParser::T__11:
      case CodeStubAssemblerParser::CAST_KEYWORD:
      case CodeStubAssemblerParser::MAX:
      case CodeStubAssemblerParser::MIN:
      case CodeStubAssemblerParser::STRING_LITERAL:
      case CodeStubAssemblerParser::IDENTIFIER:
      case CodeStubAssemblerParser::DECIMAL_LITERAL: {
        enterOuterAlt(_localctx, 1);
        setState(304);
        arrayAccess(0);
        break;
      }

      case CodeStubAssemblerParser::INCREMENT: {
        enterOuterAlt(_localctx, 2);
        setState(305);
        match(CodeStubAssemblerParser::INCREMENT);
        setState(306);
        unaryExpression();
        break;
      }

      case CodeStubAssemblerParser::DECREMENT: {
        enterOuterAlt(_localctx, 3);
        setState(307);
        match(CodeStubAssemblerParser::DECREMENT);
        setState(308);
        unaryExpression();
        break;
      }

      case CodeStubAssemblerParser::PLUS: {
        enterOuterAlt(_localctx, 4);
        setState(309);
        match(CodeStubAssemblerParser::PLUS);
        setState(310);
        unaryExpression();
        break;
      }

      case CodeStubAssemblerParser::MINUS: {
        enterOuterAlt(_localctx, 5);
        setState(311);
        match(CodeStubAssemblerParser::MINUS);
        setState(312);
        unaryExpression();
        break;
      }

      case CodeStubAssemblerParser::BITWISE_NOT: {
        enterOuterAlt(_localctx, 6);
        setState(313);
        match(CodeStubAssemblerParser::BITWISE_NOT);
        setState(314);
        unaryExpression();
        break;
      }

      case CodeStubAssemblerParser::NOT: {
        enterOuterAlt(_localctx, 7);
        setState(315);
        match(CodeStubAssemblerParser::NOT);
        setState(316);
        unaryExpression();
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

//----------------- ArrayAccessContext
//------------------------------------------------------------------

CodeStubAssemblerParser::ArrayAccessContext::ArrayAccessContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::FieldAccessContext*
CodeStubAssemblerParser::ArrayAccessContext::fieldAccess() {
  return getRuleContext<CodeStubAssemblerParser::FieldAccessContext>(0);
}

CodeStubAssemblerParser::ArrayAccessContext*
CodeStubAssemblerParser::ArrayAccessContext::arrayAccess() {
  return getRuleContext<CodeStubAssemblerParser::ArrayAccessContext>(0);
}

size_t CodeStubAssemblerParser::ArrayAccessContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleArrayAccess;
}

void CodeStubAssemblerParser::ArrayAccessContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterArrayAccess(this);
}

void CodeStubAssemblerParser::ArrayAccessContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitArrayAccess(this);
}

antlrcpp::Any CodeStubAssemblerParser::ArrayAccessContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitArrayAccess(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::ArrayAccessContext*
CodeStubAssemblerParser::arrayAccess() {
  return arrayAccess(0);
}

CodeStubAssemblerParser::ArrayAccessContext*
CodeStubAssemblerParser::arrayAccess(int precedence) {
  ParserRuleContext* parentContext = _ctx;
  size_t parentState = getState();
  CodeStubAssemblerParser::ArrayAccessContext* _localctx =
      _tracker.createInstance<ArrayAccessContext>(_ctx, parentState);
  CodeStubAssemblerParser::ArrayAccessContext* previousContext = _localctx;
  size_t startState = 40;
  enterRecursionRule(_localctx, 40, CodeStubAssemblerParser::RuleArrayAccess,
                     precedence);

  auto onExit = finally([=] { unrollRecursionContexts(parentContext); });
  try {
    size_t alt;
    enterOuterAlt(_localctx, 1);
    setState(320);
    fieldAccess();
    _ctx->stop = _input->LT(-1);
    setState(329);
    _errHandler->sync(this);
    alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 23,
                                                                     _ctx);
    while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER) {
      if (alt == 1) {
        if (!_parseListeners.empty()) triggerExitRuleEvent();
        previousContext = _localctx;
        _localctx = _tracker.createInstance<ArrayAccessContext>(parentContext,
                                                                parentState);
        pushNewRecursionContext(_localctx, startState, RuleArrayAccess);
        setState(322);

        if (!(precpred(_ctx, 1)))
          throw FailedPredicateException(this, "precpred(_ctx, 1)");
        setState(323);
        match(CodeStubAssemblerParser::T__22);
        setState(324);
        fieldAccess();
        setState(325);
        match(CodeStubAssemblerParser::T__23);
      }
      setState(331);
      _errHandler->sync(this);
      alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
          _input, 23, _ctx);
    }
  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }
  return _localctx;
}

//----------------- FieldAccessContext
//------------------------------------------------------------------

CodeStubAssemblerParser::FieldAccessContext::FieldAccessContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::PrimaryExpressionContext*
CodeStubAssemblerParser::FieldAccessContext::primaryExpression() {
  return getRuleContext<CodeStubAssemblerParser::PrimaryExpressionContext>(0);
}

tree::TerminalNode* CodeStubAssemblerParser::FieldAccessContext::IDENTIFIER() {
  return getToken(CodeStubAssemblerParser::IDENTIFIER, 0);
}

size_t CodeStubAssemblerParser::FieldAccessContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleFieldAccess;
}

void CodeStubAssemblerParser::FieldAccessContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterFieldAccess(this);
}

void CodeStubAssemblerParser::FieldAccessContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitFieldAccess(this);
}

antlrcpp::Any CodeStubAssemblerParser::FieldAccessContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitFieldAccess(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::FieldAccessContext*
CodeStubAssemblerParser::fieldAccess() {
  FieldAccessContext* _localctx =
      _tracker.createInstance<FieldAccessContext>(_ctx, getState());
  enterRule(_localctx, 42, CodeStubAssemblerParser::RuleFieldAccess);

  auto onExit = finally([=] { exitRule(); });
  try {
    setState(337);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
        _input, 24, _ctx)) {
      case 1: {
        enterOuterAlt(_localctx, 1);
        setState(332);
        primaryExpression();
        break;
      }

      case 2: {
        enterOuterAlt(_localctx, 2);
        setState(333);
        primaryExpression();
        setState(334);
        match(CodeStubAssemblerParser::T__24);
        setState(335);
        match(CodeStubAssemblerParser::IDENTIFIER);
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

//----------------- PrimaryExpressionContext
//------------------------------------------------------------------

CodeStubAssemblerParser::PrimaryExpressionContext::PrimaryExpressionContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::HelperCallContext*
CodeStubAssemblerParser::PrimaryExpressionContext::helperCall() {
  return getRuleContext<CodeStubAssemblerParser::HelperCallContext>(0);
}

tree::TerminalNode*
CodeStubAssemblerParser::PrimaryExpressionContext::IDENTIFIER() {
  return getToken(CodeStubAssemblerParser::IDENTIFIER, 0);
}

tree::TerminalNode*
CodeStubAssemblerParser::PrimaryExpressionContext::DECIMAL_LITERAL() {
  return getToken(CodeStubAssemblerParser::DECIMAL_LITERAL, 0);
}

tree::TerminalNode*
CodeStubAssemblerParser::PrimaryExpressionContext::STRING_LITERAL() {
  return getToken(CodeStubAssemblerParser::STRING_LITERAL, 0);
}

tree::TerminalNode*
CodeStubAssemblerParser::PrimaryExpressionContext::CAST_KEYWORD() {
  return getToken(CodeStubAssemblerParser::CAST_KEYWORD, 0);
}

CodeStubAssemblerParser::TypeContext*
CodeStubAssemblerParser::PrimaryExpressionContext::type() {
  return getRuleContext<CodeStubAssemblerParser::TypeContext>(0);
}

CodeStubAssemblerParser::ExpressionContext*
CodeStubAssemblerParser::PrimaryExpressionContext::expression() {
  return getRuleContext<CodeStubAssemblerParser::ExpressionContext>(0);
}

size_t CodeStubAssemblerParser::PrimaryExpressionContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RulePrimaryExpression;
}

void CodeStubAssemblerParser::PrimaryExpressionContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterPrimaryExpression(this);
}

void CodeStubAssemblerParser::PrimaryExpressionContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitPrimaryExpression(this);
}

antlrcpp::Any CodeStubAssemblerParser::PrimaryExpressionContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitPrimaryExpression(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::PrimaryExpressionContext*
CodeStubAssemblerParser::primaryExpression() {
  PrimaryExpressionContext* _localctx =
      _tracker.createInstance<PrimaryExpressionContext>(_ctx, getState());
  enterRule(_localctx, 44, CodeStubAssemblerParser::RulePrimaryExpression);

  auto onExit = finally([=] { exitRule(); });
  try {
    setState(355);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
        _input, 25, _ctx)) {
      case 1: {
        enterOuterAlt(_localctx, 1);
        setState(339);
        helperCall();
        break;
      }

      case 2: {
        enterOuterAlt(_localctx, 2);
        setState(340);
        match(CodeStubAssemblerParser::IDENTIFIER);
        break;
      }

      case 3: {
        enterOuterAlt(_localctx, 3);
        setState(341);
        match(CodeStubAssemblerParser::DECIMAL_LITERAL);
        break;
      }

      case 4: {
        enterOuterAlt(_localctx, 4);
        setState(342);
        match(CodeStubAssemblerParser::STRING_LITERAL);
        break;
      }

      case 5: {
        enterOuterAlt(_localctx, 5);
        setState(343);
        match(CodeStubAssemblerParser::CAST_KEYWORD);
        setState(344);
        match(CodeStubAssemblerParser::LESS_THAN);
        setState(345);
        type();
        setState(346);
        match(CodeStubAssemblerParser::GREATER_THAN);
        setState(347);
        match(CodeStubAssemblerParser::T__11);
        setState(348);
        expression();
        setState(349);
        match(CodeStubAssemblerParser::T__13);
        break;
      }

      case 6: {
        enterOuterAlt(_localctx, 6);
        setState(351);
        match(CodeStubAssemblerParser::T__11);
        setState(352);
        expression();
        setState(353);
        match(CodeStubAssemblerParser::T__13);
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

//----------------- ForInitializationContext
//------------------------------------------------------------------

CodeStubAssemblerParser::ForInitializationContext::ForInitializationContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

tree::TerminalNode*
CodeStubAssemblerParser::ForInitializationContext::IDENTIFIER() {
  return getToken(CodeStubAssemblerParser::IDENTIFIER, 0);
}

CodeStubAssemblerParser::ExpressionContext*
CodeStubAssemblerParser::ForInitializationContext::expression() {
  return getRuleContext<CodeStubAssemblerParser::ExpressionContext>(0);
}

CodeStubAssemblerParser::TypeContext*
CodeStubAssemblerParser::ForInitializationContext::type() {
  return getRuleContext<CodeStubAssemblerParser::TypeContext>(0);
}

size_t CodeStubAssemblerParser::ForInitializationContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleForInitialization;
}

void CodeStubAssemblerParser::ForInitializationContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterForInitialization(this);
}

void CodeStubAssemblerParser::ForInitializationContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitForInitialization(this);
}

antlrcpp::Any CodeStubAssemblerParser::ForInitializationContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitForInitialization(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::ForInitializationContext*
CodeStubAssemblerParser::forInitialization() {
  ForInitializationContext* _localctx =
      _tracker.createInstance<ForInitializationContext>(_ctx, getState());
  enterRule(_localctx, 46, CodeStubAssemblerParser::RuleForInitialization);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(357);
    match(CodeStubAssemblerParser::IDENTIFIER);
    setState(360);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CodeStubAssemblerParser::T__14) {
      setState(358);
      match(CodeStubAssemblerParser::T__14);
      setState(359);
      type();
    }
    setState(362);
    match(CodeStubAssemblerParser::T__15);
    setState(363);
    expression();

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- ForLoopContext
//------------------------------------------------------------------

CodeStubAssemblerParser::ForLoopContext::ForLoopContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

tree::TerminalNode* CodeStubAssemblerParser::ForLoopContext::FOR() {
  return getToken(CodeStubAssemblerParser::FOR, 0);
}

CodeStubAssemblerParser::ForInitializationContext*
CodeStubAssemblerParser::ForLoopContext::forInitialization() {
  return getRuleContext<CodeStubAssemblerParser::ForInitializationContext>(0);
}

CodeStubAssemblerParser::ExpressionContext*
CodeStubAssemblerParser::ForLoopContext::expression() {
  return getRuleContext<CodeStubAssemblerParser::ExpressionContext>(0);
}

CodeStubAssemblerParser::AssignmentContext*
CodeStubAssemblerParser::ForLoopContext::assignment() {
  return getRuleContext<CodeStubAssemblerParser::AssignmentContext>(0);
}

CodeStubAssemblerParser::StatementBlockContext*
CodeStubAssemblerParser::ForLoopContext::statementBlock() {
  return getRuleContext<CodeStubAssemblerParser::StatementBlockContext>(0);
}

size_t CodeStubAssemblerParser::ForLoopContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleForLoop;
}

void CodeStubAssemblerParser::ForLoopContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterForLoop(this);
}

void CodeStubAssemblerParser::ForLoopContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitForLoop(this);
}

antlrcpp::Any CodeStubAssemblerParser::ForLoopContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitForLoop(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::ForLoopContext* CodeStubAssemblerParser::forLoop() {
  ForLoopContext* _localctx =
      _tracker.createInstance<ForLoopContext>(_ctx, getState());
  enterRule(_localctx, 48, CodeStubAssemblerParser::RuleForLoop);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(365);
    match(CodeStubAssemblerParser::FOR);
    setState(366);
    match(CodeStubAssemblerParser::T__11);
    setState(367);
    forInitialization();
    setState(368);
    match(CodeStubAssemblerParser::T__25);
    setState(369);
    expression();
    setState(370);
    match(CodeStubAssemblerParser::T__25);
    setState(371);
    assignment();
    setState(372);
    match(CodeStubAssemblerParser::T__13);
    setState(373);
    statementBlock();

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- RangeSpecifierContext
//------------------------------------------------------------------

CodeStubAssemblerParser::RangeSpecifierContext::RangeSpecifierContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

std::vector<CodeStubAssemblerParser::ExpressionContext*>
CodeStubAssemblerParser::RangeSpecifierContext::expression() {
  return getRuleContexts<CodeStubAssemblerParser::ExpressionContext>();
}

CodeStubAssemblerParser::ExpressionContext*
CodeStubAssemblerParser::RangeSpecifierContext::expression(size_t i) {
  return getRuleContext<CodeStubAssemblerParser::ExpressionContext>(i);
}

size_t CodeStubAssemblerParser::RangeSpecifierContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleRangeSpecifier;
}

void CodeStubAssemblerParser::RangeSpecifierContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterRangeSpecifier(this);
}

void CodeStubAssemblerParser::RangeSpecifierContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitRangeSpecifier(this);
}

antlrcpp::Any CodeStubAssemblerParser::RangeSpecifierContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitRangeSpecifier(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::RangeSpecifierContext*
CodeStubAssemblerParser::rangeSpecifier() {
  RangeSpecifierContext* _localctx =
      _tracker.createInstance<RangeSpecifierContext>(_ctx, getState());
  enterRule(_localctx, 50, CodeStubAssemblerParser::RuleRangeSpecifier);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(375);
    match(CodeStubAssemblerParser::T__22);
    setState(377);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (((((_la - 12) & ~0x3fULL) == 0) &&
         ((1ULL << (_la - 12)) &
          ((1ULL << (CodeStubAssemblerParser::T__11 - 12)) |
           (1ULL << (CodeStubAssemblerParser::CAST_KEYWORD - 12)) |
           (1ULL << (CodeStubAssemblerParser::PLUS - 12)) |
           (1ULL << (CodeStubAssemblerParser::MINUS - 12)) |
           (1ULL << (CodeStubAssemblerParser::MAX - 12)) |
           (1ULL << (CodeStubAssemblerParser::MIN - 12)) |
           (1ULL << (CodeStubAssemblerParser::INCREMENT - 12)) |
           (1ULL << (CodeStubAssemblerParser::DECREMENT - 12)) |
           (1ULL << (CodeStubAssemblerParser::NOT - 12)) |
           (1ULL << (CodeStubAssemblerParser::BITWISE_NOT - 12)) |
           (1ULL << (CodeStubAssemblerParser::STRING_LITERAL - 12)) |
           (1ULL << (CodeStubAssemblerParser::IDENTIFIER - 12)) |
           (1ULL << (CodeStubAssemblerParser::DECIMAL_LITERAL - 12)))) != 0)) {
      setState(376);
      dynamic_cast<RangeSpecifierContext*>(_localctx)->begin = expression();
    }
    setState(379);
    match(CodeStubAssemblerParser::T__14);
    setState(381);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (((((_la - 12) & ~0x3fULL) == 0) &&
         ((1ULL << (_la - 12)) &
          ((1ULL << (CodeStubAssemblerParser::T__11 - 12)) |
           (1ULL << (CodeStubAssemblerParser::CAST_KEYWORD - 12)) |
           (1ULL << (CodeStubAssemblerParser::PLUS - 12)) |
           (1ULL << (CodeStubAssemblerParser::MINUS - 12)) |
           (1ULL << (CodeStubAssemblerParser::MAX - 12)) |
           (1ULL << (CodeStubAssemblerParser::MIN - 12)) |
           (1ULL << (CodeStubAssemblerParser::INCREMENT - 12)) |
           (1ULL << (CodeStubAssemblerParser::DECREMENT - 12)) |
           (1ULL << (CodeStubAssemblerParser::NOT - 12)) |
           (1ULL << (CodeStubAssemblerParser::BITWISE_NOT - 12)) |
           (1ULL << (CodeStubAssemblerParser::STRING_LITERAL - 12)) |
           (1ULL << (CodeStubAssemblerParser::IDENTIFIER - 12)) |
           (1ULL << (CodeStubAssemblerParser::DECIMAL_LITERAL - 12)))) != 0)) {
      setState(380);
      dynamic_cast<RangeSpecifierContext*>(_localctx)->end = expression();
    }
    setState(383);
    match(CodeStubAssemblerParser::T__23);

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- ForEachRangeContext
//------------------------------------------------------------------

CodeStubAssemblerParser::ForEachRangeContext::ForEachRangeContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::RangeSpecifierContext*
CodeStubAssemblerParser::ForEachRangeContext::rangeSpecifier() {
  return getRuleContext<CodeStubAssemblerParser::RangeSpecifierContext>(0);
}

size_t CodeStubAssemblerParser::ForEachRangeContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleForEachRange;
}

void CodeStubAssemblerParser::ForEachRangeContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterForEachRange(this);
}

void CodeStubAssemblerParser::ForEachRangeContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitForEachRange(this);
}

antlrcpp::Any CodeStubAssemblerParser::ForEachRangeContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitForEachRange(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::ForEachRangeContext*
CodeStubAssemblerParser::forEachRange() {
  ForEachRangeContext* _localctx =
      _tracker.createInstance<ForEachRangeContext>(_ctx, getState());
  enterRule(_localctx, 52, CodeStubAssemblerParser::RuleForEachRange);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(386);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CodeStubAssemblerParser::T__22) {
      setState(385);
      rangeSpecifier();
    }

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- ForEachLoopContext
//------------------------------------------------------------------

CodeStubAssemblerParser::ForEachLoopContext::ForEachLoopContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

tree::TerminalNode* CodeStubAssemblerParser::ForEachLoopContext::FOR() {
  return getToken(CodeStubAssemblerParser::FOR, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::ForEachLoopContext::IDENTIFIER() {
  return getToken(CodeStubAssemblerParser::IDENTIFIER, 0);
}

CodeStubAssemblerParser::TypeContext*
CodeStubAssemblerParser::ForEachLoopContext::type() {
  return getRuleContext<CodeStubAssemblerParser::TypeContext>(0);
}

CodeStubAssemblerParser::ExpressionContext*
CodeStubAssemblerParser::ForEachLoopContext::expression() {
  return getRuleContext<CodeStubAssemblerParser::ExpressionContext>(0);
}

CodeStubAssemblerParser::ForEachRangeContext*
CodeStubAssemblerParser::ForEachLoopContext::forEachRange() {
  return getRuleContext<CodeStubAssemblerParser::ForEachRangeContext>(0);
}

CodeStubAssemblerParser::StatementBlockContext*
CodeStubAssemblerParser::ForEachLoopContext::statementBlock() {
  return getRuleContext<CodeStubAssemblerParser::StatementBlockContext>(0);
}

size_t CodeStubAssemblerParser::ForEachLoopContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleForEachLoop;
}

void CodeStubAssemblerParser::ForEachLoopContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterForEachLoop(this);
}

void CodeStubAssemblerParser::ForEachLoopContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitForEachLoop(this);
}

antlrcpp::Any CodeStubAssemblerParser::ForEachLoopContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitForEachLoop(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::ForEachLoopContext*
CodeStubAssemblerParser::forEachLoop() {
  ForEachLoopContext* _localctx =
      _tracker.createInstance<ForEachLoopContext>(_ctx, getState());
  enterRule(_localctx, 54, CodeStubAssemblerParser::RuleForEachLoop);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(388);
    match(CodeStubAssemblerParser::FOR);
    setState(389);
    match(CodeStubAssemblerParser::T__11);
    setState(390);
    match(CodeStubAssemblerParser::IDENTIFIER);
    setState(391);
    match(CodeStubAssemblerParser::T__14);
    setState(392);
    type();
    setState(393);
    match(CodeStubAssemblerParser::T__26);
    setState(394);
    expression();
    setState(395);
    forEachRange();
    setState(396);
    match(CodeStubAssemblerParser::T__13);
    setState(397);
    statementBlock();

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
  enterRule(_localctx, 56, CodeStubAssemblerParser::RuleArgument);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(399);
    expression();

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- ArgumentListContext
//------------------------------------------------------------------

CodeStubAssemblerParser::ArgumentListContext::ArgumentListContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

std::vector<CodeStubAssemblerParser::ArgumentContext*>
CodeStubAssemblerParser::ArgumentListContext::argument() {
  return getRuleContexts<CodeStubAssemblerParser::ArgumentContext>();
}

CodeStubAssemblerParser::ArgumentContext*
CodeStubAssemblerParser::ArgumentListContext::argument(size_t i) {
  return getRuleContext<CodeStubAssemblerParser::ArgumentContext>(i);
}

size_t CodeStubAssemblerParser::ArgumentListContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleArgumentList;
}

void CodeStubAssemblerParser::ArgumentListContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterArgumentList(this);
}

void CodeStubAssemblerParser::ArgumentListContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitArgumentList(this);
}

antlrcpp::Any CodeStubAssemblerParser::ArgumentListContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitArgumentList(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::ArgumentListContext*
CodeStubAssemblerParser::argumentList() {
  ArgumentListContext* _localctx =
      _tracker.createInstance<ArgumentListContext>(_ctx, getState());
  enterRule(_localctx, 58, CodeStubAssemblerParser::RuleArgumentList);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(401);
    match(CodeStubAssemblerParser::T__11);
    setState(403);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (((((_la - 12) & ~0x3fULL) == 0) &&
         ((1ULL << (_la - 12)) &
          ((1ULL << (CodeStubAssemblerParser::T__11 - 12)) |
           (1ULL << (CodeStubAssemblerParser::CAST_KEYWORD - 12)) |
           (1ULL << (CodeStubAssemblerParser::PLUS - 12)) |
           (1ULL << (CodeStubAssemblerParser::MINUS - 12)) |
           (1ULL << (CodeStubAssemblerParser::MAX - 12)) |
           (1ULL << (CodeStubAssemblerParser::MIN - 12)) |
           (1ULL << (CodeStubAssemblerParser::INCREMENT - 12)) |
           (1ULL << (CodeStubAssemblerParser::DECREMENT - 12)) |
           (1ULL << (CodeStubAssemblerParser::NOT - 12)) |
           (1ULL << (CodeStubAssemblerParser::BITWISE_NOT - 12)) |
           (1ULL << (CodeStubAssemblerParser::STRING_LITERAL - 12)) |
           (1ULL << (CodeStubAssemblerParser::IDENTIFIER - 12)) |
           (1ULL << (CodeStubAssemblerParser::DECIMAL_LITERAL - 12)))) != 0)) {
      setState(402);
      argument();
    }
    setState(409);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (_la == CodeStubAssemblerParser::T__12) {
      setState(405);
      match(CodeStubAssemblerParser::T__12);
      setState(406);
      argument();
      setState(411);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(412);
    match(CodeStubAssemblerParser::T__13);

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- HelperCallContext
//------------------------------------------------------------------

CodeStubAssemblerParser::HelperCallContext::HelperCallContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::ArgumentListContext*
CodeStubAssemblerParser::HelperCallContext::argumentList() {
  return getRuleContext<CodeStubAssemblerParser::ArgumentListContext>(0);
}

tree::TerminalNode* CodeStubAssemblerParser::HelperCallContext::MIN() {
  return getToken(CodeStubAssemblerParser::MIN, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::HelperCallContext::MAX() {
  return getToken(CodeStubAssemblerParser::MAX, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::HelperCallContext::IDENTIFIER() {
  return getToken(CodeStubAssemblerParser::IDENTIFIER, 0);
}

size_t CodeStubAssemblerParser::HelperCallContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleHelperCall;
}

void CodeStubAssemblerParser::HelperCallContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterHelperCall(this);
}

void CodeStubAssemblerParser::HelperCallContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitHelperCall(this);
}

antlrcpp::Any CodeStubAssemblerParser::HelperCallContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitHelperCall(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::HelperCallContext*
CodeStubAssemblerParser::helperCall() {
  HelperCallContext* _localctx =
      _tracker.createInstance<HelperCallContext>(_ctx, getState());
  enterRule(_localctx, 60, CodeStubAssemblerParser::RuleHelperCall);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(414);
    _la = _input->LA(1);
    if (!(((((_la - 53) & ~0x3fULL) == 0) &&
           ((1ULL << (_la - 53)) &
            ((1ULL << (CodeStubAssemblerParser::MAX - 53)) |
             (1ULL << (CodeStubAssemblerParser::MIN - 53)) |
             (1ULL << (CodeStubAssemblerParser::IDENTIFIER - 53)))) != 0))) {
      _errHandler->recoverInline(this);
    } else {
      _errHandler->reportMatch(this);
      consume();
    }
    setState(415);
    argumentList();

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- VariableDeclarationContext
//------------------------------------------------------------------

CodeStubAssemblerParser::VariableDeclarationContext::VariableDeclarationContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

tree::TerminalNode*
CodeStubAssemblerParser::VariableDeclarationContext::IDENTIFIER() {
  return getToken(CodeStubAssemblerParser::IDENTIFIER, 0);
}

CodeStubAssemblerParser::TypeContext*
CodeStubAssemblerParser::VariableDeclarationContext::type() {
  return getRuleContext<CodeStubAssemblerParser::TypeContext>(0);
}

CodeStubAssemblerParser::ExpressionContext*
CodeStubAssemblerParser::VariableDeclarationContext::expression() {
  return getRuleContext<CodeStubAssemblerParser::ExpressionContext>(0);
}

size_t CodeStubAssemblerParser::VariableDeclarationContext::getRuleIndex()
    const {
  return CodeStubAssemblerParser::RuleVariableDeclaration;
}

void CodeStubAssemblerParser::VariableDeclarationContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterVariableDeclaration(this);
}

void CodeStubAssemblerParser::VariableDeclarationContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitVariableDeclaration(this);
}

antlrcpp::Any CodeStubAssemblerParser::VariableDeclarationContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitVariableDeclaration(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::VariableDeclarationContext*
CodeStubAssemblerParser::variableDeclaration() {
  VariableDeclarationContext* _localctx =
      _tracker.createInstance<VariableDeclarationContext>(_ctx, getState());
  enterRule(_localctx, 62, CodeStubAssemblerParser::RuleVariableDeclaration);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(417);
    match(CodeStubAssemblerParser::IDENTIFIER);
    setState(418);
    match(CodeStubAssemblerParser::T__14);
    setState(419);
    type();
    setState(422);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CodeStubAssemblerParser::T__15) {
      setState(420);
      match(CodeStubAssemblerParser::T__15);
      setState(421);
      expression();
    }

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- HelperCallStatementContext
//------------------------------------------------------------------

CodeStubAssemblerParser::HelperCallStatementContext::HelperCallStatementContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::HelperCallContext*
CodeStubAssemblerParser::HelperCallStatementContext::helperCall() {
  return getRuleContext<CodeStubAssemblerParser::HelperCallContext>(0);
}

size_t CodeStubAssemblerParser::HelperCallStatementContext::getRuleIndex()
    const {
  return CodeStubAssemblerParser::RuleHelperCallStatement;
}

void CodeStubAssemblerParser::HelperCallStatementContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterHelperCallStatement(this);
}

void CodeStubAssemblerParser::HelperCallStatementContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitHelperCallStatement(this);
}

antlrcpp::Any CodeStubAssemblerParser::HelperCallStatementContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitHelperCallStatement(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::HelperCallStatementContext*
CodeStubAssemblerParser::helperCallStatement() {
  HelperCallStatementContext* _localctx =
      _tracker.createInstance<HelperCallStatementContext>(_ctx, getState());
  enterRule(_localctx, 64, CodeStubAssemblerParser::RuleHelperCallStatement);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(424);
    helperCall();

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

tree::TerminalNode* CodeStubAssemblerParser::AssignmentContext::IDENTIFIER() {
  return getToken(CodeStubAssemblerParser::IDENTIFIER, 0);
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
  enterRule(_localctx, 66, CodeStubAssemblerParser::RuleAssignment);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(426);
    match(CodeStubAssemblerParser::IDENTIFIER);
    setState(427);
    match(CodeStubAssemblerParser::T__15);
    setState(428);
    expression();

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- IfStatementContext
//------------------------------------------------------------------

CodeStubAssemblerParser::IfStatementContext::IfStatementContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

tree::TerminalNode* CodeStubAssemblerParser::IfStatementContext::IF() {
  return getToken(CodeStubAssemblerParser::IF, 0);
}

CodeStubAssemblerParser::ExpressionContext*
CodeStubAssemblerParser::IfStatementContext::expression() {
  return getRuleContext<CodeStubAssemblerParser::ExpressionContext>(0);
}

std::vector<CodeStubAssemblerParser::StatementBlockContext*>
CodeStubAssemblerParser::IfStatementContext::statementBlock() {
  return getRuleContexts<CodeStubAssemblerParser::StatementBlockContext>();
}

CodeStubAssemblerParser::StatementBlockContext*
CodeStubAssemblerParser::IfStatementContext::statementBlock(size_t i) {
  return getRuleContext<CodeStubAssemblerParser::StatementBlockContext>(i);
}

size_t CodeStubAssemblerParser::IfStatementContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleIfStatement;
}

void CodeStubAssemblerParser::IfStatementContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterIfStatement(this);
}

void CodeStubAssemblerParser::IfStatementContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitIfStatement(this);
}

antlrcpp::Any CodeStubAssemblerParser::IfStatementContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitIfStatement(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::IfStatementContext*
CodeStubAssemblerParser::ifStatement() {
  IfStatementContext* _localctx =
      _tracker.createInstance<IfStatementContext>(_ctx, getState());
  enterRule(_localctx, 68, CodeStubAssemblerParser::RuleIfStatement);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(430);
    match(CodeStubAssemblerParser::IF);
    setState(431);
    match(CodeStubAssemblerParser::T__11);
    setState(432);
    expression();
    setState(433);
    match(CodeStubAssemblerParser::T__13);
    setState(434);
    statementBlock();
    setState(437);
    _errHandler->sync(this);

    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
        _input, 33, _ctx)) {
      case 1: {
        setState(435);
        match(CodeStubAssemblerParser::T__27);
        setState(436);
        statementBlock();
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

//----------------- WhileLoopContext
//------------------------------------------------------------------

CodeStubAssemblerParser::WhileLoopContext::WhileLoopContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

tree::TerminalNode* CodeStubAssemblerParser::WhileLoopContext::WHILE() {
  return getToken(CodeStubAssemblerParser::WHILE, 0);
}

CodeStubAssemblerParser::ExpressionContext*
CodeStubAssemblerParser::WhileLoopContext::expression() {
  return getRuleContext<CodeStubAssemblerParser::ExpressionContext>(0);
}

CodeStubAssemblerParser::StatementBlockContext*
CodeStubAssemblerParser::WhileLoopContext::statementBlock() {
  return getRuleContext<CodeStubAssemblerParser::StatementBlockContext>(0);
}

size_t CodeStubAssemblerParser::WhileLoopContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleWhileLoop;
}

void CodeStubAssemblerParser::WhileLoopContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterWhileLoop(this);
}

void CodeStubAssemblerParser::WhileLoopContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitWhileLoop(this);
}

antlrcpp::Any CodeStubAssemblerParser::WhileLoopContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitWhileLoop(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::WhileLoopContext*
CodeStubAssemblerParser::whileLoop() {
  WhileLoopContext* _localctx =
      _tracker.createInstance<WhileLoopContext>(_ctx, getState());
  enterRule(_localctx, 70, CodeStubAssemblerParser::RuleWhileLoop);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(439);
    match(CodeStubAssemblerParser::WHILE);
    setState(440);
    match(CodeStubAssemblerParser::T__11);
    setState(441);
    expression();
    setState(442);
    match(CodeStubAssemblerParser::T__13);
    setState(443);
    statementBlock();

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- ReturnStatementContext
//------------------------------------------------------------------

CodeStubAssemblerParser::ReturnStatementContext::ReturnStatementContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

tree::TerminalNode* CodeStubAssemblerParser::ReturnStatementContext::RETURN() {
  return getToken(CodeStubAssemblerParser::RETURN, 0);
}

CodeStubAssemblerParser::ExpressionContext*
CodeStubAssemblerParser::ReturnStatementContext::expression() {
  return getRuleContext<CodeStubAssemblerParser::ExpressionContext>(0);
}

size_t CodeStubAssemblerParser::ReturnStatementContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleReturnStatement;
}

void CodeStubAssemblerParser::ReturnStatementContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterReturnStatement(this);
}

void CodeStubAssemblerParser::ReturnStatementContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitReturnStatement(this);
}

antlrcpp::Any CodeStubAssemblerParser::ReturnStatementContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitReturnStatement(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::ReturnStatementContext*
CodeStubAssemblerParser::returnStatement() {
  ReturnStatementContext* _localctx =
      _tracker.createInstance<ReturnStatementContext>(_ctx, getState());
  enterRule(_localctx, 72, CodeStubAssemblerParser::RuleReturnStatement);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(445);
    match(CodeStubAssemblerParser::RETURN);
    setState(446);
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

CodeStubAssemblerParser::VariableDeclarationContext*
CodeStubAssemblerParser::StatementContext::variableDeclaration() {
  return getRuleContext<CodeStubAssemblerParser::VariableDeclarationContext>(0);
}

CodeStubAssemblerParser::HelperCallStatementContext*
CodeStubAssemblerParser::StatementContext::helperCallStatement() {
  return getRuleContext<CodeStubAssemblerParser::HelperCallStatementContext>(0);
}

CodeStubAssemblerParser::AssignmentContext*
CodeStubAssemblerParser::StatementContext::assignment() {
  return getRuleContext<CodeStubAssemblerParser::AssignmentContext>(0);
}

CodeStubAssemblerParser::ReturnStatementContext*
CodeStubAssemblerParser::StatementContext::returnStatement() {
  return getRuleContext<CodeStubAssemblerParser::ReturnStatementContext>(0);
}

CodeStubAssemblerParser::IfStatementContext*
CodeStubAssemblerParser::StatementContext::ifStatement() {
  return getRuleContext<CodeStubAssemblerParser::IfStatementContext>(0);
}

CodeStubAssemblerParser::WhileLoopContext*
CodeStubAssemblerParser::StatementContext::whileLoop() {
  return getRuleContext<CodeStubAssemblerParser::WhileLoopContext>(0);
}

CodeStubAssemblerParser::ForEachLoopContext*
CodeStubAssemblerParser::StatementContext::forEachLoop() {
  return getRuleContext<CodeStubAssemblerParser::ForEachLoopContext>(0);
}

CodeStubAssemblerParser::ForLoopContext*
CodeStubAssemblerParser::StatementContext::forLoop() {
  return getRuleContext<CodeStubAssemblerParser::ForLoopContext>(0);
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
  enterRule(_localctx, 74, CodeStubAssemblerParser::RuleStatement);

  auto onExit = finally([=] { exitRule(); });
  try {
    setState(464);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
        _input, 34, _ctx)) {
      case 1: {
        enterOuterAlt(_localctx, 1);
        setState(448);
        variableDeclaration();
        setState(449);
        match(CodeStubAssemblerParser::T__25);
        break;
      }

      case 2: {
        enterOuterAlt(_localctx, 2);
        setState(451);
        helperCallStatement();
        setState(452);
        match(CodeStubAssemblerParser::T__25);
        break;
      }

      case 3: {
        enterOuterAlt(_localctx, 3);
        setState(454);
        assignment();
        setState(455);
        match(CodeStubAssemblerParser::T__25);
        break;
      }

      case 4: {
        enterOuterAlt(_localctx, 4);
        setState(457);
        returnStatement();
        setState(458);
        match(CodeStubAssemblerParser::T__25);
        break;
      }

      case 5: {
        enterOuterAlt(_localctx, 5);
        setState(460);
        ifStatement();
        break;
      }

      case 6: {
        enterOuterAlt(_localctx, 6);
        setState(461);
        whileLoop();
        break;
      }

      case 7: {
        enterOuterAlt(_localctx, 7);
        setState(462);
        forEachLoop();
        break;
      }

      case 8: {
        enterOuterAlt(_localctx, 8);
        setState(463);
        forLoop();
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

//----------------- StatementListContext
//------------------------------------------------------------------

CodeStubAssemblerParser::StatementListContext::StatementListContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

std::vector<CodeStubAssemblerParser::StatementContext*>
CodeStubAssemblerParser::StatementListContext::statement() {
  return getRuleContexts<CodeStubAssemblerParser::StatementContext>();
}

CodeStubAssemblerParser::StatementContext*
CodeStubAssemblerParser::StatementListContext::statement(size_t i) {
  return getRuleContext<CodeStubAssemblerParser::StatementContext>(i);
}

size_t CodeStubAssemblerParser::StatementListContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleStatementList;
}

void CodeStubAssemblerParser::StatementListContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterStatementList(this);
}

void CodeStubAssemblerParser::StatementListContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitStatementList(this);
}

antlrcpp::Any CodeStubAssemblerParser::StatementListContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitStatementList(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::StatementListContext*
CodeStubAssemblerParser::statementList() {
  StatementListContext* _localctx =
      _tracker.createInstance<StatementListContext>(_ctx, getState());
  enterRule(_localctx, 76, CodeStubAssemblerParser::RuleStatementList);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(469);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (((((_la - 43) & ~0x3fULL) == 0) &&
            ((1ULL << (_la - 43)) &
             ((1ULL << (CodeStubAssemblerParser::IF - 43)) |
              (1ULL << (CodeStubAssemblerParser::FOR - 43)) |
              (1ULL << (CodeStubAssemblerParser::WHILE - 43)) |
              (1ULL << (CodeStubAssemblerParser::RETURN - 43)) |
              (1ULL << (CodeStubAssemblerParser::MAX - 43)) |
              (1ULL << (CodeStubAssemblerParser::MIN - 43)) |
              (1ULL << (CodeStubAssemblerParser::IDENTIFIER - 43)))) != 0)) {
      setState(466);
      statement();
      setState(471);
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

//----------------- StatementScopeContext
//------------------------------------------------------------------

CodeStubAssemblerParser::StatementScopeContext::StatementScopeContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::StatementListContext*
CodeStubAssemblerParser::StatementScopeContext::statementList() {
  return getRuleContext<CodeStubAssemblerParser::StatementListContext>(0);
}

tree::TerminalNode* CodeStubAssemblerParser::StatementScopeContext::DEFERRED() {
  return getToken(CodeStubAssemblerParser::DEFERRED, 0);
}

size_t CodeStubAssemblerParser::StatementScopeContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleStatementScope;
}

void CodeStubAssemblerParser::StatementScopeContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterStatementScope(this);
}

void CodeStubAssemblerParser::StatementScopeContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitStatementScope(this);
}

antlrcpp::Any CodeStubAssemblerParser::StatementScopeContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitStatementScope(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::StatementScopeContext*
CodeStubAssemblerParser::statementScope() {
  StatementScopeContext* _localctx =
      _tracker.createInstance<StatementScopeContext>(_ctx, getState());
  enterRule(_localctx, 78, CodeStubAssemblerParser::RuleStatementScope);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(473);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CodeStubAssemblerParser::DEFERRED) {
      setState(472);
      match(CodeStubAssemblerParser::DEFERRED);
    }
    setState(475);
    match(CodeStubAssemblerParser::BLOCK_BEGIN);
    setState(476);
    statementList();
    setState(477);
    match(CodeStubAssemblerParser::T__28);

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- StatementBlockContext
//------------------------------------------------------------------

CodeStubAssemblerParser::StatementBlockContext::StatementBlockContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::StatementContext*
CodeStubAssemblerParser::StatementBlockContext::statement() {
  return getRuleContext<CodeStubAssemblerParser::StatementContext>(0);
}

CodeStubAssemblerParser::StatementScopeContext*
CodeStubAssemblerParser::StatementBlockContext::statementScope() {
  return getRuleContext<CodeStubAssemblerParser::StatementScopeContext>(0);
}

size_t CodeStubAssemblerParser::StatementBlockContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleStatementBlock;
}

void CodeStubAssemblerParser::StatementBlockContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterStatementBlock(this);
}

void CodeStubAssemblerParser::StatementBlockContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitStatementBlock(this);
}

antlrcpp::Any CodeStubAssemblerParser::StatementBlockContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitStatementBlock(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::StatementBlockContext*
CodeStubAssemblerParser::statementBlock() {
  StatementBlockContext* _localctx =
      _tracker.createInstance<StatementBlockContext>(_ctx, getState());
  enterRule(_localctx, 80, CodeStubAssemblerParser::RuleStatementBlock);

  auto onExit = finally([=] { exitRule(); });
  try {
    setState(481);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case CodeStubAssemblerParser::IF:
      case CodeStubAssemblerParser::FOR:
      case CodeStubAssemblerParser::WHILE:
      case CodeStubAssemblerParser::RETURN:
      case CodeStubAssemblerParser::MAX:
      case CodeStubAssemblerParser::MIN:
      case CodeStubAssemblerParser::IDENTIFIER: {
        enterOuterAlt(_localctx, 1);
        setState(479);
        statement();
        break;
      }

      case CodeStubAssemblerParser::DEFERRED:
      case CodeStubAssemblerParser::BLOCK_BEGIN: {
        enterOuterAlt(_localctx, 2);
        setState(480);
        statementScope();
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

//----------------- HelperBodyContext
//------------------------------------------------------------------

CodeStubAssemblerParser::HelperBodyContext::HelperBodyContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::StatementScopeContext*
CodeStubAssemblerParser::HelperBodyContext::statementScope() {
  return getRuleContext<CodeStubAssemblerParser::StatementScopeContext>(0);
}

size_t CodeStubAssemblerParser::HelperBodyContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleHelperBody;
}

void CodeStubAssemblerParser::HelperBodyContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterHelperBody(this);
}

void CodeStubAssemblerParser::HelperBodyContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitHelperBody(this);
}

antlrcpp::Any CodeStubAssemblerParser::HelperBodyContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitHelperBody(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::HelperBodyContext*
CodeStubAssemblerParser::helperBody() {
  HelperBodyContext* _localctx =
      _tracker.createInstance<HelperBodyContext>(_ctx, getState());
  enterRule(_localctx, 82, CodeStubAssemblerParser::RuleHelperBody);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(483);
    statementScope();

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- GeneratesDeclarationContext
//------------------------------------------------------------------

CodeStubAssemblerParser::GeneratesDeclarationContext::
    GeneratesDeclarationContext(ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

tree::TerminalNode*
CodeStubAssemblerParser::GeneratesDeclarationContext::STRING_LITERAL() {
  return getToken(CodeStubAssemblerParser::STRING_LITERAL, 0);
}

size_t CodeStubAssemblerParser::GeneratesDeclarationContext::getRuleIndex()
    const {
  return CodeStubAssemblerParser::RuleGeneratesDeclaration;
}

void CodeStubAssemblerParser::GeneratesDeclarationContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr)
    parserListener->enterGeneratesDeclaration(this);
}

void CodeStubAssemblerParser::GeneratesDeclarationContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitGeneratesDeclaration(this);
}

antlrcpp::Any CodeStubAssemblerParser::GeneratesDeclarationContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitGeneratesDeclaration(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::GeneratesDeclarationContext*
CodeStubAssemblerParser::generatesDeclaration() {
  GeneratesDeclarationContext* _localctx =
      _tracker.createInstance<GeneratesDeclarationContext>(_ctx, getState());
  enterRule(_localctx, 84, CodeStubAssemblerParser::RuleGeneratesDeclaration);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(485);
    match(CodeStubAssemblerParser::T__29);
    setState(486);
    match(CodeStubAssemblerParser::STRING_LITERAL);

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- ExtendsDeclarationContext
//------------------------------------------------------------------

CodeStubAssemblerParser::ExtendsDeclarationContext::ExtendsDeclarationContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

tree::TerminalNode*
CodeStubAssemblerParser::ExtendsDeclarationContext::IDENTIFIER() {
  return getToken(CodeStubAssemblerParser::IDENTIFIER, 0);
}

size_t CodeStubAssemblerParser::ExtendsDeclarationContext::getRuleIndex()
    const {
  return CodeStubAssemblerParser::RuleExtendsDeclaration;
}

void CodeStubAssemblerParser::ExtendsDeclarationContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterExtendsDeclaration(this);
}

void CodeStubAssemblerParser::ExtendsDeclarationContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitExtendsDeclaration(this);
}

antlrcpp::Any CodeStubAssemblerParser::ExtendsDeclarationContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitExtendsDeclaration(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::ExtendsDeclarationContext*
CodeStubAssemblerParser::extendsDeclaration() {
  ExtendsDeclarationContext* _localctx =
      _tracker.createInstance<ExtendsDeclarationContext>(_ctx, getState());
  enterRule(_localctx, 86, CodeStubAssemblerParser::RuleExtendsDeclaration);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(488);
    match(CodeStubAssemblerParser::T__30);
    setState(489);
    match(CodeStubAssemblerParser::IDENTIFIER);

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- TypeDeclarationContext
//------------------------------------------------------------------

CodeStubAssemblerParser::TypeDeclarationContext::TypeDeclarationContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

tree::TerminalNode*
CodeStubAssemblerParser::TypeDeclarationContext::IDENTIFIER() {
  return getToken(CodeStubAssemblerParser::IDENTIFIER, 0);
}

CodeStubAssemblerParser::ExtendsDeclarationContext*
CodeStubAssemblerParser::TypeDeclarationContext::extendsDeclaration() {
  return getRuleContext<CodeStubAssemblerParser::ExtendsDeclarationContext>(0);
}

CodeStubAssemblerParser::GeneratesDeclarationContext*
CodeStubAssemblerParser::TypeDeclarationContext::generatesDeclaration() {
  return getRuleContext<CodeStubAssemblerParser::GeneratesDeclarationContext>(
      0);
}

size_t CodeStubAssemblerParser::TypeDeclarationContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleTypeDeclaration;
}

void CodeStubAssemblerParser::TypeDeclarationContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterTypeDeclaration(this);
}

void CodeStubAssemblerParser::TypeDeclarationContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitTypeDeclaration(this);
}

antlrcpp::Any CodeStubAssemblerParser::TypeDeclarationContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitTypeDeclaration(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::TypeDeclarationContext*
CodeStubAssemblerParser::typeDeclaration() {
  TypeDeclarationContext* _localctx =
      _tracker.createInstance<TypeDeclarationContext>(_ctx, getState());
  enterRule(_localctx, 88, CodeStubAssemblerParser::RuleTypeDeclaration);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(491);
    match(CodeStubAssemblerParser::T__31);
    setState(492);
    match(CodeStubAssemblerParser::IDENTIFIER);
    setState(494);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CodeStubAssemblerParser::T__30) {
      setState(493);
      extendsDeclaration();
    }
    setState(497);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CodeStubAssemblerParser::T__29) {
      setState(496);
      generatesDeclaration();
    }
    setState(499);
    match(CodeStubAssemblerParser::T__25);

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- ExternalBuiltinContext
//------------------------------------------------------------------

CodeStubAssemblerParser::ExternalBuiltinContext::ExternalBuiltinContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

tree::TerminalNode* CodeStubAssemblerParser::ExternalBuiltinContext::BUILTIN() {
  return getToken(CodeStubAssemblerParser::BUILTIN, 0);
}

tree::TerminalNode*
CodeStubAssemblerParser::ExternalBuiltinContext::IDENTIFIER() {
  return getToken(CodeStubAssemblerParser::IDENTIFIER, 0);
}

CodeStubAssemblerParser::TypeListContext*
CodeStubAssemblerParser::ExternalBuiltinContext::typeList() {
  return getRuleContext<CodeStubAssemblerParser::TypeListContext>(0);
}

CodeStubAssemblerParser::OptionalTypeContext*
CodeStubAssemblerParser::ExternalBuiltinContext::optionalType() {
  return getRuleContext<CodeStubAssemblerParser::OptionalTypeContext>(0);
}

tree::TerminalNode*
CodeStubAssemblerParser::ExternalBuiltinContext::JAVASCRIPT() {
  return getToken(CodeStubAssemblerParser::JAVASCRIPT, 0);
}

size_t CodeStubAssemblerParser::ExternalBuiltinContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleExternalBuiltin;
}

void CodeStubAssemblerParser::ExternalBuiltinContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterExternalBuiltin(this);
}

void CodeStubAssemblerParser::ExternalBuiltinContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitExternalBuiltin(this);
}

antlrcpp::Any CodeStubAssemblerParser::ExternalBuiltinContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitExternalBuiltin(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::ExternalBuiltinContext*
CodeStubAssemblerParser::externalBuiltin() {
  ExternalBuiltinContext* _localctx =
      _tracker.createInstance<ExternalBuiltinContext>(_ctx, getState());
  enterRule(_localctx, 90, CodeStubAssemblerParser::RuleExternalBuiltin);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(501);
    match(CodeStubAssemblerParser::T__32);
    setState(503);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CodeStubAssemblerParser::JAVASCRIPT) {
      setState(502);
      match(CodeStubAssemblerParser::JAVASCRIPT);
    }
    setState(505);
    match(CodeStubAssemblerParser::BUILTIN);
    setState(506);
    match(CodeStubAssemblerParser::IDENTIFIER);
    setState(507);
    typeList();
    setState(508);
    optionalType();
    setState(509);
    match(CodeStubAssemblerParser::T__25);

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- ExternalMacroContext
//------------------------------------------------------------------

CodeStubAssemblerParser::ExternalMacroContext::ExternalMacroContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

tree::TerminalNode* CodeStubAssemblerParser::ExternalMacroContext::MACRO() {
  return getToken(CodeStubAssemblerParser::MACRO, 0);
}

tree::TerminalNode*
CodeStubAssemblerParser::ExternalMacroContext::IDENTIFIER() {
  return getToken(CodeStubAssemblerParser::IDENTIFIER, 0);
}

CodeStubAssemblerParser::TypeListContext*
CodeStubAssemblerParser::ExternalMacroContext::typeList() {
  return getRuleContext<CodeStubAssemblerParser::TypeListContext>(0);
}

CodeStubAssemblerParser::OptionalTypeContext*
CodeStubAssemblerParser::ExternalMacroContext::optionalType() {
  return getRuleContext<CodeStubAssemblerParser::OptionalTypeContext>(0);
}

tree::TerminalNode*
CodeStubAssemblerParser::ExternalMacroContext::STRING_LITERAL() {
  return getToken(CodeStubAssemblerParser::STRING_LITERAL, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::ExternalMacroContext::IMPLICIT() {
  return getToken(CodeStubAssemblerParser::IMPLICIT, 0);
}

size_t CodeStubAssemblerParser::ExternalMacroContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleExternalMacro;
}

void CodeStubAssemblerParser::ExternalMacroContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterExternalMacro(this);
}

void CodeStubAssemblerParser::ExternalMacroContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitExternalMacro(this);
}

antlrcpp::Any CodeStubAssemblerParser::ExternalMacroContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitExternalMacro(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::ExternalMacroContext*
CodeStubAssemblerParser::externalMacro() {
  ExternalMacroContext* _localctx =
      _tracker.createInstance<ExternalMacroContext>(_ctx, getState());
  enterRule(_localctx, 92, CodeStubAssemblerParser::RuleExternalMacro);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(511);
    match(CodeStubAssemblerParser::T__32);
    setState(517);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CodeStubAssemblerParser::T__33

        || _la == CodeStubAssemblerParser::IMPLICIT) {
      setState(513);
      _errHandler->sync(this);

      _la = _input->LA(1);
      if (_la == CodeStubAssemblerParser::IMPLICIT) {
        setState(512);
        match(CodeStubAssemblerParser::IMPLICIT);
      }
      setState(515);
      match(CodeStubAssemblerParser::T__33);
      setState(516);
      match(CodeStubAssemblerParser::STRING_LITERAL);
    }
    setState(519);
    match(CodeStubAssemblerParser::MACRO);
    setState(520);
    match(CodeStubAssemblerParser::IDENTIFIER);
    setState(521);
    typeList();
    setState(522);
    optionalType();
    setState(523);
    match(CodeStubAssemblerParser::T__25);

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- ExternalRuntimeContext
//------------------------------------------------------------------

CodeStubAssemblerParser::ExternalRuntimeContext::ExternalRuntimeContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

tree::TerminalNode* CodeStubAssemblerParser::ExternalRuntimeContext::RUNTIME() {
  return getToken(CodeStubAssemblerParser::RUNTIME, 0);
}

tree::TerminalNode*
CodeStubAssemblerParser::ExternalRuntimeContext::IDENTIFIER() {
  return getToken(CodeStubAssemblerParser::IDENTIFIER, 0);
}

CodeStubAssemblerParser::TypeListContext*
CodeStubAssemblerParser::ExternalRuntimeContext::typeList() {
  return getRuleContext<CodeStubAssemblerParser::TypeListContext>(0);
}

CodeStubAssemblerParser::OptionalTypeContext*
CodeStubAssemblerParser::ExternalRuntimeContext::optionalType() {
  return getRuleContext<CodeStubAssemblerParser::OptionalTypeContext>(0);
}

size_t CodeStubAssemblerParser::ExternalRuntimeContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleExternalRuntime;
}

void CodeStubAssemblerParser::ExternalRuntimeContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterExternalRuntime(this);
}

void CodeStubAssemblerParser::ExternalRuntimeContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitExternalRuntime(this);
}

antlrcpp::Any CodeStubAssemblerParser::ExternalRuntimeContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitExternalRuntime(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::ExternalRuntimeContext*
CodeStubAssemblerParser::externalRuntime() {
  ExternalRuntimeContext* _localctx =
      _tracker.createInstance<ExternalRuntimeContext>(_ctx, getState());
  enterRule(_localctx, 94, CodeStubAssemblerParser::RuleExternalRuntime);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(525);
    match(CodeStubAssemblerParser::T__32);
    setState(526);
    match(CodeStubAssemblerParser::RUNTIME);
    setState(527);
    match(CodeStubAssemblerParser::IDENTIFIER);
    setState(528);
    typeList();
    setState(529);
    optionalType();
    setState(530);
    match(CodeStubAssemblerParser::T__25);

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- BuiltinDeclarationContext
//------------------------------------------------------------------

CodeStubAssemblerParser::BuiltinDeclarationContext::BuiltinDeclarationContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

tree::TerminalNode*
CodeStubAssemblerParser::BuiltinDeclarationContext::BUILTIN() {
  return getToken(CodeStubAssemblerParser::BUILTIN, 0);
}

tree::TerminalNode*
CodeStubAssemblerParser::BuiltinDeclarationContext::IDENTIFIER() {
  return getToken(CodeStubAssemblerParser::IDENTIFIER, 0);
}

CodeStubAssemblerParser::ParameterListContext*
CodeStubAssemblerParser::BuiltinDeclarationContext::parameterList() {
  return getRuleContext<CodeStubAssemblerParser::ParameterListContext>(0);
}

CodeStubAssemblerParser::OptionalTypeContext*
CodeStubAssemblerParser::BuiltinDeclarationContext::optionalType() {
  return getRuleContext<CodeStubAssemblerParser::OptionalTypeContext>(0);
}

CodeStubAssemblerParser::HelperBodyContext*
CodeStubAssemblerParser::BuiltinDeclarationContext::helperBody() {
  return getRuleContext<CodeStubAssemblerParser::HelperBodyContext>(0);
}

tree::TerminalNode*
CodeStubAssemblerParser::BuiltinDeclarationContext::JAVASCRIPT() {
  return getToken(CodeStubAssemblerParser::JAVASCRIPT, 0);
}

size_t CodeStubAssemblerParser::BuiltinDeclarationContext::getRuleIndex()
    const {
  return CodeStubAssemblerParser::RuleBuiltinDeclaration;
}

void CodeStubAssemblerParser::BuiltinDeclarationContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterBuiltinDeclaration(this);
}

void CodeStubAssemblerParser::BuiltinDeclarationContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitBuiltinDeclaration(this);
}

antlrcpp::Any CodeStubAssemblerParser::BuiltinDeclarationContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitBuiltinDeclaration(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::BuiltinDeclarationContext*
CodeStubAssemblerParser::builtinDeclaration() {
  BuiltinDeclarationContext* _localctx =
      _tracker.createInstance<BuiltinDeclarationContext>(_ctx, getState());
  enterRule(_localctx, 96, CodeStubAssemblerParser::RuleBuiltinDeclaration);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(533);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CodeStubAssemblerParser::JAVASCRIPT) {
      setState(532);
      match(CodeStubAssemblerParser::JAVASCRIPT);
    }
    setState(535);
    match(CodeStubAssemblerParser::BUILTIN);
    setState(536);
    match(CodeStubAssemblerParser::IDENTIFIER);
    setState(537);
    parameterList();
    setState(538);
    optionalType();
    setState(539);
    helperBody();

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- MacroDeclarationContext
//------------------------------------------------------------------

CodeStubAssemblerParser::MacroDeclarationContext::MacroDeclarationContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

tree::TerminalNode* CodeStubAssemblerParser::MacroDeclarationContext::MACRO() {
  return getToken(CodeStubAssemblerParser::MACRO, 0);
}

tree::TerminalNode*
CodeStubAssemblerParser::MacroDeclarationContext::IDENTIFIER() {
  return getToken(CodeStubAssemblerParser::IDENTIFIER, 0);
}

CodeStubAssemblerParser::ParameterListContext*
CodeStubAssemblerParser::MacroDeclarationContext::parameterList() {
  return getRuleContext<CodeStubAssemblerParser::ParameterListContext>(0);
}

CodeStubAssemblerParser::OptionalTypeContext*
CodeStubAssemblerParser::MacroDeclarationContext::optionalType() {
  return getRuleContext<CodeStubAssemblerParser::OptionalTypeContext>(0);
}

CodeStubAssemblerParser::HelperBodyContext*
CodeStubAssemblerParser::MacroDeclarationContext::helperBody() {
  return getRuleContext<CodeStubAssemblerParser::HelperBodyContext>(0);
}

size_t CodeStubAssemblerParser::MacroDeclarationContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleMacroDeclaration;
}

void CodeStubAssemblerParser::MacroDeclarationContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterMacroDeclaration(this);
}

void CodeStubAssemblerParser::MacroDeclarationContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitMacroDeclaration(this);
}

antlrcpp::Any CodeStubAssemblerParser::MacroDeclarationContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitMacroDeclaration(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::MacroDeclarationContext*
CodeStubAssemblerParser::macroDeclaration() {
  MacroDeclarationContext* _localctx =
      _tracker.createInstance<MacroDeclarationContext>(_ctx, getState());
  enterRule(_localctx, 98, CodeStubAssemblerParser::RuleMacroDeclaration);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(541);
    match(CodeStubAssemblerParser::MACRO);
    setState(542);
    match(CodeStubAssemblerParser::IDENTIFIER);
    setState(543);
    parameterList();
    setState(544);
    optionalType();
    setState(545);
    helperBody();

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- VerbatimDeclarationContext
//------------------------------------------------------------------

CodeStubAssemblerParser::VerbatimDeclarationContext::VerbatimDeclarationContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

tree::TerminalNode*
CodeStubAssemblerParser::VerbatimDeclarationContext::IDENTIFIER() {
  return getToken(CodeStubAssemblerParser::IDENTIFIER, 0);
}

CodeStubAssemblerParser::TypeContext*
CodeStubAssemblerParser::VerbatimDeclarationContext::type() {
  return getRuleContext<CodeStubAssemblerParser::TypeContext>(0);
}

tree::TerminalNode*
CodeStubAssemblerParser::VerbatimDeclarationContext::STRING_LITERAL() {
  return getToken(CodeStubAssemblerParser::STRING_LITERAL, 0);
}

size_t CodeStubAssemblerParser::VerbatimDeclarationContext::getRuleIndex()
    const {
  return CodeStubAssemblerParser::RuleVerbatimDeclaration;
}

void CodeStubAssemblerParser::VerbatimDeclarationContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterVerbatimDeclaration(this);
}

void CodeStubAssemblerParser::VerbatimDeclarationContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitVerbatimDeclaration(this);
}

antlrcpp::Any CodeStubAssemblerParser::VerbatimDeclarationContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitVerbatimDeclaration(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::VerbatimDeclarationContext*
CodeStubAssemblerParser::verbatimDeclaration() {
  VerbatimDeclarationContext* _localctx =
      _tracker.createInstance<VerbatimDeclarationContext>(_ctx, getState());
  enterRule(_localctx, 100, CodeStubAssemblerParser::RuleVerbatimDeclaration);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(547);
    match(CodeStubAssemblerParser::T__34);
    setState(548);
    match(CodeStubAssemblerParser::IDENTIFIER);
    setState(549);
    match(CodeStubAssemblerParser::T__14);
    setState(550);
    type();
    setState(551);
    match(CodeStubAssemblerParser::T__15);
    setState(552);
    match(CodeStubAssemblerParser::STRING_LITERAL);
    setState(553);
    match(CodeStubAssemblerParser::T__25);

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

CodeStubAssemblerParser::TypeDeclarationContext*
CodeStubAssemblerParser::DeclarationContext::typeDeclaration() {
  return getRuleContext<CodeStubAssemblerParser::TypeDeclarationContext>(0);
}

CodeStubAssemblerParser::BuiltinDeclarationContext*
CodeStubAssemblerParser::DeclarationContext::builtinDeclaration() {
  return getRuleContext<CodeStubAssemblerParser::BuiltinDeclarationContext>(0);
}

CodeStubAssemblerParser::MacroDeclarationContext*
CodeStubAssemblerParser::DeclarationContext::macroDeclaration() {
  return getRuleContext<CodeStubAssemblerParser::MacroDeclarationContext>(0);
}

CodeStubAssemblerParser::ExternalMacroContext*
CodeStubAssemblerParser::DeclarationContext::externalMacro() {
  return getRuleContext<CodeStubAssemblerParser::ExternalMacroContext>(0);
}

CodeStubAssemblerParser::ExternalBuiltinContext*
CodeStubAssemblerParser::DeclarationContext::externalBuiltin() {
  return getRuleContext<CodeStubAssemblerParser::ExternalBuiltinContext>(0);
}

CodeStubAssemblerParser::ExternalRuntimeContext*
CodeStubAssemblerParser::DeclarationContext::externalRuntime() {
  return getRuleContext<CodeStubAssemblerParser::ExternalRuntimeContext>(0);
}

CodeStubAssemblerParser::VerbatimDeclarationContext*
CodeStubAssemblerParser::DeclarationContext::verbatimDeclaration() {
  return getRuleContext<CodeStubAssemblerParser::VerbatimDeclarationContext>(0);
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
  enterRule(_localctx, 102, CodeStubAssemblerParser::RuleDeclaration);

  auto onExit = finally([=] { exitRule(); });
  try {
    setState(562);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
        _input, 44, _ctx)) {
      case 1: {
        enterOuterAlt(_localctx, 1);
        setState(555);
        typeDeclaration();
        break;
      }

      case 2: {
        enterOuterAlt(_localctx, 2);
        setState(556);
        builtinDeclaration();
        break;
      }

      case 3: {
        enterOuterAlt(_localctx, 3);
        setState(557);
        macroDeclaration();
        break;
      }

      case 4: {
        enterOuterAlt(_localctx, 4);
        setState(558);
        externalMacro();
        break;
      }

      case 5: {
        enterOuterAlt(_localctx, 5);
        setState(559);
        externalBuiltin();
        break;
      }

      case 6: {
        enterOuterAlt(_localctx, 6);
        setState(560);
        externalRuntime();
        break;
      }

      case 7: {
        enterOuterAlt(_localctx, 7);
        setState(561);
        verbatimDeclaration();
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

//----------------- ModuleDeclarationContext
//------------------------------------------------------------------

CodeStubAssemblerParser::ModuleDeclarationContext::ModuleDeclarationContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

tree::TerminalNode*
CodeStubAssemblerParser::ModuleDeclarationContext::MODULE() {
  return getToken(CodeStubAssemblerParser::MODULE, 0);
}

tree::TerminalNode*
CodeStubAssemblerParser::ModuleDeclarationContext::IDENTIFIER() {
  return getToken(CodeStubAssemblerParser::IDENTIFIER, 0);
}

std::vector<CodeStubAssemblerParser::DeclarationContext*>
CodeStubAssemblerParser::ModuleDeclarationContext::declaration() {
  return getRuleContexts<CodeStubAssemblerParser::DeclarationContext>();
}

CodeStubAssemblerParser::DeclarationContext*
CodeStubAssemblerParser::ModuleDeclarationContext::declaration(size_t i) {
  return getRuleContext<CodeStubAssemblerParser::DeclarationContext>(i);
}

size_t CodeStubAssemblerParser::ModuleDeclarationContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleModuleDeclaration;
}

void CodeStubAssemblerParser::ModuleDeclarationContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterModuleDeclaration(this);
}

void CodeStubAssemblerParser::ModuleDeclarationContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitModuleDeclaration(this);
}

antlrcpp::Any CodeStubAssemblerParser::ModuleDeclarationContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitModuleDeclaration(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::ModuleDeclarationContext*
CodeStubAssemblerParser::moduleDeclaration() {
  ModuleDeclarationContext* _localctx =
      _tracker.createInstance<ModuleDeclarationContext>(_ctx, getState());
  enterRule(_localctx, 104, CodeStubAssemblerParser::RuleModuleDeclaration);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(564);
    match(CodeStubAssemblerParser::MODULE);
    setState(565);
    match(CodeStubAssemblerParser::IDENTIFIER);
    setState(566);
    match(CodeStubAssemblerParser::BLOCK_BEGIN);
    setState(570);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while ((((_la & ~0x3fULL) == 0) &&
            ((1ULL << _la) & ((1ULL << CodeStubAssemblerParser::T__31) |
                              (1ULL << CodeStubAssemblerParser::T__32) |
                              (1ULL << CodeStubAssemblerParser::T__34) |
                              (1ULL << CodeStubAssemblerParser::MACRO) |
                              (1ULL << CodeStubAssemblerParser::BUILTIN) |
                              (1ULL << CodeStubAssemblerParser::JAVASCRIPT))) !=
                0)) {
      setState(567);
      declaration();
      setState(572);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(573);
    match(CodeStubAssemblerParser::T__28);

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

std::vector<CodeStubAssemblerParser::ModuleDeclarationContext*>
CodeStubAssemblerParser::FileContext::moduleDeclaration() {
  return getRuleContexts<CodeStubAssemblerParser::ModuleDeclarationContext>();
}

CodeStubAssemblerParser::ModuleDeclarationContext*
CodeStubAssemblerParser::FileContext::moduleDeclaration(size_t i) {
  return getRuleContext<CodeStubAssemblerParser::ModuleDeclarationContext>(i);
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
  enterRule(_localctx, 106, CodeStubAssemblerParser::RuleFile);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(579);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while ((((_la & ~0x3fULL) == 0) &&
            ((1ULL << _la) & ((1ULL << CodeStubAssemblerParser::T__31) |
                              (1ULL << CodeStubAssemblerParser::T__32) |
                              (1ULL << CodeStubAssemblerParser::T__34) |
                              (1ULL << CodeStubAssemblerParser::MACRO) |
                              (1ULL << CodeStubAssemblerParser::BUILTIN) |
                              (1ULL << CodeStubAssemblerParser::MODULE) |
                              (1ULL << CodeStubAssemblerParser::JAVASCRIPT))) !=
                0)) {
      setState(577);
      _errHandler->sync(this);
      switch (_input->LA(1)) {
        case CodeStubAssemblerParser::MODULE: {
          setState(575);
          moduleDeclaration();
          break;
        }

        case CodeStubAssemblerParser::T__31:
        case CodeStubAssemblerParser::T__32:
        case CodeStubAssemblerParser::T__34:
        case CodeStubAssemblerParser::MACRO:
        case CodeStubAssemblerParser::BUILTIN:
        case CodeStubAssemblerParser::JAVASCRIPT: {
          setState(576);
          declaration();
          break;
        }

        default:
          throw NoViableAltException(this);
      }
      setState(581);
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

bool CodeStubAssemblerParser::sempred(RuleContext* context, size_t ruleIndex,
                                      size_t predicateIndex) {
  switch (ruleIndex) {
    case 9:
      return logicalORExpressionSempred(
          dynamic_cast<LogicalORExpressionContext*>(context), predicateIndex);
    case 10:
      return logicalANDExpressionSempred(
          dynamic_cast<LogicalANDExpressionContext*>(context), predicateIndex);
    case 11:
      return bitwiseORExpressionSempred(
          dynamic_cast<BitwiseORExpressionContext*>(context), predicateIndex);
    case 12:
      return bitwiseXORExpressionSempred(
          dynamic_cast<BitwiseXORExpressionContext*>(context), predicateIndex);
    case 13:
      return bitwiseANDExpressionSempred(
          dynamic_cast<BitwiseANDExpressionContext*>(context), predicateIndex);
    case 14:
      return equalityExpressionSempred(
          dynamic_cast<EqualityExpressionContext*>(context), predicateIndex);
    case 15:
      return relationalExpressionSempred(
          dynamic_cast<RelationalExpressionContext*>(context), predicateIndex);
    case 16:
      return shiftExpressionSempred(
          dynamic_cast<ShiftExpressionContext*>(context), predicateIndex);
    case 17:
      return additiveExpressionSempred(
          dynamic_cast<AdditiveExpressionContext*>(context), predicateIndex);
    case 18:
      return multiplicativeExpressionSempred(
          dynamic_cast<MultiplicativeExpressionContext*>(context),
          predicateIndex);
    case 20:
      return arrayAccessSempred(dynamic_cast<ArrayAccessContext*>(context),
                                predicateIndex);

    default:
      break;
  }
  return true;
}

bool CodeStubAssemblerParser::logicalORExpressionSempred(
    LogicalORExpressionContext* _localctx, size_t predicateIndex) {
  switch (predicateIndex) {
    case 0:
      return precpred(_ctx, 1);

    default:
      break;
  }
  return true;
}

bool CodeStubAssemblerParser::logicalANDExpressionSempred(
    LogicalANDExpressionContext* _localctx, size_t predicateIndex) {
  switch (predicateIndex) {
    case 1:
      return precpred(_ctx, 1);

    default:
      break;
  }
  return true;
}

bool CodeStubAssemblerParser::bitwiseORExpressionSempred(
    BitwiseORExpressionContext* _localctx, size_t predicateIndex) {
  switch (predicateIndex) {
    case 2:
      return precpred(_ctx, 1);

    default:
      break;
  }
  return true;
}

bool CodeStubAssemblerParser::bitwiseXORExpressionSempred(
    BitwiseXORExpressionContext* _localctx, size_t predicateIndex) {
  switch (predicateIndex) {
    case 3:
      return precpred(_ctx, 1);

    default:
      break;
  }
  return true;
}

bool CodeStubAssemblerParser::bitwiseANDExpressionSempred(
    BitwiseANDExpressionContext* _localctx, size_t predicateIndex) {
  switch (predicateIndex) {
    case 4:
      return precpred(_ctx, 1);

    default:
      break;
  }
  return true;
}

bool CodeStubAssemblerParser::equalityExpressionSempred(
    EqualityExpressionContext* _localctx, size_t predicateIndex) {
  switch (predicateIndex) {
    case 5:
      return precpred(_ctx, 1);

    default:
      break;
  }
  return true;
}

bool CodeStubAssemblerParser::relationalExpressionSempred(
    RelationalExpressionContext* _localctx, size_t predicateIndex) {
  switch (predicateIndex) {
    case 6:
      return precpred(_ctx, 1);

    default:
      break;
  }
  return true;
}

bool CodeStubAssemblerParser::shiftExpressionSempred(
    ShiftExpressionContext* _localctx, size_t predicateIndex) {
  switch (predicateIndex) {
    case 7:
      return precpred(_ctx, 3);
    case 8:
      return precpred(_ctx, 2);
    case 9:
      return precpred(_ctx, 1);

    default:
      break;
  }
  return true;
}

bool CodeStubAssemblerParser::additiveExpressionSempred(
    AdditiveExpressionContext* _localctx, size_t predicateIndex) {
  switch (predicateIndex) {
    case 10:
      return precpred(_ctx, 1);

    default:
      break;
  }
  return true;
}

bool CodeStubAssemblerParser::multiplicativeExpressionSempred(
    MultiplicativeExpressionContext* _localctx, size_t predicateIndex) {
  switch (predicateIndex) {
    case 11:
      return precpred(_ctx, 3);
    case 12:
      return precpred(_ctx, 2);
    case 13:
      return precpred(_ctx, 1);

    default:
      break;
  }
  return true;
}

bool CodeStubAssemblerParser::arrayAccessSempred(ArrayAccessContext* _localctx,
                                                 size_t predicateIndex) {
  switch (predicateIndex) {
    case 14:
      return precpred(_ctx, 1);

    default:
      break;
  }
  return true;
}

// Static vars and initialization.
std::vector<dfa::DFA> CodeStubAssemblerParser::_decisionToDFA;
atn::PredictionContextCache CodeStubAssemblerParser::_sharedContextCache;

// We own the ATN which in turn owns the ATN states.
atn::ATN CodeStubAssemblerParser::_atn;
std::vector<uint16_t> CodeStubAssemblerParser::_serializedATN;

std::vector<std::string> CodeStubAssemblerParser::_ruleNames = {
    "assignmentOperator",
    "type",
    "typeList",
    "optionalType",
    "parameter",
    "parameterList",
    "expression",
    "assignmentExpression",
    "conditionalExpression",
    "logicalORExpression",
    "logicalANDExpression",
    "bitwiseORExpression",
    "bitwiseXORExpression",
    "bitwiseANDExpression",
    "equalityExpression",
    "relationalExpression",
    "shiftExpression",
    "additiveExpression",
    "multiplicativeExpression",
    "unaryExpression",
    "arrayAccess",
    "fieldAccess",
    "primaryExpression",
    "forInitialization",
    "forLoop",
    "rangeSpecifier",
    "forEachRange",
    "forEachLoop",
    "argument",
    "argumentList",
    "helperCall",
    "variableDeclaration",
    "helperCallStatement",
    "assignment",
    "ifStatement",
    "whileLoop",
    "returnStatement",
    "statement",
    "statementList",
    "statementScope",
    "statementBlock",
    "helperBody",
    "generatesDeclaration",
    "extendsDeclaration",
    "typeDeclaration",
    "externalBuiltin",
    "externalMacro",
    "externalRuntime",
    "builtinDeclaration",
    "macroDeclaration",
    "verbatimDeclaration",
    "declaration",
    "moduleDeclaration",
    "file"};

std::vector<std::string> CodeStubAssemblerParser::_literalNames = {
    "",
    "'*='",
    "'/='",
    "'%='",
    "'+='",
    "'-='",
    "'<<='",
    "'>>='",
    "'>>>='",
    "'&='",
    "'^='",
    "'|='",
    "'('",
    "','",
    "')'",
    "':'",
    "'='",
    "'?'",
    "'||'",
    "'&&'",
    "'|'",
    "'^'",
    "'&'",
    "'['",
    "']'",
    "'.'",
    "';'",
    "'of'",
    "'else'",
    "'}'",
    "'generates'",
    "'extends'",
    "'type'",
    "'extern'",
    "'operator'",
    "'const'",
    "'macro'",
    "'builtin'",
    "'runtime'",
    "'module'",
    "'javascript'",
    "'implicit'",
    "'deferred'",
    "'if'",
    "'cast'",
    "'for'",
    "'while'",
    "'return'",
    "'+'",
    "'-'",
    "'*'",
    "'/'",
    "'%'",
    "'max'",
    "'min'",
    "'=='",
    "'!='",
    "'<'",
    "'<='",
    "'>'",
    "'>='",
    "'<<'",
    "'>>'",
    "'>>>'",
    "'...'",
    "",
    "'{'",
    "'++'",
    "'--'",
    "'!'",
    "'~'"};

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
    "MACRO",
    "BUILTIN",
    "RUNTIME",
    "MODULE",
    "JAVASCRIPT",
    "IMPLICIT",
    "DEFERRED",
    "IF",
    "CAST_KEYWORD",
    "FOR",
    "WHILE",
    "RETURN",
    "PLUS",
    "MINUS",
    "MULTIPLY",
    "DIVIDE",
    "MODULO",
    "MAX",
    "MIN",
    "EQUAL",
    "NOT_EQUAL",
    "LESS_THAN",
    "LESS_THAN_EQUAL",
    "GREATER_THAN",
    "GREATER_THAN_EQUAL",
    "SHIFT_LEFT",
    "SHIFT_RIGHT",
    "SHIFT_RIGHT_ARITHMETIC",
    "VARARGS",
    "EQUALITY_OPERATOR",
    "BLOCK_BEGIN",
    "INCREMENT",
    "DECREMENT",
    "NOT",
    "BITWISE_NOT",
    "STRING_LITERAL",
    "IDENTIFIER",
    "SL_COMMENT",
    "WS",
    "DECIMAL_LITERAL"};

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
      0x3,   0x608b, 0xa72a, 0x8133, 0xb9ed, 0x417c, 0x3be7, 0x7786, 0x5964,
      0x3,   0x4d,   0x249,  0x4,    0x2,    0x9,    0x2,    0x4,    0x3,
      0x9,   0x3,    0x4,    0x4,    0x9,    0x4,    0x4,    0x5,    0x9,
      0x5,   0x4,    0x6,    0x9,    0x6,    0x4,    0x7,    0x9,    0x7,
      0x4,   0x8,    0x9,    0x8,    0x4,    0x9,    0x9,    0x9,    0x4,
      0xa,   0x9,    0xa,    0x4,    0xb,    0x9,    0xb,    0x4,    0xc,
      0x9,   0xc,    0x4,    0xd,    0x9,    0xd,    0x4,    0xe,    0x9,
      0xe,   0x4,    0xf,    0x9,    0xf,    0x4,    0x10,   0x9,    0x10,
      0x4,   0x11,   0x9,    0x11,   0x4,    0x12,   0x9,    0x12,   0x4,
      0x13,  0x9,    0x13,   0x4,    0x14,   0x9,    0x14,   0x4,    0x15,
      0x9,   0x15,   0x4,    0x16,   0x9,    0x16,   0x4,    0x17,   0x9,
      0x17,  0x4,    0x18,   0x9,    0x18,   0x4,    0x19,   0x9,    0x19,
      0x4,   0x1a,   0x9,    0x1a,   0x4,    0x1b,   0x9,    0x1b,   0x4,
      0x1c,  0x9,    0x1c,   0x4,    0x1d,   0x9,    0x1d,   0x4,    0x1e,
      0x9,   0x1e,   0x4,    0x1f,   0x9,    0x1f,   0x4,    0x20,   0x9,
      0x20,  0x4,    0x21,   0x9,    0x21,   0x4,    0x22,   0x9,    0x22,
      0x4,   0x23,   0x9,    0x23,   0x4,    0x24,   0x9,    0x24,   0x4,
      0x25,  0x9,    0x25,   0x4,    0x26,   0x9,    0x26,   0x4,    0x27,
      0x9,   0x27,   0x4,    0x28,   0x9,    0x28,   0x4,    0x29,   0x9,
      0x29,  0x4,    0x2a,   0x9,    0x2a,   0x4,    0x2b,   0x9,    0x2b,
      0x4,   0x2c,   0x9,    0x2c,   0x4,    0x2d,   0x9,    0x2d,   0x4,
      0x2e,  0x9,    0x2e,   0x4,    0x2f,   0x9,    0x2f,   0x4,    0x30,
      0x9,   0x30,   0x4,    0x31,   0x9,    0x31,   0x4,    0x32,   0x9,
      0x32,  0x4,    0x33,   0x9,    0x33,   0x4,    0x34,   0x9,    0x34,
      0x4,   0x35,   0x9,    0x35,   0x4,    0x36,   0x9,    0x36,   0x4,
      0x37,  0x9,    0x37,   0x3,    0x2,    0x3,    0x2,    0x3,    0x3,
      0x3,   0x3,    0x3,    0x4,    0x3,    0x4,    0x5,    0x4,    0x75,
      0xa,   0x4,    0x3,    0x4,    0x3,    0x4,    0x7,    0x4,    0x79,
      0xa,   0x4,    0xc,    0x4,    0xe,    0x4,    0x7c,   0xb,    0x4,
      0x3,   0x4,    0x3,    0x4,    0x3,    0x4,    0x3,    0x4,    0x3,
      0x4,   0x3,    0x4,    0x3,    0x4,    0x5,    0x4,    0x85,   0xa,
      0x4,   0x3,    0x5,    0x3,    0x5,    0x5,    0x5,    0x89,   0xa,
      0x5,   0x3,    0x6,    0x3,    0x6,    0x3,    0x6,    0x5,    0x6,
      0x8e,  0xa,    0x6,    0x3,    0x7,    0x3,    0x7,    0x5,    0x7,
      0x92,  0xa,    0x7,    0x3,    0x7,    0x3,    0x7,    0x7,    0x7,
      0x96,  0xa,    0x7,    0xc,    0x7,    0xe,    0x7,    0x99,   0xb,
      0x7,   0x3,    0x7,    0x3,    0x7,    0x3,    0x7,    0x3,    0x7,
      0x3,   0x7,    0x3,    0x7,    0x3,    0x7,    0x5,    0x7,    0xa2,
      0xa,   0x7,    0x3,    0x8,    0x3,    0x8,    0x3,    0x9,    0x3,
      0x9,   0x3,    0x9,    0x3,    0x9,    0x3,    0x9,    0x3,    0x9,
      0x3,   0x9,    0x3,    0x9,    0x5,    0x9,    0xae,   0xa,    0x9,
      0x3,   0xa,    0x3,    0xa,    0x3,    0xa,    0x3,    0xa,    0x3,
      0xa,   0x3,    0xa,    0x3,    0xa,    0x5,    0xa,    0xb7,   0xa,
      0xa,   0x3,    0xb,    0x3,    0xb,    0x3,    0xb,    0x3,    0xb,
      0x3,   0xb,    0x3,    0xb,    0x7,    0xb,    0xbf,   0xa,    0xb,
      0xc,   0xb,    0xe,    0xb,    0xc2,   0xb,    0xb,    0x3,    0xc,
      0x3,   0xc,    0x3,    0xc,    0x3,    0xc,    0x3,    0xc,    0x3,
      0xc,   0x7,    0xc,    0xca,   0xa,    0xc,    0xc,    0xc,    0xe,
      0xc,   0xcd,   0xb,    0xc,    0x3,    0xd,    0x3,    0xd,    0x3,
      0xd,   0x3,    0xd,    0x3,    0xd,    0x3,    0xd,    0x7,    0xd,
      0xd5,  0xa,    0xd,    0xc,    0xd,    0xe,    0xd,    0xd8,   0xb,
      0xd,   0x3,    0xe,    0x3,    0xe,    0x3,    0xe,    0x3,    0xe,
      0x3,   0xe,    0x3,    0xe,    0x7,    0xe,    0xe0,   0xa,    0xe,
      0xc,   0xe,    0xe,    0xe,    0xe3,   0xb,    0xe,    0x3,    0xf,
      0x3,   0xf,    0x3,    0xf,    0x3,    0xf,    0x3,    0xf,    0x3,
      0xf,   0x7,    0xf,    0xeb,   0xa,    0xf,    0xc,    0xf,    0xe,
      0xf,   0xee,   0xb,    0xf,    0x3,    0x10,   0x3,    0x10,   0x3,
      0x10,  0x3,    0x10,   0x3,    0x10,   0x3,    0x10,   0x7,    0x10,
      0xf6,  0xa,    0x10,   0xc,    0x10,   0xe,    0x10,   0xf9,   0xb,
      0x10,  0x3,    0x11,   0x3,    0x11,   0x3,    0x11,   0x3,    0x11,
      0x3,   0x11,   0x3,    0x11,   0x7,    0x11,   0x101,  0xa,    0x11,
      0xc,   0x11,   0xe,    0x11,   0x104,  0xb,    0x11,   0x3,    0x12,
      0x3,   0x12,   0x3,    0x12,   0x3,    0x12,   0x3,    0x12,   0x3,
      0x12,  0x3,    0x12,   0x3,    0x12,   0x3,    0x12,   0x3,    0x12,
      0x3,   0x12,   0x3,    0x12,   0x7,    0x12,   0x112,  0xa,    0x12,
      0xc,   0x12,   0xe,    0x12,   0x115,  0xb,    0x12,   0x3,    0x13,
      0x3,   0x13,   0x3,    0x13,   0x3,    0x13,   0x3,    0x13,   0x3,
      0x13,  0x7,    0x13,   0x11d,  0xa,    0x13,   0xc,    0x13,   0xe,
      0x13,  0x120,  0xb,    0x13,   0x3,    0x14,   0x3,    0x14,   0x3,
      0x14,  0x3,    0x14,   0x3,    0x14,   0x3,    0x14,   0x3,    0x14,
      0x3,   0x14,   0x3,    0x14,   0x3,    0x14,   0x3,    0x14,   0x3,
      0x14,  0x7,    0x14,   0x12e,  0xa,    0x14,   0xc,    0x14,   0xe,
      0x14,  0x131,  0xb,    0x14,   0x3,    0x15,   0x3,    0x15,   0x3,
      0x15,  0x3,    0x15,   0x3,    0x15,   0x3,    0x15,   0x3,    0x15,
      0x3,   0x15,   0x3,    0x15,   0x3,    0x15,   0x3,    0x15,   0x3,
      0x15,  0x3,    0x15,   0x5,    0x15,   0x140,  0xa,    0x15,   0x3,
      0x16,  0x3,    0x16,   0x3,    0x16,   0x3,    0x16,   0x3,    0x16,
      0x3,   0x16,   0x3,    0x16,   0x3,    0x16,   0x7,    0x16,   0x14a,
      0xa,   0x16,   0xc,    0x16,   0xe,    0x16,   0x14d,  0xb,    0x16,
      0x3,   0x17,   0x3,    0x17,   0x3,    0x17,   0x3,    0x17,   0x3,
      0x17,  0x5,    0x17,   0x154,  0xa,    0x17,   0x3,    0x18,   0x3,
      0x18,  0x3,    0x18,   0x3,    0x18,   0x3,    0x18,   0x3,    0x18,
      0x3,   0x18,   0x3,    0x18,   0x3,    0x18,   0x3,    0x18,   0x3,
      0x18,  0x3,    0x18,   0x3,    0x18,   0x3,    0x18,   0x3,    0x18,
      0x3,   0x18,   0x5,    0x18,   0x166,  0xa,    0x18,   0x3,    0x19,
      0x3,   0x19,   0x3,    0x19,   0x5,    0x19,   0x16b,  0xa,    0x19,
      0x3,   0x19,   0x3,    0x19,   0x3,    0x19,   0x3,    0x1a,   0x3,
      0x1a,  0x3,    0x1a,   0x3,    0x1a,   0x3,    0x1a,   0x3,    0x1a,
      0x3,   0x1a,   0x3,    0x1a,   0x3,    0x1a,   0x3,    0x1a,   0x3,
      0x1b,  0x3,    0x1b,   0x5,    0x1b,   0x17c,  0xa,    0x1b,   0x3,
      0x1b,  0x3,    0x1b,   0x5,    0x1b,   0x180,  0xa,    0x1b,   0x3,
      0x1b,  0x3,    0x1b,   0x3,    0x1c,   0x5,    0x1c,   0x185,  0xa,
      0x1c,  0x3,    0x1d,   0x3,    0x1d,   0x3,    0x1d,   0x3,    0x1d,
      0x3,   0x1d,   0x3,    0x1d,   0x3,    0x1d,   0x3,    0x1d,   0x3,
      0x1d,  0x3,    0x1d,   0x3,    0x1d,   0x3,    0x1e,   0x3,    0x1e,
      0x3,   0x1f,   0x3,    0x1f,   0x5,    0x1f,   0x196,  0xa,    0x1f,
      0x3,   0x1f,   0x3,    0x1f,   0x7,    0x1f,   0x19a,  0xa,    0x1f,
      0xc,   0x1f,   0xe,    0x1f,   0x19d,  0xb,    0x1f,   0x3,    0x1f,
      0x3,   0x1f,   0x3,    0x20,   0x3,    0x20,   0x3,    0x20,   0x3,
      0x21,  0x3,    0x21,   0x3,    0x21,   0x3,    0x21,   0x3,    0x21,
      0x5,   0x21,   0x1a9,  0xa,    0x21,   0x3,    0x22,   0x3,    0x22,
      0x3,   0x23,   0x3,    0x23,   0x3,    0x23,   0x3,    0x23,   0x3,
      0x24,  0x3,    0x24,   0x3,    0x24,   0x3,    0x24,   0x3,    0x24,
      0x3,   0x24,   0x3,    0x24,   0x5,    0x24,   0x1b8,  0xa,    0x24,
      0x3,   0x25,   0x3,    0x25,   0x3,    0x25,   0x3,    0x25,   0x3,
      0x25,  0x3,    0x25,   0x3,    0x26,   0x3,    0x26,   0x3,    0x26,
      0x3,   0x27,   0x3,    0x27,   0x3,    0x27,   0x3,    0x27,   0x3,
      0x27,  0x3,    0x27,   0x3,    0x27,   0x3,    0x27,   0x3,    0x27,
      0x3,   0x27,   0x3,    0x27,   0x3,    0x27,   0x3,    0x27,   0x3,
      0x27,  0x3,    0x27,   0x3,    0x27,   0x5,    0x27,   0x1d3,  0xa,
      0x27,  0x3,    0x28,   0x7,    0x28,   0x1d6,  0xa,    0x28,   0xc,
      0x28,  0xe,    0x28,   0x1d9,  0xb,    0x28,   0x3,    0x29,   0x5,
      0x29,  0x1dc,  0xa,    0x29,   0x3,    0x29,   0x3,    0x29,   0x3,
      0x29,  0x3,    0x29,   0x3,    0x2a,   0x3,    0x2a,   0x5,    0x2a,
      0x1e4, 0xa,    0x2a,   0x3,    0x2b,   0x3,    0x2b,   0x3,    0x2c,
      0x3,   0x2c,   0x3,    0x2c,   0x3,    0x2d,   0x3,    0x2d,   0x3,
      0x2d,  0x3,    0x2e,   0x3,    0x2e,   0x3,    0x2e,   0x5,    0x2e,
      0x1f1, 0xa,    0x2e,   0x3,    0x2e,   0x5,    0x2e,   0x1f4,  0xa,
      0x2e,  0x3,    0x2e,   0x3,    0x2e,   0x3,    0x2f,   0x3,    0x2f,
      0x5,   0x2f,   0x1fa,  0xa,    0x2f,   0x3,    0x2f,   0x3,    0x2f,
      0x3,   0x2f,   0x3,    0x2f,   0x3,    0x2f,   0x3,    0x2f,   0x3,
      0x30,  0x3,    0x30,   0x5,    0x30,   0x204,  0xa,    0x30,   0x3,
      0x30,  0x3,    0x30,   0x5,    0x30,   0x208,  0xa,    0x30,   0x3,
      0x30,  0x3,    0x30,   0x3,    0x30,   0x3,    0x30,   0x3,    0x30,
      0x3,   0x30,   0x3,    0x31,   0x3,    0x31,   0x3,    0x31,   0x3,
      0x31,  0x3,    0x31,   0x3,    0x31,   0x3,    0x31,   0x3,    0x32,
      0x5,   0x32,   0x218,  0xa,    0x32,   0x3,    0x32,   0x3,    0x32,
      0x3,   0x32,   0x3,    0x32,   0x3,    0x32,   0x3,    0x32,   0x3,
      0x33,  0x3,    0x33,   0x3,    0x33,   0x3,    0x33,   0x3,    0x33,
      0x3,   0x33,   0x3,    0x34,   0x3,    0x34,   0x3,    0x34,   0x3,
      0x34,  0x3,    0x34,   0x3,    0x34,   0x3,    0x34,   0x3,    0x34,
      0x3,   0x35,   0x3,    0x35,   0x3,    0x35,   0x3,    0x35,   0x3,
      0x35,  0x3,    0x35,   0x3,    0x35,   0x5,    0x35,   0x235,  0xa,
      0x35,  0x3,    0x36,   0x3,    0x36,   0x3,    0x36,   0x3,    0x36,
      0x7,   0x36,   0x23b,  0xa,    0x36,   0xc,    0x36,   0xe,    0x36,
      0x23e, 0xb,    0x36,   0x3,    0x36,   0x3,    0x36,   0x3,    0x37,
      0x3,   0x37,   0x7,    0x37,   0x244,  0xa,    0x37,   0xc,    0x37,
      0xe,   0x37,   0x247,  0xb,    0x37,   0x3,    0x37,   0x2,    0xd,
      0x14,  0x16,   0x18,   0x1a,   0x1c,   0x1e,   0x20,   0x22,   0x24,
      0x26,  0x2a,   0x38,   0x2,    0x4,    0x6,    0x8,    0xa,    0xc,
      0xe,   0x10,   0x12,   0x14,   0x16,   0x18,   0x1a,   0x1c,   0x1e,
      0x20,  0x22,   0x24,   0x26,   0x28,   0x2a,   0x2c,   0x2e,   0x30,
      0x32,  0x34,   0x36,   0x38,   0x3a,   0x3c,   0x3e,   0x40,   0x42,
      0x44,  0x46,   0x48,   0x4a,   0x4c,   0x4e,   0x50,   0x52,   0x54,
      0x56,  0x58,   0x5a,   0x5c,   0x5e,   0x60,   0x62,   0x64,   0x66,
      0x68,  0x6a,   0x6c,   0x2,    0x7,    0x3,    0x2,    0x3,    0xd,
      0x3,   0x2,    0x39,   0x3a,   0x3,    0x2,    0x3b,   0x3e,   0x3,
      0x2,   0x32,   0x33,   0x4,    0x2,    0x37,   0x38,   0x4a,   0x4a,
      0x2,   0x259,  0x2,    0x6e,   0x3,    0x2,    0x2,    0x2,    0x4,
      0x70,  0x3,    0x2,    0x2,    0x2,    0x6,    0x84,   0x3,    0x2,
      0x2,   0x2,    0x8,    0x88,   0x3,    0x2,    0x2,    0x2,    0xa,
      0x8a,  0x3,    0x2,    0x2,    0x2,    0xc,    0xa1,   0x3,    0x2,
      0x2,   0x2,    0xe,    0xa3,   0x3,    0x2,    0x2,    0x2,    0x10,
      0xad,  0x3,    0x2,    0x2,    0x2,    0x12,   0xb6,   0x3,    0x2,
      0x2,   0x2,    0x14,   0xb8,   0x3,    0x2,    0x2,    0x2,    0x16,
      0xc3,  0x3,    0x2,    0x2,    0x2,    0x18,   0xce,   0x3,    0x2,
      0x2,   0x2,    0x1a,   0xd9,   0x3,    0x2,    0x2,    0x2,    0x1c,
      0xe4,  0x3,    0x2,    0x2,    0x2,    0x1e,   0xef,   0x3,    0x2,
      0x2,   0x2,    0x20,   0xfa,   0x3,    0x2,    0x2,    0x2,    0x22,
      0x105, 0x3,    0x2,    0x2,    0x2,    0x24,   0x116,  0x3,    0x2,
      0x2,   0x2,    0x26,   0x121,  0x3,    0x2,    0x2,    0x2,    0x28,
      0x13f, 0x3,    0x2,    0x2,    0x2,    0x2a,   0x141,  0x3,    0x2,
      0x2,   0x2,    0x2c,   0x153,  0x3,    0x2,    0x2,    0x2,    0x2e,
      0x165, 0x3,    0x2,    0x2,    0x2,    0x30,   0x167,  0x3,    0x2,
      0x2,   0x2,    0x32,   0x16f,  0x3,    0x2,    0x2,    0x2,    0x34,
      0x179, 0x3,    0x2,    0x2,    0x2,    0x36,   0x184,  0x3,    0x2,
      0x2,   0x2,    0x38,   0x186,  0x3,    0x2,    0x2,    0x2,    0x3a,
      0x191, 0x3,    0x2,    0x2,    0x2,    0x3c,   0x193,  0x3,    0x2,
      0x2,   0x2,    0x3e,   0x1a0,  0x3,    0x2,    0x2,    0x2,    0x40,
      0x1a3, 0x3,    0x2,    0x2,    0x2,    0x42,   0x1aa,  0x3,    0x2,
      0x2,   0x2,    0x44,   0x1ac,  0x3,    0x2,    0x2,    0x2,    0x46,
      0x1b0, 0x3,    0x2,    0x2,    0x2,    0x48,   0x1b9,  0x3,    0x2,
      0x2,   0x2,    0x4a,   0x1bf,  0x3,    0x2,    0x2,    0x2,    0x4c,
      0x1d2, 0x3,    0x2,    0x2,    0x2,    0x4e,   0x1d7,  0x3,    0x2,
      0x2,   0x2,    0x50,   0x1db,  0x3,    0x2,    0x2,    0x2,    0x52,
      0x1e3, 0x3,    0x2,    0x2,    0x2,    0x54,   0x1e5,  0x3,    0x2,
      0x2,   0x2,    0x56,   0x1e7,  0x3,    0x2,    0x2,    0x2,    0x58,
      0x1ea, 0x3,    0x2,    0x2,    0x2,    0x5a,   0x1ed,  0x3,    0x2,
      0x2,   0x2,    0x5c,   0x1f7,  0x3,    0x2,    0x2,    0x2,    0x5e,
      0x201, 0x3,    0x2,    0x2,    0x2,    0x60,   0x20f,  0x3,    0x2,
      0x2,   0x2,    0x62,   0x217,  0x3,    0x2,    0x2,    0x2,    0x64,
      0x21f, 0x3,    0x2,    0x2,    0x2,    0x66,   0x225,  0x3,    0x2,
      0x2,   0x2,    0x68,   0x234,  0x3,    0x2,    0x2,    0x2,    0x6a,
      0x236, 0x3,    0x2,    0x2,    0x2,    0x6c,   0x245,  0x3,    0x2,
      0x2,   0x2,    0x6e,   0x6f,   0x9,    0x2,    0x2,    0x2,    0x6f,
      0x3,   0x3,    0x2,    0x2,    0x2,    0x70,   0x71,   0x7,    0x4a,
      0x2,   0x2,    0x71,   0x5,    0x3,    0x2,    0x2,    0x2,    0x72,
      0x74,  0x7,    0xe,    0x2,    0x2,    0x73,   0x75,   0x5,    0x4,
      0x3,   0x2,    0x74,   0x73,   0x3,    0x2,    0x2,    0x2,    0x74,
      0x75,  0x3,    0x2,    0x2,    0x2,    0x75,   0x7a,   0x3,    0x2,
      0x2,   0x2,    0x76,   0x77,   0x7,    0xf,    0x2,    0x2,    0x77,
      0x79,  0x5,    0x4,    0x3,    0x2,    0x78,   0x76,   0x3,    0x2,
      0x2,   0x2,    0x79,   0x7c,   0x3,    0x2,    0x2,    0x2,    0x7a,
      0x78,  0x3,    0x2,    0x2,    0x2,    0x7a,   0x7b,   0x3,    0x2,
      0x2,   0x2,    0x7b,   0x7d,   0x3,    0x2,    0x2,    0x2,    0x7c,
      0x7a,  0x3,    0x2,    0x2,    0x2,    0x7d,   0x85,   0x7,    0x10,
      0x2,   0x2,    0x7e,   0x7f,   0x7,    0xe,    0x2,    0x2,    0x7f,
      0x80,  0x5,    0x4,    0x3,    0x2,    0x80,   0x81,   0x7,    0xf,
      0x2,   0x2,    0x81,   0x82,   0x7,    0x42,   0x2,    0x2,    0x82,
      0x83,  0x7,    0x10,   0x2,    0x2,    0x83,   0x85,   0x3,    0x2,
      0x2,   0x2,    0x84,   0x72,   0x3,    0x2,    0x2,    0x2,    0x84,
      0x7e,  0x3,    0x2,    0x2,    0x2,    0x85,   0x7,    0x3,    0x2,
      0x2,   0x2,    0x86,   0x87,   0x7,    0x11,   0x2,    0x2,    0x87,
      0x89,  0x5,    0x4,    0x3,    0x2,    0x88,   0x86,   0x3,    0x2,
      0x2,   0x2,    0x88,   0x89,   0x3,    0x2,    0x2,    0x2,    0x89,
      0x9,   0x3,    0x2,    0x2,    0x2,    0x8a,   0x8d,   0x7,    0x4a,
      0x2,   0x2,    0x8b,   0x8c,   0x7,    0x11,   0x2,    0x2,    0x8c,
      0x8e,  0x5,    0x4,    0x3,    0x2,    0x8d,   0x8b,   0x3,    0x2,
      0x2,   0x2,    0x8d,   0x8e,   0x3,    0x2,    0x2,    0x2,    0x8e,
      0xb,   0x3,    0x2,    0x2,    0x2,    0x8f,   0x91,   0x7,    0xe,
      0x2,   0x2,    0x90,   0x92,   0x5,    0xa,    0x6,    0x2,    0x91,
      0x90,  0x3,    0x2,    0x2,    0x2,    0x91,   0x92,   0x3,    0x2,
      0x2,   0x2,    0x92,   0x97,   0x3,    0x2,    0x2,    0x2,    0x93,
      0x94,  0x7,    0xf,    0x2,    0x2,    0x94,   0x96,   0x5,    0xa,
      0x6,   0x2,    0x95,   0x93,   0x3,    0x2,    0x2,    0x2,    0x96,
      0x99,  0x3,    0x2,    0x2,    0x2,    0x97,   0x95,   0x3,    0x2,
      0x2,   0x2,    0x97,   0x98,   0x3,    0x2,    0x2,    0x2,    0x98,
      0x9a,  0x3,    0x2,    0x2,    0x2,    0x99,   0x97,   0x3,    0x2,
      0x2,   0x2,    0x9a,   0xa2,   0x7,    0x10,   0x2,    0x2,    0x9b,
      0x9c,  0x7,    0xe,    0x2,    0x2,    0x9c,   0x9d,   0x5,    0xa,
      0x6,   0x2,    0x9d,   0x9e,   0x7,    0xf,    0x2,    0x2,    0x9e,
      0x9f,  0x7,    0x42,   0x2,    0x2,    0x9f,   0xa0,   0x7,    0x10,
      0x2,   0x2,    0xa0,   0xa2,   0x3,    0x2,    0x2,    0x2,    0xa1,
      0x8f,  0x3,    0x2,    0x2,    0x2,    0xa1,   0x9b,   0x3,    0x2,
      0x2,   0x2,    0xa2,   0xd,    0x3,    0x2,    0x2,    0x2,    0xa3,
      0xa4,  0x5,    0x10,   0x9,    0x2,    0xa4,   0xf,    0x3,    0x2,
      0x2,   0x2,    0xa5,   0xae,   0x5,    0x12,   0xa,    0x2,    0xa6,
      0xa7,  0x7,    0x4a,   0x2,    0x2,    0xa7,   0xa8,   0x7,    0x12,
      0x2,   0x2,    0xa8,   0xae,   0x5,    0x10,   0x9,    0x2,    0xa9,
      0xaa,  0x7,    0x4a,   0x2,    0x2,    0xaa,   0xab,   0x5,    0x2,
      0x2,   0x2,    0xab,   0xac,   0x5,    0x10,   0x9,    0x2,    0xac,
      0xae,  0x3,    0x2,    0x2,    0x2,    0xad,   0xa5,   0x3,    0x2,
      0x2,   0x2,    0xad,   0xa6,   0x3,    0x2,    0x2,    0x2,    0xad,
      0xa9,  0x3,    0x2,    0x2,    0x2,    0xae,   0x11,   0x3,    0x2,
      0x2,   0x2,    0xaf,   0xb7,   0x5,    0x14,   0xb,    0x2,    0xb0,
      0xb1,  0x5,    0x14,   0xb,    0x2,    0xb1,   0xb2,   0x7,    0x13,
      0x2,   0x2,    0xb2,   0xb3,   0x5,    0x10,   0x9,    0x2,    0xb3,
      0xb4,  0x7,    0x11,   0x2,    0x2,    0xb4,   0xb5,   0x5,    0x10,
      0x9,   0x2,    0xb5,   0xb7,   0x3,    0x2,    0x2,    0x2,    0xb6,
      0xaf,  0x3,    0x2,    0x2,    0x2,    0xb6,   0xb0,   0x3,    0x2,
      0x2,   0x2,    0xb7,   0x13,   0x3,    0x2,    0x2,    0x2,    0xb8,
      0xb9,  0x8,    0xb,    0x1,    0x2,    0xb9,   0xba,   0x5,    0x16,
      0xc,   0x2,    0xba,   0xc0,   0x3,    0x2,    0x2,    0x2,    0xbb,
      0xbc,  0xc,    0x3,    0x2,    0x2,    0xbc,   0xbd,   0x7,    0x14,
      0x2,   0x2,    0xbd,   0xbf,   0x5,    0x16,   0xc,    0x2,    0xbe,
      0xbb,  0x3,    0x2,    0x2,    0x2,    0xbf,   0xc2,   0x3,    0x2,
      0x2,   0x2,    0xc0,   0xbe,   0x3,    0x2,    0x2,    0x2,    0xc0,
      0xc1,  0x3,    0x2,    0x2,    0x2,    0xc1,   0x15,   0x3,    0x2,
      0x2,   0x2,    0xc2,   0xc0,   0x3,    0x2,    0x2,    0x2,    0xc3,
      0xc4,  0x8,    0xc,    0x1,    0x2,    0xc4,   0xc5,   0x5,    0x18,
      0xd,   0x2,    0xc5,   0xcb,   0x3,    0x2,    0x2,    0x2,    0xc6,
      0xc7,  0xc,    0x3,    0x2,    0x2,    0xc7,   0xc8,   0x7,    0x15,
      0x2,   0x2,    0xc8,   0xca,   0x5,    0x18,   0xd,    0x2,    0xc9,
      0xc6,  0x3,    0x2,    0x2,    0x2,    0xca,   0xcd,   0x3,    0x2,
      0x2,   0x2,    0xcb,   0xc9,   0x3,    0x2,    0x2,    0x2,    0xcb,
      0xcc,  0x3,    0x2,    0x2,    0x2,    0xcc,   0x17,   0x3,    0x2,
      0x2,   0x2,    0xcd,   0xcb,   0x3,    0x2,    0x2,    0x2,    0xce,
      0xcf,  0x8,    0xd,    0x1,    0x2,    0xcf,   0xd0,   0x5,    0x1a,
      0xe,   0x2,    0xd0,   0xd6,   0x3,    0x2,    0x2,    0x2,    0xd1,
      0xd2,  0xc,    0x3,    0x2,    0x2,    0xd2,   0xd3,   0x7,    0x16,
      0x2,   0x2,    0xd3,   0xd5,   0x5,    0x1a,   0xe,    0x2,    0xd4,
      0xd1,  0x3,    0x2,    0x2,    0x2,    0xd5,   0xd8,   0x3,    0x2,
      0x2,   0x2,    0xd6,   0xd4,   0x3,    0x2,    0x2,    0x2,    0xd6,
      0xd7,  0x3,    0x2,    0x2,    0x2,    0xd7,   0x19,   0x3,    0x2,
      0x2,   0x2,    0xd8,   0xd6,   0x3,    0x2,    0x2,    0x2,    0xd9,
      0xda,  0x8,    0xe,    0x1,    0x2,    0xda,   0xdb,   0x5,    0x1c,
      0xf,   0x2,    0xdb,   0xe1,   0x3,    0x2,    0x2,    0x2,    0xdc,
      0xdd,  0xc,    0x3,    0x2,    0x2,    0xdd,   0xde,   0x7,    0x17,
      0x2,   0x2,    0xde,   0xe0,   0x5,    0x1c,   0xf,    0x2,    0xdf,
      0xdc,  0x3,    0x2,    0x2,    0x2,    0xe0,   0xe3,   0x3,    0x2,
      0x2,   0x2,    0xe1,   0xdf,   0x3,    0x2,    0x2,    0x2,    0xe1,
      0xe2,  0x3,    0x2,    0x2,    0x2,    0xe2,   0x1b,   0x3,    0x2,
      0x2,   0x2,    0xe3,   0xe1,   0x3,    0x2,    0x2,    0x2,    0xe4,
      0xe5,  0x8,    0xf,    0x1,    0x2,    0xe5,   0xe6,   0x5,    0x1e,
      0x10,  0x2,    0xe6,   0xec,   0x3,    0x2,    0x2,    0x2,    0xe7,
      0xe8,  0xc,    0x3,    0x2,    0x2,    0xe8,   0xe9,   0x7,    0x18,
      0x2,   0x2,    0xe9,   0xeb,   0x5,    0x1e,   0x10,   0x2,    0xea,
      0xe7,  0x3,    0x2,    0x2,    0x2,    0xeb,   0xee,   0x3,    0x2,
      0x2,   0x2,    0xec,   0xea,   0x3,    0x2,    0x2,    0x2,    0xec,
      0xed,  0x3,    0x2,    0x2,    0x2,    0xed,   0x1d,   0x3,    0x2,
      0x2,   0x2,    0xee,   0xec,   0x3,    0x2,    0x2,    0x2,    0xef,
      0xf0,  0x8,    0x10,   0x1,    0x2,    0xf0,   0xf1,   0x5,    0x20,
      0x11,  0x2,    0xf1,   0xf7,   0x3,    0x2,    0x2,    0x2,    0xf2,
      0xf3,  0xc,    0x3,    0x2,    0x2,    0xf3,   0xf4,   0x9,    0x3,
      0x2,   0x2,    0xf4,   0xf6,   0x5,    0x20,   0x11,   0x2,    0xf5,
      0xf2,  0x3,    0x2,    0x2,    0x2,    0xf6,   0xf9,   0x3,    0x2,
      0x2,   0x2,    0xf7,   0xf5,   0x3,    0x2,    0x2,    0x2,    0xf7,
      0xf8,  0x3,    0x2,    0x2,    0x2,    0xf8,   0x1f,   0x3,    0x2,
      0x2,   0x2,    0xf9,   0xf7,   0x3,    0x2,    0x2,    0x2,    0xfa,
      0xfb,  0x8,    0x11,   0x1,    0x2,    0xfb,   0xfc,   0x5,    0x22,
      0x12,  0x2,    0xfc,   0x102,  0x3,    0x2,    0x2,    0x2,    0xfd,
      0xfe,  0xc,    0x3,    0x2,    0x2,    0xfe,   0xff,   0x9,    0x4,
      0x2,   0x2,    0xff,   0x101,  0x5,    0x22,   0x12,   0x2,    0x100,
      0xfd,  0x3,    0x2,    0x2,    0x2,    0x101,  0x104,  0x3,    0x2,
      0x2,   0x2,    0x102,  0x100,  0x3,    0x2,    0x2,    0x2,    0x102,
      0x103, 0x3,    0x2,    0x2,    0x2,    0x103,  0x21,   0x3,    0x2,
      0x2,   0x2,    0x104,  0x102,  0x3,    0x2,    0x2,    0x2,    0x105,
      0x106, 0x8,    0x12,   0x1,    0x2,    0x106,  0x107,  0x5,    0x24,
      0x13,  0x2,    0x107,  0x113,  0x3,    0x2,    0x2,    0x2,    0x108,
      0x109, 0xc,    0x5,    0x2,    0x2,    0x109,  0x10a,  0x7,    0x40,
      0x2,   0x2,    0x10a,  0x112,  0x5,    0x24,   0x13,   0x2,    0x10b,
      0x10c, 0xc,    0x4,    0x2,    0x2,    0x10c,  0x10d,  0x7,    0x3f,
      0x2,   0x2,    0x10d,  0x112,  0x5,    0x24,   0x13,   0x2,    0x10e,
      0x10f, 0xc,    0x3,    0x2,    0x2,    0x10f,  0x110,  0x7,    0x41,
      0x2,   0x2,    0x110,  0x112,  0x5,    0x24,   0x13,   0x2,    0x111,
      0x108, 0x3,    0x2,    0x2,    0x2,    0x111,  0x10b,  0x3,    0x2,
      0x2,   0x2,    0x111,  0x10e,  0x3,    0x2,    0x2,    0x2,    0x112,
      0x115, 0x3,    0x2,    0x2,    0x2,    0x113,  0x111,  0x3,    0x2,
      0x2,   0x2,    0x113,  0x114,  0x3,    0x2,    0x2,    0x2,    0x114,
      0x23,  0x3,    0x2,    0x2,    0x2,    0x115,  0x113,  0x3,    0x2,
      0x2,   0x2,    0x116,  0x117,  0x8,    0x13,   0x1,    0x2,    0x117,
      0x118, 0x5,    0x26,   0x14,   0x2,    0x118,  0x11e,  0x3,    0x2,
      0x2,   0x2,    0x119,  0x11a,  0xc,    0x3,    0x2,    0x2,    0x11a,
      0x11b, 0x9,    0x5,    0x2,    0x2,    0x11b,  0x11d,  0x5,    0x26,
      0x14,  0x2,    0x11c,  0x119,  0x3,    0x2,    0x2,    0x2,    0x11d,
      0x120, 0x3,    0x2,    0x2,    0x2,    0x11e,  0x11c,  0x3,    0x2,
      0x2,   0x2,    0x11e,  0x11f,  0x3,    0x2,    0x2,    0x2,    0x11f,
      0x25,  0x3,    0x2,    0x2,    0x2,    0x120,  0x11e,  0x3,    0x2,
      0x2,   0x2,    0x121,  0x122,  0x8,    0x14,   0x1,    0x2,    0x122,
      0x123, 0x5,    0x28,   0x15,   0x2,    0x123,  0x12f,  0x3,    0x2,
      0x2,   0x2,    0x124,  0x125,  0xc,    0x5,    0x2,    0x2,    0x125,
      0x126, 0x7,    0x34,   0x2,    0x2,    0x126,  0x12e,  0x5,    0x28,
      0x15,  0x2,    0x127,  0x128,  0xc,    0x4,    0x2,    0x2,    0x128,
      0x129, 0x7,    0x35,   0x2,    0x2,    0x129,  0x12e,  0x5,    0x28,
      0x15,  0x2,    0x12a,  0x12b,  0xc,    0x3,    0x2,    0x2,    0x12b,
      0x12c, 0x7,    0x36,   0x2,    0x2,    0x12c,  0x12e,  0x5,    0x28,
      0x15,  0x2,    0x12d,  0x124,  0x3,    0x2,    0x2,    0x2,    0x12d,
      0x127, 0x3,    0x2,    0x2,    0x2,    0x12d,  0x12a,  0x3,    0x2,
      0x2,   0x2,    0x12e,  0x131,  0x3,    0x2,    0x2,    0x2,    0x12f,
      0x12d, 0x3,    0x2,    0x2,    0x2,    0x12f,  0x130,  0x3,    0x2,
      0x2,   0x2,    0x130,  0x27,   0x3,    0x2,    0x2,    0x2,    0x131,
      0x12f, 0x3,    0x2,    0x2,    0x2,    0x132,  0x140,  0x5,    0x2a,
      0x16,  0x2,    0x133,  0x134,  0x7,    0x45,   0x2,    0x2,    0x134,
      0x140, 0x5,    0x28,   0x15,   0x2,    0x135,  0x136,  0x7,    0x46,
      0x2,   0x2,    0x136,  0x140,  0x5,    0x28,   0x15,   0x2,    0x137,
      0x138, 0x7,    0x32,   0x2,    0x2,    0x138,  0x140,  0x5,    0x28,
      0x15,  0x2,    0x139,  0x13a,  0x7,    0x33,   0x2,    0x2,    0x13a,
      0x140, 0x5,    0x28,   0x15,   0x2,    0x13b,  0x13c,  0x7,    0x48,
      0x2,   0x2,    0x13c,  0x140,  0x5,    0x28,   0x15,   0x2,    0x13d,
      0x13e, 0x7,    0x47,   0x2,    0x2,    0x13e,  0x140,  0x5,    0x28,
      0x15,  0x2,    0x13f,  0x132,  0x3,    0x2,    0x2,    0x2,    0x13f,
      0x133, 0x3,    0x2,    0x2,    0x2,    0x13f,  0x135,  0x3,    0x2,
      0x2,   0x2,    0x13f,  0x137,  0x3,    0x2,    0x2,    0x2,    0x13f,
      0x139, 0x3,    0x2,    0x2,    0x2,    0x13f,  0x13b,  0x3,    0x2,
      0x2,   0x2,    0x13f,  0x13d,  0x3,    0x2,    0x2,    0x2,    0x140,
      0x29,  0x3,    0x2,    0x2,    0x2,    0x141,  0x142,  0x8,    0x16,
      0x1,   0x2,    0x142,  0x143,  0x5,    0x2c,   0x17,   0x2,    0x143,
      0x14b, 0x3,    0x2,    0x2,    0x2,    0x144,  0x145,  0xc,    0x3,
      0x2,   0x2,    0x145,  0x146,  0x7,    0x19,   0x2,    0x2,    0x146,
      0x147, 0x5,    0x2c,   0x17,   0x2,    0x147,  0x148,  0x7,    0x1a,
      0x2,   0x2,    0x148,  0x14a,  0x3,    0x2,    0x2,    0x2,    0x149,
      0x144, 0x3,    0x2,    0x2,    0x2,    0x14a,  0x14d,  0x3,    0x2,
      0x2,   0x2,    0x14b,  0x149,  0x3,    0x2,    0x2,    0x2,    0x14b,
      0x14c, 0x3,    0x2,    0x2,    0x2,    0x14c,  0x2b,   0x3,    0x2,
      0x2,   0x2,    0x14d,  0x14b,  0x3,    0x2,    0x2,    0x2,    0x14e,
      0x154, 0x5,    0x2e,   0x18,   0x2,    0x14f,  0x150,  0x5,    0x2e,
      0x18,  0x2,    0x150,  0x151,  0x7,    0x1b,   0x2,    0x2,    0x151,
      0x152, 0x7,    0x4a,   0x2,    0x2,    0x152,  0x154,  0x3,    0x2,
      0x2,   0x2,    0x153,  0x14e,  0x3,    0x2,    0x2,    0x2,    0x153,
      0x14f, 0x3,    0x2,    0x2,    0x2,    0x154,  0x2d,   0x3,    0x2,
      0x2,   0x2,    0x155,  0x166,  0x5,    0x3e,   0x20,   0x2,    0x156,
      0x166, 0x7,    0x4a,   0x2,    0x2,    0x157,  0x166,  0x7,    0x4d,
      0x2,   0x2,    0x158,  0x166,  0x7,    0x49,   0x2,    0x2,    0x159,
      0x15a, 0x7,    0x2e,   0x2,    0x2,    0x15a,  0x15b,  0x7,    0x3b,
      0x2,   0x2,    0x15b,  0x15c,  0x5,    0x4,    0x3,    0x2,    0x15c,
      0x15d, 0x7,    0x3d,   0x2,    0x2,    0x15d,  0x15e,  0x7,    0xe,
      0x2,   0x2,    0x15e,  0x15f,  0x5,    0xe,    0x8,    0x2,    0x15f,
      0x160, 0x7,    0x10,   0x2,    0x2,    0x160,  0x166,  0x3,    0x2,
      0x2,   0x2,    0x161,  0x162,  0x7,    0xe,    0x2,    0x2,    0x162,
      0x163, 0x5,    0xe,    0x8,    0x2,    0x163,  0x164,  0x7,    0x10,
      0x2,   0x2,    0x164,  0x166,  0x3,    0x2,    0x2,    0x2,    0x165,
      0x155, 0x3,    0x2,    0x2,    0x2,    0x165,  0x156,  0x3,    0x2,
      0x2,   0x2,    0x165,  0x157,  0x3,    0x2,    0x2,    0x2,    0x165,
      0x158, 0x3,    0x2,    0x2,    0x2,    0x165,  0x159,  0x3,    0x2,
      0x2,   0x2,    0x165,  0x161,  0x3,    0x2,    0x2,    0x2,    0x166,
      0x2f,  0x3,    0x2,    0x2,    0x2,    0x167,  0x16a,  0x7,    0x4a,
      0x2,   0x2,    0x168,  0x169,  0x7,    0x11,   0x2,    0x2,    0x169,
      0x16b, 0x5,    0x4,    0x3,    0x2,    0x16a,  0x168,  0x3,    0x2,
      0x2,   0x2,    0x16a,  0x16b,  0x3,    0x2,    0x2,    0x2,    0x16b,
      0x16c, 0x3,    0x2,    0x2,    0x2,    0x16c,  0x16d,  0x7,    0x12,
      0x2,   0x2,    0x16d,  0x16e,  0x5,    0xe,    0x8,    0x2,    0x16e,
      0x31,  0x3,    0x2,    0x2,    0x2,    0x16f,  0x170,  0x7,    0x2f,
      0x2,   0x2,    0x170,  0x171,  0x7,    0xe,    0x2,    0x2,    0x171,
      0x172, 0x5,    0x30,   0x19,   0x2,    0x172,  0x173,  0x7,    0x1c,
      0x2,   0x2,    0x173,  0x174,  0x5,    0xe,    0x8,    0x2,    0x174,
      0x175, 0x7,    0x1c,   0x2,    0x2,    0x175,  0x176,  0x5,    0x44,
      0x23,  0x2,    0x176,  0x177,  0x7,    0x10,   0x2,    0x2,    0x177,
      0x178, 0x5,    0x52,   0x2a,   0x2,    0x178,  0x33,   0x3,    0x2,
      0x2,   0x2,    0x179,  0x17b,  0x7,    0x19,   0x2,    0x2,    0x17a,
      0x17c, 0x5,    0xe,    0x8,    0x2,    0x17b,  0x17a,  0x3,    0x2,
      0x2,   0x2,    0x17b,  0x17c,  0x3,    0x2,    0x2,    0x2,    0x17c,
      0x17d, 0x3,    0x2,    0x2,    0x2,    0x17d,  0x17f,  0x7,    0x11,
      0x2,   0x2,    0x17e,  0x180,  0x5,    0xe,    0x8,    0x2,    0x17f,
      0x17e, 0x3,    0x2,    0x2,    0x2,    0x17f,  0x180,  0x3,    0x2,
      0x2,   0x2,    0x180,  0x181,  0x3,    0x2,    0x2,    0x2,    0x181,
      0x182, 0x7,    0x1a,   0x2,    0x2,    0x182,  0x35,   0x3,    0x2,
      0x2,   0x2,    0x183,  0x185,  0x5,    0x34,   0x1b,   0x2,    0x184,
      0x183, 0x3,    0x2,    0x2,    0x2,    0x184,  0x185,  0x3,    0x2,
      0x2,   0x2,    0x185,  0x37,   0x3,    0x2,    0x2,    0x2,    0x186,
      0x187, 0x7,    0x2f,   0x2,    0x2,    0x187,  0x188,  0x7,    0xe,
      0x2,   0x2,    0x188,  0x189,  0x7,    0x4a,   0x2,    0x2,    0x189,
      0x18a, 0x7,    0x11,   0x2,    0x2,    0x18a,  0x18b,  0x5,    0x4,
      0x3,   0x2,    0x18b,  0x18c,  0x7,    0x1d,   0x2,    0x2,    0x18c,
      0x18d, 0x5,    0xe,    0x8,    0x2,    0x18d,  0x18e,  0x5,    0x36,
      0x1c,  0x2,    0x18e,  0x18f,  0x7,    0x10,   0x2,    0x2,    0x18f,
      0x190, 0x5,    0x52,   0x2a,   0x2,    0x190,  0x39,   0x3,    0x2,
      0x2,   0x2,    0x191,  0x192,  0x5,    0xe,    0x8,    0x2,    0x192,
      0x3b,  0x3,    0x2,    0x2,    0x2,    0x193,  0x195,  0x7,    0xe,
      0x2,   0x2,    0x194,  0x196,  0x5,    0x3a,   0x1e,   0x2,    0x195,
      0x194, 0x3,    0x2,    0x2,    0x2,    0x195,  0x196,  0x3,    0x2,
      0x2,   0x2,    0x196,  0x19b,  0x3,    0x2,    0x2,    0x2,    0x197,
      0x198, 0x7,    0xf,    0x2,    0x2,    0x198,  0x19a,  0x5,    0x3a,
      0x1e,  0x2,    0x199,  0x197,  0x3,    0x2,    0x2,    0x2,    0x19a,
      0x19d, 0x3,    0x2,    0x2,    0x2,    0x19b,  0x199,  0x3,    0x2,
      0x2,   0x2,    0x19b,  0x19c,  0x3,    0x2,    0x2,    0x2,    0x19c,
      0x19e, 0x3,    0x2,    0x2,    0x2,    0x19d,  0x19b,  0x3,    0x2,
      0x2,   0x2,    0x19e,  0x19f,  0x7,    0x10,   0x2,    0x2,    0x19f,
      0x3d,  0x3,    0x2,    0x2,    0x2,    0x1a0,  0x1a1,  0x9,    0x6,
      0x2,   0x2,    0x1a1,  0x1a2,  0x5,    0x3c,   0x1f,   0x2,    0x1a2,
      0x3f,  0x3,    0x2,    0x2,    0x2,    0x1a3,  0x1a4,  0x7,    0x4a,
      0x2,   0x2,    0x1a4,  0x1a5,  0x7,    0x11,   0x2,    0x2,    0x1a5,
      0x1a8, 0x5,    0x4,    0x3,    0x2,    0x1a6,  0x1a7,  0x7,    0x12,
      0x2,   0x2,    0x1a7,  0x1a9,  0x5,    0xe,    0x8,    0x2,    0x1a8,
      0x1a6, 0x3,    0x2,    0x2,    0x2,    0x1a8,  0x1a9,  0x3,    0x2,
      0x2,   0x2,    0x1a9,  0x41,   0x3,    0x2,    0x2,    0x2,    0x1aa,
      0x1ab, 0x5,    0x3e,   0x20,   0x2,    0x1ab,  0x43,   0x3,    0x2,
      0x2,   0x2,    0x1ac,  0x1ad,  0x7,    0x4a,   0x2,    0x2,    0x1ad,
      0x1ae, 0x7,    0x12,   0x2,    0x2,    0x1ae,  0x1af,  0x5,    0xe,
      0x8,   0x2,    0x1af,  0x45,   0x3,    0x2,    0x2,    0x2,    0x1b0,
      0x1b1, 0x7,    0x2d,   0x2,    0x2,    0x1b1,  0x1b2,  0x7,    0xe,
      0x2,   0x2,    0x1b2,  0x1b3,  0x5,    0xe,    0x8,    0x2,    0x1b3,
      0x1b4, 0x7,    0x10,   0x2,    0x2,    0x1b4,  0x1b7,  0x5,    0x52,
      0x2a,  0x2,    0x1b5,  0x1b6,  0x7,    0x1e,   0x2,    0x2,    0x1b6,
      0x1b8, 0x5,    0x52,   0x2a,   0x2,    0x1b7,  0x1b5,  0x3,    0x2,
      0x2,   0x2,    0x1b7,  0x1b8,  0x3,    0x2,    0x2,    0x2,    0x1b8,
      0x47,  0x3,    0x2,    0x2,    0x2,    0x1b9,  0x1ba,  0x7,    0x30,
      0x2,   0x2,    0x1ba,  0x1bb,  0x7,    0xe,    0x2,    0x2,    0x1bb,
      0x1bc, 0x5,    0xe,    0x8,    0x2,    0x1bc,  0x1bd,  0x7,    0x10,
      0x2,   0x2,    0x1bd,  0x1be,  0x5,    0x52,   0x2a,   0x2,    0x1be,
      0x49,  0x3,    0x2,    0x2,    0x2,    0x1bf,  0x1c0,  0x7,    0x31,
      0x2,   0x2,    0x1c0,  0x1c1,  0x5,    0xe,    0x8,    0x2,    0x1c1,
      0x4b,  0x3,    0x2,    0x2,    0x2,    0x1c2,  0x1c3,  0x5,    0x40,
      0x21,  0x2,    0x1c3,  0x1c4,  0x7,    0x1c,   0x2,    0x2,    0x1c4,
      0x1d3, 0x3,    0x2,    0x2,    0x2,    0x1c5,  0x1c6,  0x5,    0x42,
      0x22,  0x2,    0x1c6,  0x1c7,  0x7,    0x1c,   0x2,    0x2,    0x1c7,
      0x1d3, 0x3,    0x2,    0x2,    0x2,    0x1c8,  0x1c9,  0x5,    0x44,
      0x23,  0x2,    0x1c9,  0x1ca,  0x7,    0x1c,   0x2,    0x2,    0x1ca,
      0x1d3, 0x3,    0x2,    0x2,    0x2,    0x1cb,  0x1cc,  0x5,    0x4a,
      0x26,  0x2,    0x1cc,  0x1cd,  0x7,    0x1c,   0x2,    0x2,    0x1cd,
      0x1d3, 0x3,    0x2,    0x2,    0x2,    0x1ce,  0x1d3,  0x5,    0x46,
      0x24,  0x2,    0x1cf,  0x1d3,  0x5,    0x48,   0x25,   0x2,    0x1d0,
      0x1d3, 0x5,    0x38,   0x1d,   0x2,    0x1d1,  0x1d3,  0x5,    0x32,
      0x1a,  0x2,    0x1d2,  0x1c2,  0x3,    0x2,    0x2,    0x2,    0x1d2,
      0x1c5, 0x3,    0x2,    0x2,    0x2,    0x1d2,  0x1c8,  0x3,    0x2,
      0x2,   0x2,    0x1d2,  0x1cb,  0x3,    0x2,    0x2,    0x2,    0x1d2,
      0x1ce, 0x3,    0x2,    0x2,    0x2,    0x1d2,  0x1cf,  0x3,    0x2,
      0x2,   0x2,    0x1d2,  0x1d0,  0x3,    0x2,    0x2,    0x2,    0x1d2,
      0x1d1, 0x3,    0x2,    0x2,    0x2,    0x1d3,  0x4d,   0x3,    0x2,
      0x2,   0x2,    0x1d4,  0x1d6,  0x5,    0x4c,   0x27,   0x2,    0x1d5,
      0x1d4, 0x3,    0x2,    0x2,    0x2,    0x1d6,  0x1d9,  0x3,    0x2,
      0x2,   0x2,    0x1d7,  0x1d5,  0x3,    0x2,    0x2,    0x2,    0x1d7,
      0x1d8, 0x3,    0x2,    0x2,    0x2,    0x1d8,  0x4f,   0x3,    0x2,
      0x2,   0x2,    0x1d9,  0x1d7,  0x3,    0x2,    0x2,    0x2,    0x1da,
      0x1dc, 0x7,    0x2c,   0x2,    0x2,    0x1db,  0x1da,  0x3,    0x2,
      0x2,   0x2,    0x1db,  0x1dc,  0x3,    0x2,    0x2,    0x2,    0x1dc,
      0x1dd, 0x3,    0x2,    0x2,    0x2,    0x1dd,  0x1de,  0x7,    0x44,
      0x2,   0x2,    0x1de,  0x1df,  0x5,    0x4e,   0x28,   0x2,    0x1df,
      0x1e0, 0x7,    0x1f,   0x2,    0x2,    0x1e0,  0x51,   0x3,    0x2,
      0x2,   0x2,    0x1e1,  0x1e4,  0x5,    0x4c,   0x27,   0x2,    0x1e2,
      0x1e4, 0x5,    0x50,   0x29,   0x2,    0x1e3,  0x1e1,  0x3,    0x2,
      0x2,   0x2,    0x1e3,  0x1e2,  0x3,    0x2,    0x2,    0x2,    0x1e4,
      0x53,  0x3,    0x2,    0x2,    0x2,    0x1e5,  0x1e6,  0x5,    0x50,
      0x29,  0x2,    0x1e6,  0x55,   0x3,    0x2,    0x2,    0x2,    0x1e7,
      0x1e8, 0x7,    0x20,   0x2,    0x2,    0x1e8,  0x1e9,  0x7,    0x49,
      0x2,   0x2,    0x1e9,  0x57,   0x3,    0x2,    0x2,    0x2,    0x1ea,
      0x1eb, 0x7,    0x21,   0x2,    0x2,    0x1eb,  0x1ec,  0x7,    0x4a,
      0x2,   0x2,    0x1ec,  0x59,   0x3,    0x2,    0x2,    0x2,    0x1ed,
      0x1ee, 0x7,    0x22,   0x2,    0x2,    0x1ee,  0x1f0,  0x7,    0x4a,
      0x2,   0x2,    0x1ef,  0x1f1,  0x5,    0x58,   0x2d,   0x2,    0x1f0,
      0x1ef, 0x3,    0x2,    0x2,    0x2,    0x1f0,  0x1f1,  0x3,    0x2,
      0x2,   0x2,    0x1f1,  0x1f3,  0x3,    0x2,    0x2,    0x2,    0x1f2,
      0x1f4, 0x5,    0x56,   0x2c,   0x2,    0x1f3,  0x1f2,  0x3,    0x2,
      0x2,   0x2,    0x1f3,  0x1f4,  0x3,    0x2,    0x2,    0x2,    0x1f4,
      0x1f5, 0x3,    0x2,    0x2,    0x2,    0x1f5,  0x1f6,  0x7,    0x1c,
      0x2,   0x2,    0x1f6,  0x5b,   0x3,    0x2,    0x2,    0x2,    0x1f7,
      0x1f9, 0x7,    0x23,   0x2,    0x2,    0x1f8,  0x1fa,  0x7,    0x2a,
      0x2,   0x2,    0x1f9,  0x1f8,  0x3,    0x2,    0x2,    0x2,    0x1f9,
      0x1fa, 0x3,    0x2,    0x2,    0x2,    0x1fa,  0x1fb,  0x3,    0x2,
      0x2,   0x2,    0x1fb,  0x1fc,  0x7,    0x27,   0x2,    0x2,    0x1fc,
      0x1fd, 0x7,    0x4a,   0x2,    0x2,    0x1fd,  0x1fe,  0x5,    0x6,
      0x4,   0x2,    0x1fe,  0x1ff,  0x5,    0x8,    0x5,    0x2,    0x1ff,
      0x200, 0x7,    0x1c,   0x2,    0x2,    0x200,  0x5d,   0x3,    0x2,
      0x2,   0x2,    0x201,  0x207,  0x7,    0x23,   0x2,    0x2,    0x202,
      0x204, 0x7,    0x2b,   0x2,    0x2,    0x203,  0x202,  0x3,    0x2,
      0x2,   0x2,    0x203,  0x204,  0x3,    0x2,    0x2,    0x2,    0x204,
      0x205, 0x3,    0x2,    0x2,    0x2,    0x205,  0x206,  0x7,    0x24,
      0x2,   0x2,    0x206,  0x208,  0x7,    0x49,   0x2,    0x2,    0x207,
      0x203, 0x3,    0x2,    0x2,    0x2,    0x207,  0x208,  0x3,    0x2,
      0x2,   0x2,    0x208,  0x209,  0x3,    0x2,    0x2,    0x2,    0x209,
      0x20a, 0x7,    0x26,   0x2,    0x2,    0x20a,  0x20b,  0x7,    0x4a,
      0x2,   0x2,    0x20b,  0x20c,  0x5,    0x6,    0x4,    0x2,    0x20c,
      0x20d, 0x5,    0x8,    0x5,    0x2,    0x20d,  0x20e,  0x7,    0x1c,
      0x2,   0x2,    0x20e,  0x5f,   0x3,    0x2,    0x2,    0x2,    0x20f,
      0x210, 0x7,    0x23,   0x2,    0x2,    0x210,  0x211,  0x7,    0x28,
      0x2,   0x2,    0x211,  0x212,  0x7,    0x4a,   0x2,    0x2,    0x212,
      0x213, 0x5,    0x6,    0x4,    0x2,    0x213,  0x214,  0x5,    0x8,
      0x5,   0x2,    0x214,  0x215,  0x7,    0x1c,   0x2,    0x2,    0x215,
      0x61,  0x3,    0x2,    0x2,    0x2,    0x216,  0x218,  0x7,    0x2a,
      0x2,   0x2,    0x217,  0x216,  0x3,    0x2,    0x2,    0x2,    0x217,
      0x218, 0x3,    0x2,    0x2,    0x2,    0x218,  0x219,  0x3,    0x2,
      0x2,   0x2,    0x219,  0x21a,  0x7,    0x27,   0x2,    0x2,    0x21a,
      0x21b, 0x7,    0x4a,   0x2,    0x2,    0x21b,  0x21c,  0x5,    0xc,
      0x7,   0x2,    0x21c,  0x21d,  0x5,    0x8,    0x5,    0x2,    0x21d,
      0x21e, 0x5,    0x54,   0x2b,   0x2,    0x21e,  0x63,   0x3,    0x2,
      0x2,   0x2,    0x21f,  0x220,  0x7,    0x26,   0x2,    0x2,    0x220,
      0x221, 0x7,    0x4a,   0x2,    0x2,    0x221,  0x222,  0x5,    0xc,
      0x7,   0x2,    0x222,  0x223,  0x5,    0x8,    0x5,    0x2,    0x223,
      0x224, 0x5,    0x54,   0x2b,   0x2,    0x224,  0x65,   0x3,    0x2,
      0x2,   0x2,    0x225,  0x226,  0x7,    0x25,   0x2,    0x2,    0x226,
      0x227, 0x7,    0x4a,   0x2,    0x2,    0x227,  0x228,  0x7,    0x11,
      0x2,   0x2,    0x228,  0x229,  0x5,    0x4,    0x3,    0x2,    0x229,
      0x22a, 0x7,    0x12,   0x2,    0x2,    0x22a,  0x22b,  0x7,    0x49,
      0x2,   0x2,    0x22b,  0x22c,  0x7,    0x1c,   0x2,    0x2,    0x22c,
      0x67,  0x3,    0x2,    0x2,    0x2,    0x22d,  0x235,  0x5,    0x5a,
      0x2e,  0x2,    0x22e,  0x235,  0x5,    0x62,   0x32,   0x2,    0x22f,
      0x235, 0x5,    0x64,   0x33,   0x2,    0x230,  0x235,  0x5,    0x5e,
      0x30,  0x2,    0x231,  0x235,  0x5,    0x5c,   0x2f,   0x2,    0x232,
      0x235, 0x5,    0x60,   0x31,   0x2,    0x233,  0x235,  0x5,    0x66,
      0x34,  0x2,    0x234,  0x22d,  0x3,    0x2,    0x2,    0x2,    0x234,
      0x22e, 0x3,    0x2,    0x2,    0x2,    0x234,  0x22f,  0x3,    0x2,
      0x2,   0x2,    0x234,  0x230,  0x3,    0x2,    0x2,    0x2,    0x234,
      0x231, 0x3,    0x2,    0x2,    0x2,    0x234,  0x232,  0x3,    0x2,
      0x2,   0x2,    0x234,  0x233,  0x3,    0x2,    0x2,    0x2,    0x235,
      0x69,  0x3,    0x2,    0x2,    0x2,    0x236,  0x237,  0x7,    0x29,
      0x2,   0x2,    0x237,  0x238,  0x7,    0x4a,   0x2,    0x2,    0x238,
      0x23c, 0x7,    0x44,   0x2,    0x2,    0x239,  0x23b,  0x5,    0x68,
      0x35,  0x2,    0x23a,  0x239,  0x3,    0x2,    0x2,    0x2,    0x23b,
      0x23e, 0x3,    0x2,    0x2,    0x2,    0x23c,  0x23a,  0x3,    0x2,
      0x2,   0x2,    0x23c,  0x23d,  0x3,    0x2,    0x2,    0x2,    0x23d,
      0x23f, 0x3,    0x2,    0x2,    0x2,    0x23e,  0x23c,  0x3,    0x2,
      0x2,   0x2,    0x23f,  0x240,  0x7,    0x1f,   0x2,    0x2,    0x240,
      0x6b,  0x3,    0x2,    0x2,    0x2,    0x241,  0x244,  0x5,    0x6a,
      0x36,  0x2,    0x242,  0x244,  0x5,    0x68,   0x35,   0x2,    0x243,
      0x241, 0x3,    0x2,    0x2,    0x2,    0x243,  0x242,  0x3,    0x2,
      0x2,   0x2,    0x244,  0x247,  0x3,    0x2,    0x2,    0x2,    0x245,
      0x243, 0x3,    0x2,    0x2,    0x2,    0x245,  0x246,  0x3,    0x2,
      0x2,   0x2,    0x246,  0x6d,   0x3,    0x2,    0x2,    0x2,    0x247,
      0x245, 0x3,    0x2,    0x2,    0x2,    0x32,   0x74,   0x7a,   0x84,
      0x88,  0x8d,   0x91,   0x97,   0xa1,   0xad,   0xb6,   0xc0,   0xcb,
      0xd6,  0xe1,   0xec,   0xf7,   0x102,  0x111,  0x113,  0x11e,  0x12d,
      0x12f, 0x13f,  0x14b,  0x153,  0x165,  0x16a,  0x17b,  0x17f,  0x184,
      0x195, 0x19b,  0x1a8,  0x1b7,  0x1d2,  0x1d7,  0x1db,  0x1e3,  0x1f0,
      0x1f3, 0x1f9,  0x203,  0x207,  0x217,  0x234,  0x23c,  0x243,  0x245,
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
