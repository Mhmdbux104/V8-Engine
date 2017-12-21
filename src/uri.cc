// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/uri.h"

#include <vector>

#include "src/char-predicates-inl.h"
#include "src/handles.h"
#include "src/isolate-inl.h"
#include "src/string-search.h"
#include "src/third_party/utf8-decoder/utf8-decoder.h"
#include "src/unicode-inl.h"

namespace v8 {
namespace internal {

namespace {  // anonymous namespace for DecodeURI helper functions
bool IsReservedPredicate(const uint8_t c) {
  switch (c) {
    case '#':
    case '$':
    case '&':
    case '+':
    case ',':
    case '/':
    case ':':
    case ';':
    case '=':
    case '?':
    case '@':
      return true;
    default:
      return false;
  }
}

int TwoDigitHex(uc16 character1, uc16 character2) {
  if (character1 > 'f') return -1;
  int high = HexValue(character1);
  if (high == -1) return -1;
  if (character2 > 'f') return -1;
  int low = HexValue(character2);
  if (low == -1) return -1;
  return (high << 4) + low;
}

template <typename SourceChar, typename DestChar>
static MaybeHandle<String> DecodeSlow(Isolate* isolate, Handle<String> uri,
                                      bool is_uri, int length, bool two_byte) {
  Handle<String> decoded_handle;
  Address decoded;

  if (two_byte) {
    Handle<SeqTwoByteString> handle =
        isolate->factory()->NewRawTwoByteString(length).ToHandleChecked();

    decoded_handle = handle;
    decoded = handle->GetCharsAddress();
  } else {
    Handle<SeqOneByteString> handle =
        isolate->factory()->NewRawOneByteString(length).ToHandleChecked();

    decoded_handle = handle;
    decoded = handle->GetCharsAddress();
  }

  DisallowHeapAllocation no_allocation;
  Vector<const SourceChar> content = uri->GetCharVector<SourceChar>();
  AllowHeapAllocation allocate_error_and_return;

  const SourceChar* const end = content.end();

  // The current octet that we are decoding.
  const SourceChar* k = std::find(content.begin(), end, '%');

  // The position of the first octet in this series.
  const SourceChar* start_of_octets = k;

  // The position of the first character after the last decoded octet.
  // Everything from this point on (up to the start of the next octet sequence)
  // will need to be copied to the insertion point if a new octet series is
  // encountered.
  const SourceChar* start_of_chars = content.begin();

  // The current "insertion" pointer, where we move our decoded and normal
  // characters.
  DestChar* insertion = reinterpret_cast<DestChar*>(decoded);

  // The current octet series' accumulating buffer.
  uint32_t buffer = 0;

  // The state of the decoding FSM.
  Utf8DfaDecoder::State state = Utf8DfaDecoder::State::kAccept;

  // Normally, we'd have to check for k < length - 2, but we've already
  // done that check.
  while (k < end) {
    // The character at k is always a '%', guaranteed by the std::find.
    // So, interpret the hex chars as a single value and decode.
    int two_digits = TwoDigitHex(*(k + 1), *(k + 2));
    Utf8DfaDecoder::Decode(two_digits, &state, &buffer);

    switch (state) {
      case Utf8DfaDecoder::State::kAccept:
        // A full code point has been found!

        // If this code point is a reserved char (decodeURI), don't decode it.
        if (!is_uri || buffer > '@' || !IsReservedPredicate(buffer)) {
          // We first need copy any normal characters over, after the last
          // decoded octet series.
          const size_t chars = start_of_octets - start_of_chars;
          if (chars) {
            CopyChars(insertion, start_of_chars, chars);
            insertion += chars;
          }

          // Push either a single character, or a surrogate character.
          if (buffer <=
              static_cast<uc32>(unibrow::Utf16::kMaxNonSurrogateCharCode)) {
            *insertion++ = buffer;
          } else {
            *insertion++ = unibrow::Utf16::LeadSurrogate(buffer);
            *insertion++ = unibrow::Utf16::TrailSurrogate(buffer);
          }

          // Now, the first char after this octet is the next start_of_chars.
          start_of_chars = k + 3;
        }

        // Find our next '%', after this sequence
        k = start_of_octets = std::find(k + 3, end, '%');
        buffer = 0;
        break;

      default:
        // We're in the middle of a multi-octet series.
        // Move to the next octet.
        k += 3;

        // If we've reached the end of the string, or the new position isn't a
        // '%', we've encountered an invalid octet series.
        if (k >= end || *k != '%') {
          THROW_NEW_ERROR(isolate, NewURIError(), String);
        }
        break;

      case Utf8DfaDecoder::State::kReject:
        THROW_NEW_ERROR(isolate, NewURIError(), String);
    }
  }

  // Finally, if there are any normal characters after the last decoded octets,
  // we need to copy them over.
  const size_t chars = end - start_of_chars;
  if (chars) {
    CopyChars(insertion, start_of_chars, chars);
  }

  return decoded_handle;
}

template <typename Char>
static MaybeHandle<String> DecodePrivate(Isolate* isolate, Handle<String> uri,
                                         bool is_uri, bool two_byte) {
  int length;

  // Let's determine the total decoded length of the URI.
  {
    DisallowHeapAllocation no_allocation;
    Vector<const Char> content = uri->GetCharVector<Char>();
    AllowHeapAllocation allocate_error_and_return;

    length = content.length();

    const Char* const end = content.end();

    auto percent = std::find(content.begin(), end, '%');

    // If there are no percents to decode, we can early return.
    if (percent == end) {
      return uri;
    }

    // Loop through the URI finding each octet. From the lead octet, we can
    // determine the expected length of the decode (if the octets are valid).
    while (percent < end - 2) {
      int two_digits = TwoDigitHex(*(percent + 1), *(percent + 2));
      if (two_digits == -1) {
        THROW_NEW_ERROR(isolate, NewURIError(), String);
      }

      if (!two_byte) {
        two_byte = two_digits >= 0x80;
      }

      if (is_uri && IsReservedPredicate(two_digits)) {
        // reserved bytes don't get decoded
      } else if ((two_digits & 0xC0) == 0x80) {
        // Continuation byte
        length -= 3;
      } else if (two_digits < 0xF0) {
        // Single octets, double octets, and triple octets all decode into a
        // single char (either uint8_t or uc16)
        length = length - 3 + 1;
      } else {
        // Quadruple octets all decode into two uc16 chars.
        length = length - 3 + 2;
      }

      percent = std::find(percent + 3, end, '%');
    }

    // '%' in the last 2 chars is an easily detectable early error,
    // and it cleans up logic further down.
    if (percent < end) {
      THROW_NEW_ERROR(isolate, NewURIError(), String);
    }

    // If we "decoded" only reserved chars, we can early return.
    if (length == content.length()) {
      return uri;
    } else if (length <= 0) {
      // The length is non-positive because of missing or superfluous
      // continuation bytes ("%F0", or "%80").
      THROW_NEW_ERROR(isolate, NewURIError(), String);
    }
  }

  if (two_byte) {
    return DecodeSlow<Char, uc16>(isolate, uri, is_uri, length, true);
  } else {
    return DecodeSlow<uint8_t, uint8_t>(isolate, uri, is_uri, length, false);
  }
}

}  // anonymous namespace

MaybeHandle<String> Uri::Decode(Isolate* isolate, Handle<String> uri,
                                bool is_uri) {
  uri = String::Flatten(uri);
  return uri->IsOneByteRepresentationUnderneath()
             ? DecodePrivate<uint8_t>(isolate, uri, is_uri, false)
             : DecodePrivate<uc16>(isolate, uri, is_uri, true);
}

namespace {  // anonymous namespace for EncodeURI helper functions
bool IsUnescapePredicateInUriComponent(uc16 c) {
  if (IsAlphaNumeric(c)) {
    return true;
  }

  switch (c) {
    case '!':
    case '\'':
    case '(':
    case ')':
    case '*':
    case '-':
    case '.':
    case '_':
    case '~':
      return true;
    default:
      return false;
  }
}

bool IsUriSeparator(uc16 c) {
  switch (c) {
    case '#':
    case '$':
    case '&':
    case '+':
    case ',':
    case '/':
    case ':':
    case ';':
    case '=':
    case '?':
    case '@':
      return true;
    default:
      return false;
  }
}

void AddEncodedOctetToBuffer(uint8_t octet, std::vector<uint8_t>* buffer) {
  buffer->push_back('%');
  buffer->push_back(HexCharOfValue(octet >> 4));
  buffer->push_back(HexCharOfValue(octet & 0x0F));
}

void EncodeSingle(uc16 c, std::vector<uint8_t>* buffer) {
  char s[4] = {};
  int number_of_bytes;
  number_of_bytes =
      unibrow::Utf8::Encode(s, c, unibrow::Utf16::kNoPreviousCharacter, false);
  for (int k = 0; k < number_of_bytes; k++) {
    AddEncodedOctetToBuffer(s[k], buffer);
  }
}

void EncodePair(uc16 cc1, uc16 cc2, std::vector<uint8_t>* buffer) {
  char s[4] = {};
  int number_of_bytes =
      unibrow::Utf8::Encode(s, unibrow::Utf16::CombineSurrogatePair(cc1, cc2),
                            unibrow::Utf16::kNoPreviousCharacter, false);
  for (int k = 0; k < number_of_bytes; k++) {
    AddEncodedOctetToBuffer(s[k], buffer);
  }
}

}  // anonymous namespace

MaybeHandle<String> Uri::Encode(Isolate* isolate, Handle<String> uri,
                                bool is_uri) {
  uri = String::Flatten(uri);
  int uri_length = uri->length();
  std::vector<uint8_t> buffer;
  buffer.reserve(uri_length);

  {
    DisallowHeapAllocation no_gc;
    String::FlatContent uri_content = uri->GetFlatContent();

    for (int k = 0; k < uri_length; k++) {
      uc16 cc1 = uri_content.Get(k);
      if (unibrow::Utf16::IsLeadSurrogate(cc1)) {
        k++;
        if (k < uri_length) {
          uc16 cc2 = uri->Get(k);
          if (unibrow::Utf16::IsTrailSurrogate(cc2)) {
            EncodePair(cc1, cc2, &buffer);
            continue;
          }
        }
      } else if (!unibrow::Utf16::IsTrailSurrogate(cc1)) {
        if (IsUnescapePredicateInUriComponent(cc1) ||
            (is_uri && IsUriSeparator(cc1))) {
          buffer.push_back(cc1);
        } else {
          EncodeSingle(cc1, &buffer);
        }
        continue;
      }

      AllowHeapAllocation allocate_error_and_return;
      THROW_NEW_ERROR(isolate, NewURIError(), String);
    }
  }

  return isolate->factory()->NewStringFromOneByte(
      Vector<const uint8_t>(buffer.data(), static_cast<int>(buffer.size())));
}

namespace {  // Anonymous namespace for Escape and Unescape

template <typename Char>
int UnescapeChar(Vector<const Char> vector, int i, int length, int* step) {
  uint16_t character = vector[i];
  int32_t hi = 0;
  int32_t lo = 0;
  if (character == '%' && i <= length - 6 && vector[i + 1] == 'u' &&
      (hi = TwoDigitHex(vector[i + 2], vector[i + 3])) > -1 &&
      (lo = TwoDigitHex(vector[i + 4], vector[i + 5])) > -1) {
    *step = 6;
    return (hi << 8) + lo;
  } else if (character == '%' && i <= length - 3 &&
             (lo = TwoDigitHex(vector[i + 1], vector[i + 2])) > -1) {
    *step = 3;
    return lo;
  } else {
    *step = 1;
    return character;
  }
}

template <typename Char>
MaybeHandle<String> UnescapeSlow(Isolate* isolate, Handle<String> string,
                                 int start_index) {
  bool one_byte = true;
  int length = string->length();

  int unescaped_length = 0;
  {
    DisallowHeapAllocation no_allocation;
    Vector<const Char> vector = string->GetCharVector<Char>();
    for (int i = start_index; i < length; unescaped_length++) {
      int step;
      if (UnescapeChar(vector, i, length, &step) >
          String::kMaxOneByteCharCode) {
        one_byte = false;
      }
      i += step;
    }
  }

  DCHECK(start_index < length);
  Handle<String> first_part =
      isolate->factory()->NewProperSubString(string, 0, start_index);

  int dest_position = 0;
  Handle<String> second_part;
  DCHECK_LE(unescaped_length, String::kMaxLength);
  if (one_byte) {
    Handle<SeqOneByteString> dest = isolate->factory()
                                        ->NewRawOneByteString(unescaped_length)
                                        .ToHandleChecked();
    DisallowHeapAllocation no_allocation;
    Vector<const Char> vector = string->GetCharVector<Char>();
    for (int i = start_index; i < length; dest_position++) {
      int step;
      dest->SeqOneByteStringSet(dest_position,
                                UnescapeChar(vector, i, length, &step));
      i += step;
    }
    second_part = dest;
  } else {
    Handle<SeqTwoByteString> dest = isolate->factory()
                                        ->NewRawTwoByteString(unescaped_length)
                                        .ToHandleChecked();
    DisallowHeapAllocation no_allocation;
    Vector<const Char> vector = string->GetCharVector<Char>();
    for (int i = start_index; i < length; dest_position++) {
      int step;
      dest->SeqTwoByteStringSet(dest_position,
                                UnescapeChar(vector, i, length, &step));
      i += step;
    }
    second_part = dest;
  }
  return isolate->factory()->NewConsString(first_part, second_part);
}

bool IsNotEscaped(uint16_t c) {
  if (IsAlphaNumeric(c)) {
    return true;
  }
  //  @*_+-./
  switch (c) {
    case '@':
    case '*':
    case '_':
    case '+':
    case '-':
    case '.':
    case '/':
      return true;
    default:
      return false;
  }
}

template <typename Char>
static MaybeHandle<String> UnescapePrivate(Isolate* isolate,
                                           Handle<String> source) {
  int index;
  {
    DisallowHeapAllocation no_allocation;
    StringSearch<uint8_t, Char> search(isolate, STATIC_CHAR_VECTOR("%"));
    index = search.Search(source->GetCharVector<Char>(), 0);
    if (index < 0) return source;
  }
  return UnescapeSlow<Char>(isolate, source, index);
}

template <typename Char>
static MaybeHandle<String> EscapePrivate(Isolate* isolate,
                                         Handle<String> string) {
  DCHECK(string->IsFlat());
  int escaped_length = 0;
  int length = string->length();

  {
    DisallowHeapAllocation no_allocation;
    Vector<const Char> vector = string->GetCharVector<Char>();
    for (int i = 0; i < length; i++) {
      uint16_t c = vector[i];
      if (c >= 256) {
        escaped_length += 6;
      } else if (IsNotEscaped(c)) {
        escaped_length++;
      } else {
        escaped_length += 3;
      }

      // We don't allow strings that are longer than a maximal length.
      DCHECK_LT(String::kMaxLength, 0x7FFFFFFF - 6);   // Cannot overflow.
      if (escaped_length > String::kMaxLength) break;  // Provoke exception.
    }
  }

  // No length change implies no change.  Return original string if no change.
  if (escaped_length == length) return string;

  Handle<SeqOneByteString> dest;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, dest, isolate->factory()->NewRawOneByteString(escaped_length),
      String);
  int dest_position = 0;

