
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
    T__35 = 36,
    MACRO = 37,
    BUILTIN = 38,
    RUNTIME = 39,
    MODULE = 40,
    JAVASCRIPT = 41,
    IMPLICIT = 42,
    DEFERRED = 43,
    IF = 44,
    CAST_KEYWORD = 45,
    FOR = 46,
    WHILE = 47,
    RETURN = 48,
    CONTINUE = 49,
    BREAK = 50,
    THROW = 51,
    THROWS = 52,
    TRY = 53,
    CATCH = 54,
    TAIL = 55,
    PLUS = 56,
    MINUS = 57,
    MULTIPLY = 58,
    DIVIDE = 59,
    MODULO = 60,
    MAX = 61,
    MIN = 62,
    EQUAL = 63,
    NOT_EQUAL = 64,
    LESS_THAN = 65,
    LESS_THAN_EQUAL = 66,
    GREATER_THAN = 67,
    GREATER_THAN_EQUAL = 68,
    SHIFT_LEFT = 69,
    SHIFT_RIGHT = 70,
    SHIFT_RIGHT_ARITHMETIC = 71,
    VARARGS = 72,
    EQUALITY_OPERATOR = 73,
    INCREMENT = 74,
    DECREMENT = 75,
    NOT = 76,
    BITWISE_NOT = 77,
    STRING_LITERAL = 78,
    IDENTIFIER = 79,
    WS = 80,
    BLOCK_COMMENT = 81,
    LINE_COMMENT = 82,
    DECIMAL_LITERAL = 83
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
