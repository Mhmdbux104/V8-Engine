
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
    setState(90);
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

tree::TerminalNode* CodeStubAssemblerParser::TypeContext::CONTEXT_TYPE() {
  return getToken(CodeStubAssemblerParser::CONTEXT_TYPE, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::TypeContext::BOOLEAN_TYPE() {
  return getToken(CodeStubAssemblerParser::BOOLEAN_TYPE, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::TypeContext::BOOL_TYPE() {
  return getToken(CodeStubAssemblerParser::BOOL_TYPE, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::TypeContext::NUMBER_TYPE() {
  return getToken(CodeStubAssemblerParser::NUMBER_TYPE, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::TypeContext::STRING_TYPE() {
  return getToken(CodeStubAssemblerParser::STRING_TYPE, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::TypeContext::SMI_TYPE() {
  return getToken(CodeStubAssemblerParser::SMI_TYPE, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::TypeContext::INT32_TYPE() {
  return getToken(CodeStubAssemblerParser::INT32_TYPE, 0);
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
    setState(92);
    _la = _input->LA(1);
    if (!(((((_la - 61) & ~0x3fULL) == 0) &&
           ((1ULL << (_la - 61)) &
            ((1ULL << (CodeStubAssemblerParser::VERBATIM_TYPE - 61)) |
             (1ULL << (CodeStubAssemblerParser::TAGGED_TYPE - 61)) |
             (1ULL << (CodeStubAssemblerParser::CONTEXT_TYPE - 61)) |
             (1ULL << (CodeStubAssemblerParser::OBJECT_TYPE - 61)) |
             (1ULL << (CodeStubAssemblerParser::STRING_TYPE - 61)) |
             (1ULL << (CodeStubAssemblerParser::INT32_TYPE - 61)) |
             (1ULL << (CodeStubAssemblerParser::NUMBER_TYPE - 61)) |
             (1ULL << (CodeStubAssemblerParser::SMI_TYPE - 61)) |
             (1ULL << (CodeStubAssemblerParser::BOOL_TYPE - 61)) |
             (1ULL << (CodeStubAssemblerParser::BOOLEAN_TYPE - 61)))) != 0))) {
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
    enterOuterAlt(_localctx, 1);
    setState(94);
    match(CodeStubAssemblerParser::T__11);
    setState(96);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (((((_la - 61) & ~0x3fULL) == 0) &&
         ((1ULL << (_la - 61)) &
          ((1ULL << (CodeStubAssemblerParser::VERBATIM_TYPE - 61)) |
           (1ULL << (CodeStubAssemblerParser::TAGGED_TYPE - 61)) |
           (1ULL << (CodeStubAssemblerParser::CONTEXT_TYPE - 61)) |
           (1ULL << (CodeStubAssemblerParser::OBJECT_TYPE - 61)) |
           (1ULL << (CodeStubAssemblerParser::STRING_TYPE - 61)) |
           (1ULL << (CodeStubAssemblerParser::INT32_TYPE - 61)) |
           (1ULL << (CodeStubAssemblerParser::NUMBER_TYPE - 61)) |
           (1ULL << (CodeStubAssemblerParser::SMI_TYPE - 61)) |
           (1ULL << (CodeStubAssemblerParser::BOOL_TYPE - 61)) |
           (1ULL << (CodeStubAssemblerParser::BOOLEAN_TYPE - 61)))) != 0)) {
      setState(95);
      type();
    }
    setState(102);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (_la == CodeStubAssemblerParser::T__12) {
      setState(98);
      match(CodeStubAssemblerParser::T__12);
      setState(99);
      type();
      setState(104);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(105);
    match(CodeStubAssemblerParser::T__13);

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- TypeOrVoidContext
//------------------------------------------------------------------

CodeStubAssemblerParser::TypeOrVoidContext::TypeOrVoidContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::TypeContext*
CodeStubAssemblerParser::TypeOrVoidContext::type() {
  return getRuleContext<CodeStubAssemblerParser::TypeContext>(0);
}

tree::TerminalNode* CodeStubAssemblerParser::TypeOrVoidContext::VOID_TYPE() {
  return getToken(CodeStubAssemblerParser::VOID_TYPE, 0);
}

size_t CodeStubAssemblerParser::TypeOrVoidContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleTypeOrVoid;
}

void CodeStubAssemblerParser::TypeOrVoidContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterTypeOrVoid(this);
}

void CodeStubAssemblerParser::TypeOrVoidContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitTypeOrVoid(this);
}

antlrcpp::Any CodeStubAssemblerParser::TypeOrVoidContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitTypeOrVoid(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::TypeOrVoidContext*
CodeStubAssemblerParser::typeOrVoid() {
  TypeOrVoidContext* _localctx =
      _tracker.createInstance<TypeOrVoidContext>(_ctx, getState());
  enterRule(_localctx, 6, CodeStubAssemblerParser::RuleTypeOrVoid);

  auto onExit = finally([=] { exitRule(); });
  try {
    setState(109);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case CodeStubAssemblerParser::VERBATIM_TYPE:
      case CodeStubAssemblerParser::TAGGED_TYPE:
      case CodeStubAssemblerParser::CONTEXT_TYPE:
      case CodeStubAssemblerParser::OBJECT_TYPE:
      case CodeStubAssemblerParser::STRING_TYPE:
      case CodeStubAssemblerParser::INT32_TYPE:
      case CodeStubAssemblerParser::NUMBER_TYPE:
      case CodeStubAssemblerParser::SMI_TYPE:
      case CodeStubAssemblerParser::BOOL_TYPE:
      case CodeStubAssemblerParser::BOOLEAN_TYPE: {
        enterOuterAlt(_localctx, 1);
        setState(107);
        type();
        break;
      }

      case CodeStubAssemblerParser::VOID_TYPE: {
        enterOuterAlt(_localctx, 2);
        setState(108);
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

//----------------- NonVoidIgnoreContext
//------------------------------------------------------------------

CodeStubAssemblerParser::NonVoidIgnoreContext::NonVoidIgnoreContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

tree::TerminalNode* CodeStubAssemblerParser::NonVoidIgnoreContext::VOID_TYPE() {
  return getToken(CodeStubAssemblerParser::VOID_TYPE, 0);
}

size_t CodeStubAssemblerParser::NonVoidIgnoreContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleNonVoidIgnore;
}

void CodeStubAssemblerParser::NonVoidIgnoreContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterNonVoidIgnore(this);
}

void CodeStubAssemblerParser::NonVoidIgnoreContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitNonVoidIgnore(this);
}

antlrcpp::Any CodeStubAssemblerParser::NonVoidIgnoreContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitNonVoidIgnore(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::NonVoidIgnoreContext*
CodeStubAssemblerParser::nonVoidIgnore() {
  NonVoidIgnoreContext* _localctx =
      _tracker.createInstance<NonVoidIgnoreContext>(_ctx, getState());
  enterRule(_localctx, 8, CodeStubAssemblerParser::RuleNonVoidIgnore);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(111);
    match(CodeStubAssemblerParser::T__11);
    setState(112);
    match(CodeStubAssemblerParser::VOID_TYPE);
    setState(113);
    match(CodeStubAssemblerParser::T__13);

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
  enterRule(_localctx, 10, CodeStubAssemblerParser::RuleParameter);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(115);
    match(CodeStubAssemblerParser::IDENTIFIER);
    setState(118);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CodeStubAssemblerParser::T__14) {
      setState(116);
      match(CodeStubAssemblerParser::T__14);
      setState(117);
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
  enterRule(_localctx, 12, CodeStubAssemblerParser::RuleParameterList);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(120);
    match(CodeStubAssemblerParser::T__11);
    setState(122);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CodeStubAssemblerParser::IDENTIFIER) {
      setState(121);
      parameter();
    }
    setState(128);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (_la == CodeStubAssemblerParser::T__12) {
      setState(124);
      match(CodeStubAssemblerParser::T__12);
      setState(125);
      parameter();
      setState(130);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(131);
    match(CodeStubAssemblerParser::T__13);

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
  enterRule(_localctx, 14, CodeStubAssemblerParser::RuleExpression);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(133);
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
  enterRule(_localctx, 16, CodeStubAssemblerParser::RuleAssignmentExpression);

  auto onExit = finally([=] { exitRule(); });
  try {
    setState(143);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
        _input, 6, _ctx)) {
      case 1: {
        enterOuterAlt(_localctx, 1);
        setState(135);
        conditionalExpression();
        break;
      }

      case 2: {
        enterOuterAlt(_localctx, 2);
        setState(136);
        match(CodeStubAssemblerParser::IDENTIFIER);
        setState(137);
        match(CodeStubAssemblerParser::T__15);
        setState(138);
        assignmentExpression();
        break;
      }

      case 3: {
        enterOuterAlt(_localctx, 3);
        setState(139);
        match(CodeStubAssemblerParser::IDENTIFIER);
        setState(140);
        assignmentOperator();
        setState(141);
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
  enterRule(_localctx, 18, CodeStubAssemblerParser::RuleConditionalExpression);

  auto onExit = finally([=] { exitRule(); });
  try {
    setState(152);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
        _input, 7, _ctx)) {
      case 1: {
        enterOuterAlt(_localctx, 1);
        setState(145);
        logicalORExpression(0);
        break;
      }

      case 2: {
        enterOuterAlt(_localctx, 2);
        setState(146);
        logicalORExpression(0);
        setState(147);
        match(CodeStubAssemblerParser::T__16);
        setState(148);
        assignmentExpression();
        setState(149);
        match(CodeStubAssemblerParser::T__14);
        setState(150);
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
  size_t startState = 20;
  enterRecursionRule(_localctx, 20,
                     CodeStubAssemblerParser::RuleLogicalORExpression,
                     precedence);

  auto onExit = finally([=] { unrollRecursionContexts(parentContext); });
  try {
    size_t alt;
    enterOuterAlt(_localctx, 1);
    setState(155);
    logicalANDExpression(0);
    _ctx->stop = _input->LT(-1);
    setState(162);
    _errHandler->sync(this);
    alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 8,
                                                                     _ctx);
    while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER) {
      if (alt == 1) {
        if (!_parseListeners.empty()) triggerExitRuleEvent();
        previousContext = _localctx;
        _localctx = _tracker.createInstance<LogicalORExpressionContext>(
            parentContext, parentState);
        pushNewRecursionContext(_localctx, startState, RuleLogicalORExpression);
        setState(157);

        if (!(precpred(_ctx, 1)))
          throw FailedPredicateException(this, "precpred(_ctx, 1)");
        setState(158);
        match(CodeStubAssemblerParser::T__17);
        setState(159);
        logicalANDExpression(0);
      }
      setState(164);
      _errHandler->sync(this);
      alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input,
                                                                       8, _ctx);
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
  size_t startState = 22;
  enterRecursionRule(_localctx, 22,
                     CodeStubAssemblerParser::RuleLogicalANDExpression,
                     precedence);

  auto onExit = finally([=] { unrollRecursionContexts(parentContext); });
  try {
    size_t alt;
    enterOuterAlt(_localctx, 1);
    setState(166);
    bitwiseORExpression(0);
    _ctx->stop = _input->LT(-1);
    setState(173);
    _errHandler->sync(this);
    alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 9,
                                                                     _ctx);
    while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER) {
      if (alt == 1) {
        if (!_parseListeners.empty()) triggerExitRuleEvent();
        previousContext = _localctx;
        _localctx = _tracker.createInstance<LogicalANDExpressionContext>(
            parentContext, parentState);
        pushNewRecursionContext(_localctx, startState,
                                RuleLogicalANDExpression);
        setState(168);

        if (!(precpred(_ctx, 1)))
          throw FailedPredicateException(this, "precpred(_ctx, 1)");
        setState(169);
        match(CodeStubAssemblerParser::T__18);
        setState(170);
        bitwiseORExpression(0);
      }
      setState(175);
      _errHandler->sync(this);
      alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input,
                                                                       9, _ctx);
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
  size_t startState = 24;
  enterRecursionRule(_localctx, 24,
                     CodeStubAssemblerParser::RuleBitwiseORExpression,
                     precedence);

  auto onExit = finally([=] { unrollRecursionContexts(parentContext); });
  try {
    size_t alt;
    enterOuterAlt(_localctx, 1);
    setState(177);
    bitwiseXORExpression(0);
    _ctx->stop = _input->LT(-1);
    setState(184);
    _errHandler->sync(this);
    alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 10,
                                                                     _ctx);
    while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER) {
      if (alt == 1) {
        if (!_parseListeners.empty()) triggerExitRuleEvent();
        previousContext = _localctx;
        _localctx = _tracker.createInstance<BitwiseORExpressionContext>(
            parentContext, parentState);
        pushNewRecursionContext(_localctx, startState, RuleBitwiseORExpression);
        setState(179);

        if (!(precpred(_ctx, 1)))
          throw FailedPredicateException(this, "precpred(_ctx, 1)");
        setState(180);
        match(CodeStubAssemblerParser::T__19);
        setState(181);
        bitwiseXORExpression(0);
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
  size_t startState = 26;
  enterRecursionRule(_localctx, 26,
                     CodeStubAssemblerParser::RuleBitwiseXORExpression,
                     precedence);

  auto onExit = finally([=] { unrollRecursionContexts(parentContext); });
  try {
    size_t alt;
    enterOuterAlt(_localctx, 1);
    setState(188);
    bitwiseANDExpression(0);
    _ctx->stop = _input->LT(-1);
    setState(195);
    _errHandler->sync(this);
    alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 11,
                                                                     _ctx);
    while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER) {
      if (alt == 1) {
        if (!_parseListeners.empty()) triggerExitRuleEvent();
        previousContext = _localctx;
        _localctx = _tracker.createInstance<BitwiseXORExpressionContext>(
            parentContext, parentState);
        pushNewRecursionContext(_localctx, startState,
                                RuleBitwiseXORExpression);
        setState(190);

        if (!(precpred(_ctx, 1)))
          throw FailedPredicateException(this, "precpred(_ctx, 1)");
        setState(191);
        match(CodeStubAssemblerParser::T__20);
        setState(192);
        bitwiseANDExpression(0);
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
  size_t startState = 28;
  enterRecursionRule(_localctx, 28,
                     CodeStubAssemblerParser::RuleBitwiseANDExpression,
                     precedence);

  auto onExit = finally([=] { unrollRecursionContexts(parentContext); });
  try {
    size_t alt;
    enterOuterAlt(_localctx, 1);
    setState(199);
    equalityExpression();
    _ctx->stop = _input->LT(-1);
    setState(206);
    _errHandler->sync(this);
    alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 12,
                                                                     _ctx);
    while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER) {
      if (alt == 1) {
        if (!_parseListeners.empty()) triggerExitRuleEvent();
        previousContext = _localctx;
        _localctx = _tracker.createInstance<BitwiseANDExpressionContext>(
            parentContext, parentState);
        pushNewRecursionContext(_localctx, startState,
                                RuleBitwiseANDExpression);
        setState(201);

        if (!(precpred(_ctx, 1)))
          throw FailedPredicateException(this, "precpred(_ctx, 1)");
        setState(202);
        match(CodeStubAssemblerParser::T__21);
        setState(203);
        equalityExpression();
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

tree::TerminalNode*
CodeStubAssemblerParser::EqualityExpressionContext::EQUAL() {
  return getToken(CodeStubAssemblerParser::EQUAL, 0);
}

CodeStubAssemblerParser::EqualityExpressionContext*
CodeStubAssemblerParser::EqualityExpressionContext::equalityExpression() {
  return getRuleContext<CodeStubAssemblerParser::EqualityExpressionContext>(0);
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
  EqualityExpressionContext* _localctx =
      _tracker.createInstance<EqualityExpressionContext>(_ctx, getState());
  enterRule(_localctx, 30, CodeStubAssemblerParser::RuleEqualityExpression);

  auto onExit = finally([=] { exitRule(); });
  try {
    setState(218);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
        _input, 13, _ctx)) {
      case 1: {
        enterOuterAlt(_localctx, 1);
        setState(209);
        relationalExpression(0);
        break;
      }

      case 2: {
        enterOuterAlt(_localctx, 2);
        setState(210);
        relationalExpression(0);
        setState(211);
        match(CodeStubAssemblerParser::EQUAL);
        setState(212);
        equalityExpression();
        break;
      }

      case 3: {
        enterOuterAlt(_localctx, 3);
        setState(214);
        relationalExpression(0);
        setState(215);
        match(CodeStubAssemblerParser::NOT_EQUAL);
        setState(216);
        equalityExpression();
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
  size_t startState = 32;
  enterRecursionRule(_localctx, 32,
                     CodeStubAssemblerParser::RuleRelationalExpression,
                     precedence);

  auto onExit = finally([=] { unrollRecursionContexts(parentContext); });
  try {
    size_t alt;
    enterOuterAlt(_localctx, 1);
    setState(221);
    shiftExpression(0);
    _ctx->stop = _input->LT(-1);
    setState(237);
    _errHandler->sync(this);
    alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 15,
                                                                     _ctx);
    while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER) {
      if (alt == 1) {
        if (!_parseListeners.empty()) triggerExitRuleEvent();
        previousContext = _localctx;
        setState(235);
        _errHandler->sync(this);
        switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
            _input, 14, _ctx)) {
          case 1: {
            _localctx = _tracker.createInstance<RelationalExpressionContext>(
                parentContext, parentState);
            pushNewRecursionContext(_localctx, startState,
                                    RuleRelationalExpression);
            setState(223);

            if (!(precpred(_ctx, 4)))
              throw FailedPredicateException(this, "precpred(_ctx, 4)");
            setState(224);
            match(CodeStubAssemblerParser::LESS_THAN);
            setState(225);
            shiftExpression(0);
            break;
          }

          case 2: {
            _localctx = _tracker.createInstance<RelationalExpressionContext>(
                parentContext, parentState);
            pushNewRecursionContext(_localctx, startState,
                                    RuleRelationalExpression);
            setState(226);

            if (!(precpred(_ctx, 3)))
              throw FailedPredicateException(this, "precpred(_ctx, 3)");
            setState(227);
            match(CodeStubAssemblerParser::LESS_THAN_EQUAL);
            setState(228);
            shiftExpression(0);
            break;
          }

          case 3: {
            _localctx = _tracker.createInstance<RelationalExpressionContext>(
                parentContext, parentState);
            pushNewRecursionContext(_localctx, startState,
                                    RuleRelationalExpression);
            setState(229);

            if (!(precpred(_ctx, 2)))
              throw FailedPredicateException(this, "precpred(_ctx, 2)");
            setState(230);
            match(CodeStubAssemblerParser::GREATER_THAN);
            setState(231);
            shiftExpression(0);
            break;
          }

          case 4: {
            _localctx = _tracker.createInstance<RelationalExpressionContext>(
                parentContext, parentState);
            pushNewRecursionContext(_localctx, startState,
                                    RuleRelationalExpression);
            setState(232);

            if (!(precpred(_ctx, 1)))
              throw FailedPredicateException(this, "precpred(_ctx, 1)");
            setState(233);
            match(CodeStubAssemblerParser::GREATER_THAN_EQUAL);
            setState(234);
            shiftExpression(0);
            break;
          }
        }
      }
      setState(239);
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
  size_t startState = 34;
  enterRecursionRule(_localctx, 34,
                     CodeStubAssemblerParser::RuleShiftExpression, precedence);

  auto onExit = finally([=] { unrollRecursionContexts(parentContext); });
  try {
    size_t alt;
    enterOuterAlt(_localctx, 1);
    setState(241);
    additiveExpression(0);
    _ctx->stop = _input->LT(-1);
    setState(254);
    _errHandler->sync(this);
    alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 17,
                                                                     _ctx);
    while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER) {
      if (alt == 1) {
        if (!_parseListeners.empty()) triggerExitRuleEvent();
        previousContext = _localctx;
        setState(252);
        _errHandler->sync(this);
        switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
            _input, 16, _ctx)) {
          case 1: {
            _localctx = _tracker.createInstance<ShiftExpressionContext>(
                parentContext, parentState);
            pushNewRecursionContext(_localctx, startState, RuleShiftExpression);
            setState(243);

            if (!(precpred(_ctx, 3)))
              throw FailedPredicateException(this, "precpred(_ctx, 3)");
            setState(244);
            match(CodeStubAssemblerParser::SHIFT_RIGHT);
            setState(245);
            additiveExpression(0);
            break;
          }

          case 2: {
            _localctx = _tracker.createInstance<ShiftExpressionContext>(
                parentContext, parentState);
            pushNewRecursionContext(_localctx, startState, RuleShiftExpression);
            setState(246);

            if (!(precpred(_ctx, 2)))
              throw FailedPredicateException(this, "precpred(_ctx, 2)");
            setState(247);
            match(CodeStubAssemblerParser::SHIFT_LEFT);
            setState(248);
            additiveExpression(0);
            break;
          }

          case 3: {
            _localctx = _tracker.createInstance<ShiftExpressionContext>(
                parentContext, parentState);
            pushNewRecursionContext(_localctx, startState, RuleShiftExpression);
            setState(249);

            if (!(precpred(_ctx, 1)))
              throw FailedPredicateException(this, "precpred(_ctx, 1)");
            setState(250);
            match(CodeStubAssemblerParser::SHIFT_RIGHT_ARITHMETIC);
            setState(251);
            additiveExpression(0);
            break;
          }
        }
      }
      setState(256);
      _errHandler->sync(this);
      alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
          _input, 17, _ctx);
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
  size_t startState = 36;
  enterRecursionRule(_localctx, 36,
                     CodeStubAssemblerParser::RuleAdditiveExpression,
                     precedence);

  auto onExit = finally([=] { unrollRecursionContexts(parentContext); });
  try {
    size_t alt;
    enterOuterAlt(_localctx, 1);
    setState(258);
    multiplicativeExpression(0);
    _ctx->stop = _input->LT(-1);
    setState(268);
    _errHandler->sync(this);
    alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 19,
                                                                     _ctx);
    while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER) {
      if (alt == 1) {
        if (!_parseListeners.empty()) triggerExitRuleEvent();
        previousContext = _localctx;
        setState(266);
        _errHandler->sync(this);
        switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
            _input, 18, _ctx)) {
          case 1: {
            _localctx = _tracker.createInstance<AdditiveExpressionContext>(
                parentContext, parentState);
            pushNewRecursionContext(_localctx, startState,
                                    RuleAdditiveExpression);
            setState(260);

            if (!(precpred(_ctx, 2)))
              throw FailedPredicateException(this, "precpred(_ctx, 2)");
            setState(261);
            match(CodeStubAssemblerParser::PLUS);
            setState(262);
            multiplicativeExpression(0);
            break;
          }

          case 2: {
            _localctx = _tracker.createInstance<AdditiveExpressionContext>(
                parentContext, parentState);
            pushNewRecursionContext(_localctx, startState,
                                    RuleAdditiveExpression);
            setState(263);

            if (!(precpred(_ctx, 1)))
              throw FailedPredicateException(this, "precpred(_ctx, 1)");
            setState(264);
            match(CodeStubAssemblerParser::MINUS);
            setState(265);
            multiplicativeExpression(0);
            break;
          }
        }
      }
      setState(270);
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
  size_t startState = 38;
  enterRecursionRule(_localctx, 38,
                     CodeStubAssemblerParser::RuleMultiplicativeExpression,
                     precedence);

  auto onExit = finally([=] { unrollRecursionContexts(parentContext); });
  try {
    size_t alt;
    enterOuterAlt(_localctx, 1);
    setState(272);
    unaryExpression();
    _ctx->stop = _input->LT(-1);
    setState(285);
    _errHandler->sync(this);
    alt = getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(_input, 21,
                                                                     _ctx);
    while (alt != 2 && alt != atn::ATN::INVALID_ALT_NUMBER) {
      if (alt == 1) {
        if (!_parseListeners.empty()) triggerExitRuleEvent();
        previousContext = _localctx;
        setState(283);
        _errHandler->sync(this);
        switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
            _input, 20, _ctx)) {
          case 1: {
            _localctx =
                _tracker.createInstance<MultiplicativeExpressionContext>(
                    parentContext, parentState);
            pushNewRecursionContext(_localctx, startState,
                                    RuleMultiplicativeExpression);
            setState(274);

            if (!(precpred(_ctx, 3)))
              throw FailedPredicateException(this, "precpred(_ctx, 3)");
            setState(275);
            match(CodeStubAssemblerParser::MULTIPLY);
            setState(276);
            unaryExpression();
            break;
          }

          case 2: {
            _localctx =
                _tracker.createInstance<MultiplicativeExpressionContext>(
                    parentContext, parentState);
            pushNewRecursionContext(_localctx, startState,
                                    RuleMultiplicativeExpression);
            setState(277);

            if (!(precpred(_ctx, 2)))
              throw FailedPredicateException(this, "precpred(_ctx, 2)");
            setState(278);
            match(CodeStubAssemblerParser::DIVIDE);
            setState(279);
            unaryExpression();
            break;
          }

          case 3: {
            _localctx =
                _tracker.createInstance<MultiplicativeExpressionContext>(
                    parentContext, parentState);
            pushNewRecursionContext(_localctx, startState,
                                    RuleMultiplicativeExpression);
            setState(280);

            if (!(precpred(_ctx, 1)))
              throw FailedPredicateException(this, "precpred(_ctx, 1)");
            setState(281);
            match(CodeStubAssemblerParser::MODULO);
            setState(282);
            unaryExpression();
            break;
          }
        }
      }
      setState(287);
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

CodeStubAssemblerParser::PrimaryExpressionContext*
CodeStubAssemblerParser::UnaryExpressionContext::primaryExpression() {
  return getRuleContext<CodeStubAssemblerParser::PrimaryExpressionContext>(0);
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
  enterRule(_localctx, 40, CodeStubAssemblerParser::RuleUnaryExpression);

  auto onExit = finally([=] { exitRule(); });
  try {
    setState(301);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case CodeStubAssemblerParser::T__11:
      case CodeStubAssemblerParser::CAST:
      case CodeStubAssemblerParser::TRUE:
      case CodeStubAssemblerParser::FALSE:
      case CodeStubAssemblerParser::UNDEFINED:
      case CodeStubAssemblerParser::NULL_OBJECT:
      case CodeStubAssemblerParser::STRING_LITERAL:
      case CodeStubAssemblerParser::IDENTIFIER:
      case CodeStubAssemblerParser::DECIMAL_LITERAL: {
        enterOuterAlt(_localctx, 1);
        setState(288);
        primaryExpression();
        break;
      }

      case CodeStubAssemblerParser::INCREMENT: {
        enterOuterAlt(_localctx, 2);
        setState(289);
        match(CodeStubAssemblerParser::INCREMENT);
        setState(290);
        unaryExpression();
        break;
      }

      case CodeStubAssemblerParser::DECREMENT: {
        enterOuterAlt(_localctx, 3);
        setState(291);
        match(CodeStubAssemblerParser::DECREMENT);
        setState(292);
        unaryExpression();
        break;
      }

      case CodeStubAssemblerParser::PLUS: {
        enterOuterAlt(_localctx, 4);
        setState(293);
        match(CodeStubAssemblerParser::PLUS);
        setState(294);
        unaryExpression();
        break;
      }

      case CodeStubAssemblerParser::MINUS: {
        enterOuterAlt(_localctx, 5);
        setState(295);
        match(CodeStubAssemblerParser::MINUS);
        setState(296);
        unaryExpression();
        break;
      }

      case CodeStubAssemblerParser::BITWISE_NOT: {
        enterOuterAlt(_localctx, 6);
        setState(297);
        match(CodeStubAssemblerParser::BITWISE_NOT);
        setState(298);
        unaryExpression();
        break;
      }

      case CodeStubAssemblerParser::NOT: {
        enterOuterAlt(_localctx, 7);
        setState(299);
        match(CodeStubAssemblerParser::NOT);
        setState(300);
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

//----------------- PrimaryExpressionContext
//------------------------------------------------------------------

CodeStubAssemblerParser::PrimaryExpressionContext::PrimaryExpressionContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::FunctionCallContext*
CodeStubAssemblerParser::PrimaryExpressionContext::functionCall() {
  return getRuleContext<CodeStubAssemblerParser::FunctionCallContext>(0);
}

tree::TerminalNode*
CodeStubAssemblerParser::PrimaryExpressionContext::IDENTIFIER() {
  return getToken(CodeStubAssemblerParser::IDENTIFIER, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::PrimaryExpressionContext::TRUE() {
  return getToken(CodeStubAssemblerParser::TRUE, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::PrimaryExpressionContext::FALSE() {
  return getToken(CodeStubAssemblerParser::FALSE, 0);
}

tree::TerminalNode*
CodeStubAssemblerParser::PrimaryExpressionContext::UNDEFINED() {
  return getToken(CodeStubAssemblerParser::UNDEFINED, 0);
}

tree::TerminalNode*
CodeStubAssemblerParser::PrimaryExpressionContext::NULL_OBJECT() {
  return getToken(CodeStubAssemblerParser::NULL_OBJECT, 0);
}

tree::TerminalNode*
CodeStubAssemblerParser::PrimaryExpressionContext::DECIMAL_LITERAL() {
  return getToken(CodeStubAssemblerParser::DECIMAL_LITERAL, 0);
}

tree::TerminalNode*
CodeStubAssemblerParser::PrimaryExpressionContext::STRING_LITERAL() {
  return getToken(CodeStubAssemblerParser::STRING_LITERAL, 0);
}

tree::TerminalNode* CodeStubAssemblerParser::PrimaryExpressionContext::CAST() {
  return getToken(CodeStubAssemblerParser::CAST, 0);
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
  enterRule(_localctx, 42, CodeStubAssemblerParser::RulePrimaryExpression);

  auto onExit = finally([=] { exitRule(); });
  try {
    setState(323);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
        _input, 23, _ctx)) {
      case 1: {
        enterOuterAlt(_localctx, 1);
        setState(303);
        functionCall();
        break;
      }

      case 2: {
        enterOuterAlt(_localctx, 2);
        setState(304);
        match(CodeStubAssemblerParser::IDENTIFIER);
        break;
      }

      case 3: {
        enterOuterAlt(_localctx, 3);
        setState(305);
        match(CodeStubAssemblerParser::TRUE);
        break;
      }

      case 4: {
        enterOuterAlt(_localctx, 4);
        setState(306);
        match(CodeStubAssemblerParser::FALSE);
        break;
      }

      case 5: {
        enterOuterAlt(_localctx, 5);
        setState(307);
        match(CodeStubAssemblerParser::UNDEFINED);
        break;
      }

      case 6: {
        enterOuterAlt(_localctx, 6);
        setState(308);
        match(CodeStubAssemblerParser::NULL_OBJECT);
        break;
      }

      case 7: {
        enterOuterAlt(_localctx, 7);
        setState(309);
        match(CodeStubAssemblerParser::DECIMAL_LITERAL);
        break;
      }

      case 8: {
        enterOuterAlt(_localctx, 8);
        setState(310);
        match(CodeStubAssemblerParser::STRING_LITERAL);
        break;
      }

      case 9: {
        enterOuterAlt(_localctx, 9);
        setState(311);
        match(CodeStubAssemblerParser::CAST);
        setState(312);
        match(CodeStubAssemblerParser::LESS_THAN);
        setState(313);
        type();
        setState(314);
        match(CodeStubAssemblerParser::GREATER_THAN);
        setState(315);
        match(CodeStubAssemblerParser::T__11);
        setState(316);
        expression();
        setState(317);
        match(CodeStubAssemblerParser::T__13);
        break;
      }

      case 10: {
        enterOuterAlt(_localctx, 10);
        setState(319);
        match(CodeStubAssemblerParser::T__11);
        setState(320);
        expression();
        setState(321);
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
  enterRule(_localctx, 44, CodeStubAssemblerParser::RuleForInitialization);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(325);
    match(CodeStubAssemblerParser::IDENTIFIER);
    setState(328);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CodeStubAssemblerParser::T__14) {
      setState(326);
      match(CodeStubAssemblerParser::T__14);
      setState(327);
      type();
    }
    setState(330);
    match(CodeStubAssemblerParser::T__15);
    setState(331);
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
  enterRule(_localctx, 46, CodeStubAssemblerParser::RuleArgument);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(333);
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
  enterRule(_localctx, 48, CodeStubAssemblerParser::RuleArgumentList);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(335);
    match(CodeStubAssemblerParser::T__11);
    setState(337);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if ((((_la & ~0x3fULL) == 0) &&
         ((1ULL << _la) & ((1ULL << CodeStubAssemblerParser::T__11) |
                           (1ULL << CodeStubAssemblerParser::CAST) |
                           (1ULL << CodeStubAssemblerParser::TRUE) |
                           (1ULL << CodeStubAssemblerParser::FALSE) |
                           (1ULL << CodeStubAssemblerParser::UNDEFINED) |
                           (1ULL << CodeStubAssemblerParser::NULL_OBJECT) |
                           (1ULL << CodeStubAssemblerParser::PLUS) |
                           (1ULL << CodeStubAssemblerParser::MINUS) |
                           (1ULL << CodeStubAssemblerParser::INCREMENT) |
                           (1ULL << CodeStubAssemblerParser::DECREMENT) |
                           (1ULL << CodeStubAssemblerParser::NOT) |
                           (1ULL << CodeStubAssemblerParser::BITWISE_NOT))) !=
             0) ||
        ((((_la - 72) & ~0x3fULL) == 0) &&
         ((1ULL << (_la - 72)) &
          ((1ULL << (CodeStubAssemblerParser::STRING_LITERAL - 72)) |
           (1ULL << (CodeStubAssemblerParser::IDENTIFIER - 72)) |
           (1ULL << (CodeStubAssemblerParser::DECIMAL_LITERAL - 72)))) != 0)) {
      setState(336);
      argument();
    }
    setState(343);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (_la == CodeStubAssemblerParser::T__12) {
      setState(339);
      match(CodeStubAssemblerParser::T__12);
      setState(340);
      argument();
      setState(345);
      _errHandler->sync(this);
      _la = _input->LA(1);
    }
    setState(346);
    match(CodeStubAssemblerParser::T__13);

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- FunctionCallContext
//------------------------------------------------------------------

CodeStubAssemblerParser::FunctionCallContext::FunctionCallContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

tree::TerminalNode* CodeStubAssemblerParser::FunctionCallContext::IDENTIFIER() {
  return getToken(CodeStubAssemblerParser::IDENTIFIER, 0);
}

CodeStubAssemblerParser::ArgumentListContext*
CodeStubAssemblerParser::FunctionCallContext::argumentList() {
  return getRuleContext<CodeStubAssemblerParser::ArgumentListContext>(0);
}

size_t CodeStubAssemblerParser::FunctionCallContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleFunctionCall;
}

void CodeStubAssemblerParser::FunctionCallContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterFunctionCall(this);
}

void CodeStubAssemblerParser::FunctionCallContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitFunctionCall(this);
}

antlrcpp::Any CodeStubAssemblerParser::FunctionCallContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitFunctionCall(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::FunctionCallContext*
CodeStubAssemblerParser::functionCall() {
  FunctionCallContext* _localctx =
      _tracker.createInstance<FunctionCallContext>(_ctx, getState());
  enterRule(_localctx, 50, CodeStubAssemblerParser::RuleFunctionCall);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(348);
    match(CodeStubAssemblerParser::IDENTIFIER);
    setState(349);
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
  enterRule(_localctx, 52, CodeStubAssemblerParser::RuleVariableDeclaration);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(351);
    match(CodeStubAssemblerParser::IDENTIFIER);
    setState(352);
    match(CodeStubAssemblerParser::T__14);
    setState(353);
    type();
    setState(356);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CodeStubAssemblerParser::T__15) {
      setState(354);
      match(CodeStubAssemblerParser::T__15);
      setState(355);
      expression();
    }

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- FunctionCallStatementContext
//------------------------------------------------------------------

CodeStubAssemblerParser::FunctionCallStatementContext::
    FunctionCallStatementContext(ParserRuleContext* parent,
                                 size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::FunctionCallContext*
CodeStubAssemblerParser::FunctionCallStatementContext::functionCall() {
  return getRuleContext<CodeStubAssemblerParser::FunctionCallContext>(0);
}

CodeStubAssemblerParser::NonVoidIgnoreContext*
CodeStubAssemblerParser::FunctionCallStatementContext::nonVoidIgnore() {
  return getRuleContext<CodeStubAssemblerParser::NonVoidIgnoreContext>(0);
}

size_t CodeStubAssemblerParser::FunctionCallStatementContext::getRuleIndex()
    const {
  return CodeStubAssemblerParser::RuleFunctionCallStatement;
}

void CodeStubAssemblerParser::FunctionCallStatementContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr)
    parserListener->enterFunctionCallStatement(this);
}

void CodeStubAssemblerParser::FunctionCallStatementContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr)
    parserListener->exitFunctionCallStatement(this);
}

antlrcpp::Any CodeStubAssemblerParser::FunctionCallStatementContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitFunctionCallStatement(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::FunctionCallStatementContext*
CodeStubAssemblerParser::functionCallStatement() {
  FunctionCallStatementContext* _localctx =
      _tracker.createInstance<FunctionCallStatementContext>(_ctx, getState());
  enterRule(_localctx, 54, CodeStubAssemblerParser::RuleFunctionCallStatement);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(359);
    _errHandler->sync(this);

    _la = _input->LA(1);
    if (_la == CodeStubAssemblerParser::T__11) {
      setState(358);
      nonVoidIgnore();
    }
    setState(361);
    functionCall();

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
  enterRule(_localctx, 56, CodeStubAssemblerParser::RuleAssignment);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(363);
    match(CodeStubAssemblerParser::IDENTIFIER);
    setState(364);
    match(CodeStubAssemblerParser::T__15);
    setState(365);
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
  enterRule(_localctx, 58, CodeStubAssemblerParser::RuleIfStatement);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(367);
    match(CodeStubAssemblerParser::IF);
    setState(368);
    match(CodeStubAssemblerParser::T__11);
    setState(369);
    expression();
    setState(370);
    match(CodeStubAssemblerParser::T__13);
    setState(371);
    statementBlock();
    setState(374);
    _errHandler->sync(this);

    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
        _input, 29, _ctx)) {
      case 1: {
        setState(372);
        match(CodeStubAssemblerParser::T__22);
        setState(373);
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
  enterRule(_localctx, 60, CodeStubAssemblerParser::RuleForLoop);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(376);
    match(CodeStubAssemblerParser::FOR);
    setState(377);
    match(CodeStubAssemblerParser::T__11);
    setState(378);
    forInitialization();
    setState(379);
    match(CodeStubAssemblerParser::T__23);
    setState(380);
    expression();
    setState(381);
    match(CodeStubAssemblerParser::T__23);
    setState(382);
    assignment();
    setState(383);
    match(CodeStubAssemblerParser::T__13);
    setState(384);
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
  enterRule(_localctx, 62, CodeStubAssemblerParser::RuleReturnStatement);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(386);
    match(CodeStubAssemblerParser::RETURN);
    setState(387);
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

CodeStubAssemblerParser::FunctionCallStatementContext*
CodeStubAssemblerParser::StatementContext::functionCallStatement() {
  return getRuleContext<CodeStubAssemblerParser::FunctionCallStatementContext>(
      0);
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
  enterRule(_localctx, 64, CodeStubAssemblerParser::RuleStatement);

  auto onExit = finally([=] { exitRule(); });
  try {
    setState(403);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
        _input, 30, _ctx)) {
      case 1: {
        enterOuterAlt(_localctx, 1);
        setState(389);
        variableDeclaration();
        setState(390);
        match(CodeStubAssemblerParser::T__23);
        break;
      }

      case 2: {
        enterOuterAlt(_localctx, 2);
        setState(392);
        functionCallStatement();
        setState(393);
        match(CodeStubAssemblerParser::T__23);
        break;
      }

      case 3: {
        enterOuterAlt(_localctx, 3);
        setState(395);
        assignment();
        setState(396);
        match(CodeStubAssemblerParser::T__23);
        break;
      }

      case 4: {
        enterOuterAlt(_localctx, 4);
        setState(398);
        returnStatement();
        setState(399);
        match(CodeStubAssemblerParser::T__23);
        break;
      }

      case 5: {
        enterOuterAlt(_localctx, 5);
        setState(401);
        ifStatement();
        break;
      }

      case 6: {
        enterOuterAlt(_localctx, 6);
        setState(402);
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
  enterRule(_localctx, 66, CodeStubAssemblerParser::RuleStatementList);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(408);
    _errHandler->sync(this);
    _la = _input->LA(1);
    while (((((_la - 12) & ~0x3fULL) == 0) &&
            ((1ULL << (_la - 12)) &
             ((1ULL << (CodeStubAssemblerParser::T__11 - 12)) |
              (1ULL << (CodeStubAssemblerParser::FOR - 12)) |
              (1ULL << (CodeStubAssemblerParser::IF - 12)) |
              (1ULL << (CodeStubAssemblerParser::RETURN - 12)) |
              (1ULL << (CodeStubAssemblerParser::IDENTIFIER - 12)))) != 0)) {
      setState(405);
      statement();
      setState(410);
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

tree::TerminalNode*
CodeStubAssemblerParser::StatementScopeContext::BLOCK_BEGIN() {
  return getToken(CodeStubAssemblerParser::BLOCK_BEGIN, 0);
}

tree::TerminalNode*
CodeStubAssemblerParser::StatementScopeContext::DEFERRED_BLOCK_BEGIN() {
  return getToken(CodeStubAssemblerParser::DEFERRED_BLOCK_BEGIN, 0);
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
  enterRule(_localctx, 68, CodeStubAssemblerParser::RuleStatementScope);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(411);
    _la = _input->LA(1);
    if (!(_la == CodeStubAssemblerParser::BLOCK_BEGIN

          || _la == CodeStubAssemblerParser::DEFERRED_BLOCK_BEGIN)) {
      _errHandler->recoverInline(this);
    } else {
      _errHandler->reportMatch(this);
      consume();
    }
    setState(412);
    statementList();
    setState(413);
    match(CodeStubAssemblerParser::T__24);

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
  enterRule(_localctx, 70, CodeStubAssemblerParser::RuleStatementBlock);

  auto onExit = finally([=] { exitRule(); });
  try {
    setState(417);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case CodeStubAssemblerParser::T__11:
      case CodeStubAssemblerParser::FOR:
      case CodeStubAssemblerParser::IF:
      case CodeStubAssemblerParser::RETURN:
      case CodeStubAssemblerParser::IDENTIFIER: {
        enterOuterAlt(_localctx, 1);
        setState(415);
        statement();
        break;
      }

      case CodeStubAssemblerParser::BLOCK_BEGIN:
      case CodeStubAssemblerParser::DEFERRED_BLOCK_BEGIN: {
        enterOuterAlt(_localctx, 2);
        setState(416);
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

//----------------- FunctionBodyContext
//------------------------------------------------------------------

CodeStubAssemblerParser::FunctionBodyContext::FunctionBodyContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

CodeStubAssemblerParser::StatementScopeContext*
CodeStubAssemblerParser::FunctionBodyContext::statementScope() {
  return getRuleContext<CodeStubAssemblerParser::StatementScopeContext>(0);
}

size_t CodeStubAssemblerParser::FunctionBodyContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleFunctionBody;
}

void CodeStubAssemblerParser::FunctionBodyContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterFunctionBody(this);
}

void CodeStubAssemblerParser::FunctionBodyContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitFunctionBody(this);
}

antlrcpp::Any CodeStubAssemblerParser::FunctionBodyContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitFunctionBody(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::FunctionBodyContext*
CodeStubAssemblerParser::functionBody() {
  FunctionBodyContext* _localctx =
      _tracker.createInstance<FunctionBodyContext>(_ctx, getState());
  enterRule(_localctx, 72, CodeStubAssemblerParser::RuleFunctionBody);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(419);
    statementScope();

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

CodeStubAssemblerParser::TypeOrVoidContext*
CodeStubAssemblerParser::ExternalBuiltinContext::typeOrVoid() {
  return getRuleContext<CodeStubAssemblerParser::TypeOrVoidContext>(0);
}

tree::TerminalNode*
CodeStubAssemblerParser::ExternalBuiltinContext::IDENTIFIER() {
  return getToken(CodeStubAssemblerParser::IDENTIFIER, 0);
}

CodeStubAssemblerParser::TypeListContext*
CodeStubAssemblerParser::ExternalBuiltinContext::typeList() {
  return getRuleContext<CodeStubAssemblerParser::TypeListContext>(0);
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
  enterRule(_localctx, 74, CodeStubAssemblerParser::RuleExternalBuiltin);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(421);
    match(CodeStubAssemblerParser::T__25);
    setState(422);
    match(CodeStubAssemblerParser::BUILTIN);
    setState(423);
    typeOrVoid();
    setState(424);
    match(CodeStubAssemblerParser::IDENTIFIER);
    setState(425);
    typeList();
    setState(426);
    match(CodeStubAssemblerParser::T__23);

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- ExternalFunctionContext
//------------------------------------------------------------------

CodeStubAssemblerParser::ExternalFunctionContext::ExternalFunctionContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

tree::TerminalNode*
CodeStubAssemblerParser::ExternalFunctionContext::FUNCTION() {
  return getToken(CodeStubAssemblerParser::FUNCTION, 0);
}

CodeStubAssemblerParser::TypeOrVoidContext*
CodeStubAssemblerParser::ExternalFunctionContext::typeOrVoid() {
  return getRuleContext<CodeStubAssemblerParser::TypeOrVoidContext>(0);
}

tree::TerminalNode*
CodeStubAssemblerParser::ExternalFunctionContext::IDENTIFIER() {
  return getToken(CodeStubAssemblerParser::IDENTIFIER, 0);
}

CodeStubAssemblerParser::TypeListContext*
CodeStubAssemblerParser::ExternalFunctionContext::typeList() {
  return getRuleContext<CodeStubAssemblerParser::TypeListContext>(0);
}

size_t CodeStubAssemblerParser::ExternalFunctionContext::getRuleIndex() const {
  return CodeStubAssemblerParser::RuleExternalFunction;
}

void CodeStubAssemblerParser::ExternalFunctionContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterExternalFunction(this);
}

void CodeStubAssemblerParser::ExternalFunctionContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitExternalFunction(this);
}

antlrcpp::Any CodeStubAssemblerParser::ExternalFunctionContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitExternalFunction(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::ExternalFunctionContext*
CodeStubAssemblerParser::externalFunction() {
  ExternalFunctionContext* _localctx =
      _tracker.createInstance<ExternalFunctionContext>(_ctx, getState());
  enterRule(_localctx, 76, CodeStubAssemblerParser::RuleExternalFunction);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(428);
    match(CodeStubAssemblerParser::T__25);
    setState(429);
    match(CodeStubAssemblerParser::FUNCTION);
    setState(430);
    typeOrVoid();
    setState(431);
    match(CodeStubAssemblerParser::IDENTIFIER);
    setState(432);
    typeList();
    setState(433);
    match(CodeStubAssemblerParser::T__23);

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

CodeStubAssemblerParser::TypeOrVoidContext*
CodeStubAssemblerParser::BuiltinDeclarationContext::typeOrVoid() {
  return getRuleContext<CodeStubAssemblerParser::TypeOrVoidContext>(0);
}

tree::TerminalNode*
CodeStubAssemblerParser::BuiltinDeclarationContext::IDENTIFIER() {
  return getToken(CodeStubAssemblerParser::IDENTIFIER, 0);
}

CodeStubAssemblerParser::ParameterListContext*
CodeStubAssemblerParser::BuiltinDeclarationContext::parameterList() {
  return getRuleContext<CodeStubAssemblerParser::ParameterListContext>(0);
}

CodeStubAssemblerParser::FunctionBodyContext*
CodeStubAssemblerParser::BuiltinDeclarationContext::functionBody() {
  return getRuleContext<CodeStubAssemblerParser::FunctionBodyContext>(0);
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
  enterRule(_localctx, 78, CodeStubAssemblerParser::RuleBuiltinDeclaration);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(435);
    match(CodeStubAssemblerParser::BUILTIN);
    setState(436);
    typeOrVoid();
    setState(437);
    match(CodeStubAssemblerParser::IDENTIFIER);
    setState(438);
    parameterList();
    setState(439);
    functionBody();

  } catch (RecognitionException& e) {
    _errHandler->reportError(this, e);
    _localctx->exception = std::current_exception();
    _errHandler->recover(this, _localctx->exception);
  }

  return _localctx;
}

//----------------- FunctionDeclarationContext
//------------------------------------------------------------------

CodeStubAssemblerParser::FunctionDeclarationContext::FunctionDeclarationContext(
    ParserRuleContext* parent, size_t invokingState)
    : ParserRuleContext(parent, invokingState) {}

tree::TerminalNode*
CodeStubAssemblerParser::FunctionDeclarationContext::FUNCTION() {
  return getToken(CodeStubAssemblerParser::FUNCTION, 0);
}

CodeStubAssemblerParser::TypeOrVoidContext*
CodeStubAssemblerParser::FunctionDeclarationContext::typeOrVoid() {
  return getRuleContext<CodeStubAssemblerParser::TypeOrVoidContext>(0);
}

tree::TerminalNode*
CodeStubAssemblerParser::FunctionDeclarationContext::IDENTIFIER() {
  return getToken(CodeStubAssemblerParser::IDENTIFIER, 0);
}

CodeStubAssemblerParser::ParameterListContext*
CodeStubAssemblerParser::FunctionDeclarationContext::parameterList() {
  return getRuleContext<CodeStubAssemblerParser::ParameterListContext>(0);
}

CodeStubAssemblerParser::FunctionBodyContext*
CodeStubAssemblerParser::FunctionDeclarationContext::functionBody() {
  return getRuleContext<CodeStubAssemblerParser::FunctionBodyContext>(0);
}

size_t CodeStubAssemblerParser::FunctionDeclarationContext::getRuleIndex()
    const {
  return CodeStubAssemblerParser::RuleFunctionDeclaration;
}

void CodeStubAssemblerParser::FunctionDeclarationContext::enterRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->enterFunctionDeclaration(this);
}

void CodeStubAssemblerParser::FunctionDeclarationContext::exitRule(
    tree::ParseTreeListener* listener) {
  auto parserListener = dynamic_cast<CodeStubAssemblerListener*>(listener);
  if (parserListener != nullptr) parserListener->exitFunctionDeclaration(this);
}

antlrcpp::Any CodeStubAssemblerParser::FunctionDeclarationContext::accept(
    tree::ParseTreeVisitor* visitor) {
  if (auto parserVisitor = dynamic_cast<CodeStubAssemblerVisitor*>(visitor))
    return parserVisitor->visitFunctionDeclaration(this);
  else
    return visitor->visitChildren(this);
}

CodeStubAssemblerParser::FunctionDeclarationContext*
CodeStubAssemblerParser::functionDeclaration() {
  FunctionDeclarationContext* _localctx =
      _tracker.createInstance<FunctionDeclarationContext>(_ctx, getState());
  enterRule(_localctx, 80, CodeStubAssemblerParser::RuleFunctionDeclaration);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(441);
    match(CodeStubAssemblerParser::FUNCTION);
    setState(442);
    typeOrVoid();
    setState(443);
    match(CodeStubAssemblerParser::IDENTIFIER);
    setState(444);
    parameterList();
    setState(445);
    functionBody();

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
  enterRule(_localctx, 82, CodeStubAssemblerParser::RuleVerbatimDeclaration);

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(447);
    match(CodeStubAssemblerParser::VERBATIM_TYPE);
    setState(448);
    match(CodeStubAssemblerParser::IDENTIFIER);
    setState(449);
    match(CodeStubAssemblerParser::T__15);
    setState(450);
    match(CodeStubAssemblerParser::STRING_LITERAL);
    setState(451);
    match(CodeStubAssemblerParser::T__23);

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

CodeStubAssemblerParser::BuiltinDeclarationContext*
CodeStubAssemblerParser::DeclarationContext::builtinDeclaration() {
  return getRuleContext<CodeStubAssemblerParser::BuiltinDeclarationContext>(0);
}

CodeStubAssemblerParser::FunctionDeclarationContext*
CodeStubAssemblerParser::DeclarationContext::functionDeclaration() {
  return getRuleContext<CodeStubAssemblerParser::FunctionDeclarationContext>(0);
}

CodeStubAssemblerParser::ExternalFunctionContext*
CodeStubAssemblerParser::DeclarationContext::externalFunction() {
  return getRuleContext<CodeStubAssemblerParser::ExternalFunctionContext>(0);
}

CodeStubAssemblerParser::ExternalBuiltinContext*
CodeStubAssemblerParser::DeclarationContext::externalBuiltin() {
  return getRuleContext<CodeStubAssemblerParser::ExternalBuiltinContext>(0);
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
  enterRule(_localctx, 84, CodeStubAssemblerParser::RuleDeclaration);

  auto onExit = finally([=] { exitRule(); });
  try {
    setState(458);
    _errHandler->sync(this);
    switch (getInterpreter<atn::ParserATNSimulator>()->adaptivePredict(
        _input, 33, _ctx)) {
      case 1: {
        enterOuterAlt(_localctx, 1);
        setState(453);
        builtinDeclaration();
        break;
      }

      case 2: {
        enterOuterAlt(_localctx, 2);
        setState(454);
        functionDeclaration();
        break;
      }

      case 3: {
        enterOuterAlt(_localctx, 3);
        setState(455);
        externalFunction();
        break;
      }

      case 4: {
        enterOuterAlt(_localctx, 4);
        setState(456);
        externalBuiltin();
        break;
      }

      case 5: {
        enterOuterAlt(_localctx, 5);
        setState(457);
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
  enterRule(_localctx, 86, CodeStubAssemblerParser::RuleModuleDeclaration);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    enterOuterAlt(_localctx, 1);
    setState(460);
    match(CodeStubAssemblerParser::MODULE);
    setState(461);
    match(CodeStubAssemblerParser::IDENTIFIER);
    setState(462);
    match(CodeStubAssemblerParser::BLOCK_BEGIN);
    setState(464);
    _errHandler->sync(this);
    _la = _input->LA(1);
    do {
      setState(463);
      declaration();
      setState(466);
      _errHandler->sync(this);
      _la = _input->LA(1);
    } while ((((_la & ~0x3fULL) == 0) &&
              ((1ULL << _la) &
               ((1ULL << CodeStubAssemblerParser::T__25) |
                (1ULL << CodeStubAssemblerParser::BUILTIN) |
                (1ULL << CodeStubAssemblerParser::FUNCTION) |
                (1ULL << CodeStubAssemblerParser::VERBATIM_TYPE))) != 0));
    setState(468);
    match(CodeStubAssemblerParser::T__24);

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
  enterRule(_localctx, 88, CodeStubAssemblerParser::RuleFile);
  size_t _la = 0;

  auto onExit = finally([=] { exitRule(); });
  try {
    setState(476);
    _errHandler->sync(this);
    switch (_input->LA(1)) {
      case CodeStubAssemblerParser::MODULE: {
        enterOuterAlt(_localctx, 1);
        setState(470);
        moduleDeclaration();
        break;
      }

      case CodeStubAssemblerParser::T__25:
      case CodeStubAssemblerParser::BUILTIN:
      case CodeStubAssemblerParser::FUNCTION:
      case CodeStubAssemblerParser::VERBATIM_TYPE: {
        enterOuterAlt(_localctx, 2);
        setState(472);
        _errHandler->sync(this);
        _la = _input->LA(1);
        do {
          setState(471);
          declaration();
          setState(474);
          _errHandler->sync(this);
          _la = _input->LA(1);
        } while ((((_la & ~0x3fULL) == 0) &&
                  ((1ULL << _la) &
                   ((1ULL << CodeStubAssemblerParser::T__25) |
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

bool CodeStubAssemblerParser::sempred(RuleContext* context, size_t ruleIndex,
                                      size_t predicateIndex) {
  switch (ruleIndex) {
    case 10:
      return logicalORExpressionSempred(
          dynamic_cast<LogicalORExpressionContext*>(context), predicateIndex);
    case 11:
      return logicalANDExpressionSempred(
          dynamic_cast<LogicalANDExpressionContext*>(context), predicateIndex);
    case 12:
      return bitwiseORExpressionSempred(
          dynamic_cast<BitwiseORExpressionContext*>(context), predicateIndex);
    case 13:
      return bitwiseXORExpressionSempred(
          dynamic_cast<BitwiseXORExpressionContext*>(context), predicateIndex);
    case 14:
      return bitwiseANDExpressionSempred(
          dynamic_cast<BitwiseANDExpressionContext*>(context), predicateIndex);
    case 16:
      return relationalExpressionSempred(
          dynamic_cast<RelationalExpressionContext*>(context), predicateIndex);
    case 17:
      return shiftExpressionSempred(
          dynamic_cast<ShiftExpressionContext*>(context), predicateIndex);
    case 18:
      return additiveExpressionSempred(
          dynamic_cast<AdditiveExpressionContext*>(context), predicateIndex);
    case 19:
      return multiplicativeExpressionSempred(
          dynamic_cast<MultiplicativeExpressionContext*>(context),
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

bool CodeStubAssemblerParser::relationalExpressionSempred(
    RelationalExpressionContext* _localctx, size_t predicateIndex) {
  switch (predicateIndex) {
    case 5:
      return precpred(_ctx, 4);
    case 6:
      return precpred(_ctx, 3);
    case 7:
      return precpred(_ctx, 2);
    case 8:
      return precpred(_ctx, 1);

    default:
      break;
  }
  return true;
}

bool CodeStubAssemblerParser::shiftExpressionSempred(
    ShiftExpressionContext* _localctx, size_t predicateIndex) {
  switch (predicateIndex) {
    case 9:
      return precpred(_ctx, 3);
    case 10:
      return precpred(_ctx, 2);
    case 11:
      return precpred(_ctx, 1);

    default:
      break;
  }
  return true;
}

bool CodeStubAssemblerParser::additiveExpressionSempred(
    AdditiveExpressionContext* _localctx, size_t predicateIndex) {
  switch (predicateIndex) {
    case 12:
      return precpred(_ctx, 2);
    case 13:
      return precpred(_ctx, 1);

    default:
      break;
  }
  return true;
}

bool CodeStubAssemblerParser::multiplicativeExpressionSempred(
    MultiplicativeExpressionContext* _localctx, size_t predicateIndex) {
  switch (predicateIndex) {
    case 14:
      return precpred(_ctx, 3);
    case 15:
      return precpred(_ctx, 2);
    case 16:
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
    "typeOrVoid",
    "nonVoidIgnore",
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
    "primaryExpression",
    "forInitialization",
    "argument",
    "argumentList",
    "functionCall",
    "variableDeclaration",
    "functionCallStatement",
    "assignment",
    "ifStatement",
    "forLoop",
    "returnStatement",
    "statement",
    "statementList",
    "statementScope",
    "statementBlock",
    "functionBody",
    "externalBuiltin",
    "externalFunction",
    "builtinDeclaration",
    "functionDeclaration",
    "verbatimDeclaration",
    "declaration",
    "moduleDeclaration",
    "file"};

std::vector<std::string> CodeStubAssemblerParser::_literalNames = {
    "",         "'*='",       "'/='",        "'%='",
    "'+='",     "'-='",       "'<<='",       "'>>='",
    "'>>>='",   "'&='",       "'^='",        "'|='",
    "'('",      "','",        "')'",         "':'",
    "'='",      "'?'",        "'||'",        "'&&'",
    "'|'",      "'^'",        "'&'",         "'else'",
    "';'",      "'}'",        "'extern'",    "'builtin'",
    "'for'",    "'cast'",     "'function'",  "'if'",
    "'module'", "'return'",   "'is-live'",   "'is-not-live'",
    "'true'",   "'false'",    "'undefined'", "'null'",
    "'+'",      "'-'",        "'*'",         "'/'",
    "'%'",      "'=='",       "'!='",        "'<'",
    "'<='",     "'>'",        "'>='",        "'<<'",
    "'>>'",     "'>>>'",      "'{'",         "'{-'",
    "'++'",     "'--'",       "'!'",         "'~'",
    "'void'",   "'verbatim'", "'tagged'",    "'Context'",
    "'Object'", "'decimal'",  "'String'",    "'int32'",
    "'number'", "'smi'",      "'bool'",      "'Boolean'"};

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
    "BUILTIN",
    "FOR",
    "CAST",
    "FUNCTION",
    "IF",
    "MODULE",
    "RETURN",
    "LIVE",
    "NOT_LIVE",
    "TRUE",
    "FALSE",
    "UNDEFINED",
    "NULL_OBJECT",
    "PLUS",
    "MINUS",
    "MULTIPLY",
    "DIVIDE",
    "MODULO",
    "EQUAL",
    "NOT_EQUAL",
    "LESS_THAN",
    "LESS_THAN_EQUAL",
    "GREATER_THAN",
    "GREATER_THAN_EQUAL",
    "SHIFT_LEFT",
    "SHIFT_RIGHT",
    "SHIFT_RIGHT_ARITHMETIC",
    "BLOCK_BEGIN",
    "DEFERRED_BLOCK_BEGIN",
    "INCREMENT",
    "DECREMENT",
    "NOT",
    "BITWISE_NOT",
    "VOID_TYPE",
    "VERBATIM_TYPE",
    "TAGGED_TYPE",
    "CONTEXT_TYPE",
    "OBJECT_TYPE",
    "DECIMAL_TYPE",
    "STRING_TYPE",
    "INT32_TYPE",
    "NUMBER_TYPE",
    "SMI_TYPE",
    "BOOL_TYPE",
    "BOOLEAN_TYPE",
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
      0x3,   0x4e,   0x1e1,  0x4,    0x2,    0x9,    0x2,    0x4,    0x3,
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
      0x2e,  0x9,    0x2e,   0x3,    0x2,    0x3,    0x2,    0x3,    0x3,
      0x3,   0x3,    0x3,    0x4,    0x3,    0x4,    0x5,    0x4,    0x63,
      0xa,   0x4,    0x3,    0x4,    0x3,    0x4,    0x7,    0x4,    0x67,
      0xa,   0x4,    0xc,    0x4,    0xe,    0x4,    0x6a,   0xb,    0x4,
      0x3,   0x4,    0x3,    0x4,    0x3,    0x5,    0x3,    0x5,    0x5,
      0x5,   0x70,   0xa,    0x5,    0x3,    0x6,    0x3,    0x6,    0x3,
      0x6,   0x3,    0x6,    0x3,    0x7,    0x3,    0x7,    0x3,    0x7,
      0x5,   0x7,    0x79,   0xa,    0x7,    0x3,    0x8,    0x3,    0x8,
      0x5,   0x8,    0x7d,   0xa,    0x8,    0x3,    0x8,    0x3,    0x8,
      0x7,   0x8,    0x81,   0xa,    0x8,    0xc,    0x8,    0xe,    0x8,
      0x84,  0xb,    0x8,    0x3,    0x8,    0x3,    0x8,    0x3,    0x9,
      0x3,   0x9,    0x3,    0xa,    0x3,    0xa,    0x3,    0xa,    0x3,
      0xa,   0x3,    0xa,    0x3,    0xa,    0x3,    0xa,    0x3,    0xa,
      0x5,   0xa,    0x92,   0xa,    0xa,    0x3,    0xb,    0x3,    0xb,
      0x3,   0xb,    0x3,    0xb,    0x3,    0xb,    0x3,    0xb,    0x3,
      0xb,   0x5,    0xb,    0x9b,   0xa,    0xb,    0x3,    0xc,    0x3,
      0xc,   0x3,    0xc,    0x3,    0xc,    0x3,    0xc,    0x3,    0xc,
      0x7,   0xc,    0xa3,   0xa,    0xc,    0xc,    0xc,    0xe,    0xc,
      0xa6,  0xb,    0xc,    0x3,    0xd,    0x3,    0xd,    0x3,    0xd,
      0x3,   0xd,    0x3,    0xd,    0x3,    0xd,    0x7,    0xd,    0xae,
      0xa,   0xd,    0xc,    0xd,    0xe,    0xd,    0xb1,   0xb,    0xd,
      0x3,   0xe,    0x3,    0xe,    0x3,    0xe,    0x3,    0xe,    0x3,
      0xe,   0x3,    0xe,    0x7,    0xe,    0xb9,   0xa,    0xe,    0xc,
      0xe,   0xe,    0xe,    0xbc,   0xb,    0xe,    0x3,    0xf,    0x3,
      0xf,   0x3,    0xf,    0x3,    0xf,    0x3,    0xf,    0x3,    0xf,
      0x7,   0xf,    0xc4,   0xa,    0xf,    0xc,    0xf,    0xe,    0xf,
      0xc7,  0xb,    0xf,    0x3,    0x10,   0x3,    0x10,   0x3,    0x10,
      0x3,   0x10,   0x3,    0x10,   0x3,    0x10,   0x7,    0x10,   0xcf,
      0xa,   0x10,   0xc,    0x10,   0xe,    0x10,   0xd2,   0xb,    0x10,
      0x3,   0x11,   0x3,    0x11,   0x3,    0x11,   0x3,    0x11,   0x3,
      0x11,  0x3,    0x11,   0x3,    0x11,   0x3,    0x11,   0x3,    0x11,
      0x5,   0x11,   0xdd,   0xa,    0x11,   0x3,    0x12,   0x3,    0x12,
      0x3,   0x12,   0x3,    0x12,   0x3,    0x12,   0x3,    0x12,   0x3,
      0x12,  0x3,    0x12,   0x3,    0x12,   0x3,    0x12,   0x3,    0x12,
      0x3,   0x12,   0x3,    0x12,   0x3,    0x12,   0x3,    0x12,   0x7,
      0x12,  0xee,   0xa,    0x12,   0xc,    0x12,   0xe,    0x12,   0xf1,
      0xb,   0x12,   0x3,    0x13,   0x3,    0x13,   0x3,    0x13,   0x3,
      0x13,  0x3,    0x13,   0x3,    0x13,   0x3,    0x13,   0x3,    0x13,
      0x3,   0x13,   0x3,    0x13,   0x3,    0x13,   0x3,    0x13,   0x7,
      0x13,  0xff,   0xa,    0x13,   0xc,    0x13,   0xe,    0x13,   0x102,
      0xb,   0x13,   0x3,    0x14,   0x3,    0x14,   0x3,    0x14,   0x3,
      0x14,  0x3,    0x14,   0x3,    0x14,   0x3,    0x14,   0x3,    0x14,
      0x3,   0x14,   0x7,    0x14,   0x10d,  0xa,    0x14,   0xc,    0x14,
      0xe,   0x14,   0x110,  0xb,    0x14,   0x3,    0x15,   0x3,    0x15,
      0x3,   0x15,   0x3,    0x15,   0x3,    0x15,   0x3,    0x15,   0x3,
      0x15,  0x3,    0x15,   0x3,    0x15,   0x3,    0x15,   0x3,    0x15,
      0x3,   0x15,   0x7,    0x15,   0x11e,  0xa,    0x15,   0xc,    0x15,
      0xe,   0x15,   0x121,  0xb,    0x15,   0x3,    0x16,   0x3,    0x16,
      0x3,   0x16,   0x3,    0x16,   0x3,    0x16,   0x3,    0x16,   0x3,
      0x16,  0x3,    0x16,   0x3,    0x16,   0x3,    0x16,   0x3,    0x16,
      0x3,   0x16,   0x3,    0x16,   0x5,    0x16,   0x130,  0xa,    0x16,
      0x3,   0x17,   0x3,    0x17,   0x3,    0x17,   0x3,    0x17,   0x3,
      0x17,  0x3,    0x17,   0x3,    0x17,   0x3,    0x17,   0x3,    0x17,
      0x3,   0x17,   0x3,    0x17,   0x3,    0x17,   0x3,    0x17,   0x3,
      0x17,  0x3,    0x17,   0x3,    0x17,   0x3,    0x17,   0x3,    0x17,
      0x3,   0x17,   0x3,    0x17,   0x5,    0x17,   0x146,  0xa,    0x17,
      0x3,   0x18,   0x3,    0x18,   0x3,    0x18,   0x5,    0x18,   0x14b,
      0xa,   0x18,   0x3,    0x18,   0x3,    0x18,   0x3,    0x18,   0x3,
      0x19,  0x3,    0x19,   0x3,    0x1a,   0x3,    0x1a,   0x5,    0x1a,
      0x154, 0xa,    0x1a,   0x3,    0x1a,   0x3,    0x1a,   0x7,    0x1a,
      0x158, 0xa,    0x1a,   0xc,    0x1a,   0xe,    0x1a,   0x15b,  0xb,
      0x1a,  0x3,    0x1a,   0x3,    0x1a,   0x3,    0x1b,   0x3,    0x1b,
      0x3,   0x1b,   0x3,    0x1c,   0x3,    0x1c,   0x3,    0x1c,   0x3,
      0x1c,  0x3,    0x1c,   0x5,    0x1c,   0x167,  0xa,    0x1c,   0x3,
      0x1d,  0x5,    0x1d,   0x16a,  0xa,    0x1d,   0x3,    0x1d,   0x3,
      0x1d,  0x3,    0x1e,   0x3,    0x1e,   0x3,    0x1e,   0x3,    0x1e,
      0x3,   0x1f,   0x3,    0x1f,   0x3,    0x1f,   0x3,    0x1f,   0x3,
      0x1f,  0x3,    0x1f,   0x3,    0x1f,   0x5,    0x1f,   0x179,  0xa,
      0x1f,  0x3,    0x20,   0x3,    0x20,   0x3,    0x20,   0x3,    0x20,
      0x3,   0x20,   0x3,    0x20,   0x3,    0x20,   0x3,    0x20,   0x3,
      0x20,  0x3,    0x20,   0x3,    0x21,   0x3,    0x21,   0x3,    0x21,
      0x3,   0x22,   0x3,    0x22,   0x3,    0x22,   0x3,    0x22,   0x3,
      0x22,  0x3,    0x22,   0x3,    0x22,   0x3,    0x22,   0x3,    0x22,
      0x3,   0x22,   0x3,    0x22,   0x3,    0x22,   0x3,    0x22,   0x3,
      0x22,  0x5,    0x22,   0x196,  0xa,    0x22,   0x3,    0x23,   0x7,
      0x23,  0x199,  0xa,    0x23,   0xc,    0x23,   0xe,    0x23,   0x19c,
      0xb,   0x23,   0x3,    0x24,   0x3,    0x24,   0x3,    0x24,   0x3,
      0x24,  0x3,    0x25,   0x3,    0x25,   0x5,    0x25,   0x1a4,  0xa,
      0x25,  0x3,    0x26,   0x3,    0x26,   0x3,    0x27,   0x3,    0x27,
      0x3,   0x27,   0x3,    0x27,   0x3,    0x27,   0x3,    0x27,   0x3,
      0x27,  0x3,    0x28,   0x3,    0x28,   0x3,    0x28,   0x3,    0x28,
      0x3,   0x28,   0x3,    0x28,   0x3,    0x28,   0x3,    0x29,   0x3,
      0x29,  0x3,    0x29,   0x3,    0x29,   0x3,    0x29,   0x3,    0x29,
      0x3,   0x2a,   0x3,    0x2a,   0x3,    0x2a,   0x3,    0x2a,   0x3,
      0x2a,  0x3,    0x2a,   0x3,    0x2b,   0x3,    0x2b,   0x3,    0x2b,
      0x3,   0x2b,   0x3,    0x2b,   0x3,    0x2b,   0x3,    0x2c,   0x3,
      0x2c,  0x3,    0x2c,   0x3,    0x2c,   0x3,    0x2c,   0x5,    0x2c,
      0x1cd, 0xa,    0x2c,   0x3,    0x2d,   0x3,    0x2d,   0x3,    0x2d,
      0x3,   0x2d,   0x6,    0x2d,   0x1d3,  0xa,    0x2d,   0xd,    0x2d,
      0xe,   0x2d,   0x1d4,  0x3,    0x2d,   0x3,    0x2d,   0x3,    0x2e,
      0x3,   0x2e,   0x6,    0x2e,   0x1db,  0xa,    0x2e,   0xd,    0x2e,
      0xe,   0x2e,   0x1dc,  0x5,    0x2e,   0x1df,  0xa,    0x2e,   0x3,
      0x2e,  0x2,    0xb,    0x16,   0x18,   0x1a,   0x1c,   0x1e,   0x22,
      0x24,  0x26,   0x28,   0x2f,   0x2,    0x4,    0x6,    0x8,    0xa,
      0xc,   0xe,    0x10,   0x12,   0x14,   0x16,   0x18,   0x1a,   0x1c,
      0x1e,  0x20,   0x22,   0x24,   0x26,   0x28,   0x2a,   0x2c,   0x2e,
      0x30,  0x32,   0x34,   0x36,   0x38,   0x3a,   0x3c,   0x3e,   0x40,
      0x42,  0x44,   0x46,   0x48,   0x4a,   0x4c,   0x4e,   0x50,   0x52,
      0x54,  0x56,   0x58,   0x5a,   0x2,    0x5,    0x3,    0x2,    0x3,
      0xd,   0x4,    0x2,    0x3f,   0x42,   0x44,   0x49,   0x3,    0x2,
      0x38,  0x39,   0x2,    0x1f2,  0x2,    0x5c,   0x3,    0x2,    0x2,
      0x2,   0x4,    0x5e,   0x3,    0x2,    0x2,    0x2,    0x6,    0x60,
      0x3,   0x2,    0x2,    0x2,    0x8,    0x6f,   0x3,    0x2,    0x2,
      0x2,   0xa,    0x71,   0x3,    0x2,    0x2,    0x2,    0xc,    0x75,
      0x3,   0x2,    0x2,    0x2,    0xe,    0x7a,   0x3,    0x2,    0x2,
      0x2,   0x10,   0x87,   0x3,    0x2,    0x2,    0x2,    0x12,   0x91,
      0x3,   0x2,    0x2,    0x2,    0x14,   0x9a,   0x3,    0x2,    0x2,
      0x2,   0x16,   0x9c,   0x3,    0x2,    0x2,    0x2,    0x18,   0xa7,
      0x3,   0x2,    0x2,    0x2,    0x1a,   0xb2,   0x3,    0x2,    0x2,
      0x2,   0x1c,   0xbd,   0x3,    0x2,    0x2,    0x2,    0x1e,   0xc8,
      0x3,   0x2,    0x2,    0x2,    0x20,   0xdc,   0x3,    0x2,    0x2,
      0x2,   0x22,   0xde,   0x3,    0x2,    0x2,    0x2,    0x24,   0xf2,
      0x3,   0x2,    0x2,    0x2,    0x26,   0x103,  0x3,    0x2,    0x2,
      0x2,   0x28,   0x111,  0x3,    0x2,    0x2,    0x2,    0x2a,   0x12f,
      0x3,   0x2,    0x2,    0x2,    0x2c,   0x145,  0x3,    0x2,    0x2,
      0x2,   0x2e,   0x147,  0x3,    0x2,    0x2,    0x2,    0x30,   0x14f,
      0x3,   0x2,    0x2,    0x2,    0x32,   0x151,  0x3,    0x2,    0x2,
      0x2,   0x34,   0x15e,  0x3,    0x2,    0x2,    0x2,    0x36,   0x161,
      0x3,   0x2,    0x2,    0x2,    0x38,   0x169,  0x3,    0x2,    0x2,
      0x2,   0x3a,   0x16d,  0x3,    0x2,    0x2,    0x2,    0x3c,   0x171,
      0x3,   0x2,    0x2,    0x2,    0x3e,   0x17a,  0x3,    0x2,    0x2,
      0x2,   0x40,   0x184,  0x3,    0x2,    0x2,    0x2,    0x42,   0x195,
      0x3,   0x2,    0x2,    0x2,    0x44,   0x19a,  0x3,    0x2,    0x2,
      0x2,   0x46,   0x19d,  0x3,    0x2,    0x2,    0x2,    0x48,   0x1a3,
      0x3,   0x2,    0x2,    0x2,    0x4a,   0x1a5,  0x3,    0x2,    0x2,
      0x2,   0x4c,   0x1a7,  0x3,    0x2,    0x2,    0x2,    0x4e,   0x1ae,
      0x3,   0x2,    0x2,    0x2,    0x50,   0x1b5,  0x3,    0x2,    0x2,
      0x2,   0x52,   0x1bb,  0x3,    0x2,    0x2,    0x2,    0x54,   0x1c1,
      0x3,   0x2,    0x2,    0x2,    0x56,   0x1cc,  0x3,    0x2,    0x2,
      0x2,   0x58,   0x1ce,  0x3,    0x2,    0x2,    0x2,    0x5a,   0x1de,
      0x3,   0x2,    0x2,    0x2,    0x5c,   0x5d,   0x9,    0x2,    0x2,
      0x2,   0x5d,   0x3,    0x3,    0x2,    0x2,    0x2,    0x5e,   0x5f,
      0x9,   0x3,    0x2,    0x2,    0x5f,   0x5,    0x3,    0x2,    0x2,
      0x2,   0x60,   0x62,   0x7,    0xe,    0x2,    0x2,    0x61,   0x63,
      0x5,   0x4,    0x3,    0x2,    0x62,   0x61,   0x3,    0x2,    0x2,
      0x2,   0x62,   0x63,   0x3,    0x2,    0x2,    0x2,    0x63,   0x68,
      0x3,   0x2,    0x2,    0x2,    0x64,   0x65,   0x7,    0xf,    0x2,
      0x2,   0x65,   0x67,   0x5,    0x4,    0x3,    0x2,    0x66,   0x64,
      0x3,   0x2,    0x2,    0x2,    0x67,   0x6a,   0x3,    0x2,    0x2,
      0x2,   0x68,   0x66,   0x3,    0x2,    0x2,    0x2,    0x68,   0x69,
      0x3,   0x2,    0x2,    0x2,    0x69,   0x6b,   0x3,    0x2,    0x2,
      0x2,   0x6a,   0x68,   0x3,    0x2,    0x2,    0x2,    0x6b,   0x6c,
      0x7,   0x10,   0x2,    0x2,    0x6c,   0x7,    0x3,    0x2,    0x2,
      0x2,   0x6d,   0x70,   0x5,    0x4,    0x3,    0x2,    0x6e,   0x70,
      0x7,   0x3e,   0x2,    0x2,    0x6f,   0x6d,   0x3,    0x2,    0x2,
      0x2,   0x6f,   0x6e,   0x3,    0x2,    0x2,    0x2,    0x70,   0x9,
      0x3,   0x2,    0x2,    0x2,    0x71,   0x72,   0x7,    0xe,    0x2,
      0x2,   0x72,   0x73,   0x7,    0x3e,   0x2,    0x2,    0x73,   0x74,
      0x7,   0x10,   0x2,    0x2,    0x74,   0xb,    0x3,    0x2,    0x2,
      0x2,   0x75,   0x78,   0x7,    0x4b,   0x2,    0x2,    0x76,   0x77,
      0x7,   0x11,   0x2,    0x2,    0x77,   0x79,   0x5,    0x4,    0x3,
      0x2,   0x78,   0x76,   0x3,    0x2,    0x2,    0x2,    0x78,   0x79,
      0x3,   0x2,    0x2,    0x2,    0x79,   0xd,    0x3,    0x2,    0x2,
      0x2,   0x7a,   0x7c,   0x7,    0xe,    0x2,    0x2,    0x7b,   0x7d,
      0x5,   0xc,    0x7,    0x2,    0x7c,   0x7b,   0x3,    0x2,    0x2,
      0x2,   0x7c,   0x7d,   0x3,    0x2,    0x2,    0x2,    0x7d,   0x82,
      0x3,   0x2,    0x2,    0x2,    0x7e,   0x7f,   0x7,    0xf,    0x2,
      0x2,   0x7f,   0x81,   0x5,    0xc,    0x7,    0x2,    0x80,   0x7e,
      0x3,   0x2,    0x2,    0x2,    0x81,   0x84,   0x3,    0x2,    0x2,
      0x2,   0x82,   0x80,   0x3,    0x2,    0x2,    0x2,    0x82,   0x83,
      0x3,   0x2,    0x2,    0x2,    0x83,   0x85,   0x3,    0x2,    0x2,
      0x2,   0x84,   0x82,   0x3,    0x2,    0x2,    0x2,    0x85,   0x86,
      0x7,   0x10,   0x2,    0x2,    0x86,   0xf,    0x3,    0x2,    0x2,
      0x2,   0x87,   0x88,   0x5,    0x12,   0xa,    0x2,    0x88,   0x11,
      0x3,   0x2,    0x2,    0x2,    0x89,   0x92,   0x5,    0x14,   0xb,
      0x2,   0x8a,   0x8b,   0x7,    0x4b,   0x2,    0x2,    0x8b,   0x8c,
      0x7,   0x12,   0x2,    0x2,    0x8c,   0x92,   0x5,    0x12,   0xa,
      0x2,   0x8d,   0x8e,   0x7,    0x4b,   0x2,    0x2,    0x8e,   0x8f,
      0x5,   0x2,    0x2,    0x2,    0x8f,   0x90,   0x5,    0x12,   0xa,
      0x2,   0x90,   0x92,   0x3,    0x2,    0x2,    0x2,    0x91,   0x89,
      0x3,   0x2,    0x2,    0x2,    0x91,   0x8a,   0x3,    0x2,    0x2,
      0x2,   0x91,   0x8d,   0x3,    0x2,    0x2,    0x2,    0x92,   0x13,
      0x3,   0x2,    0x2,    0x2,    0x93,   0x9b,   0x5,    0x16,   0xc,
      0x2,   0x94,   0x95,   0x5,    0x16,   0xc,    0x2,    0x95,   0x96,
      0x7,   0x13,   0x2,    0x2,    0x96,   0x97,   0x5,    0x12,   0xa,
      0x2,   0x97,   0x98,   0x7,    0x11,   0x2,    0x2,    0x98,   0x99,
      0x5,   0x12,   0xa,    0x2,    0x99,   0x9b,   0x3,    0x2,    0x2,
      0x2,   0x9a,   0x93,   0x3,    0x2,    0x2,    0x2,    0x9a,   0x94,
      0x3,   0x2,    0x2,    0x2,    0x9b,   0x15,   0x3,    0x2,    0x2,
      0x2,   0x9c,   0x9d,   0x8,    0xc,    0x1,    0x2,    0x9d,   0x9e,
      0x5,   0x18,   0xd,    0x2,    0x9e,   0xa4,   0x3,    0x2,    0x2,
      0x2,   0x9f,   0xa0,   0xc,    0x3,    0x2,    0x2,    0xa0,   0xa1,
      0x7,   0x14,   0x2,    0x2,    0xa1,   0xa3,   0x5,    0x18,   0xd,
      0x2,   0xa2,   0x9f,   0x3,    0x2,    0x2,    0x2,    0xa3,   0xa6,
      0x3,   0x2,    0x2,    0x2,    0xa4,   0xa2,   0x3,    0x2,    0x2,
      0x2,   0xa4,   0xa5,   0x3,    0x2,    0x2,    0x2,    0xa5,   0x17,
      0x3,   0x2,    0x2,    0x2,    0xa6,   0xa4,   0x3,    0x2,    0x2,
      0x2,   0xa7,   0xa8,   0x8,    0xd,    0x1,    0x2,    0xa8,   0xa9,
      0x5,   0x1a,   0xe,    0x2,    0xa9,   0xaf,   0x3,    0x2,    0x2,
      0x2,   0xaa,   0xab,   0xc,    0x3,    0x2,    0x2,    0xab,   0xac,
      0x7,   0x15,   0x2,    0x2,    0xac,   0xae,   0x5,    0x1a,   0xe,
      0x2,   0xad,   0xaa,   0x3,    0x2,    0x2,    0x2,    0xae,   0xb1,
      0x3,   0x2,    0x2,    0x2,    0xaf,   0xad,   0x3,    0x2,    0x2,
      0x2,   0xaf,   0xb0,   0x3,    0x2,    0x2,    0x2,    0xb0,   0x19,
      0x3,   0x2,    0x2,    0x2,    0xb1,   0xaf,   0x3,    0x2,    0x2,
      0x2,   0xb2,   0xb3,   0x8,    0xe,    0x1,    0x2,    0xb3,   0xb4,
      0x5,   0x1c,   0xf,    0x2,    0xb4,   0xba,   0x3,    0x2,    0x2,
      0x2,   0xb5,   0xb6,   0xc,    0x3,    0x2,    0x2,    0xb6,   0xb7,
      0x7,   0x16,   0x2,    0x2,    0xb7,   0xb9,   0x5,    0x1c,   0xf,
      0x2,   0xb8,   0xb5,   0x3,    0x2,    0x2,    0x2,    0xb9,   0xbc,
      0x3,   0x2,    0x2,    0x2,    0xba,   0xb8,   0x3,    0x2,    0x2,
      0x2,   0xba,   0xbb,   0x3,    0x2,    0x2,    0x2,    0xbb,   0x1b,
      0x3,   0x2,    0x2,    0x2,    0xbc,   0xba,   0x3,    0x2,    0x2,
      0x2,   0xbd,   0xbe,   0x8,    0xf,    0x1,    0x2,    0xbe,   0xbf,
      0x5,   0x1e,   0x10,   0x2,    0xbf,   0xc5,   0x3,    0x2,    0x2,
      0x2,   0xc0,   0xc1,   0xc,    0x3,    0x2,    0x2,    0xc1,   0xc2,
      0x7,   0x17,   0x2,    0x2,    0xc2,   0xc4,   0x5,    0x1e,   0x10,
      0x2,   0xc3,   0xc0,   0x3,    0x2,    0x2,    0x2,    0xc4,   0xc7,
      0x3,   0x2,    0x2,    0x2,    0xc5,   0xc3,   0x3,    0x2,    0x2,
      0x2,   0xc5,   0xc6,   0x3,    0x2,    0x2,    0x2,    0xc6,   0x1d,
      0x3,   0x2,    0x2,    0x2,    0xc7,   0xc5,   0x3,    0x2,    0x2,
      0x2,   0xc8,   0xc9,   0x8,    0x10,   0x1,    0x2,    0xc9,   0xca,
      0x5,   0x20,   0x11,   0x2,    0xca,   0xd0,   0x3,    0x2,    0x2,
      0x2,   0xcb,   0xcc,   0xc,    0x3,    0x2,    0x2,    0xcc,   0xcd,
      0x7,   0x18,   0x2,    0x2,    0xcd,   0xcf,   0x5,    0x20,   0x11,
      0x2,   0xce,   0xcb,   0x3,    0x2,    0x2,    0x2,    0xcf,   0xd2,
      0x3,   0x2,    0x2,    0x2,    0xd0,   0xce,   0x3,    0x2,    0x2,
      0x2,   0xd0,   0xd1,   0x3,    0x2,    0x2,    0x2,    0xd1,   0x1f,
      0x3,   0x2,    0x2,    0x2,    0xd2,   0xd0,   0x3,    0x2,    0x2,
      0x2,   0xd3,   0xdd,   0x5,    0x22,   0x12,   0x2,    0xd4,   0xd5,
      0x5,   0x22,   0x12,   0x2,    0xd5,   0xd6,   0x7,    0x2f,   0x2,
      0x2,   0xd6,   0xd7,   0x5,    0x20,   0x11,   0x2,    0xd7,   0xdd,
      0x3,   0x2,    0x2,    0x2,    0xd8,   0xd9,   0x5,    0x22,   0x12,
      0x2,   0xd9,   0xda,   0x7,    0x30,   0x2,    0x2,    0xda,   0xdb,
      0x5,   0x20,   0x11,   0x2,    0xdb,   0xdd,   0x3,    0x2,    0x2,
      0x2,   0xdc,   0xd3,   0x3,    0x2,    0x2,    0x2,    0xdc,   0xd4,
      0x3,   0x2,    0x2,    0x2,    0xdc,   0xd8,   0x3,    0x2,    0x2,
      0x2,   0xdd,   0x21,   0x3,    0x2,    0x2,    0x2,    0xde,   0xdf,
      0x8,   0x12,   0x1,    0x2,    0xdf,   0xe0,   0x5,    0x24,   0x13,
      0x2,   0xe0,   0xef,   0x3,    0x2,    0x2,    0x2,    0xe1,   0xe2,
      0xc,   0x6,    0x2,    0x2,    0xe2,   0xe3,   0x7,    0x31,   0x2,
      0x2,   0xe3,   0xee,   0x5,    0x24,   0x13,   0x2,    0xe4,   0xe5,
      0xc,   0x5,    0x2,    0x2,    0xe5,   0xe6,   0x7,    0x32,   0x2,
      0x2,   0xe6,   0xee,   0x5,    0x24,   0x13,   0x2,    0xe7,   0xe8,
      0xc,   0x4,    0x2,    0x2,    0xe8,   0xe9,   0x7,    0x33,   0x2,
      0x2,   0xe9,   0xee,   0x5,    0x24,   0x13,   0x2,    0xea,   0xeb,
      0xc,   0x3,    0x2,    0x2,    0xeb,   0xec,   0x7,    0x34,   0x2,
      0x2,   0xec,   0xee,   0x5,    0x24,   0x13,   0x2,    0xed,   0xe1,
      0x3,   0x2,    0x2,    0x2,    0xed,   0xe4,   0x3,    0x2,    0x2,
      0x2,   0xed,   0xe7,   0x3,    0x2,    0x2,    0x2,    0xed,   0xea,
      0x3,   0x2,    0x2,    0x2,    0xee,   0xf1,   0x3,    0x2,    0x2,
      0x2,   0xef,   0xed,   0x3,    0x2,    0x2,    0x2,    0xef,   0xf0,
      0x3,   0x2,    0x2,    0x2,    0xf0,   0x23,   0x3,    0x2,    0x2,
      0x2,   0xf1,   0xef,   0x3,    0x2,    0x2,    0x2,    0xf2,   0xf3,
      0x8,   0x13,   0x1,    0x2,    0xf3,   0xf4,   0x5,    0x26,   0x14,
      0x2,   0xf4,   0x100,  0x3,    0x2,    0x2,    0x2,    0xf5,   0xf6,
      0xc,   0x5,    0x2,    0x2,    0xf6,   0xf7,   0x7,    0x36,   0x2,
      0x2,   0xf7,   0xff,   0x5,    0x26,   0x14,   0x2,    0xf8,   0xf9,
      0xc,   0x4,    0x2,    0x2,    0xf9,   0xfa,   0x7,    0x35,   0x2,
      0x2,   0xfa,   0xff,   0x5,    0x26,   0x14,   0x2,    0xfb,   0xfc,
      0xc,   0x3,    0x2,    0x2,    0xfc,   0xfd,   0x7,    0x37,   0x2,
      0x2,   0xfd,   0xff,   0x5,    0x26,   0x14,   0x2,    0xfe,   0xf5,
      0x3,   0x2,    0x2,    0x2,    0xfe,   0xf8,   0x3,    0x2,    0x2,
      0x2,   0xfe,   0xfb,   0x3,    0x2,    0x2,    0x2,    0xff,   0x102,
      0x3,   0x2,    0x2,    0x2,    0x100,  0xfe,   0x3,    0x2,    0x2,
      0x2,   0x100,  0x101,  0x3,    0x2,    0x2,    0x2,    0x101,  0x25,
      0x3,   0x2,    0x2,    0x2,    0x102,  0x100,  0x3,    0x2,    0x2,
      0x2,   0x103,  0x104,  0x8,    0x14,   0x1,    0x2,    0x104,  0x105,
      0x5,   0x28,   0x15,   0x2,    0x105,  0x10e,  0x3,    0x2,    0x2,
      0x2,   0x106,  0x107,  0xc,    0x4,    0x2,    0x2,    0x107,  0x108,
      0x7,   0x2a,   0x2,    0x2,    0x108,  0x10d,  0x5,    0x28,   0x15,
      0x2,   0x109,  0x10a,  0xc,    0x3,    0x2,    0x2,    0x10a,  0x10b,
      0x7,   0x2b,   0x2,    0x2,    0x10b,  0x10d,  0x5,    0x28,   0x15,
      0x2,   0x10c,  0x106,  0x3,    0x2,    0x2,    0x2,    0x10c,  0x109,
      0x3,   0x2,    0x2,    0x2,    0x10d,  0x110,  0x3,    0x2,    0x2,
      0x2,   0x10e,  0x10c,  0x3,    0x2,    0x2,    0x2,    0x10e,  0x10f,
      0x3,   0x2,    0x2,    0x2,    0x10f,  0x27,   0x3,    0x2,    0x2,
      0x2,   0x110,  0x10e,  0x3,    0x2,    0x2,    0x2,    0x111,  0x112,
      0x8,   0x15,   0x1,    0x2,    0x112,  0x113,  0x5,    0x2a,   0x16,
      0x2,   0x113,  0x11f,  0x3,    0x2,    0x2,    0x2,    0x114,  0x115,
      0xc,   0x5,    0x2,    0x2,    0x115,  0x116,  0x7,    0x2c,   0x2,
      0x2,   0x116,  0x11e,  0x5,    0x2a,   0x16,   0x2,    0x117,  0x118,
      0xc,   0x4,    0x2,    0x2,    0x118,  0x119,  0x7,    0x2d,   0x2,
      0x2,   0x119,  0x11e,  0x5,    0x2a,   0x16,   0x2,    0x11a,  0x11b,
      0xc,   0x3,    0x2,    0x2,    0x11b,  0x11c,  0x7,    0x2e,   0x2,
      0x2,   0x11c,  0x11e,  0x5,    0x2a,   0x16,   0x2,    0x11d,  0x114,
      0x3,   0x2,    0x2,    0x2,    0x11d,  0x117,  0x3,    0x2,    0x2,
      0x2,   0x11d,  0x11a,  0x3,    0x2,    0x2,    0x2,    0x11e,  0x121,
      0x3,   0x2,    0x2,    0x2,    0x11f,  0x11d,  0x3,    0x2,    0x2,
      0x2,   0x11f,  0x120,  0x3,    0x2,    0x2,    0x2,    0x120,  0x29,
      0x3,   0x2,    0x2,    0x2,    0x121,  0x11f,  0x3,    0x2,    0x2,
      0x2,   0x122,  0x130,  0x5,    0x2c,   0x17,   0x2,    0x123,  0x124,
      0x7,   0x3a,   0x2,    0x2,    0x124,  0x130,  0x5,    0x2a,   0x16,
      0x2,   0x125,  0x126,  0x7,    0x3b,   0x2,    0x2,    0x126,  0x130,
      0x5,   0x2a,   0x16,   0x2,    0x127,  0x128,  0x7,    0x2a,   0x2,
      0x2,   0x128,  0x130,  0x5,    0x2a,   0x16,   0x2,    0x129,  0x12a,
      0x7,   0x2b,   0x2,    0x2,    0x12a,  0x130,  0x5,    0x2a,   0x16,
      0x2,   0x12b,  0x12c,  0x7,    0x3d,   0x2,    0x2,    0x12c,  0x130,
      0x5,   0x2a,   0x16,   0x2,    0x12d,  0x12e,  0x7,    0x3c,   0x2,
      0x2,   0x12e,  0x130,  0x5,    0x2a,   0x16,   0x2,    0x12f,  0x122,
      0x3,   0x2,    0x2,    0x2,    0x12f,  0x123,  0x3,    0x2,    0x2,
      0x2,   0x12f,  0x125,  0x3,    0x2,    0x2,    0x2,    0x12f,  0x127,
      0x3,   0x2,    0x2,    0x2,    0x12f,  0x129,  0x3,    0x2,    0x2,
      0x2,   0x12f,  0x12b,  0x3,    0x2,    0x2,    0x2,    0x12f,  0x12d,
      0x3,   0x2,    0x2,    0x2,    0x130,  0x2b,   0x3,    0x2,    0x2,
      0x2,   0x131,  0x146,  0x5,    0x34,   0x1b,   0x2,    0x132,  0x146,
      0x7,   0x4b,   0x2,    0x2,    0x133,  0x146,  0x7,    0x26,   0x2,
      0x2,   0x134,  0x146,  0x7,    0x27,   0x2,    0x2,    0x135,  0x146,
      0x7,   0x28,   0x2,    0x2,    0x136,  0x146,  0x7,    0x29,   0x2,
      0x2,   0x137,  0x146,  0x7,    0x4e,   0x2,    0x2,    0x138,  0x146,
      0x7,   0x4a,   0x2,    0x2,    0x139,  0x13a,  0x7,    0x1f,   0x2,
      0x2,   0x13a,  0x13b,  0x7,    0x31,   0x2,    0x2,    0x13b,  0x13c,
      0x5,   0x4,    0x3,    0x2,    0x13c,  0x13d,  0x7,    0x33,   0x2,
      0x2,   0x13d,  0x13e,  0x7,    0xe,    0x2,    0x2,    0x13e,  0x13f,
      0x5,   0x10,   0x9,    0x2,    0x13f,  0x140,  0x7,    0x10,   0x2,
      0x2,   0x140,  0x146,  0x3,    0x2,    0x2,    0x2,    0x141,  0x142,
      0x7,   0xe,    0x2,    0x2,    0x142,  0x143,  0x5,    0x10,   0x9,
      0x2,   0x143,  0x144,  0x7,    0x10,   0x2,    0x2,    0x144,  0x146,
      0x3,   0x2,    0x2,    0x2,    0x145,  0x131,  0x3,    0x2,    0x2,
      0x2,   0x145,  0x132,  0x3,    0x2,    0x2,    0x2,    0x145,  0x133,
      0x3,   0x2,    0x2,    0x2,    0x145,  0x134,  0x3,    0x2,    0x2,
      0x2,   0x145,  0x135,  0x3,    0x2,    0x2,    0x2,    0x145,  0x136,
      0x3,   0x2,    0x2,    0x2,    0x145,  0x137,  0x3,    0x2,    0x2,
      0x2,   0x145,  0x138,  0x3,    0x2,    0x2,    0x2,    0x145,  0x139,
      0x3,   0x2,    0x2,    0x2,    0x145,  0x141,  0x3,    0x2,    0x2,
      0x2,   0x146,  0x2d,   0x3,    0x2,    0x2,    0x2,    0x147,  0x14a,
      0x7,   0x4b,   0x2,    0x2,    0x148,  0x149,  0x7,    0x11,   0x2,
      0x2,   0x149,  0x14b,  0x5,    0x4,    0x3,    0x2,    0x14a,  0x148,
      0x3,   0x2,    0x2,    0x2,    0x14a,  0x14b,  0x3,    0x2,    0x2,
      0x2,   0x14b,  0x14c,  0x3,    0x2,    0x2,    0x2,    0x14c,  0x14d,
      0x7,   0x12,   0x2,    0x2,    0x14d,  0x14e,  0x5,    0x10,   0x9,
      0x2,   0x14e,  0x2f,   0x3,    0x2,    0x2,    0x2,    0x14f,  0x150,
      0x5,   0x10,   0x9,    0x2,    0x150,  0x31,   0x3,    0x2,    0x2,
      0x2,   0x151,  0x153,  0x7,    0xe,    0x2,    0x2,    0x152,  0x154,
      0x5,   0x30,   0x19,   0x2,    0x153,  0x152,  0x3,    0x2,    0x2,
      0x2,   0x153,  0x154,  0x3,    0x2,    0x2,    0x2,    0x154,  0x159,
      0x3,   0x2,    0x2,    0x2,    0x155,  0x156,  0x7,    0xf,    0x2,
      0x2,   0x156,  0x158,  0x5,    0x30,   0x19,   0x2,    0x157,  0x155,
      0x3,   0x2,    0x2,    0x2,    0x158,  0x15b,  0x3,    0x2,    0x2,
      0x2,   0x159,  0x157,  0x3,    0x2,    0x2,    0x2,    0x159,  0x15a,
      0x3,   0x2,    0x2,    0x2,    0x15a,  0x15c,  0x3,    0x2,    0x2,
      0x2,   0x15b,  0x159,  0x3,    0x2,    0x2,    0x2,    0x15c,  0x15d,
      0x7,   0x10,   0x2,    0x2,    0x15d,  0x33,   0x3,    0x2,    0x2,
      0x2,   0x15e,  0x15f,  0x7,    0x4b,   0x2,    0x2,    0x15f,  0x160,
      0x5,   0x32,   0x1a,   0x2,    0x160,  0x35,   0x3,    0x2,    0x2,
      0x2,   0x161,  0x162,  0x7,    0x4b,   0x2,    0x2,    0x162,  0x163,
      0x7,   0x11,   0x2,    0x2,    0x163,  0x166,  0x5,    0x4,    0x3,
      0x2,   0x164,  0x165,  0x7,    0x12,   0x2,    0x2,    0x165,  0x167,
      0x5,   0x10,   0x9,    0x2,    0x166,  0x164,  0x3,    0x2,    0x2,
      0x2,   0x166,  0x167,  0x3,    0x2,    0x2,    0x2,    0x167,  0x37,
      0x3,   0x2,    0x2,    0x2,    0x168,  0x16a,  0x5,    0xa,    0x6,
      0x2,   0x169,  0x168,  0x3,    0x2,    0x2,    0x2,    0x169,  0x16a,
      0x3,   0x2,    0x2,    0x2,    0x16a,  0x16b,  0x3,    0x2,    0x2,
      0x2,   0x16b,  0x16c,  0x5,    0x34,   0x1b,   0x2,    0x16c,  0x39,
      0x3,   0x2,    0x2,    0x2,    0x16d,  0x16e,  0x7,    0x4b,   0x2,
      0x2,   0x16e,  0x16f,  0x7,    0x12,   0x2,    0x2,    0x16f,  0x170,
      0x5,   0x10,   0x9,    0x2,    0x170,  0x3b,   0x3,    0x2,    0x2,
      0x2,   0x171,  0x172,  0x7,    0x21,   0x2,    0x2,    0x172,  0x173,
      0x7,   0xe,    0x2,    0x2,    0x173,  0x174,  0x5,    0x10,   0x9,
      0x2,   0x174,  0x175,  0x7,    0x10,   0x2,    0x2,    0x175,  0x178,
      0x5,   0x48,   0x25,   0x2,    0x176,  0x177,  0x7,    0x19,   0x2,
      0x2,   0x177,  0x179,  0x5,    0x48,   0x25,   0x2,    0x178,  0x176,
      0x3,   0x2,    0x2,    0x2,    0x178,  0x179,  0x3,    0x2,    0x2,
      0x2,   0x179,  0x3d,   0x3,    0x2,    0x2,    0x2,    0x17a,  0x17b,
      0x7,   0x1e,   0x2,    0x2,    0x17b,  0x17c,  0x7,    0xe,    0x2,
      0x2,   0x17c,  0x17d,  0x5,    0x2e,   0x18,   0x2,    0x17d,  0x17e,
      0x7,   0x1a,   0x2,    0x2,    0x17e,  0x17f,  0x5,    0x10,   0x9,
      0x2,   0x17f,  0x180,  0x7,    0x1a,   0x2,    0x2,    0x180,  0x181,
      0x5,   0x3a,   0x1e,   0x2,    0x181,  0x182,  0x7,    0x10,   0x2,
      0x2,   0x182,  0x183,  0x5,    0x48,   0x25,   0x2,    0x183,  0x3f,
      0x3,   0x2,    0x2,    0x2,    0x184,  0x185,  0x7,    0x23,   0x2,
      0x2,   0x185,  0x186,  0x5,    0x10,   0x9,    0x2,    0x186,  0x41,
      0x3,   0x2,    0x2,    0x2,    0x187,  0x188,  0x5,    0x36,   0x1c,
      0x2,   0x188,  0x189,  0x7,    0x1a,   0x2,    0x2,    0x189,  0x196,
      0x3,   0x2,    0x2,    0x2,    0x18a,  0x18b,  0x5,    0x38,   0x1d,
      0x2,   0x18b,  0x18c,  0x7,    0x1a,   0x2,    0x2,    0x18c,  0x196,
      0x3,   0x2,    0x2,    0x2,    0x18d,  0x18e,  0x5,    0x3a,   0x1e,
      0x2,   0x18e,  0x18f,  0x7,    0x1a,   0x2,    0x2,    0x18f,  0x196,
      0x3,   0x2,    0x2,    0x2,    0x190,  0x191,  0x5,    0x40,   0x21,
      0x2,   0x191,  0x192,  0x7,    0x1a,   0x2,    0x2,    0x192,  0x196,
      0x3,   0x2,    0x2,    0x2,    0x193,  0x196,  0x5,    0x3c,   0x1f,
      0x2,   0x194,  0x196,  0x5,    0x3e,   0x20,   0x2,    0x195,  0x187,
      0x3,   0x2,    0x2,    0x2,    0x195,  0x18a,  0x3,    0x2,    0x2,
      0x2,   0x195,  0x18d,  0x3,    0x2,    0x2,    0x2,    0x195,  0x190,
      0x3,   0x2,    0x2,    0x2,    0x195,  0x193,  0x3,    0x2,    0x2,
      0x2,   0x195,  0x194,  0x3,    0x2,    0x2,    0x2,    0x196,  0x43,
      0x3,   0x2,    0x2,    0x2,    0x197,  0x199,  0x5,    0x42,   0x22,
      0x2,   0x198,  0x197,  0x3,    0x2,    0x2,    0x2,    0x199,  0x19c,
      0x3,   0x2,    0x2,    0x2,    0x19a,  0x198,  0x3,    0x2,    0x2,
      0x2,   0x19a,  0x19b,  0x3,    0x2,    0x2,    0x2,    0x19b,  0x45,
      0x3,   0x2,    0x2,    0x2,    0x19c,  0x19a,  0x3,    0x2,    0x2,
      0x2,   0x19d,  0x19e,  0x9,    0x4,    0x2,    0x2,    0x19e,  0x19f,
      0x5,   0x44,   0x23,   0x2,    0x19f,  0x1a0,  0x7,    0x1b,   0x2,
      0x2,   0x1a0,  0x47,   0x3,    0x2,    0x2,    0x2,    0x1a1,  0x1a4,
      0x5,   0x42,   0x22,   0x2,    0x1a2,  0x1a4,  0x5,    0x46,   0x24,
      0x2,   0x1a3,  0x1a1,  0x3,    0x2,    0x2,    0x2,    0x1a3,  0x1a2,
      0x3,   0x2,    0x2,    0x2,    0x1a4,  0x49,   0x3,    0x2,    0x2,
      0x2,   0x1a5,  0x1a6,  0x5,    0x46,   0x24,   0x2,    0x1a6,  0x4b,
      0x3,   0x2,    0x2,    0x2,    0x1a7,  0x1a8,  0x7,    0x1c,   0x2,
      0x2,   0x1a8,  0x1a9,  0x7,    0x1d,   0x2,    0x2,    0x1a9,  0x1aa,
      0x5,   0x8,    0x5,    0x2,    0x1aa,  0x1ab,  0x7,    0x4b,   0x2,
      0x2,   0x1ab,  0x1ac,  0x5,    0x6,    0x4,    0x2,    0x1ac,  0x1ad,
      0x7,   0x1a,   0x2,    0x2,    0x1ad,  0x4d,   0x3,    0x2,    0x2,
      0x2,   0x1ae,  0x1af,  0x7,    0x1c,   0x2,    0x2,    0x1af,  0x1b0,
      0x7,   0x20,   0x2,    0x2,    0x1b0,  0x1b1,  0x5,    0x8,    0x5,
      0x2,   0x1b1,  0x1b2,  0x7,    0x4b,   0x2,    0x2,    0x1b2,  0x1b3,
      0x5,   0x6,    0x4,    0x2,    0x1b3,  0x1b4,  0x7,    0x1a,   0x2,
      0x2,   0x1b4,  0x4f,   0x3,    0x2,    0x2,    0x2,    0x1b5,  0x1b6,
      0x7,   0x1d,   0x2,    0x2,    0x1b6,  0x1b7,  0x5,    0x8,    0x5,
      0x2,   0x1b7,  0x1b8,  0x7,    0x4b,   0x2,    0x2,    0x1b8,  0x1b9,
      0x5,   0xe,    0x8,    0x2,    0x1b9,  0x1ba,  0x5,    0x4a,   0x26,
      0x2,   0x1ba,  0x51,   0x3,    0x2,    0x2,    0x2,    0x1bb,  0x1bc,
      0x7,   0x20,   0x2,    0x2,    0x1bc,  0x1bd,  0x5,    0x8,    0x5,
      0x2,   0x1bd,  0x1be,  0x7,    0x4b,   0x2,    0x2,    0x1be,  0x1bf,
      0x5,   0xe,    0x8,    0x2,    0x1bf,  0x1c0,  0x5,    0x4a,   0x26,
      0x2,   0x1c0,  0x53,   0x3,    0x2,    0x2,    0x2,    0x1c1,  0x1c2,
      0x7,   0x3f,   0x2,    0x2,    0x1c2,  0x1c3,  0x7,    0x4b,   0x2,
      0x2,   0x1c3,  0x1c4,  0x7,    0x12,   0x2,    0x2,    0x1c4,  0x1c5,
      0x7,   0x4a,   0x2,    0x2,    0x1c5,  0x1c6,  0x7,    0x1a,   0x2,
      0x2,   0x1c6,  0x55,   0x3,    0x2,    0x2,    0x2,    0x1c7,  0x1cd,
      0x5,   0x50,   0x29,   0x2,    0x1c8,  0x1cd,  0x5,    0x52,   0x2a,
      0x2,   0x1c9,  0x1cd,  0x5,    0x4e,   0x28,   0x2,    0x1ca,  0x1cd,
      0x5,   0x4c,   0x27,   0x2,    0x1cb,  0x1cd,  0x5,    0x54,   0x2b,
      0x2,   0x1cc,  0x1c7,  0x3,    0x2,    0x2,    0x2,    0x1cc,  0x1c8,
      0x3,   0x2,    0x2,    0x2,    0x1cc,  0x1c9,  0x3,    0x2,    0x2,
      0x2,   0x1cc,  0x1ca,  0x3,    0x2,    0x2,    0x2,    0x1cc,  0x1cb,
      0x3,   0x2,    0x2,    0x2,    0x1cd,  0x57,   0x3,    0x2,    0x2,
      0x2,   0x1ce,  0x1cf,  0x7,    0x22,   0x2,    0x2,    0x1cf,  0x1d0,
      0x7,   0x4b,   0x2,    0x2,    0x1d0,  0x1d2,  0x7,    0x38,   0x2,
      0x2,   0x1d1,  0x1d3,  0x5,    0x56,   0x2c,   0x2,    0x1d2,  0x1d1,
      0x3,   0x2,    0x2,    0x2,    0x1d3,  0x1d4,  0x3,    0x2,    0x2,
      0x2,   0x1d4,  0x1d2,  0x3,    0x2,    0x2,    0x2,    0x1d4,  0x1d5,
      0x3,   0x2,    0x2,    0x2,    0x1d5,  0x1d6,  0x3,    0x2,    0x2,
      0x2,   0x1d6,  0x1d7,  0x7,    0x1b,   0x2,    0x2,    0x1d7,  0x59,
      0x3,   0x2,    0x2,    0x2,    0x1d8,  0x1df,  0x5,    0x58,   0x2d,
      0x2,   0x1d9,  0x1db,  0x5,    0x56,   0x2c,   0x2,    0x1da,  0x1d9,
      0x3,   0x2,    0x2,    0x2,    0x1db,  0x1dc,  0x3,    0x2,    0x2,
      0x2,   0x1dc,  0x1da,  0x3,    0x2,    0x2,    0x2,    0x1dc,  0x1dd,
      0x3,   0x2,    0x2,    0x2,    0x1dd,  0x1df,  0x3,    0x2,    0x2,
      0x2,   0x1de,  0x1d8,  0x3,    0x2,    0x2,    0x2,    0x1de,  0x1da,
      0x3,   0x2,    0x2,    0x2,    0x1df,  0x5b,   0x3,    0x2,    0x2,
      0x2,   0x27,   0x62,   0x68,   0x6f,   0x78,   0x7c,   0x82,   0x91,
      0x9a,  0xa4,   0xaf,   0xba,   0xc5,   0xd0,   0xdc,   0xed,   0xef,
      0xfe,  0x100,  0x10c,  0x10e,  0x11d,  0x11f,  0x12f,  0x145,  0x14a,
      0x153, 0x159,  0x166,  0x169,  0x178,  0x195,  0x19a,  0x1a3,  0x1cc,
      0x1d4, 0x1dc,  0x1de,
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
