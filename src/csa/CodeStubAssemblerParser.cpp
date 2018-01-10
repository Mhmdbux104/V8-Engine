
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
    setState(102);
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

tree::TerminalNode* CodeStubAssemblerParser::TypeContext::TAGGED_TYPE() {
  return getToken(CodeStubAssemblerParser::TAGGED_TYPE, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::TypeContext::OBJECT_TYPE() {
  return getToken(CodeStubAssemblerParser::OBJECT_TYPE, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::TypeContext::ARRAY_TYPE() {
  return getToken(CodeStubAssemblerParser::ARRAY_TYPE, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::TypeContext::ARGUMENTS_TYPE() {
  return getToken(CodeStubAssemblerParser::ARGUMENTS_TYPE, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::TypeContext::CONTEXT_TYPE() {
  return getToken(CodeStubAssemblerParser::CONTEXT_TYPE, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::TypeContext::BOOLEAN_TYPE() {
  return getToken(CodeStubAssemblerParser::BOOLEAN_TYPE, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::TypeContext::BIT_TYPE() {
  return getToken(CodeStubAssemblerParser::BIT_TYPE, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::TypeContext::BRANCH_TYPE() {
  return getToken(CodeStubAssemblerParser::BRANCH_TYPE, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::TypeContext::CONST_INT31_TYPE() {
  return getToken(CodeStubAssemblerParser::CONST_INT31_TYPE, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::TypeContext::CONST_SMI_TYPE() {
  return getToken(CodeStubAssemblerParser::CONST_SMI_TYPE, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::TypeContext::CONST_INT32_TYPE() {
  return getToken(CodeStubAssemblerParser::CONST_INT32_TYPE, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::TypeContext::CONST_FLOAT64_TYPE() {
  return getToken(CodeStubAssemblerParser::CONST_FLOAT64_TYPE, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::TypeContext::CONST_NUMBER_TYPE() {
  return getToken(CodeStubAssemblerParser::CONST_NUMBER_TYPE, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::TypeContext::NUMBER_TYPE() {
  return getToken(CodeStubAssemblerParser::NUMBER_TYPE, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::TypeContext::JSSTRING_TYPE() {
  return getToken(CodeStubAssemblerParser::JSSTRING_TYPE, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::TypeContext::SMI_TYPE() {
  return getToken(CodeStubAssemblerParser::SMI_TYPE, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::TypeContext::INT32_TYPE() {
  return getToken(CodeStubAssemblerParser::INT32_TYPE, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::TypeContext::INTPTR_TYPE() {
  return getToken(CodeStubAssemblerParser::INTPTR_TYPE, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::TypeContext::ODDBALL_TYPE() {
  return getToken(CodeStubAssemblerParser::ODDBALL_TYPE, 0);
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
    setState(104);
    _la = _input->LA(1);
    if (!(((((_la - 80) & ~0x3fULL) == 0) &&
           ((1ULL << (_la - 80)) &
            ((1ULL << (CodeStubAssemblerParser::VERBATIM_TYPE - 80)) |
             (1ULL << (CodeStubAssemblerParser::TAGGED_TYPE - 80)) |
             (1ULL << (CodeStubAssemblerParser::CONTEXT_TYPE - 80)) |
             (1ULL << (CodeStubAssemblerParser::OBJECT_TYPE - 80)) |
             (1ULL << (CodeStubAssemblerParser::ARRAY_TYPE - 80)) |
             (1ULL << (CodeStubAssemblerParser::ARGUMENTS_TYPE - 80)) |
             (1ULL << (CodeStubAssemblerParser::JSSTRING_TYPE - 80)) |
             (1ULL << (CodeStubAssemblerParser::BIT_TYPE - 80)) |
             (1ULL << (CodeStubAssemblerParser::BRANCH_TYPE - 80)) |
             (1ULL << (CodeStubAssemblerParser::BOOLEAN_TYPE - 80)) |
             (1ULL << (CodeStubAssemblerParser::ODDBALL_TYPE - 80)) |
             (1ULL << (CodeStubAssemblerParser::CONST_INT31_TYPE - 80)) |
             (1ULL << (CodeStubAssemblerParser::CONST_SMI_TYPE - 80)) |
             (1ULL << (CodeStubAssemblerParser::CONST_INT32_TYPE - 80)) |
             (1ULL << (CodeStubAssemblerParser::CONST_FLOAT64_TYPE - 80)) |
             (1ULL << (CodeStubAssemblerParser::CONST_NUMBER_TYPE - 80)) |
             (1ULL << (CodeStubAssemblerParser::SMI_TYPE - 80)) |
             (1ULL << (CodeStubAssemblerParser::INT32_TYPE - 80)) |
             (1ULL << (CodeStubAssemblerParser::INTPTR_TYPE - 80)) |
             (1ULL << (CodeStubAssemblerParser::NUMBER_TYPE - 80)))) != 0))) {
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
    setState(124);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
        _input, 2, _ctx)) {
      case 1: {
        enterOuterAlt(_localctx, 1);
        setState(106);
        match(CodeStubAssemblerParser::T__11);
        setState(108);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if (((((_la - 80) & ~0x3fULL) == 0) &&
             ((1ULL << (_la - 80)) &
              ((1ULL << (CodeStubAssemblerParser::VERBATIM_TYPE - 80)) |
               (1ULL << (CodeStubAssemblerParser::TAGGED_TYPE - 80)) |
               (1ULL << (CodeStubAssemblerParser::CONTEXT_TYPE - 80)) |
               (1ULL << (CodeStubAssemblerParser::OBJECT_TYPE - 80)) |
               (1ULL << (CodeStubAssemblerParser::ARRAY_TYPE - 80)) |
               (1ULL << (CodeStubAssemblerParser::ARGUMENTS_TYPE - 80)) |
               (1ULL << (CodeStubAssemblerParser::JSSTRING_TYPE - 80)) |
               (1ULL << (CodeStubAssemblerParser::BIT_TYPE - 80)) |
               (1ULL << (CodeStubAssemblerParser::BRANCH_TYPE - 80)) |
               (1ULL << (CodeStubAssemblerParser::BOOLEAN_TYPE - 80)) |
               (1ULL << (CodeStubAssemblerParser::ODDBALL_TYPE - 80)) |
               (1ULL << (CodeStubAssemblerParser::CONST_INT31_TYPE - 80)) |
               (1ULL << (CodeStubAssemblerParser::CONST_SMI_TYPE - 80)) |
               (1ULL << (CodeStubAssemblerParser::CONST_INT32_TYPE - 80)) |
               (1ULL << (CodeStubAssemblerParser::CONST_FLOAT64_TYPE - 80)) |
               (1ULL << (CodeStubAssemblerParser::CONST_NUMBER_TYPE - 80)) |
               (1ULL << (CodeStubAssemblerParser::SMI_TYPE - 80)) |
               (1ULL << (CodeStubAssemblerParser::INT32_TYPE - 80)) |
               (1ULL << (CodeStubAssemblerParser::INTPTR_TYPE - 80)) |
               (1ULL << (CodeStubAssemblerParser::NUMBER_TYPE - 80)))) != 0)) {
          setState(107);
          type();
        }
        setState(114);
        _errHandler->sync(this);
        _la = _input->LA(1);
        while (_la == CodeStubAssemblerParser::T__12) {
          setState(110);
          match(CodeStubAssemblerParser::T__12);
          setState(111);
          type();
          setState(116);
          _errHandler->sync(this);
          _la = _input->LA(1);
        }
        setState(117);
        match(CodeStubAssemblerParser::T__13);
        break;
      }

      case 2: {
        enterOuterAlt(_localctx, 2);
        setState(118);
        match(CodeStubAssemblerParser::T__11);
        setState(119);
        type();
        setState(120);
        match(CodeStubAssemblerParser::T__12);
        setState(121);
        match(CodeStubAssemblerParser::VARARGS);
        setState(122);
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
    setState(128);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CodeStubAssemblerParser::T__14) {
      setState(126);
      match(CodeStubAssemblerParser::T__14);
      setState(127);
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
    setState(130);
    match(CodeStubAssemblerParser::IDENTIFIER);
    setState(133);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CodeStubAssemblerParser::T__14) {
      setState(131);
      match(CodeStubAssemblerParser::T__14);
      setState(132);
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
    setState(153);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
        _input, 7, _ctx)) {
      case 1: {
        enterOuterAlt(_localctx, 1);
        setState(135);
        match(CodeStubAssemblerParser::T__11);
        setState(137);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if (_la == CodeStubAssemblerParser::IDENTIFIER) {
          setState(136);
          parameter();
        }
        setState(143);
        _errHandler->sync(this);
        _la = _input->LA(1);
        while (_la == CodeStubAssemblerParser::T__12) {
          setState(139);
          match(CodeStubAssemblerParser::T__12);
          setState(140);
          parameter();
          setState(145);
          _errHandler->sync(this);
          _la = _input->LA(1);
        }
        setState(146);
        match(CodeStubAssemblerParser::T__13);
        break;
      }

      case 2: {
        enterOuterAlt(_localctx, 2);
        setState(147);
        match(CodeStubAssemblerParser::T__11);
        setState(148);
        parameter();
        setState(149);
        match(CodeStubAssemblerParser::T__12);
        setState(150);
        match(CodeStubAssemblerParser::VARARGS);
        setState(151);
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
    setState(155);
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
    setState(165);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
        _input, 8, _ctx)) {
      case 1: {
        enterOuterAlt(_localctx, 1);
        setState(157);
        conditionalExpression();
        break;
      }

      case 2: {
        enterOuterAlt(_localctx, 2);
        setState(158);
        match(CodeStubAssemblerParser::IDENTIFIER);
        setState(159);
        match(CodeStubAssemblerParser::T__15);
        setState(160);
        assignmentExpression();
        break;
      }

      case 3: {
        enterOuterAlt(_localctx, 3);
        setState(161);
        match(CodeStubAssemblerParser::IDENTIFIER);
        setState(162);
        assignmentOperator();
        setState(163);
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
    setState(174);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
        _input, 9, _ctx)) {
      case 1: {
        enterOuterAlt(_localctx, 1);
        setState(167);
        logicalORExpression(0);
        break;
      }

      case 2: {
        enterOuterAlt(_localctx, 2);
        setState(168);
        logicalORExpression(0);
        setState(169);
        match(CodeStubAssemblerParser::T__16);
        setState(170);
        assignmentExpression();
        setState(171);
        match(CodeStubAssemblerParser::T__14);
        setState(172);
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
    setState(177);
    logicalANDExpression(0);
    _ctx->stop = _input->LT(-1);
    setState(184);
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
        setState(179);

        if (!(precpred(_ctx, 1)))
          throw FailedPredicateException(this, "precpred(_ctx, 1)");
        setState(180);
        match(CodeStubAssemblerParser::T__17);
        setState(181);
        logicalANDExpression(0);
      }
      setState(186);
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
    setState(188);
    bitwiseORExpression(0);
    _ctx->stop = _input->LT(-1);
    setState(195);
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
        setState(190);

        if (!(precpred(_ctx, 1)))
          throw FailedPredicateException(this, "precpred(_ctx, 1)");
        setState(191);
        match(CodeStubAssemblerParser::T__18);
        setState(192);
        bitwiseORExpression(0);
      }
      setState(197);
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
    setState(199);
    bitwiseXORExpression(0);
    _ctx->stop = _input->LT(-1);
    setState(206);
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
        setState(201);

        if (!(precpred(_ctx, 1)))
          throw FailedPredicateException(this, "precpred(_ctx, 1)");
        setState(202);
        match(CodeStubAssemblerParser::T__19);
        setState(203);
        bitwiseXORExpression(0);
      }
      setState(208);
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
    setState(210);
    bitwiseANDExpression(0);
    _ctx->stop = _input->LT(-1);
    setState(217);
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
        setState(212);

        if (!(precpred(_ctx, 1)))
          throw FailedPredicateException(this, "precpred(_ctx, 1)");
        setState(213);
        match(CodeStubAssemblerParser::T__20);
        setState(214);
        bitwiseANDExpression(0);
      }
      setState(219);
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
    setState(221);
    equalityExpression(0);
    _ctx->stop = _input->LT(-1);
    setState(228);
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
        setState(223);

        if (!(precpred(_ctx, 1)))
          throw FailedPredicateException(this, "precpred(_ctx, 1)");
        setState(224);
        match(CodeStubAssemblerParser::T__21);
        setState(225);
        equalityExpression(0);
      }
      setState(230);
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
    setState(232);
    relationalExpression(0);
    _ctx->stop = _input->LT(-1);
    setState(239);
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
        setState(234);

        if (!(precpred(_ctx, 1)))
          throw FailedPredicateException(this, "precpred(_ctx, 1)");
        setState(235);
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
        setState(236);
        relationalExpression(0);
      }
      setState(241);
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
    setState(243);
    shiftExpression(0);
    _ctx->stop = _input->LT(-1);
    setState(250);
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
        setState(245);

        if (!(precpred(_ctx, 1)))
          throw FailedPredicateException(this, "precpred(_ctx, 1)");
        setState(246);
        dynamic_cast<RelationalExpressionContext*>(_localctx)->op =
            _input->LT(1);
        _la = _input->LA(1);
        if (!(((((_la - 65) & ~0x3fULL) == 0) &&
               ((1ULL << (_la - 65)) &
                ((1ULL << (CodeStubAssemblerParser::LESS_THAN - 65)) |
                 (1ULL << (CodeStubAssemblerParser::LESS_THAN_EQUAL - 65)) |
                 (1ULL << (CodeStubAssemblerParser::GREATER_THAN - 65)) |
                 (1ULL << (CodeStubAssemblerParser::GREATER_THAN_EQUAL -
                           65)))) != 0))) {
          dynamic_cast<RelationalExpressionContext*>(_localctx)->op =
              _errHandler->recoverInline(this);
        } else {
          _errHandler->reportMatch(this);
          consume();
        }
        setState(247);
        shiftExpression(0);
      }
      setState(252);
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
    setState(254);
    additiveExpression(0);
    _ctx->stop = _input->LT(-1);
    setState(267);
    _errHandler->sync(this);
    alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 18,
                                                                     _ctx);
    while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER) {
      if (alt == 1) {
        if (!_parseListeners.empty()) triggerExitRuleEvent();
        previousContext = _localctx;
        setState(265);
        _errHandler->sync(this);
        switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
            _input, 17, _ctx)) {
          case 1: {
            _localctx = _tracker.createInstance<ShiftExpressionContext>(
                parentContext, parentState);
            pushNewRecursionContext(_localctx, startState, RuleShiftExpression);
            setState(256);

            if (!(precpred(_ctx, 3)))
              throw FailedPredicateException(this, "precpred(_ctx, 3)");
            setState(257);
            match(CodeStubAssemblerParser::SHIFT_RIGHT);
            setState(258);
            additiveExpression(0);
            break;
          }

          case 2: {
            _localctx = _tracker.createInstance<ShiftExpressionContext>(
                parentContext, parentState);
            pushNewRecursionContext(_localctx, startState, RuleShiftExpression);
            setState(259);

            if (!(precpred(_ctx, 2)))
              throw FailedPredicateException(this, "precpred(_ctx, 2)");
            setState(260);
            match(CodeStubAssemblerParser::SHIFT_LEFT);
            setState(261);
            additiveExpression(0);
            break;
          }

          case 3: {
            _localctx = _tracker.createInstance<ShiftExpressionContext>(
                parentContext, parentState);
            pushNewRecursionContext(_localctx, startState, RuleShiftExpression);
            setState(262);

            if (!(precpred(_ctx, 1)))
              throw FailedPredicateException(this, "precpred(_ctx, 1)");
            setState(263);
            match(CodeStubAssemblerParser::SHIFT_RIGHT_ARITHMETIC);
            setState(264);
            additiveExpression(0);
            break;
          }
        }
      }
      setState(269);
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
    setState(271);
    multiplicativeExpression(0);
    _ctx->stop = _input->LT(-1);
    setState(278);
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
        setState(273);

        if (!(precpred(_ctx, 1)))
          throw FailedPredicateException(this, "precpred(_ctx, 1)");
        setState(274);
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
        setState(275);
        multiplicativeExpression(0);
      }
      setState(280);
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
    setState(282);
    unaryExpression();
    _ctx->stop = _input->LT(-1);
    setState(295);
    _errHandler->sync(this);
    alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 21,
                                                                     _ctx);
    while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER) {
      if (alt == 1) {
        if (!_parseListeners.empty()) triggerExitRuleEvent();
        previousContext = _localctx;
        setState(293);
        _errHandler->sync(this);
        switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
            _input, 20, _ctx)) {
          case 1: {
            _localctx =
                _tracker.createInstance<MultiplicativeExpressionContext>(
                    parentContext, parentState);
            pushNewRecursionContext(_localctx, startState,
                                    RuleMultiplicativeExpression);
            setState(284);

            if (!(precpred(_ctx, 3)))
              throw FailedPredicateException(this, "precpred(_ctx, 3)");
            setState(285);
            match(CodeStubAssemblerParser::MULTIPLY);
            setState(286);
            unaryExpression();
            break;
          }

          case 2: {
            _localctx =
                _tracker.createInstance<MultiplicativeExpressionContext>(
                    parentContext, parentState);
            pushNewRecursionContext(_localctx, startState,
                                    RuleMultiplicativeExpression);
            setState(287);

            if (!(precpred(_ctx, 2)))
              throw FailedPredicateException(this, "precpred(_ctx, 2)");
            setState(288);
            match(CodeStubAssemblerParser::DIVIDE);
            setState(289);
            unaryExpression();
            break;
          }

          case 3: {
            _localctx =
                _tracker.createInstance<MultiplicativeExpressionContext>(
                    parentContext, parentState);
            pushNewRecursionContext(_localctx, startState,
                                    RuleMultiplicativeExpression);
            setState(290);

            if (!(precpred(_ctx, 1)))
              throw FailedPredicateException(this, "precpred(_ctx, 1)");
            setState(291);
            match(CodeStubAssemblerParser::MODULO);
            setState(292);
            unaryExpression();
            break;
          }
        }
      }
      setState(297);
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
    setState(311);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case CodeStubAssemblerParser::T__11:
      case CodeStubAssemblerParser::CAST_KEYWORD:
      case CodeStubAssemblerParser::ARGUMENTS:
      case CodeStubAssemblerParser::RECEIVER:
      case CodeStubAssemblerParser::TRUE_CONSTANT:
      case CodeStubAssemblerParser::FALSE_CONSTANT:
      case CodeStubAssemblerParser::UNDEFINED_CONSTANT:
      case CodeStubAssemblerParser::NULL_CONSTANT:
      case CodeStubAssemblerParser::MAX:
      case CodeStubAssemblerParser::MIN:
      case CodeStubAssemblerParser::STRING_LITERAL:
      case CodeStubAssemblerParser::IDENTIFIER:
      case CodeStubAssemblerParser::DECIMAL_LITERAL: {
        enterOuterAlt(_localctx, 1);
        setState(298);
        arrayAccess(0);
        break;
      }

      case CodeStubAssemblerParser::INCREMENT: {
        enterOuterAlt(_localctx, 2);
        setState(299);
        match(CodeStubAssemblerParser::INCREMENT);
        setState(300);
        unaryExpression();
        break;
      }

      case CodeStubAssemblerParser::DECREMENT: {
        enterOuterAlt(_localctx, 3);
        setState(301);
        match(CodeStubAssemblerParser::DECREMENT);
        setState(302);
        unaryExpression();
        break;
      }

      case CodeStubAssemblerParser::PLUS: {
        enterOuterAlt(_localctx, 4);
        setState(303);
        match(CodeStubAssemblerParser::PLUS);
        setState(304);
        unaryExpression();
        break;
      }

      case CodeStubAssemblerParser::MINUS: {
        enterOuterAlt(_localctx, 5);
        setState(305);
        match(CodeStubAssemblerParser::MINUS);
        setState(306);
        unaryExpression();
        break;
      }

      case CodeStubAssemblerParser::BITWISE_NOT: {
        enterOuterAlt(_localctx, 6);
        setState(307);
        match(CodeStubAssemblerParser::BITWISE_NOT);
        setState(308);
        unaryExpression();
        break;
      }

      case CodeStubAssemblerParser::NOT: {
        enterOuterAlt(_localctx, 7);
        setState(309);
        match(CodeStubAssemblerParser::NOT);
        setState(310);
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
    setState(314);
    fieldAccess();
    _ctx->stop = _input->LT(-1);
    setState(323);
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
        setState(316);

        if (!(precpred(_ctx, 1)))
          throw FailedPredicateException(this, "precpred(_ctx, 1)");
        setState(317);
        match(CodeStubAssemblerParser::T__22);
        setState(318);
        fieldAccess();
        setState(319);
        match(CodeStubAssemblerParser::T__23);
      }
      setState(325);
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
    setState(331);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
        _input, 24, _ctx)) {
      case 1: {
        enterOuterAlt(_localctx, 1);
        setState(326);
        primaryExpression();
        break;
      }

      case 2: {
        enterOuterAlt(_localctx, 2);
        setState(327);
        primaryExpression();
        setState(328);
        match(CodeStubAssemblerParser::T__24);
        setState(329);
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
CodeStubAssemblerParser::PrimaryExpressionContext::RECEIVER() {
  return getToken(CodeStubAssemblerParser::RECEIVER, 0);
}

tree::TerminalNode*
CodeStubAssemblerParser::PrimaryExpressionContext::ARGUMENTS() {
  return getToken(CodeStubAssemblerParser::ARGUMENTS, 0);
}

tree::TerminalNode*
CodeStubAssemblerParser::PrimaryExpressionContext::TRUE_CONSTANT() {
  return getToken(CodeStubAssemblerParser::TRUE_CONSTANT, 0);
}

tree::TerminalNode*
CodeStubAssemblerParser::PrimaryExpressionContext::FALSE_CONSTANT() {
  return getToken(CodeStubAssemblerParser::FALSE_CONSTANT, 0);
}

tree::TerminalNode*
CodeStubAssemblerParser::PrimaryExpressionContext::UNDEFINED_CONSTANT() {
  return getToken(CodeStubAssemblerParser::UNDEFINED_CONSTANT, 0);
}

tree::TerminalNode*
CodeStubAssemblerParser::PrimaryExpressionContext::NULL_CONSTANT() {
  return getToken(CodeStubAssemblerParser::NULL_CONSTANT, 0);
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
        setState(333);
        helperCall();
        break;
      }

      case 2: {
        enterOuterAlt(_localctx, 2);
        setState(334);
        match(CodeStubAssemblerParser::IDENTIFIER);
        break;
      }

      case 3: {
        enterOuterAlt(_localctx, 3);
        setState(335);
        match(CodeStubAssemblerParser::RECEIVER);
        break;
      }

      case 4: {
        enterOuterAlt(_localctx, 4);
        setState(336);
        match(CodeStubAssemblerParser::ARGUMENTS);
        break;
      }

      case 5: {
        enterOuterAlt(_localctx, 5);
        setState(337);
        match(CodeStubAssemblerParser::TRUE_CONSTANT);
        break;
      }

      case 6: {
        enterOuterAlt(_localctx, 6);
        setState(338);
        match(CodeStubAssemblerParser::FALSE_CONSTANT);
        break;
      }

      case 7: {
        enterOuterAlt(_localctx, 7);
        setState(339);
        match(CodeStubAssemblerParser::UNDEFINED_CONSTANT);
        break;
      }

      case 8: {
        enterOuterAlt(_localctx, 8);
        setState(340);
        match(CodeStubAssemblerParser::NULL_CONSTANT);
        break;
      }

      case 9: {
        enterOuterAlt(_localctx, 9);
        setState(341);
        match(CodeStubAssemblerParser::DECIMAL_LITERAL);
        break;
      }

      case 10: {
        enterOuterAlt(_localctx, 10);
        setState(342);
        match(CodeStubAssemblerParser::STRING_LITERAL);
        break;
      }

      case 11: {
        enterOuterAlt(_localctx, 11);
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

      case 12: {
        enterOuterAlt(_localctx, 12);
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
  enterRule(_localctx, 48, CodeStubAssemblerParser::RuleArgument);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(365);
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
  enterRule(_localctx, 50, CodeStubAssemblerParser::RuleArgumentList);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(367);
    match(CodeStubAssemblerParser::T__11);
    setState(369);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if ((((_la & ~0x3fULL) == 0) &&
         ((1ULL << _la) &
          ((1ULL << CodeStubAssemblerParser::T__11) |
           (1ULL << CodeStubAssemblerParser::CAST_KEYWORD) |
           (1ULL << CodeStubAssemblerParser::ARGUMENTS) |
           (1ULL << CodeStubAssemblerParser::RECEIVER) |
           (1ULL << CodeStubAssemblerParser::TRUE_CONSTANT) |
           (1ULL << CodeStubAssemblerParser::FALSE_CONSTANT) |
           (1ULL << CodeStubAssemblerParser::UNDEFINED_CONSTANT) |
           (1ULL << CodeStubAssemblerParser::NULL_CONSTANT) |
           (1ULL << CodeStubAssemblerParser::PLUS) |
           (1ULL << CodeStubAssemblerParser::MINUS) |
           (1ULL << CodeStubAssemblerParser::MAX) |
           (1ULL << CodeStubAssemblerParser::MIN))) != 0) ||
        ((((_la - 75) & ~0x3fULL) == 0) &&
         ((1ULL << (_la - 75)) &
          ((1ULL << (CodeStubAssemblerParser::INCREMENT - 75)) |
           (1ULL << (CodeStubAssemblerParser::DECREMENT - 75)) |
           (1ULL << (CodeStubAssemblerParser::NOT - 75)) |
           (1ULL << (CodeStubAssemblerParser::BITWISE_NOT - 75)) |
           (1ULL << (CodeStubAssemblerParser::STRING_LITERAL - 75)) |
           (1ULL << (CodeStubAssemblerParser::IDENTIFIER - 75)) |
           (1ULL << (CodeStubAssemblerParser::DECIMAL_LITERAL - 75)))) != 0)) {
      setState(368);
      argument();
    }
    setState(375);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (_la == CodeStubAssemblerParser::T__12) {
      setState(371);
      match(CodeStubAssemblerParser::T__12);
      setState(372);
      argument();
      setState(377);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(378);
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
  enterRule(_localctx, 52, CodeStubAssemblerParser::RuleHelperCall);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(380);
    _la = _input->LA(1);
    if (!(((((_la - 61) & ~0x3fULL) == 0) &&
           ((1ULL << (_la - 61)) &
            ((1ULL << (CodeStubAssemblerParser::MAX - 61)) |
             (1ULL << (CodeStubAssemblerParser::MIN - 61)) |
             (1ULL << (CodeStubAssemblerParser::IDENTIFIER - 61)))) != 0))) {
      _errHandler->recoverInline(this);
    } else {
      _errHandler->reportMatch(this);
      consume();
    }
    setState(381);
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
  enterRule(_localctx, 54, CodeStubAssemblerParser::RuleVariableDeclaration);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(383);
    match(CodeStubAssemblerParser::IDENTIFIER);
    setState(384);
    match(CodeStubAssemblerParser::T__14);
    setState(385);
    type();
    setState(388);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CodeStubAssemblerParser::T__15) {
      setState(386);
      match(CodeStubAssemblerParser::T__15);
      setState(387);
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
  enterRule(_localctx, 56, CodeStubAssemblerParser::RuleHelperCallStatement);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(390);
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
  enterRule(_localctx, 58, CodeStubAssemblerParser::RuleAssignment);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(392);
    match(CodeStubAssemblerParser::IDENTIFIER);
    setState(393);
    match(CodeStubAssemblerParser::T__15);
    setState(394);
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
  enterRule(_localctx, 60, CodeStubAssemblerParser::RuleIfStatement);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(396);
    match(CodeStubAssemblerParser::IF);
    setState(397);
    match(CodeStubAssemblerParser::T__11);
    setState(398);
    expression();
    setState(399);
    match(CodeStubAssemblerParser::T__13);
    setState(400);
    statementBlock();
    setState(403);
    _errHandler->sync(this);

    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
        _input, 30, _ctx)) {
      case 1: {
        setState(401);
        match(CodeStubAssemblerParser::T__25);
        setState(402);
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
  enterRule(_localctx, 62, CodeStubAssemblerParser::RuleForLoop);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(405);
    match(CodeStubAssemblerParser::FOR);
    setState(406);
    match(CodeStubAssemblerParser::T__11);
    setState(407);
    forInitialization();
    setState(408);
    match(CodeStubAssemblerParser::T__26);
    setState(409);
    expression();
    setState(410);
    match(CodeStubAssemblerParser::T__26);
    setState(411);
    assignment();
    setState(412);
    match(CodeStubAssemblerParser::T__13);
    setState(413);
    statementBlock();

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
  enterRule(_localctx, 64, CodeStubAssemblerParser::RuleWhileLoop);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(415);
    match(CodeStubAssemblerParser::WHILE);
    setState(416);
    match(CodeStubAssemblerParser::T__11);
    setState(417);
    expression();
    setState(418);
    match(CodeStubAssemblerParser::T__13);
    setState(419);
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
  enterRule(_localctx, 66, CodeStubAssemblerParser::RuleReturnStatement);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(421);
    match(CodeStubAssemblerParser::RETURN);
    setState(422);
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
  enterRule(_localctx, 68, CodeStubAssemblerParser::RuleStatement);

  auto onExit = finally([=] { exitRule(); });
  try {
    setState(439);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
        _input, 31, _ctx)) {
      case 1: {
        enterOuterAlt(_localctx, 1);
        setState(424);
        variableDeclaration();
        setState(425);
        match(CodeStubAssemblerParser::T__26);
        break;
      }

      case 2: {
        enterOuterAlt(_localctx, 2);
        setState(427);
        helperCallStatement();
        setState(428);
        match(CodeStubAssemblerParser::T__26);
        break;
      }

      case 3: {
        enterOuterAlt(_localctx, 3);
        setState(430);
        assignment();
        setState(431);
        match(CodeStubAssemblerParser::T__26);
        break;
      }

      case 4: {
        enterOuterAlt(_localctx, 4);
        setState(433);
        returnStatement();
        setState(434);
        match(CodeStubAssemblerParser::T__26);
        break;
      }

      case 5: {
        enterOuterAlt(_localctx, 5);
        setState(436);
        ifStatement();
        break;
      }

      case 6: {
        enterOuterAlt(_localctx, 6);
        setState(437);
        whileLoop();
        break;
      }

      case 7: {
        enterOuterAlt(_localctx, 7);
        setState(438);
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
  enterRule(_localctx, 70, CodeStubAssemblerParser::RuleStatementList);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(444);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while ((((_la & ~0x3fULL) == 0) &&
            ((1ULL << _la) & ((1ULL << CodeStubAssemblerParser::FOR) |
                              (1ULL << CodeStubAssemblerParser::WHILE) |
                              (1ULL << CodeStubAssemblerParser::IF) |
                              (1ULL << CodeStubAssemblerParser::RETURN) |
                              (1ULL << CodeStubAssemblerParser::MAX) |
                              (1ULL << CodeStubAssemblerParser::MIN))) != 0) ||
           _la == CodeStubAssemblerParser::IDENTIFIER) {
      setState(441);
      statement();
      setState(446);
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
  enterRule(_localctx, 72, CodeStubAssemblerParser::RuleStatementScope);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(448);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CodeStubAssemblerParser::DEFERRED) {
      setState(447);
      match(CodeStubAssemblerParser::DEFERRED);
    }
    setState(450);
    match(CodeStubAssemblerParser::BLOCK_BEGIN);
    setState(451);
    statementList();
    setState(452);
    match(CodeStubAssemblerParser::T__27);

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
  enterRule(_localctx, 74, CodeStubAssemblerParser::RuleStatementBlock);

  auto onExit = finally([=] { exitRule(); });
  try {
    setState(456);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case CodeStubAssemblerParser::FOR:
      case CodeStubAssemblerParser::WHILE:
      case CodeStubAssemblerParser::IF:
      case CodeStubAssemblerParser::RETURN:
      case CodeStubAssemblerParser::MAX:
      case CodeStubAssemblerParser::MIN:
      case CodeStubAssemblerParser::IDENTIFIER: {
        enterOuterAlt(_localctx, 1);
        setState(454);
        statement();
        break;
      }

      case CodeStubAssemblerParser::DEFERRED:
      case CodeStubAssemblerParser::BLOCK_BEGIN: {
        enterOuterAlt(_localctx, 2);
        setState(455);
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
  enterRule(_localctx, 76, CodeStubAssemblerParser::RuleHelperBody);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(458);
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
  enterRule(_localctx, 78, CodeStubAssemblerParser::RuleGeneratesDeclaration);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(460);
    match(CodeStubAssemblerParser::T__28);
    setState(461);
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
CodeStubAssemblerParser::ExtendsDeclarationContext::STRING_LITERAL() {
  return getToken(CodeStubAssemblerParser::STRING_LITERAL, 0);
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
  enterRule(_localctx, 80, CodeStubAssemblerParser::RuleExtendsDeclaration);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(463);
    match(CodeStubAssemblerParser::T__29);
    setState(464);
    match(CodeStubAssemblerParser::STRING_LITERAL);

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
CodeStubAssemblerParser::TypeDeclarationContext::STRING_LITERAL() {
  return getToken(CodeStubAssemblerParser::STRING_LITERAL, 0);
}

tree::TerminalNode*
CodeStubAssemblerParser::TypeDeclarationContext::SINGLETON() {
  return getToken(CodeStubAssemblerParser::SINGLETON, 0);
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
  enterRule(_localctx, 82, CodeStubAssemblerParser::RuleTypeDeclaration);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(467);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CodeStubAssemblerParser::SINGLETON) {
      setState(466);
      match(CodeStubAssemblerParser::SINGLETON);
    }
    setState(469);
    match(CodeStubAssemblerParser::T__30);
    setState(470);
    match(CodeStubAssemblerParser::STRING_LITERAL);
    setState(472);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CodeStubAssemblerParser::T__29) {
      setState(471);
      extendsDeclaration();
    }
    setState(475);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CodeStubAssemblerParser::T__28) {
      setState(474);
      generatesDeclaration();
    }
    setState(477);
    match(CodeStubAssemblerParser::T__26);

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
  enterRule(_localctx, 84, CodeStubAssemblerParser::RuleExternalBuiltin);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(479);
    match(CodeStubAssemblerParser::T__31);
    setState(481);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CodeStubAssemblerParser::JAVASCRIPT) {
      setState(480);
      match(CodeStubAssemblerParser::JAVASCRIPT);
    }
    setState(483);
    match(CodeStubAssemblerParser::BUILTIN);
    setState(484);
    match(CodeStubAssemblerParser::IDENTIFIER);
    setState(485);
    typeList();
    setState(486);
    optionalType();
    setState(487);
    match(CodeStubAssemblerParser::T__26);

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

tree::TerminalNode* CodeStubAssemblerParser::ExternalMacroContext::TERMINUS() {
  return getToken(CodeStubAssemblerParser::TERMINUS, 0);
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
  enterRule(_localctx, 86, CodeStubAssemblerParser::RuleExternalMacro);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(489);
    match(CodeStubAssemblerParser::T__31);
    setState(500);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
        _input, 42, _ctx)) {
      case 1: {
        setState(495);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if (_la == CodeStubAssemblerParser::T__32

            || _la == CodeStubAssemblerParser::IMPLICIT) {
          setState(491);
          _errHandler->sync(this);

          _la = _input->LA(1);
          if (_la == CodeStubAssemblerParser::IMPLICIT) {
            setState(490);
            match(CodeStubAssemblerParser::IMPLICIT);
          }
          setState(493);
          match(CodeStubAssemblerParser::T__32);
          setState(494);
          match(CodeStubAssemblerParser::STRING_LITERAL);
        }
        break;
      }

      case 2: {
        setState(498);
        _errHandler->sync(this);

        _la = _input->LA(1);
        if (_la == CodeStubAssemblerParser::TERMINUS) {
          setState(497);
          match(CodeStubAssemblerParser::TERMINUS);
        }
        break;
      }
    }
    setState(502);
    match(CodeStubAssemblerParser::MACRO);
    setState(503);
    match(CodeStubAssemblerParser::IDENTIFIER);
    setState(504);
    typeList();
    setState(505);
    optionalType();
    setState(506);
    match(CodeStubAssemblerParser::T__26);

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
  enterRule(_localctx, 88, CodeStubAssemblerParser::RuleExternalRuntime);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(508);
    match(CodeStubAssemblerParser::T__31);
    setState(509);
    match(CodeStubAssemblerParser::RUNTIME);
    setState(510);
    match(CodeStubAssemblerParser::IDENTIFIER);
    setState(511);
    typeList();
    setState(512);
    optionalType();
    setState(513);
    match(CodeStubAssemblerParser::T__26);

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
  enterRule(_localctx, 90, CodeStubAssemblerParser::RuleBuiltinDeclaration);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(516);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CodeStubAssemblerParser::JAVASCRIPT) {
      setState(515);
      match(CodeStubAssemblerParser::JAVASCRIPT);
    }
    setState(518);
    match(CodeStubAssemblerParser::BUILTIN);
    setState(519);
    match(CodeStubAssemblerParser::IDENTIFIER);
    setState(520);
    parameterList();
    setState(521);
    optionalType();
    setState(522);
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
  enterRule(_localctx, 92, CodeStubAssemblerParser::RuleMacroDeclaration);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(524);
    match(CodeStubAssemblerParser::MACRO);
    setState(525);
    match(CodeStubAssemblerParser::IDENTIFIER);
    setState(526);
    parameterList();
    setState(527);
    optionalType();
    setState(528);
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
CodeStubAssemblerParser::VerbatimDeclarationContext::VERBATIM_TYPE() {
  return getToken(CodeStubAssemblerParser::VERBATIM_TYPE, 0);
}

tree::TerminalNode*
CodeStubAssemblerParser::VerbatimDeclarationContext::IDENTIFIER() {
  return getToken(CodeStubAssemblerParser::IDENTIFIER, 0);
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
  enterRule(_localctx, 94, CodeStubAssemblerParser::RuleVerbatimDeclaration);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(530);
    match(CodeStubAssemblerParser::VERBATIM_TYPE);
    setState(531);
    match(CodeStubAssemblerParser::IDENTIFIER);
    setState(532);
    match(CodeStubAssemblerParser::T__15);
    setState(533);
    match(CodeStubAssemblerParser::STRING_LITERAL);
    setState(534);
    match(CodeStubAssemblerParser::T__26);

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
  enterRule(_localctx, 96, CodeStubAssemblerParser::RuleDeclaration);

  auto onExit = finally([=] { exitRule(); });
  try {
    setState(543);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
        _input, 44, _ctx)) {
      case 1: {
        enterOuterAlt(_localctx, 1);
        setState(536);
        typeDeclaration();
        break;
      }

      case 2: {
        enterOuterAlt(_localctx, 2);
        setState(537);
        builtinDeclaration();
        break;
      }

      case 3: {
        enterOuterAlt(_localctx, 3);
        setState(538);
        macroDeclaration();
        break;
      }

      case 4: {
        enterOuterAlt(_localctx, 4);
        setState(539);
        externalMacro();
        break;
      }

      case 5: {
        enterOuterAlt(_localctx, 5);
        setState(540);
        externalBuiltin();
        break;
      }

      case 6: {
        enterOuterAlt(_localctx, 6);
        setState(541);
        externalRuntime();
        break;
      }

      case 7: {
        enterOuterAlt(_localctx, 7);
        setState(542);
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
  enterRule(_localctx, 98, CodeStubAssemblerParser::RuleModuleDeclaration);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(545);
    match(CodeStubAssemblerParser::MODULE);
    setState(546);
    match(CodeStubAssemblerParser::IDENTIFIER);
    setState(547);
    match(CodeStubAssemblerParser::BLOCK_BEGIN);
    setState(551);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (((((_la - 31) & ~0x3fULL) == 0) &&
            ((1ULL << (_la - 31)) &
             ((1ULL << (CodeStubAssemblerParser::T__30 - 31)) |
              (1ULL << (CodeStubAssemblerParser::T__31 - 31)) |
              (1ULL << (CodeStubAssemblerParser::BUILTIN - 31)) |
              (1ULL << (CodeStubAssemblerParser::JAVASCRIPT - 31)) |
              (1ULL << (CodeStubAssemblerParser::MACRO - 31)) |
              (1ULL << (CodeStubAssemblerParser::SINGLETON - 31)) |
              (1ULL << (CodeStubAssemblerParser::VERBATIM_TYPE - 31)))) != 0)) {
      setState(548);
      declaration();
      setState(553);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(554);
    match(CodeStubAssemblerParser::T__27);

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

CodeStubAssemblerParser::ModuleDeclarationContext*
CodeStubAssemblerParser::FileContext::moduleDeclaration() {
  return getRuleContext<CodeStubAssemblerParser::ModuleDeclarationContext>(0);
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
  enterRule(_localctx, 100, CodeStubAssemblerParser::RuleFile);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    setState(563);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case CodeStubAssemblerParser::MODULE: {
        enterOuterAlt(_localctx, 1);
        setState(556);
        moduleDeclaration();
        break;
      }

      case CodeStubAssemblerParser::EOF:
      case CodeStubAssemblerParser::T__30:
      case CodeStubAssemblerParser::T__31:
      case CodeStubAssemblerParser::BUILTIN:
      case CodeStubAssemblerParser::JAVASCRIPT:
      case CodeStubAssemblerParser::MACRO:
      case CodeStubAssemblerParser::SINGLETON:
      case CodeStubAssemblerParser::VERBATIM_TYPE: {
        enterOuterAlt(_localctx, 2);
        setState(560);
        _errHandler->sync(this);
        _la = _input->LA(1);
        while (((((_la - 31) & ~0x3fULL) == 0) &&
                ((1ULL << (_la - 31)) &
                 ((1ULL << (CodeStubAssemblerParser::T__30 - 31)) |
                  (1ULL << (CodeStubAssemblerParser::T__31 - 31)) |
                  (1ULL << (CodeStubAssemblerParser::BUILTIN - 31)) |
                  (1ULL << (CodeStubAssemblerParser::JAVASCRIPT - 31)) |
                  (1ULL << (CodeStubAssemblerParser::MACRO - 31)) |
                  (1ULL << (CodeStubAssemblerParser::SINGLETON - 31)) |
                  (1ULL << (CodeStubAssemblerParser::VERBATIM_TYPE - 31)))) !=
                    0)) {
          setState(557);
          declaration();
          setState(562);
          _errHandler->sync(this);
          _la = _input->LA(1);
        }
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
    "argument",
    "argumentList",
    "helperCall",
    "variableDeclaration",
    "helperCallStatement",
    "assignment",
    "ifStatement",
    "forLoop",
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
    "'else'",
    "';'",
    "'}'",
    "'generates'",
    "'extends'",
    "'type'",
    "'extern'",
    "'operator'",
    "'builtin'",
    "'javascript'",
    "'for'",
    "'while'",
    "'cast'",
    "'macro'",
    "'runtime'",
    "'arguments'",
    "'receiver'",
    "'terminus'",
    "'if'",
    "'implicit'",
    "'deferred'",
    "'module'",
    "'return'",
    "'singleton'",
    "'is-live'",
    "'is-not-live'",
    "'true'",
    "'false'",
    "'undefined'",
    "'null'",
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
    "'~'",
    "'void'",
    "'verbatim'",
    "'tagged'",
    "'Context'",
    "'Object'",
    "'Array'",
    "'Arguments'",
    "'String'",
    "'bit'",
    "'branch'",
    "'Boolean'",
    "'Oddball'",
    "'const_int31'",
    "'const_smi'",
    "'const_int32'",
    "'const_float64'",
    "'const_number'",
    "'int31'",
    "'smi'",
    "'int32'",
    "'intptr'",
    "'float64'",
    "'number'"};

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
    "BUILTIN",
    "JAVASCRIPT",
    "FOR",
    "WHILE",
    "CAST_KEYWORD",
    "MACRO",
    "RUNTIME",
    "ARGUMENTS",
    "RECEIVER",
    "TERMINUS",
    "IF",
    "IMPLICIT",
    "DEFERRED",
    "MODULE",
    "RETURN",
    "SINGLETON",
    "LIVE",
    "NOT_LIVE",
    "TRUE_CONSTANT",
    "FALSE_CONSTANT",
    "UNDEFINED_CONSTANT",
    "NULL_CONSTANT",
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
    "VOID_TYPE",
    "VERBATIM_TYPE",
    "TAGGED_TYPE",
    "CONTEXT_TYPE",
    "OBJECT_TYPE",
    "ARRAY_TYPE",
    "ARGUMENTS_TYPE",
    "JSSTRING_TYPE",
    "BIT_TYPE",
    "BRANCH_TYPE",
    "BOOLEAN_TYPE",
    "ODDBALL_TYPE",
    "CONST_INT31_TYPE",
    "CONST_SMI_TYPE",
    "CONST_INT32_TYPE",
    "CONST_FLOAT64_TYPE",
    "CONST_NUMBER_TYPE",
    "INT31_TYPE",
    "SMI_TYPE",
    "INT32_TYPE",
    "INTPTR_TYPE",
    "FLOAT64_TYPE",
    "NUMBER_TYPE",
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
      0x3,   0x6c,   0x238,  0x4,    0x2,    0x9,    0x2,    0x4,    0x3,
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
      0x3,   0x2,    0x3,    0x2,    0x3,    0x3,    0x3,    0x3,    0x3,
      0x4,   0x3,    0x4,    0x5,    0x4,    0x6f,   0xa,    0x4,    0x3,
      0x4,   0x3,    0x4,    0x7,    0x4,    0x73,   0xa,    0x4,    0xc,
      0x4,   0xe,    0x4,    0x76,   0xb,    0x4,    0x3,    0x4,    0x3,
      0x4,   0x3,    0x4,    0x3,    0x4,    0x3,    0x4,    0x3,    0x4,
      0x3,   0x4,    0x5,    0x4,    0x7f,   0xa,    0x4,    0x3,    0x5,
      0x3,   0x5,    0x5,    0x5,    0x83,   0xa,    0x5,    0x3,    0x6,
      0x3,   0x6,    0x3,    0x6,    0x5,    0x6,    0x88,   0xa,    0x6,
      0x3,   0x7,    0x3,    0x7,    0x5,    0x7,    0x8c,   0xa,    0x7,
      0x3,   0x7,    0x3,    0x7,    0x7,    0x7,    0x90,   0xa,    0x7,
      0xc,   0x7,    0xe,    0x7,    0x93,   0xb,    0x7,    0x3,    0x7,
      0x3,   0x7,    0x3,    0x7,    0x3,    0x7,    0x3,    0x7,    0x3,
      0x7,   0x3,    0x7,    0x5,    0x7,    0x9c,   0xa,    0x7,    0x3,
      0x8,   0x3,    0x8,    0x3,    0x9,    0x3,    0x9,    0x3,    0x9,
      0x3,   0x9,    0x3,    0x9,    0x3,    0x9,    0x3,    0x9,    0x3,
      0x9,   0x5,    0x9,    0xa8,   0xa,    0x9,    0x3,    0xa,    0x3,
      0xa,   0x3,    0xa,    0x3,    0xa,    0x3,    0xa,    0x3,    0xa,
      0x3,   0xa,    0x5,    0xa,    0xb1,   0xa,    0xa,    0x3,    0xb,
      0x3,   0xb,    0x3,    0xb,    0x3,    0xb,    0x3,    0xb,    0x3,
      0xb,   0x7,    0xb,    0xb9,   0xa,    0xb,    0xc,    0xb,    0xe,
      0xb,   0xbc,   0xb,    0xb,    0x3,    0xc,    0x3,    0xc,    0x3,
      0xc,   0x3,    0xc,    0x3,    0xc,    0x3,    0xc,    0x7,    0xc,
      0xc4,  0xa,    0xc,    0xc,    0xc,    0xe,    0xc,    0xc7,   0xb,
      0xc,   0x3,    0xd,    0x3,    0xd,    0x3,    0xd,    0x3,    0xd,
      0x3,   0xd,    0x3,    0xd,    0x7,    0xd,    0xcf,   0xa,    0xd,
      0xc,   0xd,    0xe,    0xd,    0xd2,   0xb,    0xd,    0x3,    0xe,
      0x3,   0xe,    0x3,    0xe,    0x3,    0xe,    0x3,    0xe,    0x3,
      0xe,   0x7,    0xe,    0xda,   0xa,    0xe,    0xc,    0xe,    0xe,
      0xe,   0xdd,   0xb,    0xe,    0x3,    0xf,    0x3,    0xf,    0x3,
      0xf,   0x3,    0xf,    0x3,    0xf,    0x3,    0xf,    0x7,    0xf,
      0xe5,  0xa,    0xf,    0xc,    0xf,    0xe,    0xf,    0xe8,   0xb,
      0xf,   0x3,    0x10,   0x3,    0x10,   0x3,    0x10,   0x3,    0x10,
      0x3,   0x10,   0x3,    0x10,   0x7,    0x10,   0xf0,   0xa,    0x10,
      0xc,   0x10,   0xe,    0x10,   0xf3,   0xb,    0x10,   0x3,    0x11,
      0x3,   0x11,   0x3,    0x11,   0x3,    0x11,   0x3,    0x11,   0x3,
      0x11,  0x7,    0x11,   0xfb,   0xa,    0x11,   0xc,    0x11,   0xe,
      0x11,  0xfe,   0xb,    0x11,   0x3,    0x12,   0x3,    0x12,   0x3,
      0x12,  0x3,    0x12,   0x3,    0x12,   0x3,    0x12,   0x3,    0x12,
      0x3,   0x12,   0x3,    0x12,   0x3,    0x12,   0x3,    0x12,   0x3,
      0x12,  0x7,    0x12,   0x10c,  0xa,    0x12,   0xc,    0x12,   0xe,
      0x12,  0x10f,  0xb,    0x12,   0x3,    0x13,   0x3,    0x13,   0x3,
      0x13,  0x3,    0x13,   0x3,    0x13,   0x3,    0x13,   0x7,    0x13,
      0x117, 0xa,    0x13,   0xc,    0x13,   0xe,    0x13,   0x11a,  0xb,
      0x13,  0x3,    0x14,   0x3,    0x14,   0x3,    0x14,   0x3,    0x14,
      0x3,   0x14,   0x3,    0x14,   0x3,    0x14,   0x3,    0x14,   0x3,
      0x14,  0x3,    0x14,   0x3,    0x14,   0x3,    0x14,   0x7,    0x14,
      0x128, 0xa,    0x14,   0xc,    0x14,   0xe,    0x14,   0x12b,  0xb,
      0x14,  0x3,    0x15,   0x3,    0x15,   0x3,    0x15,   0x3,    0x15,
      0x3,   0x15,   0x3,    0x15,   0x3,    0x15,   0x3,    0x15,   0x3,
      0x15,  0x3,    0x15,   0x3,    0x15,   0x3,    0x15,   0x3,    0x15,
      0x5,   0x15,   0x13a,  0xa,    0x15,   0x3,    0x16,   0x3,    0x16,
      0x3,   0x16,   0x3,    0x16,   0x3,    0x16,   0x3,    0x16,   0x3,
      0x16,  0x3,    0x16,   0x7,    0x16,   0x144,  0xa,    0x16,   0xc,
      0x16,  0xe,    0x16,   0x147,  0xb,    0x16,   0x3,    0x17,   0x3,
      0x17,  0x3,    0x17,   0x3,    0x17,   0x3,    0x17,   0x5,    0x17,
      0x14e, 0xa,    0x17,   0x3,    0x18,   0x3,    0x18,   0x3,    0x18,
      0x3,   0x18,   0x3,    0x18,   0x3,    0x18,   0x3,    0x18,   0x3,
      0x18,  0x3,    0x18,   0x3,    0x18,   0x3,    0x18,   0x3,    0x18,
      0x3,   0x18,   0x3,    0x18,   0x3,    0x18,   0x3,    0x18,   0x3,
      0x18,  0x3,    0x18,   0x3,    0x18,   0x3,    0x18,   0x3,    0x18,
      0x3,   0x18,   0x5,    0x18,   0x166,  0xa,    0x18,   0x3,    0x19,
      0x3,   0x19,   0x3,    0x19,   0x5,    0x19,   0x16b,  0xa,    0x19,
      0x3,   0x19,   0x3,    0x19,   0x3,    0x19,   0x3,    0x1a,   0x3,
      0x1a,  0x3,    0x1b,   0x3,    0x1b,   0x5,    0x1b,   0x174,  0xa,
      0x1b,  0x3,    0x1b,   0x3,    0x1b,   0x7,    0x1b,   0x178,  0xa,
      0x1b,  0xc,    0x1b,   0xe,    0x1b,   0x17b,  0xb,    0x1b,   0x3,
      0x1b,  0x3,    0x1b,   0x3,    0x1c,   0x3,    0x1c,   0x3,    0x1c,
      0x3,   0x1d,   0x3,    0x1d,   0x3,    0x1d,   0x3,    0x1d,   0x3,
      0x1d,  0x5,    0x1d,   0x187,  0xa,    0x1d,   0x3,    0x1e,   0x3,
      0x1e,  0x3,    0x1f,   0x3,    0x1f,   0x3,    0x1f,   0x3,    0x1f,
      0x3,   0x20,   0x3,    0x20,   0x3,    0x20,   0x3,    0x20,   0x3,
      0x20,  0x3,    0x20,   0x3,    0x20,   0x5,    0x20,   0x196,  0xa,
      0x20,  0x3,    0x21,   0x3,    0x21,   0x3,    0x21,   0x3,    0x21,
      0x3,   0x21,   0x3,    0x21,   0x3,    0x21,   0x3,    0x21,   0x3,
      0x21,  0x3,    0x21,   0x3,    0x22,   0x3,    0x22,   0x3,    0x22,
      0x3,   0x22,   0x3,    0x22,   0x3,    0x22,   0x3,    0x23,   0x3,
      0x23,  0x3,    0x23,   0x3,    0x24,   0x3,    0x24,   0x3,    0x24,
      0x3,   0x24,   0x3,    0x24,   0x3,    0x24,   0x3,    0x24,   0x3,
      0x24,  0x3,    0x24,   0x3,    0x24,   0x3,    0x24,   0x3,    0x24,
      0x3,   0x24,   0x3,    0x24,   0x3,    0x24,   0x5,    0x24,   0x1ba,
      0xa,   0x24,   0x3,    0x25,   0x7,    0x25,   0x1bd,  0xa,    0x25,
      0xc,   0x25,   0xe,    0x25,   0x1c0,  0xb,    0x25,   0x3,    0x26,
      0x5,   0x26,   0x1c3,  0xa,    0x26,   0x3,    0x26,   0x3,    0x26,
      0x3,   0x26,   0x3,    0x26,   0x3,    0x27,   0x3,    0x27,   0x5,
      0x27,  0x1cb,  0xa,    0x27,   0x3,    0x28,   0x3,    0x28,   0x3,
      0x29,  0x3,    0x29,   0x3,    0x29,   0x3,    0x2a,   0x3,    0x2a,
      0x3,   0x2a,   0x3,    0x2b,   0x5,    0x2b,   0x1d6,  0xa,    0x2b,
      0x3,   0x2b,   0x3,    0x2b,   0x3,    0x2b,   0x5,    0x2b,   0x1db,
      0xa,   0x2b,   0x3,    0x2b,   0x5,    0x2b,   0x1de,  0xa,    0x2b,
      0x3,   0x2b,   0x3,    0x2b,   0x3,    0x2c,   0x3,    0x2c,   0x5,
      0x2c,  0x1e4,  0xa,    0x2c,   0x3,    0x2c,   0x3,    0x2c,   0x3,
      0x2c,  0x3,    0x2c,   0x3,    0x2c,   0x3,    0x2c,   0x3,    0x2d,
      0x3,   0x2d,   0x5,    0x2d,   0x1ee,  0xa,    0x2d,   0x3,    0x2d,
      0x3,   0x2d,   0x5,    0x2d,   0x1f2,  0xa,    0x2d,   0x3,    0x2d,
      0x5,   0x2d,   0x1f5,  0xa,    0x2d,   0x5,    0x2d,   0x1f7,  0xa,
      0x2d,  0x3,    0x2d,   0x3,    0x2d,   0x3,    0x2d,   0x3,    0x2d,
      0x3,   0x2d,   0x3,    0x2d,   0x3,    0x2e,   0x3,    0x2e,   0x3,
      0x2e,  0x3,    0x2e,   0x3,    0x2e,   0x3,    0x2e,   0x3,    0x2e,
      0x3,   0x2f,   0x5,    0x2f,   0x207,  0xa,    0x2f,   0x3,    0x2f,
      0x3,   0x2f,   0x3,    0x2f,   0x3,    0x2f,   0x3,    0x2f,   0x3,
      0x2f,  0x3,    0x30,   0x3,    0x30,   0x3,    0x30,   0x3,    0x30,
      0x3,   0x30,   0x3,    0x30,   0x3,    0x31,   0x3,    0x31,   0x3,
      0x31,  0x3,    0x31,   0x3,    0x31,   0x3,    0x31,   0x3,    0x32,
      0x3,   0x32,   0x3,    0x32,   0x3,    0x32,   0x3,    0x32,   0x3,
      0x32,  0x3,    0x32,   0x5,    0x32,   0x222,  0xa,    0x32,   0x3,
      0x33,  0x3,    0x33,   0x3,    0x33,   0x3,    0x33,   0x7,    0x33,
      0x228, 0xa,    0x33,   0xc,    0x33,   0xe,    0x33,   0x22b,  0xb,
      0x33,  0x3,    0x33,   0x3,    0x33,   0x3,    0x34,   0x3,    0x34,
      0x7,   0x34,   0x231,  0xa,    0x34,   0xc,    0x34,   0xe,    0x34,
      0x234, 0xb,    0x34,   0x5,    0x34,   0x236,  0xa,    0x34,   0x3,
      0x34,  0x2,    0xd,    0x14,   0x16,   0x18,   0x1a,   0x1c,   0x1e,
      0x20,  0x22,   0x24,   0x26,   0x2a,   0x35,   0x2,    0x4,    0x6,
      0x8,   0xa,    0xc,    0xe,    0x10,   0x12,   0x14,   0x16,   0x18,
      0x1a,  0x1c,   0x1e,   0x20,   0x22,   0x24,   0x26,   0x28,   0x2a,
      0x2c,  0x2e,   0x30,   0x32,   0x34,   0x36,   0x38,   0x3a,   0x3c,
      0x3e,  0x40,   0x42,   0x44,   0x46,   0x48,   0x4a,   0x4c,   0x4e,
      0x50,  0x52,   0x54,   0x56,   0x58,   0x5a,   0x5c,   0x5e,   0x60,
      0x62,  0x64,   0x66,   0x2,    0x8,    0x3,    0x2,    0x3,    0xd,
      0x5,   0x2,    0x52,   0x61,   0x63,   0x65,   0x67,   0x67,   0x3,
      0x2,   0x41,   0x42,   0x3,    0x2,    0x43,   0x46,   0x3,    0x2,
      0x3a,  0x3b,   0x4,    0x2,    0x3f,   0x40,   0x69,   0x69,   0x2,
      0x250, 0x2,    0x68,   0x3,    0x2,    0x2,    0x2,    0x4,    0x6a,
      0x3,   0x2,    0x2,    0x2,    0x6,    0x7e,   0x3,    0x2,    0x2,
      0x2,   0x8,    0x82,   0x3,    0x2,    0x2,    0x2,    0xa,    0x84,
      0x3,   0x2,    0x2,    0x2,    0xc,    0x9b,   0x3,    0x2,    0x2,
      0x2,   0xe,    0x9d,   0x3,    0x2,    0x2,    0x2,    0x10,   0xa7,
      0x3,   0x2,    0x2,    0x2,    0x12,   0xb0,   0x3,    0x2,    0x2,
      0x2,   0x14,   0xb2,   0x3,    0x2,    0x2,    0x2,    0x16,   0xbd,
      0x3,   0x2,    0x2,    0x2,    0x18,   0xc8,   0x3,    0x2,    0x2,
      0x2,   0x1a,   0xd3,   0x3,    0x2,    0x2,    0x2,    0x1c,   0xde,
      0x3,   0x2,    0x2,    0x2,    0x1e,   0xe9,   0x3,    0x2,    0x2,
      0x2,   0x20,   0xf4,   0x3,    0x2,    0x2,    0x2,    0x22,   0xff,
      0x3,   0x2,    0x2,    0x2,    0x24,   0x110,  0x3,    0x2,    0x2,
      0x2,   0x26,   0x11b,  0x3,    0x2,    0x2,    0x2,    0x28,   0x139,
      0x3,   0x2,    0x2,    0x2,    0x2a,   0x13b,  0x3,    0x2,    0x2,
      0x2,   0x2c,   0x14d,  0x3,    0x2,    0x2,    0x2,    0x2e,   0x165,
      0x3,   0x2,    0x2,    0x2,    0x30,   0x167,  0x3,    0x2,    0x2,
      0x2,   0x32,   0x16f,  0x3,    0x2,    0x2,    0x2,    0x34,   0x171,
      0x3,   0x2,    0x2,    0x2,    0x36,   0x17e,  0x3,    0x2,    0x2,
      0x2,   0x38,   0x181,  0x3,    0x2,    0x2,    0x2,    0x3a,   0x188,
      0x3,   0x2,    0x2,    0x2,    0x3c,   0x18a,  0x3,    0x2,    0x2,
      0x2,   0x3e,   0x18e,  0x3,    0x2,    0x2,    0x2,    0x40,   0x197,
      0x3,   0x2,    0x2,    0x2,    0x42,   0x1a1,  0x3,    0x2,    0x2,
      0x2,   0x44,   0x1a7,  0x3,    0x2,    0x2,    0x2,    0x46,   0x1b9,
      0x3,   0x2,    0x2,    0x2,    0x48,   0x1be,  0x3,    0x2,    0x2,
      0x2,   0x4a,   0x1c2,  0x3,    0x2,    0x2,    0x2,    0x4c,   0x1ca,
      0x3,   0x2,    0x2,    0x2,    0x4e,   0x1cc,  0x3,    0x2,    0x2,
      0x2,   0x50,   0x1ce,  0x3,    0x2,    0x2,    0x2,    0x52,   0x1d1,
      0x3,   0x2,    0x2,    0x2,    0x54,   0x1d5,  0x3,    0x2,    0x2,
      0x2,   0x56,   0x1e1,  0x3,    0x2,    0x2,    0x2,    0x58,   0x1eb,
      0x3,   0x2,    0x2,    0x2,    0x5a,   0x1fe,  0x3,    0x2,    0x2,
      0x2,   0x5c,   0x206,  0x3,    0x2,    0x2,    0x2,    0x5e,   0x20e,
      0x3,   0x2,    0x2,    0x2,    0x60,   0x214,  0x3,    0x2,    0x2,
      0x2,   0x62,   0x221,  0x3,    0x2,    0x2,    0x2,    0x64,   0x223,
      0x3,   0x2,    0x2,    0x2,    0x66,   0x235,  0x3,    0x2,    0x2,
      0x2,   0x68,   0x69,   0x9,    0x2,    0x2,    0x2,    0x69,   0x3,
      0x3,   0x2,    0x2,    0x2,    0x6a,   0x6b,   0x9,    0x3,    0x2,
      0x2,   0x6b,   0x5,    0x3,    0x2,    0x2,    0x2,    0x6c,   0x6e,
      0x7,   0xe,    0x2,    0x2,    0x6d,   0x6f,   0x5,    0x4,    0x3,
      0x2,   0x6e,   0x6d,   0x3,    0x2,    0x2,    0x2,    0x6e,   0x6f,
      0x3,   0x2,    0x2,    0x2,    0x6f,   0x74,   0x3,    0x2,    0x2,
      0x2,   0x70,   0x71,   0x7,    0xf,    0x2,    0x2,    0x71,   0x73,
      0x5,   0x4,    0x3,    0x2,    0x72,   0x70,   0x3,    0x2,    0x2,
      0x2,   0x73,   0x76,   0x3,    0x2,    0x2,    0x2,    0x74,   0x72,
      0x3,   0x2,    0x2,    0x2,    0x74,   0x75,   0x3,    0x2,    0x2,
      0x2,   0x75,   0x77,   0x3,    0x2,    0x2,    0x2,    0x76,   0x74,
      0x3,   0x2,    0x2,    0x2,    0x77,   0x7f,   0x7,    0x10,   0x2,
      0x2,   0x78,   0x79,   0x7,    0xe,    0x2,    0x2,    0x79,   0x7a,
      0x5,   0x4,    0x3,    0x2,    0x7a,   0x7b,   0x7,    0xf,    0x2,
      0x2,   0x7b,   0x7c,   0x7,    0x4a,   0x2,    0x2,    0x7c,   0x7d,
      0x7,   0x10,   0x2,    0x2,    0x7d,   0x7f,   0x3,    0x2,    0x2,
      0x2,   0x7e,   0x6c,   0x3,    0x2,    0x2,    0x2,    0x7e,   0x78,
      0x3,   0x2,    0x2,    0x2,    0x7f,   0x7,    0x3,    0x2,    0x2,
      0x2,   0x80,   0x81,   0x7,    0x11,   0x2,    0x2,    0x81,   0x83,
      0x5,   0x4,    0x3,    0x2,    0x82,   0x80,   0x3,    0x2,    0x2,
      0x2,   0x82,   0x83,   0x3,    0x2,    0x2,    0x2,    0x83,   0x9,
      0x3,   0x2,    0x2,    0x2,    0x84,   0x87,   0x7,    0x69,   0x2,
      0x2,   0x85,   0x86,   0x7,    0x11,   0x2,    0x2,    0x86,   0x88,
      0x5,   0x4,    0x3,    0x2,    0x87,   0x85,   0x3,    0x2,    0x2,
      0x2,   0x87,   0x88,   0x3,    0x2,    0x2,    0x2,    0x88,   0xb,
      0x3,   0x2,    0x2,    0x2,    0x89,   0x8b,   0x7,    0xe,    0x2,
      0x2,   0x8a,   0x8c,   0x5,    0xa,    0x6,    0x2,    0x8b,   0x8a,
      0x3,   0x2,    0x2,    0x2,    0x8b,   0x8c,   0x3,    0x2,    0x2,
      0x2,   0x8c,   0x91,   0x3,    0x2,    0x2,    0x2,    0x8d,   0x8e,
      0x7,   0xf,    0x2,    0x2,    0x8e,   0x90,   0x5,    0xa,    0x6,
      0x2,   0x8f,   0x8d,   0x3,    0x2,    0x2,    0x2,    0x90,   0x93,
      0x3,   0x2,    0x2,    0x2,    0x91,   0x8f,   0x3,    0x2,    0x2,
      0x2,   0x91,   0x92,   0x3,    0x2,    0x2,    0x2,    0x92,   0x94,
      0x3,   0x2,    0x2,    0x2,    0x93,   0x91,   0x3,    0x2,    0x2,
      0x2,   0x94,   0x9c,   0x7,    0x10,   0x2,    0x2,    0x95,   0x96,
      0x7,   0xe,    0x2,    0x2,    0x96,   0x97,   0x5,    0xa,    0x6,
      0x2,   0x97,   0x98,   0x7,    0xf,    0x2,    0x2,    0x98,   0x99,
      0x7,   0x4a,   0x2,    0x2,    0x99,   0x9a,   0x7,    0x10,   0x2,
      0x2,   0x9a,   0x9c,   0x3,    0x2,    0x2,    0x2,    0x9b,   0x89,
      0x3,   0x2,    0x2,    0x2,    0x9b,   0x95,   0x3,    0x2,    0x2,
      0x2,   0x9c,   0xd,    0x3,    0x2,    0x2,    0x2,    0x9d,   0x9e,
      0x5,   0x10,   0x9,    0x2,    0x9e,   0xf,    0x3,    0x2,    0x2,
      0x2,   0x9f,   0xa8,   0x5,    0x12,   0xa,    0x2,    0xa0,   0xa1,
      0x7,   0x69,   0x2,    0x2,    0xa1,   0xa2,   0x7,    0x12,   0x2,
      0x2,   0xa2,   0xa8,   0x5,    0x10,   0x9,    0x2,    0xa3,   0xa4,
      0x7,   0x69,   0x2,    0x2,    0xa4,   0xa5,   0x5,    0x2,    0x2,
      0x2,   0xa5,   0xa6,   0x5,    0x10,   0x9,    0x2,    0xa6,   0xa8,
      0x3,   0x2,    0x2,    0x2,    0xa7,   0x9f,   0x3,    0x2,    0x2,
      0x2,   0xa7,   0xa0,   0x3,    0x2,    0x2,    0x2,    0xa7,   0xa3,
      0x3,   0x2,    0x2,    0x2,    0xa8,   0x11,   0x3,    0x2,    0x2,
      0x2,   0xa9,   0xb1,   0x5,    0x14,   0xb,    0x2,    0xaa,   0xab,
      0x5,   0x14,   0xb,    0x2,    0xab,   0xac,   0x7,    0x13,   0x2,
      0x2,   0xac,   0xad,   0x5,    0x10,   0x9,    0x2,    0xad,   0xae,
      0x7,   0x11,   0x2,    0x2,    0xae,   0xaf,   0x5,    0x10,   0x9,
      0x2,   0xaf,   0xb1,   0x3,    0x2,    0x2,    0x2,    0xb0,   0xa9,
      0x3,   0x2,    0x2,    0x2,    0xb0,   0xaa,   0x3,    0x2,    0x2,
      0x2,   0xb1,   0x13,   0x3,    0x2,    0x2,    0x2,    0xb2,   0xb3,
      0x8,   0xb,    0x1,    0x2,    0xb3,   0xb4,   0x5,    0x16,   0xc,
      0x2,   0xb4,   0xba,   0x3,    0x2,    0x2,    0x2,    0xb5,   0xb6,
      0xc,   0x3,    0x2,    0x2,    0xb6,   0xb7,   0x7,    0x14,   0x2,
      0x2,   0xb7,   0xb9,   0x5,    0x16,   0xc,    0x2,    0xb8,   0xb5,
      0x3,   0x2,    0x2,    0x2,    0xb9,   0xbc,   0x3,    0x2,    0x2,
      0x2,   0xba,   0xb8,   0x3,    0x2,    0x2,    0x2,    0xba,   0xbb,
      0x3,   0x2,    0x2,    0x2,    0xbb,   0x15,   0x3,    0x2,    0x2,
      0x2,   0xbc,   0xba,   0x3,    0x2,    0x2,    0x2,    0xbd,   0xbe,
      0x8,   0xc,    0x1,    0x2,    0xbe,   0xbf,   0x5,    0x18,   0xd,
      0x2,   0xbf,   0xc5,   0x3,    0x2,    0x2,    0x2,    0xc0,   0xc1,
      0xc,   0x3,    0x2,    0x2,    0xc1,   0xc2,   0x7,    0x15,   0x2,
      0x2,   0xc2,   0xc4,   0x5,    0x18,   0xd,    0x2,    0xc3,   0xc0,
      0x3,   0x2,    0x2,    0x2,    0xc4,   0xc7,   0x3,    0x2,    0x2,
      0x2,   0xc5,   0xc3,   0x3,    0x2,    0x2,    0x2,    0xc5,   0xc6,
      0x3,   0x2,    0x2,    0x2,    0xc6,   0x17,   0x3,    0x2,    0x2,
      0x2,   0xc7,   0xc5,   0x3,    0x2,    0x2,    0x2,    0xc8,   0xc9,
      0x8,   0xd,    0x1,    0x2,    0xc9,   0xca,   0x5,    0x1a,   0xe,
      0x2,   0xca,   0xd0,   0x3,    0x2,    0x2,    0x2,    0xcb,   0xcc,
      0xc,   0x3,    0x2,    0x2,    0xcc,   0xcd,   0x7,    0x16,   0x2,
      0x2,   0xcd,   0xcf,   0x5,    0x1a,   0xe,    0x2,    0xce,   0xcb,
      0x3,   0x2,    0x2,    0x2,    0xcf,   0xd2,   0x3,    0x2,    0x2,
      0x2,   0xd0,   0xce,   0x3,    0x2,    0x2,    0x2,    0xd0,   0xd1,
      0x3,   0x2,    0x2,    0x2,    0xd1,   0x19,   0x3,    0x2,    0x2,
      0x2,   0xd2,   0xd0,   0x3,    0x2,    0x2,    0x2,    0xd3,   0xd4,
      0x8,   0xe,    0x1,    0x2,    0xd4,   0xd5,   0x5,    0x1c,   0xf,
      0x2,   0xd5,   0xdb,   0x3,    0x2,    0x2,    0x2,    0xd6,   0xd7,
      0xc,   0x3,    0x2,    0x2,    0xd7,   0xd8,   0x7,    0x17,   0x2,
      0x2,   0xd8,   0xda,   0x5,    0x1c,   0xf,    0x2,    0xd9,   0xd6,
      0x3,   0x2,    0x2,    0x2,    0xda,   0xdd,   0x3,    0x2,    0x2,
      0x2,   0xdb,   0xd9,   0x3,    0x2,    0x2,    0x2,    0xdb,   0xdc,
      0x3,   0x2,    0x2,    0x2,    0xdc,   0x1b,   0x3,    0x2,    0x2,
      0x2,   0xdd,   0xdb,   0x3,    0x2,    0x2,    0x2,    0xde,   0xdf,
      0x8,   0xf,    0x1,    0x2,    0xdf,   0xe0,   0x5,    0x1e,   0x10,
      0x2,   0xe0,   0xe6,   0x3,    0x2,    0x2,    0x2,    0xe1,   0xe2,
      0xc,   0x3,    0x2,    0x2,    0xe2,   0xe3,   0x7,    0x18,   0x2,
      0x2,   0xe3,   0xe5,   0x5,    0x1e,   0x10,   0x2,    0xe4,   0xe1,
      0x3,   0x2,    0x2,    0x2,    0xe5,   0xe8,   0x3,    0x2,    0x2,
      0x2,   0xe6,   0xe4,   0x3,    0x2,    0x2,    0x2,    0xe6,   0xe7,
      0x3,   0x2,    0x2,    0x2,    0xe7,   0x1d,   0x3,    0x2,    0x2,
      0x2,   0xe8,   0xe6,   0x3,    0x2,    0x2,    0x2,    0xe9,   0xea,
      0x8,   0x10,   0x1,    0x2,    0xea,   0xeb,   0x5,    0x20,   0x11,
      0x2,   0xeb,   0xf1,   0x3,    0x2,    0x2,    0x2,    0xec,   0xed,
      0xc,   0x3,    0x2,    0x2,    0xed,   0xee,   0x9,    0x4,    0x2,
      0x2,   0xee,   0xf0,   0x5,    0x20,   0x11,   0x2,    0xef,   0xec,
      0x3,   0x2,    0x2,    0x2,    0xf0,   0xf3,   0x3,    0x2,    0x2,
      0x2,   0xf1,   0xef,   0x3,    0x2,    0x2,    0x2,    0xf1,   0xf2,
      0x3,   0x2,    0x2,    0x2,    0xf2,   0x1f,   0x3,    0x2,    0x2,
      0x2,   0xf3,   0xf1,   0x3,    0x2,    0x2,    0x2,    0xf4,   0xf5,
      0x8,   0x11,   0x1,    0x2,    0xf5,   0xf6,   0x5,    0x22,   0x12,
      0x2,   0xf6,   0xfc,   0x3,    0x2,    0x2,    0x2,    0xf7,   0xf8,
      0xc,   0x3,    0x2,    0x2,    0xf8,   0xf9,   0x9,    0x5,    0x2,
      0x2,   0xf9,   0xfb,   0x5,    0x22,   0x12,   0x2,    0xfa,   0xf7,
      0x3,   0x2,    0x2,    0x2,    0xfb,   0xfe,   0x3,    0x2,    0x2,
      0x2,   0xfc,   0xfa,   0x3,    0x2,    0x2,    0x2,    0xfc,   0xfd,
      0x3,   0x2,    0x2,    0x2,    0xfd,   0x21,   0x3,    0x2,    0x2,
      0x2,   0xfe,   0xfc,   0x3,    0x2,    0x2,    0x2,    0xff,   0x100,
      0x8,   0x12,   0x1,    0x2,    0x100,  0x101,  0x5,    0x24,   0x13,
      0x2,   0x101,  0x10d,  0x3,    0x2,    0x2,    0x2,    0x102,  0x103,
      0xc,   0x5,    0x2,    0x2,    0x103,  0x104,  0x7,    0x48,   0x2,
      0x2,   0x104,  0x10c,  0x5,    0x24,   0x13,   0x2,    0x105,  0x106,
      0xc,   0x4,    0x2,    0x2,    0x106,  0x107,  0x7,    0x47,   0x2,
      0x2,   0x107,  0x10c,  0x5,    0x24,   0x13,   0x2,    0x108,  0x109,
      0xc,   0x3,    0x2,    0x2,    0x109,  0x10a,  0x7,    0x49,   0x2,
      0x2,   0x10a,  0x10c,  0x5,    0x24,   0x13,   0x2,    0x10b,  0x102,
      0x3,   0x2,    0x2,    0x2,    0x10b,  0x105,  0x3,    0x2,    0x2,
      0x2,   0x10b,  0x108,  0x3,    0x2,    0x2,    0x2,    0x10c,  0x10f,
      0x3,   0x2,    0x2,    0x2,    0x10d,  0x10b,  0x3,    0x2,    0x2,
      0x2,   0x10d,  0x10e,  0x3,    0x2,    0x2,    0x2,    0x10e,  0x23,
      0x3,   0x2,    0x2,    0x2,    0x10f,  0x10d,  0x3,    0x2,    0x2,
      0x2,   0x110,  0x111,  0x8,    0x13,   0x1,    0x2,    0x111,  0x112,
      0x5,   0x26,   0x14,   0x2,    0x112,  0x118,  0x3,    0x2,    0x2,
      0x2,   0x113,  0x114,  0xc,    0x3,    0x2,    0x2,    0x114,  0x115,
      0x9,   0x6,    0x2,    0x2,    0x115,  0x117,  0x5,    0x26,   0x14,
      0x2,   0x116,  0x113,  0x3,    0x2,    0x2,    0x2,    0x117,  0x11a,
      0x3,   0x2,    0x2,    0x2,    0x118,  0x116,  0x3,    0x2,    0x2,
      0x2,   0x118,  0x119,  0x3,    0x2,    0x2,    0x2,    0x119,  0x25,
      0x3,   0x2,    0x2,    0x2,    0x11a,  0x118,  0x3,    0x2,    0x2,
      0x2,   0x11b,  0x11c,  0x8,    0x14,   0x1,    0x2,    0x11c,  0x11d,
      0x5,   0x28,   0x15,   0x2,    0x11d,  0x129,  0x3,    0x2,    0x2,
      0x2,   0x11e,  0x11f,  0xc,    0x5,    0x2,    0x2,    0x11f,  0x120,
      0x7,   0x3c,   0x2,    0x2,    0x120,  0x128,  0x5,    0x28,   0x15,
      0x2,   0x121,  0x122,  0xc,    0x4,    0x2,    0x2,    0x122,  0x123,
      0x7,   0x3d,   0x2,    0x2,    0x123,  0x128,  0x5,    0x28,   0x15,
      0x2,   0x124,  0x125,  0xc,    0x3,    0x2,    0x2,    0x125,  0x126,
      0x7,   0x3e,   0x2,    0x2,    0x126,  0x128,  0x5,    0x28,   0x15,
      0x2,   0x127,  0x11e,  0x3,    0x2,    0x2,    0x2,    0x127,  0x121,
      0x3,   0x2,    0x2,    0x2,    0x127,  0x124,  0x3,    0x2,    0x2,
      0x2,   0x128,  0x12b,  0x3,    0x2,    0x2,    0x2,    0x129,  0x127,
      0x3,   0x2,    0x2,    0x2,    0x129,  0x12a,  0x3,    0x2,    0x2,
      0x2,   0x12a,  0x27,   0x3,    0x2,    0x2,    0x2,    0x12b,  0x129,
      0x3,   0x2,    0x2,    0x2,    0x12c,  0x13a,  0x5,    0x2a,   0x16,
      0x2,   0x12d,  0x12e,  0x7,    0x4d,   0x2,    0x2,    0x12e,  0x13a,
      0x5,   0x28,   0x15,   0x2,    0x12f,  0x130,  0x7,    0x4e,   0x2,
      0x2,   0x130,  0x13a,  0x5,    0x28,   0x15,   0x2,    0x131,  0x132,
      0x7,   0x3a,   0x2,    0x2,    0x132,  0x13a,  0x5,    0x28,   0x15,
      0x2,   0x133,  0x134,  0x7,    0x3b,   0x2,    0x2,    0x134,  0x13a,
      0x5,   0x28,   0x15,   0x2,    0x135,  0x136,  0x7,    0x50,   0x2,
      0x2,   0x136,  0x13a,  0x5,    0x28,   0x15,   0x2,    0x137,  0x138,
      0x7,   0x4f,   0x2,    0x2,    0x138,  0x13a,  0x5,    0x28,   0x15,
      0x2,   0x139,  0x12c,  0x3,    0x2,    0x2,    0x2,    0x139,  0x12d,
      0x3,   0x2,    0x2,    0x2,    0x139,  0x12f,  0x3,    0x2,    0x2,
      0x2,   0x139,  0x131,  0x3,    0x2,    0x2,    0x2,    0x139,  0x133,
      0x3,   0x2,    0x2,    0x2,    0x139,  0x135,  0x3,    0x2,    0x2,
      0x2,   0x139,  0x137,  0x3,    0x2,    0x2,    0x2,    0x13a,  0x29,
      0x3,   0x2,    0x2,    0x2,    0x13b,  0x13c,  0x8,    0x16,   0x1,
      0x2,   0x13c,  0x13d,  0x5,    0x2c,   0x17,   0x2,    0x13d,  0x145,
      0x3,   0x2,    0x2,    0x2,    0x13e,  0x13f,  0xc,    0x3,    0x2,
      0x2,   0x13f,  0x140,  0x7,    0x19,   0x2,    0x2,    0x140,  0x141,
      0x5,   0x2c,   0x17,   0x2,    0x141,  0x142,  0x7,    0x1a,   0x2,
      0x2,   0x142,  0x144,  0x3,    0x2,    0x2,    0x2,    0x143,  0x13e,
      0x3,   0x2,    0x2,    0x2,    0x144,  0x147,  0x3,    0x2,    0x2,
      0x2,   0x145,  0x143,  0x3,    0x2,    0x2,    0x2,    0x145,  0x146,
      0x3,   0x2,    0x2,    0x2,    0x146,  0x2b,   0x3,    0x2,    0x2,
      0x2,   0x147,  0x145,  0x3,    0x2,    0x2,    0x2,    0x148,  0x14e,
      0x5,   0x2e,   0x18,   0x2,    0x149,  0x14a,  0x5,    0x2e,   0x18,
      0x2,   0x14a,  0x14b,  0x7,    0x1b,   0x2,    0x2,    0x14b,  0x14c,
      0x7,   0x69,   0x2,    0x2,    0x14c,  0x14e,  0x3,    0x2,    0x2,
      0x2,   0x14d,  0x148,  0x3,    0x2,    0x2,    0x2,    0x14d,  0x149,
      0x3,   0x2,    0x2,    0x2,    0x14e,  0x2d,   0x3,    0x2,    0x2,
      0x2,   0x14f,  0x166,  0x5,    0x36,   0x1c,   0x2,    0x150,  0x166,
      0x7,   0x69,   0x2,    0x2,    0x151,  0x166,  0x7,    0x2c,   0x2,
      0x2,   0x152,  0x166,  0x7,    0x2b,   0x2,    0x2,    0x153,  0x166,
      0x7,   0x36,   0x2,    0x2,    0x154,  0x166,  0x7,    0x37,   0x2,
      0x2,   0x155,  0x166,  0x7,    0x38,   0x2,    0x2,    0x156,  0x166,
      0x7,   0x39,   0x2,    0x2,    0x157,  0x166,  0x7,    0x6c,   0x2,
      0x2,   0x158,  0x166,  0x7,    0x68,   0x2,    0x2,    0x159,  0x15a,
      0x7,   0x28,   0x2,    0x2,    0x15a,  0x15b,  0x7,    0x43,   0x2,
      0x2,   0x15b,  0x15c,  0x5,    0x4,    0x3,    0x2,    0x15c,  0x15d,
      0x7,   0x45,   0x2,    0x2,    0x15d,  0x15e,  0x7,    0xe,    0x2,
      0x2,   0x15e,  0x15f,  0x5,    0xe,    0x8,    0x2,    0x15f,  0x160,
      0x7,   0x10,   0x2,    0x2,    0x160,  0x166,  0x3,    0x2,    0x2,
      0x2,   0x161,  0x162,  0x7,    0xe,    0x2,    0x2,    0x162,  0x163,
      0x5,   0xe,    0x8,    0x2,    0x163,  0x164,  0x7,    0x10,   0x2,
      0x2,   0x164,  0x166,  0x3,    0x2,    0x2,    0x2,    0x165,  0x14f,
      0x3,   0x2,    0x2,    0x2,    0x165,  0x150,  0x3,    0x2,    0x2,
      0x2,   0x165,  0x151,  0x3,    0x2,    0x2,    0x2,    0x165,  0x152,
      0x3,   0x2,    0x2,    0x2,    0x165,  0x153,  0x3,    0x2,    0x2,
      0x2,   0x165,  0x154,  0x3,    0x2,    0x2,    0x2,    0x165,  0x155,
      0x3,   0x2,    0x2,    0x2,    0x165,  0x156,  0x3,    0x2,    0x2,
      0x2,   0x165,  0x157,  0x3,    0x2,    0x2,    0x2,    0x165,  0x158,
      0x3,   0x2,    0x2,    0x2,    0x165,  0x159,  0x3,    0x2,    0x2,
      0x2,   0x165,  0x161,  0x3,    0x2,    0x2,    0x2,    0x166,  0x2f,
      0x3,   0x2,    0x2,    0x2,    0x167,  0x16a,  0x7,    0x69,   0x2,
      0x2,   0x168,  0x169,  0x7,    0x11,   0x2,    0x2,    0x169,  0x16b,
      0x5,   0x4,    0x3,    0x2,    0x16a,  0x168,  0x3,    0x2,    0x2,
      0x2,   0x16a,  0x16b,  0x3,    0x2,    0x2,    0x2,    0x16b,  0x16c,
      0x3,   0x2,    0x2,    0x2,    0x16c,  0x16d,  0x7,    0x12,   0x2,
      0x2,   0x16d,  0x16e,  0x5,    0xe,    0x8,    0x2,    0x16e,  0x31,
      0x3,   0x2,    0x2,    0x2,    0x16f,  0x170,  0x5,    0xe,    0x8,
      0x2,   0x170,  0x33,   0x3,    0x2,    0x2,    0x2,    0x171,  0x173,
      0x7,   0xe,    0x2,    0x2,    0x172,  0x174,  0x5,    0x32,   0x1a,
      0x2,   0x173,  0x172,  0x3,    0x2,    0x2,    0x2,    0x173,  0x174,
      0x3,   0x2,    0x2,    0x2,    0x174,  0x179,  0x3,    0x2,    0x2,
      0x2,   0x175,  0x176,  0x7,    0xf,    0x2,    0x2,    0x176,  0x178,
      0x5,   0x32,   0x1a,   0x2,    0x177,  0x175,  0x3,    0x2,    0x2,
      0x2,   0x178,  0x17b,  0x3,    0x2,    0x2,    0x2,    0x179,  0x177,
      0x3,   0x2,    0x2,    0x2,    0x179,  0x17a,  0x3,    0x2,    0x2,
      0x2,   0x17a,  0x17c,  0x3,    0x2,    0x2,    0x2,    0x17b,  0x179,
      0x3,   0x2,    0x2,    0x2,    0x17c,  0x17d,  0x7,    0x10,   0x2,
      0x2,   0x17d,  0x35,   0x3,    0x2,    0x2,    0x2,    0x17e,  0x17f,
      0x9,   0x7,    0x2,    0x2,    0x17f,  0x180,  0x5,    0x34,   0x1b,
      0x2,   0x180,  0x37,   0x3,    0x2,    0x2,    0x2,    0x181,  0x182,
      0x7,   0x69,   0x2,    0x2,    0x182,  0x183,  0x7,    0x11,   0x2,
      0x2,   0x183,  0x186,  0x5,    0x4,    0x3,    0x2,    0x184,  0x185,
      0x7,   0x12,   0x2,    0x2,    0x185,  0x187,  0x5,    0xe,    0x8,
      0x2,   0x186,  0x184,  0x3,    0x2,    0x2,    0x2,    0x186,  0x187,
      0x3,   0x2,    0x2,    0x2,    0x187,  0x39,   0x3,    0x2,    0x2,
      0x2,   0x188,  0x189,  0x5,    0x36,   0x1c,   0x2,    0x189,  0x3b,
      0x3,   0x2,    0x2,    0x2,    0x18a,  0x18b,  0x7,    0x69,   0x2,
      0x2,   0x18b,  0x18c,  0x7,    0x12,   0x2,    0x2,    0x18c,  0x18d,
      0x5,   0xe,    0x8,    0x2,    0x18d,  0x3d,   0x3,    0x2,    0x2,
      0x2,   0x18e,  0x18f,  0x7,    0x2e,   0x2,    0x2,    0x18f,  0x190,
      0x7,   0xe,    0x2,    0x2,    0x190,  0x191,  0x5,    0xe,    0x8,
      0x2,   0x191,  0x192,  0x7,    0x10,   0x2,    0x2,    0x192,  0x195,
      0x5,   0x4c,   0x27,   0x2,    0x193,  0x194,  0x7,    0x1c,   0x2,
      0x2,   0x194,  0x196,  0x5,    0x4c,   0x27,   0x2,    0x195,  0x193,
      0x3,   0x2,    0x2,    0x2,    0x195,  0x196,  0x3,    0x2,    0x2,
      0x2,   0x196,  0x3f,   0x3,    0x2,    0x2,    0x2,    0x197,  0x198,
      0x7,   0x26,   0x2,    0x2,    0x198,  0x199,  0x7,    0xe,    0x2,
      0x2,   0x199,  0x19a,  0x5,    0x30,   0x19,   0x2,    0x19a,  0x19b,
      0x7,   0x1d,   0x2,    0x2,    0x19b,  0x19c,  0x5,    0xe,    0x8,
      0x2,   0x19c,  0x19d,  0x7,    0x1d,   0x2,    0x2,    0x19d,  0x19e,
      0x5,   0x3c,   0x1f,   0x2,    0x19e,  0x19f,  0x7,    0x10,   0x2,
      0x2,   0x19f,  0x1a0,  0x5,    0x4c,   0x27,   0x2,    0x1a0,  0x41,
      0x3,   0x2,    0x2,    0x2,    0x1a1,  0x1a2,  0x7,    0x27,   0x2,
      0x2,   0x1a2,  0x1a3,  0x7,    0xe,    0x2,    0x2,    0x1a3,  0x1a4,
      0x5,   0xe,    0x8,    0x2,    0x1a4,  0x1a5,  0x7,    0x10,   0x2,
      0x2,   0x1a5,  0x1a6,  0x5,    0x4c,   0x27,   0x2,    0x1a6,  0x43,
      0x3,   0x2,    0x2,    0x2,    0x1a7,  0x1a8,  0x7,    0x32,   0x2,
      0x2,   0x1a8,  0x1a9,  0x5,    0xe,    0x8,    0x2,    0x1a9,  0x45,
      0x3,   0x2,    0x2,    0x2,    0x1aa,  0x1ab,  0x5,    0x38,   0x1d,
      0x2,   0x1ab,  0x1ac,  0x7,    0x1d,   0x2,    0x2,    0x1ac,  0x1ba,
      0x3,   0x2,    0x2,    0x2,    0x1ad,  0x1ae,  0x5,    0x3a,   0x1e,
      0x2,   0x1ae,  0x1af,  0x7,    0x1d,   0x2,    0x2,    0x1af,  0x1ba,
      0x3,   0x2,    0x2,    0x2,    0x1b0,  0x1b1,  0x5,    0x3c,   0x1f,
      0x2,   0x1b1,  0x1b2,  0x7,    0x1d,   0x2,    0x2,    0x1b2,  0x1ba,
      0x3,   0x2,    0x2,    0x2,    0x1b3,  0x1b4,  0x5,    0x44,   0x23,
      0x2,   0x1b4,  0x1b5,  0x7,    0x1d,   0x2,    0x2,    0x1b5,  0x1ba,
      0x3,   0x2,    0x2,    0x2,    0x1b6,  0x1ba,  0x5,    0x3e,   0x20,
      0x2,   0x1b7,  0x1ba,  0x5,    0x42,   0x22,   0x2,    0x1b8,  0x1ba,
      0x5,   0x40,   0x21,   0x2,    0x1b9,  0x1aa,  0x3,    0x2,    0x2,
      0x2,   0x1b9,  0x1ad,  0x3,    0x2,    0x2,    0x2,    0x1b9,  0x1b0,
      0x3,   0x2,    0x2,    0x2,    0x1b9,  0x1b3,  0x3,    0x2,    0x2,
      0x2,   0x1b9,  0x1b6,  0x3,    0x2,    0x2,    0x2,    0x1b9,  0x1b7,
      0x3,   0x2,    0x2,    0x2,    0x1b9,  0x1b8,  0x3,    0x2,    0x2,
      0x2,   0x1ba,  0x47,   0x3,    0x2,    0x2,    0x2,    0x1bb,  0x1bd,
      0x5,   0x46,   0x24,   0x2,    0x1bc,  0x1bb,  0x3,    0x2,    0x2,
      0x2,   0x1bd,  0x1c0,  0x3,    0x2,    0x2,    0x2,    0x1be,  0x1bc,
      0x3,   0x2,    0x2,    0x2,    0x1be,  0x1bf,  0x3,    0x2,    0x2,
      0x2,   0x1bf,  0x49,   0x3,    0x2,    0x2,    0x2,    0x1c0,  0x1be,
      0x3,   0x2,    0x2,    0x2,    0x1c1,  0x1c3,  0x7,    0x30,   0x2,
      0x2,   0x1c2,  0x1c1,  0x3,    0x2,    0x2,    0x2,    0x1c2,  0x1c3,
      0x3,   0x2,    0x2,    0x2,    0x1c3,  0x1c4,  0x3,    0x2,    0x2,
      0x2,   0x1c4,  0x1c5,  0x7,    0x4c,   0x2,    0x2,    0x1c5,  0x1c6,
      0x5,   0x48,   0x25,   0x2,    0x1c6,  0x1c7,  0x7,    0x1e,   0x2,
      0x2,   0x1c7,  0x4b,   0x3,    0x2,    0x2,    0x2,    0x1c8,  0x1cb,
      0x5,   0x46,   0x24,   0x2,    0x1c9,  0x1cb,  0x5,    0x4a,   0x26,
      0x2,   0x1ca,  0x1c8,  0x3,    0x2,    0x2,    0x2,    0x1ca,  0x1c9,
      0x3,   0x2,    0x2,    0x2,    0x1cb,  0x4d,   0x3,    0x2,    0x2,
      0x2,   0x1cc,  0x1cd,  0x5,    0x4a,   0x26,   0x2,    0x1cd,  0x4f,
      0x3,   0x2,    0x2,    0x2,    0x1ce,  0x1cf,  0x7,    0x1f,   0x2,
      0x2,   0x1cf,  0x1d0,  0x7,    0x68,   0x2,    0x2,    0x1d0,  0x51,
      0x3,   0x2,    0x2,    0x2,    0x1d1,  0x1d2,  0x7,    0x20,   0x2,
      0x2,   0x1d2,  0x1d3,  0x7,    0x68,   0x2,    0x2,    0x1d3,  0x53,
      0x3,   0x2,    0x2,    0x2,    0x1d4,  0x1d6,  0x7,    0x33,   0x2,
      0x2,   0x1d5,  0x1d4,  0x3,    0x2,    0x2,    0x2,    0x1d5,  0x1d6,
      0x3,   0x2,    0x2,    0x2,    0x1d6,  0x1d7,  0x3,    0x2,    0x2,
      0x2,   0x1d7,  0x1d8,  0x7,    0x21,   0x2,    0x2,    0x1d8,  0x1da,
      0x7,   0x68,   0x2,    0x2,    0x1d9,  0x1db,  0x5,    0x52,   0x2a,
      0x2,   0x1da,  0x1d9,  0x3,    0x2,    0x2,    0x2,    0x1da,  0x1db,
      0x3,   0x2,    0x2,    0x2,    0x1db,  0x1dd,  0x3,    0x2,    0x2,
      0x2,   0x1dc,  0x1de,  0x5,    0x50,   0x29,   0x2,    0x1dd,  0x1dc,
      0x3,   0x2,    0x2,    0x2,    0x1dd,  0x1de,  0x3,    0x2,    0x2,
      0x2,   0x1de,  0x1df,  0x3,    0x2,    0x2,    0x2,    0x1df,  0x1e0,
      0x7,   0x1d,   0x2,    0x2,    0x1e0,  0x55,   0x3,    0x2,    0x2,
      0x2,   0x1e1,  0x1e3,  0x7,    0x22,   0x2,    0x2,    0x1e2,  0x1e4,
      0x7,   0x25,   0x2,    0x2,    0x1e3,  0x1e2,  0x3,    0x2,    0x2,
      0x2,   0x1e3,  0x1e4,  0x3,    0x2,    0x2,    0x2,    0x1e4,  0x1e5,
      0x3,   0x2,    0x2,    0x2,    0x1e5,  0x1e6,  0x7,    0x24,   0x2,
      0x2,   0x1e6,  0x1e7,  0x7,    0x69,   0x2,    0x2,    0x1e7,  0x1e8,
      0x5,   0x6,    0x4,    0x2,    0x1e8,  0x1e9,  0x5,    0x8,    0x5,
      0x2,   0x1e9,  0x1ea,  0x7,    0x1d,   0x2,    0x2,    0x1ea,  0x57,
      0x3,   0x2,    0x2,    0x2,    0x1eb,  0x1f6,  0x7,    0x22,   0x2,
      0x2,   0x1ec,  0x1ee,  0x7,    0x2f,   0x2,    0x2,    0x1ed,  0x1ec,
      0x3,   0x2,    0x2,    0x2,    0x1ed,  0x1ee,  0x3,    0x2,    0x2,
      0x2,   0x1ee,  0x1ef,  0x3,    0x2,    0x2,    0x2,    0x1ef,  0x1f0,
      0x7,   0x23,   0x2,    0x2,    0x1f0,  0x1f2,  0x7,    0x68,   0x2,
      0x2,   0x1f1,  0x1ed,  0x3,    0x2,    0x2,    0x2,    0x1f1,  0x1f2,
      0x3,   0x2,    0x2,    0x2,    0x1f2,  0x1f7,  0x3,    0x2,    0x2,
      0x2,   0x1f3,  0x1f5,  0x7,    0x2d,   0x2,    0x2,    0x1f4,  0x1f3,
      0x3,   0x2,    0x2,    0x2,    0x1f4,  0x1f5,  0x3,    0x2,    0x2,
      0x2,   0x1f5,  0x1f7,  0x3,    0x2,    0x2,    0x2,    0x1f6,  0x1f1,
      0x3,   0x2,    0x2,    0x2,    0x1f6,  0x1f4,  0x3,    0x2,    0x2,
      0x2,   0x1f7,  0x1f8,  0x3,    0x2,    0x2,    0x2,    0x1f8,  0x1f9,
      0x7,   0x29,   0x2,    0x2,    0x1f9,  0x1fa,  0x7,    0x69,   0x2,
      0x2,   0x1fa,  0x1fb,  0x5,    0x6,    0x4,    0x2,    0x1fb,  0x1fc,
      0x5,   0x8,    0x5,    0x2,    0x1fc,  0x1fd,  0x7,    0x1d,   0x2,
      0x2,   0x1fd,  0x59,   0x3,    0x2,    0x2,    0x2,    0x1fe,  0x1ff,
      0x7,   0x22,   0x2,    0x2,    0x1ff,  0x200,  0x7,    0x2a,   0x2,
      0x2,   0x200,  0x201,  0x7,    0x69,   0x2,    0x2,    0x201,  0x202,
      0x5,   0x6,    0x4,    0x2,    0x202,  0x203,  0x5,    0x8,    0x5,
      0x2,   0x203,  0x204,  0x7,    0x1d,   0x2,    0x2,    0x204,  0x5b,
      0x3,   0x2,    0x2,    0x2,    0x205,  0x207,  0x7,    0x25,   0x2,
      0x2,   0x206,  0x205,  0x3,    0x2,    0x2,    0x2,    0x206,  0x207,
      0x3,   0x2,    0x2,    0x2,    0x207,  0x208,  0x3,    0x2,    0x2,
      0x2,   0x208,  0x209,  0x7,    0x24,   0x2,    0x2,    0x209,  0x20a,
      0x7,   0x69,   0x2,    0x2,    0x20a,  0x20b,  0x5,    0xc,    0x7,
      0x2,   0x20b,  0x20c,  0x5,    0x8,    0x5,    0x2,    0x20c,  0x20d,
      0x5,   0x4e,   0x28,   0x2,    0x20d,  0x5d,   0x3,    0x2,    0x2,
      0x2,   0x20e,  0x20f,  0x7,    0x29,   0x2,    0x2,    0x20f,  0x210,
      0x7,   0x69,   0x2,    0x2,    0x210,  0x211,  0x5,    0xc,    0x7,
      0x2,   0x211,  0x212,  0x5,    0x8,    0x5,    0x2,    0x212,  0x213,
      0x5,   0x4e,   0x28,   0x2,    0x213,  0x5f,   0x3,    0x2,    0x2,
      0x2,   0x214,  0x215,  0x7,    0x52,   0x2,    0x2,    0x215,  0x216,
      0x7,   0x69,   0x2,    0x2,    0x216,  0x217,  0x7,    0x12,   0x2,
      0x2,   0x217,  0x218,  0x7,    0x68,   0x2,    0x2,    0x218,  0x219,
      0x7,   0x1d,   0x2,    0x2,    0x219,  0x61,   0x3,    0x2,    0x2,
      0x2,   0x21a,  0x222,  0x5,    0x54,   0x2b,   0x2,    0x21b,  0x222,
      0x5,   0x5c,   0x2f,   0x2,    0x21c,  0x222,  0x5,    0x5e,   0x30,
      0x2,   0x21d,  0x222,  0x5,    0x58,   0x2d,   0x2,    0x21e,  0x222,
      0x5,   0x56,   0x2c,   0x2,    0x21f,  0x222,  0x5,    0x5a,   0x2e,
      0x2,   0x220,  0x222,  0x5,    0x60,   0x31,   0x2,    0x221,  0x21a,
      0x3,   0x2,    0x2,    0x2,    0x221,  0x21b,  0x3,    0x2,    0x2,
      0x2,   0x221,  0x21c,  0x3,    0x2,    0x2,    0x2,    0x221,  0x21d,
      0x3,   0x2,    0x2,    0x2,    0x221,  0x21e,  0x3,    0x2,    0x2,
      0x2,   0x221,  0x21f,  0x3,    0x2,    0x2,    0x2,    0x221,  0x220,
      0x3,   0x2,    0x2,    0x2,    0x222,  0x63,   0x3,    0x2,    0x2,
      0x2,   0x223,  0x224,  0x7,    0x31,   0x2,    0x2,    0x224,  0x225,
      0x7,   0x69,   0x2,    0x2,    0x225,  0x229,  0x7,    0x4c,   0x2,
      0x2,   0x226,  0x228,  0x5,    0x62,   0x32,   0x2,    0x227,  0x226,
      0x3,   0x2,    0x2,    0x2,    0x228,  0x22b,  0x3,    0x2,    0x2,
      0x2,   0x229,  0x227,  0x3,    0x2,    0x2,    0x2,    0x229,  0x22a,
      0x3,   0x2,    0x2,    0x2,    0x22a,  0x22c,  0x3,    0x2,    0x2,
      0x2,   0x22b,  0x229,  0x3,    0x2,    0x2,    0x2,    0x22c,  0x22d,
      0x7,   0x1e,   0x2,    0x2,    0x22d,  0x65,   0x3,    0x2,    0x2,
      0x2,   0x22e,  0x236,  0x5,    0x64,   0x33,   0x2,    0x22f,  0x231,
      0x5,   0x62,   0x32,   0x2,    0x230,  0x22f,  0x3,    0x2,    0x2,
      0x2,   0x231,  0x234,  0x3,    0x2,    0x2,    0x2,    0x232,  0x230,
      0x3,   0x2,    0x2,    0x2,    0x232,  0x233,  0x3,    0x2,    0x2,
      0x2,   0x233,  0x236,  0x3,    0x2,    0x2,    0x2,    0x234,  0x232,
      0x3,   0x2,    0x2,    0x2,    0x235,  0x22e,  0x3,    0x2,    0x2,
      0x2,   0x235,  0x232,  0x3,    0x2,    0x2,    0x2,    0x236,  0x67,
      0x3,   0x2,    0x2,    0x2,    0x32,   0x6e,   0x74,   0x7e,   0x82,
      0x87,  0x8b,   0x91,   0x9b,   0xa7,   0xb0,   0xba,   0xc5,   0xd0,
      0xdb,  0xe6,   0xf1,   0xfc,   0x10b,  0x10d,  0x118,  0x127,  0x129,
      0x139, 0x145,  0x14d,  0x165,  0x16a,  0x173,  0x179,  0x186,  0x195,
      0x1b9, 0x1be,  0x1c2,  0x1ca,  0x1d5,  0x1da,  0x1dd,  0x1e3,  0x1ed,
      0x1f1, 0x1f4,  0x1f6,  0x206,  0x221,  0x229,  0x232,  0x235,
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
