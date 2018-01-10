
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
    BUILTIN = 34,
    JAVASCRIPT = 35,
    FOR = 36,
    WHILE = 37,
    CAST_KEYWORD = 38,
    MACRO = 39,
    RUNTIME = 40,
    ARGUMENTS = 41,
    RECEIVER = 42,
    TERMINUS = 43,
    IF = 44,
    IMPLICIT = 45,
    DEFERRED = 46,
    MODULE = 47,
    RETURN = 48,
    SINGLETON = 49,
    LIVE = 50,
    NOT_LIVE = 51,
    TRUE_CONSTANT = 52,
    FALSE_CONSTANT = 53,
    UNDEFINED_CONSTANT = 54,
    NULL_CONSTANT = 55,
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
    BLOCK_BEGIN = 74,
    INCREMENT = 75,
    DECREMENT = 76,
    NOT = 77,
    BITWISE_NOT = 78,
    VOID_TYPE = 79,
    VERBATIM_TYPE = 80,
    TAGGED_TYPE = 81,
    CONTEXT_TYPE = 82,
    OBJECT_TYPE = 83,
    ARRAY_TYPE = 84,
    ARGUMENTS_TYPE = 85,
    JSSTRING_TYPE = 86,
    BIT_TYPE = 87,
    BRANCH_TYPE = 88,
    BOOLEAN_TYPE = 89,
    ODDBALL_TYPE = 90,
    CONST_INT31_TYPE = 91,
    CONST_SMI_TYPE = 92,
    CONST_INT32_TYPE = 93,
    CONST_FLOAT64_TYPE = 94,
    CONST_NUMBER_TYPE = 95,
    INT31_TYPE = 96,
    SMI_TYPE = 97,
    INT32_TYPE = 98,
    INTPTR_TYPE = 99,
    FLOAT64_TYPE = 100,
    NUMBER_TYPE = 101,
    STRING_LITERAL = 102,
    IDENTIFIER = 103,
    SL_COMMENT = 104,
    WS = 105,
    DECIMAL_LITERAL = 106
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