  {
    DisallowHeapAllocation no_allocation;
    Vector<const Char> vector = string->GetCharVector<Char>();
    for (int i = 0; i < length; i++) {
      uint16_t c = vector[i];
      if (c >= 256) {
        dest->SeqOneByteStringSet(dest_position, '%');
        dest->SeqOneByteStringSet(dest_position + 1, 'u');
        dest->SeqOneByteStringSet(dest_position + 2, HexCharOfValue(c >> 12));
        dest->SeqOneByteStringSet(dest_position + 3,
                                  HexCharOfValue((c >> 8) & 0xF));
        dest->SeqOneByteStringSet(dest_position + 4,
                                  HexCharOfValue((c >> 4) & 0xF));
        dest->SeqOneByteStringSet(dest_position + 5, HexCharOfValue(c & 0xF));
        dest_position += 6;
      } else if (IsNotEscaped(c)) {
        dest->SeqOneByteStringSet(dest_position, c);
        dest_position++;
      } else {
        dest->SeqOneByteStringSet(dest_position, '%');
        dest->SeqOneByteStringSet(dest_position + 1, HexCharOfValue(c >> 4));
        dest->SeqOneByteStringSet(dest_position + 2, HexCharOfValue(c & 0xF));
        dest_position += 3;
      }
    }
  }

  return dest;
}

}  // Anonymous namespace

MaybeHandle<String> Uri::Escape(Isolate* isolate, Handle<String> string) {
  string = String::Flatten(string);
  return string->IsOneByteRepresentationUnderneath()
             ? EscapePrivate<uint8_t>(isolate, string)
             : EscapePrivate<uc16>(isolate, string);
}

MaybeHandle<String> Uri::Unescape(Isolate* isolate, Handle<String> string) {
  string = String::Flatten(string);
  return string->IsOneByteRepresentationUnderneath()
             ? UnescapePrivate<uint8_t>(isolate, string)
             : UnescapePrivate<uc16>(isolate, string);
}

}  // namespace internal
}  // namespace v8
