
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
    CONTEXT = 36,
    TRUE = 37,
    FALSE = 38,
    UNDEFINED = 39,
    NULL_OBJECT = 40,
    PLUS = 41,
    MINUS = 42,
    MULTIPLY = 43,
    DIVIDE = 44,
    MODULO = 45,
    EQUAL = 46,
    NOT_EQUAL = 47,
    LESS_THAN = 48,
    LESS_THAN_EQUAL = 49,
    GREATER_THAN = 50,
    GREATER_THAN_EQUAL = 51,
    SHIFT_LEFT = 52,
    SHIFT_RIGHT = 53,
    SHIFT_RIGHT_ARITHMETIC = 54,
    BLOCK_BEGIN = 55,
    DEFERRED_BLOCK_BEGIN = 56,
    INCREMENT = 57,
    DECREMENT = 58,
    NOT = 59,
    BITWISE_NOT = 60,
    VOID_TYPE = 61,
    VERBATIM_TYPE = 62,
    TAGGED_TYPE = 63,
    CONTEXT_TYPE = 64,
    OBJECT_TYPE = 65,
    INT32_TYPE = 66,
    BOOL_TYPE = 67,
    BOOLEAN_TYPE = 68,
    STRING = 69,
    IDENTIFIER = 70,
    WS = 71,
    DecimalLiteral = 72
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
