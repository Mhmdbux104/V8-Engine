// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/asmjs/asm-scanner.h"

#include <cinttypes>

#include "src/flags/flags.h"
#include "src/numbers/conversions.h"
#include "src/parsing/scanner.h"
#include "src/strings/char-predicates-inl.h"

namespace v8 {
namespace internal {

namespace {
// Cap number of identifiers to ensure we can assign both global and
// local ones a token id in the range of an int32_t.
static const int kMaxIdentifierCount = 0xF000000;
}  // namespace

AsmJsScanner::AsmJsScanner(Utf16CharacterStream* stream)
    : stream_(stream),
      token_(kUninitialized),
      preceding_token_(kUninitialized),
      next_token_(kUninitialized),
      position_(0),
      preceding_position_(0),
      next_position_(0),
      rewind_(false),
      in_local_scope_(false),
      global_count_(0),
      double_value_(0.0),
      unsigned_value_(0),
      preceded_by_newline_(false) {
#define V(name, _junk1, _junk2, _junk3) property_names_[#name] = kToken_##name;
  STDLIB_MATH_FUNCTION_LIST(V)
  STDLIB_ARRAY_TYPE_LIST(V)
#undef V
#define V(name, _junk1) property_names_[#name] = kToken_##name;
  STDLIB_MATH_VALUE_LIST(V)
#undef V
#define V(name) property_names_[#name] = kToken_##name;
  STDLIB_OTHER_LIST(V)
#undef V
#define V(name) global_names_[#name] = kToken_##name;
  KEYWORD_NAME_LIST(V)
#undef V
  AdvanceStream();
  Next();
}

void AsmJsScanner::Next() {
  if (rewind_) {
    preceding_token_ = token_;
    preceding_position_ = position_;
    token_ = next_token_;
    position_ = next_position_;
    next_token_ = kUninitialized;
    next_position_ = 0;
    rewind_ = false;
    return;
  }

  if (token_ == kEndOfInput || token_ == kParseError) {
    return;
  }

#if DEBUG
  if (FLAG_trace_asm_scanner) {
    if (Token() == kDouble) {
      PrintF("%lf ", AsDouble());
    } else if (Token() == kUnsigned) {
      PrintF("%" PRIu32 " ", AsUnsigned());
    } else {
      std::string name = Name(Token());
      PrintF("%s ", name.c_str());
    }
  }
#endif

  preceded_by_newline_ = false;
  preceding_token_ = token_;
  preceding_position_ = position_;

  for (;;) {
    position_ = stream_->pos() - 1;
    switch (c0_) {
      case ' ':
      case '\t':
      case '\r':
        // Ignore whitespace.
        AdvanceStream();
        break;

      case '\n':
        // Track when we've passed a newline for optional semicolon support,
        // but keep scanning.
        preceded_by_newline_ = true;
        AdvanceStream();
        break;

      case kEndOfInputU:
        token_ = kEndOfInput;
        return;

      case '\'':
      case '"':
        token_ = ConsumeString();
        return;

      case '/':
        AdvanceStream();
        if (c0_ == '/') {
          ConsumeCPPComment();
        } else if (c0_ == '*') {
          if (!ConsumeCComment()) {
            token_ = kParseError;
            return;
          }
        } else {
          token_ = '/';
          return;
        }
        // Breaks out of switch, but loops again (i.e. the case when we parsed
        // a comment, but need to continue to look for the next token).
        break;

      case '<':
      case '>':
      case '=':
      case '!':
        token_ = ConsumeCompareOrShift();
        return;

#define V(single_char_token) case single_char_token:
        SIMPLE_SINGLE_TOKEN_LIST(V)
#undef V
        // Use fixed token IDs for ASCII.
        token_ = SelectToken(c0_);
        return;

      default:
        if (IsIdentifierStart(c0_)) {
          token_ = ConsumeIdentifier();
        } else if (IsNumberStart(c0_)) {
          token_ = ConsumeNumber();
        } else {
          // TODO(bradnelson): Support unicode (probably via UnicodeCache).
          token_ = kParseError;
        }
        return;
    }
  }
}

void AsmJsScanner::Rewind() {
  DCHECK_NE(kUninitialized, preceding_token_);
  // TODO(bradnelson): Currently rewinding needs to leave in place the
  // preceding newline state (in case a |0 ends a line).
  // This is weird and stateful, fix me.
  DCHECK(!rewind_);
  next_token_ = token_;
  next_position_ = position_;
  token_ = preceding_token_;
  position_ = preceding_position_;
  preceding_token_ = kUninitialized;
  preceding_position_ = 0;
  rewind_ = true;
  identifier_string_.clear();
}

void AsmJsScanner::ResetLocals() { local_names_.clear(); }

#if DEBUG
// Only used for debugging.
std::string AsmJsScanner::Name(token_t token) const {
  if (token >= 32 && token < 127) {
    return std::string(1, static_cast<char>(token));
  }
  for (auto& i : local_names_) {
    if (i.second == token) {
      return i.first;
    }
  }
  for (auto& i : global_names_) {
    if (i.second == token) {
      return i.first;
    }
  }
  for (auto& i : property_names_) {
    if (i.second == token) {
      return i.first;
    }
  }
  switch (token) {
#define V(rawname, name) \
  case kToken_##name:    \
    return rawname;
    LONG_SYMBOL_NAME_LIST(V)
#undef V
#define V(name, value, string_name) \
  case name:                        \
    return string_name;
    SPECIAL_TOKEN_LIST(V)
    default:
      break;
#undef V
  }
  UNREACHABLE();
}
#endif

void AsmJsScanner::Seek(size_t pos) {
  stream_->Seek(pos);
  preceding_token_ = kUninitialized;
  token_ = kUninitialized;
  next_token_ = kUninitialized;
  preceding_position_ = 0;
  position_ = 0;
  next_position_ = 0;
  rewind_ = false;
  Next();
}

void AsmJsScanner::AdvanceStream() { c0_ = stream_->Advance(); }
template <typename Func>
void AsmJsScanner::AdvanceStreamUntil(Func condition) {
  c0_ = stream_->AdvanceUntil(condition);
}

AsmJsScanner::token_t AsmJsScanner::ConsumeIdentifier() {
  // Consume characters while still part of the identifier.
  identifier_string_.clear();
  identifier_string_ += c0_;
  AdvanceStreamUntil([&](uc32 ch) {
    if (!IsIdentifierPart(ch)) return true;
    identifier_string_ += ch;
    return false;
  });

  // Decode what the identifier means.
  if (preceding_token_ == '.') {
    auto i = property_names_.find(identifier_string_);
    if (i != property_names_.end()) {
      return i->second;
    }
  } else {
    {
      auto i = local_names_.find(identifier_string_);
      if (i != local_names_.end()) {
        return i->second;
      }
    }
    if (!in_local_scope_) {
      auto i = global_names_.find(identifier_string_);
      if (i != global_names_.end()) {
        return i->second;
      }
    }
  }
  token_t token;
  if (preceding_token_ == '.') {
    CHECK_LT(global_count_, kMaxIdentifierCount);
    token = kGlobalsStart + global_count_++;
    property_names_[identifier_string_] = token;
  } else if (in_local_scope_) {
    CHECK_LT(local_names_.size(), kMaxIdentifierCount);
    token = kLocalsStart - static_cast<token_t>(local_names_.size());
    local_names_[identifier_string_] = token;
  } else {
    CHECK_LT(global_count_, kMaxIdentifierCount);
    token = kGlobalsStart + global_count_++;
    global_names_[identifier_string_] = token;
  }
  return token;
}

AsmJsScanner::token_t AsmJsScanner::ConsumeNumber() {
  std::string number;
  number.assign(1, c0_);
  bool has_dot = c0_ == '.';
  bool has_prefix = false;
  // Special case starting with a dot, the next character must be a digit else
  // this is just a dot token.
  if (has_dot) {
    AdvanceStream();
    if (c0_ >= '0' && c0_ <= '9') {
      number.push_back(c0_);
    } else {
      return '.';
    }
  }
  AdvanceStreamUntil([&](uc32 ch) {
    if ((ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f') ||
        (ch >= 'A' && ch <= 'F') || ch == '.' || ch == 'b' || ch == 'o' ||
        ch == 'x' ||
        ((ch == '-' || ch == '+') && !has_prefix &&
         (number[number.size() - 1] == 'e' ||
          number[number.size() - 1] == 'E'))) {
      // TODO(bradnelson): Test weird cases ending in -.
      if (ch == '.') {
        has_dot = true;
      }
      if (ch == 'b' || ch == 'o' || ch == 'x') {
        has_prefix = true;
      }
      number.push_back(ch);
      return false;
    }
    return true;
  });

  // Special case the most common number.
  if (number.size() == 1 && number[0] == '0') {
    unsigned_value_ = 0;
    return kUnsigned;
  }
  // We already special cased dots so we shouldn't hit this case again.
  DCHECK(!(number.size() == 1 && number[0] == '.'));
  // Decode numbers.
  double_value_ = StringToDouble(
      Vector<const uint8_t>::cast(VectorOf(number)),
      ALLOW_HEX | ALLOW_OCTAL | ALLOW_BINARY | ALLOW_IMPLICIT_OCTAL);
  if (std::isnan(double_value_)) {
    // Check if string to number conversion didn't consume all the characters.
    // This happens if the character filter let through something invalid
    // like: 0123ef for example.
    return kParseError;
  }
  if (has_dot || trunc(double_value_) != double_value_) {
    return kDouble;
  }
  // Exceeding safe integer range is an error.
  if (double_value_ > static_cast<double>(kMaxUInt32)) {
    return kParseError;
  }
  unsigned_value_ = static_cast<uint32_t>(double_value_);
  return kUnsigned;
}

bool AsmJsScanner::ConsumeCComment() {
  for (;;) {
    AdvanceStream();
    while (c0_ == '*') {
      AdvanceStream();
      if (c0_ == '/') {
        AdvanceStream();
        return true;
      }
    }
    if (c0_ == '\n') {
      preceded_by_newline_ = true;
    }
    if (c0_ == kEndOfInputU) {
      return false;
    }
  }
}

void AsmJsScanner::ConsumeCPPComment() {
  for (;;) {
    AdvanceStream();
    if (c0_ == '\n') {
      preceded_by_newline_ = true;
      AdvanceStream();
      return;
    }
    if (c0_ == kEndOfInputU) {
      return;
    }
  }
}

AsmJsScanner::token_t AsmJsScanner::ConsumeString() {
  // Only string allowed is 'use asm' / "use asm".
  const char* expected = "use asm";
  uc32 quote = c0_;
  for (; *expected != '\0'; ++expected) {
    AdvanceStream();
    if (c0_ != static_cast<uc32>(*expected)) {
      return kParseError;
    }
  }
  AdvanceStream();
  if (c0_ != quote) {
    return kParseError;
  }
  return SelectToken(kToken_UseAsm);
}

AsmJsScanner::token_t AsmJsScanner::ConsumeCompareOrShift() {
  uc32 ch = c0_;
  AdvanceStream();
  switch (ch) {
    case '<':
      if (c0_ == '<') {
        AdvanceStream();
        return kToken_SHL;
      }
      return SelectTokenIf('=', kToken_LE, ch);
    case '>':
      if (c0_ == '>') {
        AdvanceStream();
        if (c0_ == '>') {
          AdvanceStream();
          return kToken_SHR;
        }
        return kToken_SAR;
      }
      return SelectTokenIf('=', kToken_GE, ch);
    case '=':
      return SelectTokenIf('=', kToken_EQ, ch);
    case '!':
      return SelectTokenIf('=', kToken_NE, ch);
    default:
      return ch;
  }
}

bool AsmJsScanner::IsIdentifierStart(uc32 ch) {
  return base::IsInRange(AsciiAlphaToLower(ch), 'a', 'z') || ch == '_' ||
         ch == '$';
}

bool AsmJsScanner::IsIdentifierPart(uc32 ch) { return IsAsciiIdentifier(ch); }

bool AsmJsScanner::IsNumberStart(uc32 ch) {
  return ch == '.' || IsDecimalDigit(ch);
}

}  // namespace internal
}  // namespace v8
