// Copyright 2019 The Chromium Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <cstdlib>
#include <string>

#include "cbor.h"
#include "serializable.h"
#include "test_platform.h"

namespace v8_crdtp {
// =============================================================================
// Serializable - An object to be emitted as a sequence of bytes.
// =============================================================================

namespace {
// Tests the default behavior for ::TakeSerialized (to invoke
// ::AppendSerialized).
class SimpleExample : public Serializable {
 public:
  explicit SimpleExample(const std::vector<uint8_t>& contents)
      : contents_(contents) {}

  void AppendSerialized(std::vector<uint8_t>* out) const override {
    out->insert(out->end(), contents_.begin(), contents_.end());
  }

 private:
  std::vector<uint8_t> contents_;
};
}  // namespace

TEST(SerializableTest, YieldsContents) {
  std::vector<uint8_t> contents = {1, 2, 3};
  SimpleExample foo(contents);
  foo.AppendSerialized(&contents);  // Yields contents by appending.
  EXPECT_THAT(contents, testing::ElementsAre(1, 2, 3, 1, 2, 3));
  // Yields contents by returning.
  EXPECT_THAT(std::move(foo).TakeSerialized(), testing::ElementsAre(1, 2, 3));
}

//
// Serializable::ToJSON
//

// Smoke test only; conversion from CBOR to JSON is covered in json_test.cc.

TEST(SerializableToJSONTest, Integer) {
  // Encoded CBOR for the integer 7.
  std::vector<uint8_t> contents{7};
  SimpleExample foo(contents);
  EXPECT_EQ(std::vector<uint8_t>{'7'}, foo.ToJSON());
}

TEST(SerializableToJSONTest, Double) {
  std::vector<uint8_t> encoded;
  cbor::EncodeDouble(3.1415, &encoded);
  SimpleExample foo(encoded);
  std::string expected = "3.1415";
  EXPECT_EQ(std::vector<uint8_t>(expected.begin(), expected.end()),
            foo.ToJSON());
}

TEST(SerializableToJSONTest, 16BitCBORString) {
  // The JSON output will escape 16 bit characters.
  std::vector<uint16_t> msg = {'H', 'e', 'l',    'l',    'o',
                               ',', ' ', 0xd83c, 0xdf0e, '.'};
  std::vector<uint8_t> encoded;
  cbor::EncodeFromUTF16(span<uint16_t>(msg.data(), msg.size()), &encoded);
  SimpleExample foo(encoded);
  std::string expected = "\"Hello, \\ud83c\\udf0e.\"";
  EXPECT_EQ(std::vector<uint8_t>(expected.begin(), expected.end()),
            foo.ToJSON());
}

TEST(SerializableToJSONTest, Dict) {
  std::vector<uint8_t> encoded;
  encoded.push_back(cbor::EncodeIndefiniteLengthMapStart());
  cbor::EncodeString8(crdtp::SpanFrom("foo"), &encoded);
  cbor::EncodeString8(crdtp::SpanFrom("bar"), &encoded);
  encoded.push_back(cbor::EncodeStop());
  SimpleExample foo(encoded);
  std::string expected = "{\"foo\":\"bar\"}";
  EXPECT_EQ(std::vector<uint8_t>(expected.begin(), expected.end()),
            foo.ToJSON());
}

TEST(SerializableToJSONTest, Binary) {
  // What's a binary BLOB in CBOR is a BASE64 string in the JSON output.
  std::vector<uint8_t> encoded;
  cbor::EncodeBinary(crdtp::SpanFrom("binary blob"), &encoded);
  SimpleExample foo(encoded);
  std::vector<uint8_t> json = foo.ToJSON();
  EXPECT_EQ("\"YmluYXJ5IGJsb2I=\"", std::string(json.begin(), json.end()));
}
}  // namespace v8_crdtp
