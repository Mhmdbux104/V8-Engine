
// Generated from CodeStubAssembler.g4 by ANTLR 4.7

#pragma once

#include "antlr4-runtime.h"

class CodeStubAssemblerLexer : public antlr4::Lexer {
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
    MACRO = 35,
    BUILTIN = 36,
    RUNTIME = 37,
    MODULE = 38,
    JAVASCRIPT = 39,
    IMPLICIT = 40,
    DEFERRED = 41,
    IF = 42,
    CAST_KEYWORD = 43,
    FOR = 44,
    WHILE = 45,
    RETURN = 46,
    PLUS = 47,
    MINUS = 48,
    MULTIPLY = 49,
    DIVIDE = 50,
    MODULO = 51,
    MAX = 52,
    MIN = 53,
    EQUAL = 54,
    NOT_EQUAL = 55,
    LESS_THAN = 56,
    LESS_THAN_EQUAL = 57,
    GREATER_THAN = 58,
    GREATER_THAN_EQUAL = 59,
    SHIFT_LEFT = 60,
    SHIFT_RIGHT = 61,
    SHIFT_RIGHT_ARITHMETIC = 62,
    VARARGS = 63,
    EQUALITY_OPERATOR = 64,
    BLOCK_BEGIN = 65,
    INCREMENT = 66,
    DECREMENT = 67,
    NOT = 68,
    BITWISE_NOT = 69,
    STRING_LITERAL = 70,
    IDENTIFIER = 71,
    SL_COMMENT = 72,
    WS = 73,
    DECIMAL_LITERAL = 74
  };

  CodeStubAssemblerLexer(antlr4::CharStream* input);
  ~CodeStubAssemblerLexer();

  virtual std::string getGrammarFileName() const override;
  virtual const std::vector<std::string>& getRuleNames() const override;

  virtual const std::vector<std::string>& getChannelNames() const override;
  virtual const std::vector<std::string>& getModeNames() const override;
  virtual const std::vector<std::string>& getTokenNames()
      const override;  // deprecated, use vocabulary instead
  virtual antlr4::dfa::Vocabulary& getVocabulary() const override;

  virtual const std::vector<uint16_t> getSerializedATN() const override;
  virtual const antlr4::atn::ATN& getATN() const override;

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
