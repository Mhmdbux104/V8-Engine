// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/strings/unicode.h"
#include "src/third_party/utf8-decoder/generalized-utf8-decoder.h"
#include "src/third_party/utf8-decoder/utf8-decoder.h"
#include "test/cctest/cctest.h"

namespace v8 {
namespace internal {
namespace wasm {
namespace test_wasm_strings {

struct Utf8Decoder {
  Utf8DfaDecoder::State state = Utf8DfaDecoder::kAccept;
  uint32_t codepoint = 0;
  void Decode(uint8_t byte) {
    DCHECK(!failure());
    Utf8DfaDecoder::Decode(byte, &state, &codepoint);
  }
  bool success() const { return state == Utf8DfaDecoder::kAccept; }
  bool failure() const { return state == Utf8DfaDecoder::kReject; }
  bool done() const { return success() || failure(); }
  bool incomplete() const { return !done(); }
};

struct GeneralizedUtf8Decoder {
  GeneralizedUtf8DfaDecoder::State state = GeneralizedUtf8DfaDecoder::kAccept;
  uint32_t codepoint = 0;
  void Decode(uint8_t byte) {
    GeneralizedUtf8DfaDecoder::Decode(byte, &state, &codepoint);
  }
  bool success() const { return state == GeneralizedUtf8DfaDecoder::kAccept; }
  bool failure() const { return state == GeneralizedUtf8DfaDecoder::kReject; }
  bool done() const { return success() || failure(); }
  bool incomplete() const { return !done(); }
};

struct DecodingOracle {
  Utf8Decoder utf8;
  GeneralizedUtf8Decoder generalized_utf8;

  void Decode(uint8_t byte) {
    utf8.Decode(byte);
    generalized_utf8.Decode(byte);
  }

  void CheckSame() const {
    CHECK_EQ(utf8.success(), generalized_utf8.success());
    CHECK_EQ(utf8.failure(), generalized_utf8.failure());
    if (utf8.success()) CHECK(utf8.codepoint == generalized_utf8.codepoint);
  }

  bool success() const {
    CheckSame();
    return utf8.success();
  }
  bool failure() const {
    CheckSame();
    return utf8.failure();
  }
  bool done() const { return success() || failure(); }
  bool incomplete() const { return !done(); }
};

TEST(GeneralizedUTF8Decode) {
  // Exhaustive check that the generalized UTF-8 decoder matches the strict
  // UTF-8 encoder, except for surrogates.  Each production should end the
  // decoders accepting or rejecting the production.
  for (uint32_t byte = 0; byte <= 0xFF; byte++) {
    DecodingOracle decoder0;
    decoder0.Decode(byte);

    if (byte <= 0x7F) {
      // First byte in [0x00, 0x7F]: one-byte.
      CHECK(decoder0.success());
    } else if (byte <= 0xC1) {
      // First byte in [0x80, 0xC1]: invalid.
      CHECK(decoder0.failure());
    } else if (byte <= 0xDF) {
      // First byte in [0xC2, 0xDF]: two-byte.
      CHECK(decoder0.incomplete());
      // Second byte completes the sequence.  Only [0x80, 0xBF] is valid.
      for (uint32_t byte = 0x00; byte <= 0xFF; byte++) {
        DecodingOracle decoder1 = decoder0;
        decoder1.Decode(byte);
        if (0x80 <= byte && byte <= 0xBF) {
          CHECK(decoder1.success());
        } else {
          CHECK(decoder1.failure());
        }
      }
    } else if (byte <= 0xEF) {
      // First byte in [0xE0, 0xEF]: three-byte sequence.
      CHECK(decoder0.incomplete());
      uint32_t min = byte == 0xE0 ? 0xA0 : 0x80;
      bool maybe_surrogate = byte == 0xED;
      for (uint32_t byte = 0x00; byte <= 0xFF; byte++) {
        DecodingOracle decoder1 = decoder0;
        decoder1.Decode(byte);
        if (min <= byte && byte <= 0xBF) {
          // Second byte in [min, 0xBF]: continuation.
          bool is_surrogate = maybe_surrogate && byte >= 0xA0;
          if (is_surrogate) {
            // Here's where we expect the two decoders to differ: generalized
            // UTF-8 will get a surrogate and strict UTF-8 errors.
            CHECK(decoder1.utf8.failure());
            CHECK(decoder1.generalized_utf8.incomplete());
          } else {
            CHECK(decoder1.incomplete());
          }

          // Third byte completes the sequence.  Only [0x80, 0xBF] is valid.
          for (uint32_t byte = 0x00; byte <= 0xFF; byte++) {
            DecodingOracle decoder2 = decoder1;
            if (is_surrogate) {
              decoder2.generalized_utf8.Decode(byte);
              if (0x80 <= byte && byte <= 0xBF) {
                CHECK(decoder2.generalized_utf8.success());
                uint32_t codepoint = decoder2.generalized_utf8.codepoint;
                CHECK(unibrow::Utf16::IsLeadSurrogate(codepoint) ||
                      unibrow::Utf16::IsTrailSurrogate(codepoint));
              } else {
                CHECK(decoder2.generalized_utf8.failure());
              }
            } else {
              decoder2.Decode(byte);
              if (0x80 <= byte && byte <= 0xBF) {
                CHECK(decoder2.success());
              } else {
                CHECK(decoder2.failure());
              }
            }
          }
        } else {
          // Second byte not in range: failure.
          CHECK(decoder1.failure());
        }
      }
    } else if (byte <= 0xF4) {
      // First byte in [0xF0, 0xF4]: four-byte sequence.
      CHECK(decoder0.incomplete());
      uint32_t min = byte == 0xF0 ? 0x90 : 0x80;
      uint32_t max = byte == 0xF4 ? 0x8F : 0xBF;
      for (uint32_t byte = 0x00; byte <= 0xFF; byte++) {
        DecodingOracle decoder1 = decoder0;
        decoder1.Decode(byte);
        if (min <= byte && byte <= max) {
          // Second byte in [min, max]: continuation.
          CHECK(decoder1.incomplete());
          for (uint32_t byte = 0x00; byte <= 0xFF; byte++) {
            DecodingOracle decoder2 = decoder1;
            decoder2.Decode(byte);
            if (0x80 <= byte && byte <= 0xBF) {
              // Third byte in [0x80, BF]: continuation.
              CHECK(decoder2.incomplete());
              for (uint32_t byte = 0x00; byte <= 0xFF; byte++) {
                DecodingOracle decoder3 = decoder2;
                decoder3.Decode(byte);
                // Fourth byte completes the sequence.
                if (0x80 <= byte && byte <= 0xBF) {
                  CHECK(decoder3.success());
                } else {
                  CHECK(decoder3.failure());
                }
              }
            } else {
              CHECK(decoder2.failure());
            }
          }
        } else {
          CHECK(decoder1.failure());
        }
      }
    } else {
      // First byte in [0xF5, 0xFF]: failure.
      CHECK(decoder0.failure());
    }
  }
}

}  // namespace test_wasm_strings
}  // namespace wasm
}  // namespace internal
}  // namespace v8

#undef EMIT_CODE_WITH_END
