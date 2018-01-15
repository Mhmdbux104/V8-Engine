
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
