// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
#ifndef V8_TORQUE_TORQUELEXER_H_
#define V8_TORQUE_TORQUELEXER_H_

// Generated from Torque.g4 by ANTLR 4.7.1

#pragma once

#include "./antlr4-runtime.h"

class TorqueLexer : public antlr4::Lexer {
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
    MACRO = 22,
    BUILTIN = 23,
    RUNTIME = 24,
    MODULE = 25,
    JAVASCRIPT = 26,
    IMPLICIT = 27,
    DEFERRED = 28,
    IF = 29,
    CAST_KEYWORD = 30,
    FOR = 31,
    WHILE = 32,
    RETURN = 33,
    CONTINUE = 34,
    BREAK = 35,
    THROW = 36,
    THROWS = 37,
    TRY = 38,
    CATCH = 39,
    TAIL = 40,
    ISNT = 41,
    IS = 42,
    ASSIGNMENT = 43,
    ASSIGNMENT_OPERATOR = 44,
    EQUAL = 45,
    PLUS = 46,
    MINUS = 47,
    MULTIPLY = 48,
    DIVIDE = 49,
    MODULO = 50,
    BIT_OR = 51,
    BIT_AND = 52,
    BIT_NOT = 53,
    MAX = 54,
    MIN = 55,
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
    INCREMENT = 66,
    DECREMENT = 67,
    NOT = 68,
    BITWISE_NOT = 69,
    STRING_LITERAL = 70,
    IDENTIFIER = 71,
    WS = 72,
    BLOCK_COMMENT = 73,
    LINE_COMMENT = 74,
    DECIMAL_LITERAL = 75
  };

  explicit TorqueLexer(antlr4::CharStream* input);
  ~TorqueLexer();

  std::string getGrammarFileName() const override;
  const std::vector<std::string>& getRuleNames() const override;

  const std::vector<std::string>& getChannelNames() const override;
  const std::vector<std::string>& getModeNames() const override;
  const std::vector<std::string>& getTokenNames()
      const override;  // deprecated, use vocabulary instead
  antlr4::dfa::Vocabulary& getVocabulary() const override;

  const std::vector<uint16_t> getSerializedATN() const override;
  const antlr4::atn::ATN& getATN() const override;

 private:
  static std::vector<antlr4::dfa::DFA> _decisionToDFA;
  static antlr4::atn::PredictionContextCache _sharedContextCache;
  static std::vector<std::string> _ruleNames;
  static std::vector<std::string> _tokenNames;
  static std::vector<std::string> _channelNames;
  static std::vector<std::string> _modeNames;

  static std::vector<std::string> _literalNames;
  static std::vector<std::string> _symbolicNames;
  static antlr4::dfa::Vocabulary _vocabulary;
  static antlr4::atn::ATN _atn;
  static std::vector<uint16_t> _serializedATN;

  // Individual action functions triggered by action() above.

  // Individual semantic predicate functions triggered by sempred() above.

  struct Initializer {
    Initializer();
  };
  static Initializer _init;
};

#endif  // V8_TORQUE_TORQUELEXER_H_
