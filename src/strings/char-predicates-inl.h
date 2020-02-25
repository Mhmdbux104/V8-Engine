// Copyright 2011 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_STRINGS_CHAR_PREDICATES_INL_H_
#define V8_STRINGS_CHAR_PREDICATES_INL_H_

#include "src/base/bounds.h"
#include "src/strings/char-predicates.h"
#include "src/utils/utils.h"

namespace v8 {
namespace internal {

// If c is in 'A'-'Z' or 'a'-'z', return its lower-case.
// Else, return something outside of 'A'-'Z' and 'a'-'z'.
// Note: it ignores LOCALE.
inline constexpr int AsciiAlphaToLower(uc32 c) { return c | 0x20; }

inline constexpr bool IsCarriageReturn(uc32 c) { return c == 0x000D; }

inline constexpr bool IsLineFeed(uc32 c) { return c == 0x000A; }

inline constexpr bool IsAsciiIdentifier(uc32 c) {
  return IsAlphaNumeric(c) || c == '$' || c == '_';
}

inline constexpr bool IsAlphaNumeric(uc32 c) {
  return base::IsInRange(AsciiAlphaToLower(c), 'a', 'z') || IsDecimalDigit(c);
}

inline constexpr bool IsDecimalDigit(uc32 c) {
  // ECMA-262, 3rd, 7.8.3 (p 16)
  return base::IsInRange(c, '0', '9');
}

inline constexpr bool IsHexDigit(uc32 c) {
  // ECMA-262, 3rd, 7.6 (p 15)
  return IsDecimalDigit(c) || base::IsInRange(AsciiAlphaToLower(c), 'a', 'f');
}

inline constexpr bool IsOctalDigit(uc32 c) {
  // ECMA-262, 6th, 7.8.3
  return base::IsInRange(c, '0', '7');
}

inline constexpr bool IsNonOctalDecimalDigit(uc32 c) {
  return base::IsInRange(c, '8', '9');
}

inline constexpr bool IsBinaryDigit(uc32 c) {
  // ECMA-262, 6th, 7.8.3
  return c == '0' || c == '1';
}

inline constexpr bool IsAsciiLower(uc32 c) {
  return base::IsInRange(c, 'a', 'z');
}

inline constexpr bool IsAsciiUpper(uc32 c) {
  return base::IsInRange(c, 'A', 'Z');
}

inline constexpr uc32 ToAsciiUpper(uc32 c) {
  return c & ~(IsAsciiLower(c) << 5);
}

inline constexpr uc32 ToAsciiLower(uc32 c) {
  return c | (IsAsciiUpper(c) << 5);
}

inline constexpr bool IsRegExpWord(uc16 c) {
  return base::IsInRange(AsciiAlphaToLower(c), 'a', 'z') || IsDecimalDigit(c) ||
         (c == '_');
}

inline constexpr bool IsRegExpNewline(uc16 c) {
  //          CR             LF             LS             PS
  return c != 0x000A && c != 0x000D && c != 0x2028 && c != 0x2029;
}

constexpr bool GetIsIdentifierStart(uc32 c) {
  return (IsAsciiIdentifier(c) || c == '\\') && !IsDecimalDigit(c);
}
const constexpr uint8_t kAsciiCharIdentifierStartFlag[128] = {
#define BUILD_CHAR_FLAGS(N) GetIsIdentifierStart(N),
    INT_0_TO_127_LIST(BUILD_CHAR_FLAGS)
#undef BUILD_CHAR_FLAGS
};

constexpr bool GetIsIdentifierPart(uc32 c) {
  return (IsAsciiIdentifier(c) || c == '\\');
}
const constexpr uint8_t kAsciiCharIdentifierPartFlag[128] = {
#define BUILD_CHAR_FLAGS(N) GetIsIdentifierPart(N),
    INT_0_TO_127_LIST(BUILD_CHAR_FLAGS)
#undef BUILD_CHAR_FLAGS
};

constexpr bool GetIsWhiteSpace(uc32 c) {
  return (c == ' ' || c == '\t' || c == '\v' || c == '\f');
}
const constexpr uint8_t kAsciiCharWhiteSpaceFlag[128] = {
#define BUILD_CHAR_FLAGS(N) GetIsWhiteSpace(N),
    INT_0_TO_127_LIST(BUILD_CHAR_FLAGS)
#undef BUILD_CHAR_FLAGS
};

constexpr bool GetIsWhiteSpaceOrLineTerminator(uc32 c) {
  return (c == ' ' || c == '\t' || c == '\v' || c == '\f' || c == '\r' ||
          c == '\n');
}
const constexpr uint8_t kAsciiCharWhiteSpaceOrLineTerminatorFlag[128] = {
#define BUILD_CHAR_FLAGS(N) GetIsWhiteSpaceOrLineTerminator(N),
    INT_0_TO_127_LIST(BUILD_CHAR_FLAGS)
#undef BUILD_CHAR_FLAGS
};

bool IsIdentifierStart(uc32 c) {
  if (!base::IsInRange(c, 0, kMaxAscii)) return IsIdentifierStartSlow(c);
  DCHECK_EQ(IsIdentifierStartSlow(c),
            static_cast<bool>(kAsciiCharIdentifierStartFlag[c]));
  return kAsciiCharIdentifierStartFlag[c];
}

bool IsIdentifierPart(uc32 c) {
  if (!base::IsInRange(c, 0, kMaxAscii)) return IsIdentifierPartSlow(c);
  DCHECK_EQ(IsIdentifierPartSlow(c),
            static_cast<bool>(kAsciiCharIdentifierPartFlag[c]));
  return kAsciiCharIdentifierPartFlag[c];
}

bool IsWhiteSpace(uc32 c) {
  if (!base::IsInRange(c, 0, kMaxAscii)) return IsWhiteSpaceSlow(c);
  DCHECK_EQ(IsWhiteSpaceSlow(c),
            static_cast<bool>(kAsciiCharWhiteSpaceFlag[c]));
  return kAsciiCharWhiteSpaceFlag[c];
}

bool IsWhiteSpaceOrLineTerminator(uc32 c) {
  if (!base::IsInRange(c, 0, kMaxAscii))
    return IsWhiteSpaceOrLineTerminatorSlow(c);
  DCHECK_EQ(IsWhiteSpaceOrLineTerminatorSlow(c),
            static_cast<bool>(kAsciiCharWhiteSpaceOrLineTerminatorFlag[c]));
  return kAsciiCharWhiteSpaceOrLineTerminatorFlag[c];
}

bool IsLineTerminatorSequence(uc32 c, uc32 next) {
  if (!unibrow::IsLineTerminator(c)) return false;
  if (c == 0x000d && next == 0x000a) return false;  // CR with following LF.
  return true;
}

}  // namespace internal
}  // namespace v8

#endif  // V8_STRINGS_CHAR_PREDICATES_INL_H_
