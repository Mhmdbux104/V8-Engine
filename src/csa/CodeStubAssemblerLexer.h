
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
    BUILTIN = 27,
    FOR = 28,
    CAST = 29,
    FUNCTION = 30,
    IF = 31,
    MODULE = 32,
    RETURN = 33,
    LIVE = 34,
    NOT_LIVE = 35,
    TRUE = 36,
    FALSE = 37,
    UNDEFINED = 38,
    NULL_OBJECT = 39,
    PLUS = 40,
    MINUS = 41,
    MULTIPLY = 42,
    DIVIDE = 43,
    MODULO = 44,
    EQUAL = 45,
    NOT_EQUAL = 46,
    LESS_THAN = 47,
    LESS_THAN_EQUAL = 48,
    GREATER_THAN = 49,
    GREATER_THAN_EQUAL = 50,
    SHIFT_LEFT = 51,
    SHIFT_RIGHT = 52,
    SHIFT_RIGHT_ARITHMETIC = 53,
    BLOCK_BEGIN = 54,
    DEFERRED_BLOCK_BEGIN = 55,
    INCREMENT = 56,
    DECREMENT = 57,
    NOT = 58,
    BITWISE_NOT = 59,
    VOID_TYPE = 60,
    VERBATIM_TYPE = 61,
    TAGGED_TYPE = 62,
    CONTEXT_TYPE = 63,
    OBJECT_TYPE = 64,
    DECIMAL_TYPE = 65,
    STRING_TYPE = 66,
    INT32_TYPE = 67,
    NUMBER_TYPE = 68,
    SMI_TYPE = 69,
    BOOL_TYPE = 70,
    BOOLEAN_TYPE = 71,
    STRING_LITERAL = 72,
    IDENTIFIER = 73,
    SL_COMMENT = 74,
    WS = 75,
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
