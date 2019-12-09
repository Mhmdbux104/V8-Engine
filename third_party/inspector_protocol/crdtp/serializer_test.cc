// Copyright 2019 The Chromium Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "serializer.h"

#include <array>
#include "test_platform.h"

// The purpose of this test is to ensure that the Serializer<X>::Serialize
// methods invoke the appropriate functions from cbor.h; so, it's usually
// sufficient to compare with what cbor.h function invocations would produce,
// rather than making assertions on the specific bytes emitted by the
// Serializer code.

namespace v8_crdtp {
namespace {
TEST(Serializer, Bool) {
  std::vector<uint8_t> out;
  Serializer<bool>::Serialize(true, &out);
  Serializer<bool>::Serialize(false, &out);
  EXPECT_THAT(out,
              testing::ElementsAre(cbor::EncodeTrue(), cbor::EncodeFalse()));
}

TEST(Serializer, Double) {
  std::vector<uint8_t> out;
  Serializer<double>::Serialize(1.00001, &out);

  std::vector<uint8_t> expected;
  cbor::EncodeDouble(1.00001, &expected);

  EXPECT_THAT(out, testing::ElementsAreArray(expected));
}

TEST(Serializer, Int32) {
  std::vector<uint8_t> out;
  Serializer<int32_t>::Serialize(42, &out);

  std::vector<uint8_t> expected;
  cbor::EncodeInt32(42, &expected);

  EXPECT_THAT(out, testing::ElementsAreArray(expected));
}

TEST(Serializer, VectorOfInt32) {
  std::vector<int32_t> ints = {1, 2, 3};

  std::vector<uint8_t> out;
  Serializer<std::vector<int32_t>>::Serialize(ints, &out);

  std::vector<uint8_t> expected;
  expected.push_back(cbor::EncodeIndefiniteLengthArrayStart());
  for (int32_t v : ints)
    cbor::EncodeInt32(v, &expected);
  expected.push_back(cbor::EncodeStop());

  EXPECT_THAT(out, testing::ElementsAreArray(expected));
}

// Foo is an example for a domain specific type.
class Foo : public Serializable {
 public:
  Foo(int32_t value) : value(value) {}

  int32_t value;

  void AppendSerialized(std::vector<uint8_t>* out) const override {
    // In production, this would be generated code which emits a
    // CBOR map that has STRING8 keys corresponding to the field names
    // and field values encoded using Serializer::Serialize.
    //
    // For the test we simplify this drastically and just emit the field
    // value, for conveniently testing std::vector<std::unique_ptr<Foo>>,
    // as well as the convenience methods for raw pointer and unique_ptr.
    Serializer<int32_t>::Serialize(value, out);
  }
};

TEST(Serializer, VectorOfDomainSpecificType) {
  std::vector<std::unique_ptr<Foo>> foos;
  foos.push_back(std::make_unique<Foo>(1));
  foos.push_back(std::make_unique<Foo>(2));
  foos.push_back(std::make_unique<Foo>(3));

  std::vector<uint8_t> out;
  Serializer<std::vector<std::unique_ptr<Foo>>>::Serialize(foos, &out);

  std::vector<uint8_t> expected;
  expected.push_back(cbor::EncodeIndefiniteLengthArrayStart());
  for (int32_t v : {1, 2, 3})
    cbor::EncodeInt32(v, &expected);
  expected.push_back(cbor::EncodeStop());

  EXPECT_THAT(out, testing::ElementsAreArray(expected));
}

TEST(Serializer, ConvenienceMethods) {
  // Shows that Serializer<Foo> allows unique_ptr and raw pointers.
  Foo foo(42);
  auto bar = std::make_unique<Foo>(21);

  std::vector<uint8_t> out;
  Serializer<Foo>::Serialize(foo, &out);   // const Foo&
  Serializer<Foo>::Serialize(bar, &out);   // std::unqique_ptr<Foo>
  Serializer<Foo>::Serialize(&foo, &out);  // &Foo

  std::vector<uint8_t> expected;
  for (int32_t v : {42, 21, 42})
    cbor::EncodeInt32(v, &expected);

  EXPECT_THAT(out, testing::ElementsAreArray(expected));
}

TEST(Serializer, UTF8String) {
  std::string msg = "Hello, 🌎.";

  std::vector<uint8_t> out;
  Serializer<std::string>::Serialize(msg, &out);

  std::vector<uint8_t> expected;
  cbor::EncodeString8(SpanFrom(msg), &expected);

  EXPECT_THAT(out, testing::ElementsAreArray(expected));
}

// A simple model of WTF::String
// (see third_party/blink/renderer/platform/wtf/text/wtf_string.h in
// Chromium).
struct WTFStringStub {
  bool is_8_bit_ = false;
  const uint8_t* characters8_ = nullptr;
  const uint16_t* characters16_ = nullptr;
  size_t length_ = 0;

  bool Is8Bit() const { return is_8_bit_; }
  const uint8_t* Characters8() const { return characters8_; }
  const uint16_t* Characters16() const { return characters16_; }
  size_t length() const { return length_; }
};

TEST(Serializer, WTFString_Empty) {
  WTFStringStub null_string;

  std::vector<uint8_t> out;
  Serializer<WTFStringStub>::Serialize(null_string, &out);

  std::vector<uint8_t> expected;
  cbor::EncodeString8(SpanFrom(""), &expected);

  EXPECT_THAT(out, testing::ElementsAreArray(expected));
}

TEST(Serializer, WTFString_8Bit) {
  const char* kMsg = "Hello, world.";

  WTFStringStub str;
  str.is_8_bit_ = true;
  str.characters8_ = reinterpret_cast<const uint8_t*>(kMsg);
  str.length_ = strlen(kMsg);

  std::vector<uint8_t> out;
  Serializer<WTFStringStub>::Serialize(str, &out);

  std::vector<uint8_t> expected;
  cbor::EncodeString8(SpanFrom(kMsg), &expected);

  EXPECT_THAT(out, testing::ElementsAreArray(expected));
}

TEST(Serializer, WTFString_16Bit) {
  std::array<uint16_t, 10> msg{
      {'H', 'e', 'l', 'l', 'o', ',', ' ', 0xd83c, 0xdf0e, '.'}};

  WTFStringStub str;
  str.is_8_bit_ = false;
  str.characters16_ = msg.data();
  str.length_ = msg.size();

  std::vector<uint8_t> out;
  Serializer<WTFStringStub>::Serialize(str, &out);

  std::vector<uint8_t> expected;
  cbor::EncodeString16(span<uint16_t>(msg.data(), msg.size()), &expected);

  EXPECT_THAT(out, testing::ElementsAreArray(expected));
}

// A simple model of v8_inspector::String16
// (see v8/src/inspector/string-16.h in Chromium).
struct InspectorStringStub {
  const uint16_t* characters16_ = nullptr;
  size_t length_ = 0;

  const uint16_t* characters16() const { return characters16_; }
  size_t length() const { return length_; }
};

TEST(Serializer, Inspectorstring_16Bit) {
  std::array<uint16_t, 10> msg{
      {'H', 'e', 'l', 'l', 'o', ',', ' ', 0xd83c, 0xdf0e, '.'}};

  WTFStringStub str;
  str.is_8_bit_ = false;
  str.characters16_ = msg.data();
  str.length_ = msg.size();

  std::vector<uint8_t> out;
  Serializer<WTFStringStub>::Serialize(str, &out);

  std::vector<uint8_t> expected;
  cbor::EncodeString16(span<uint16_t>(msg.data(), msg.size()), &expected);

  EXPECT_THAT(out, testing::ElementsAreArray(expected));
}

// A trivial model of Exported.
// (see
// https://cs.chromium.org/chromium/src/out/Debug/gen/v8/include/inspector/Debugger.h).
struct Exported {
  std::string msg;
  void writeBinary(std::vector<uint8_t>* out) {
    cbor::EncodeString8(SpanFrom(msg), out);
  }
};

TEST(Serializer, Exported) {
  Exported exported;
  exported.msg = "Hello, world.";

  std::vector<uint8_t> out;
  Serializer<std::string>::Serialize(exported.msg, &out);

  std::vector<uint8_t> expected;
  cbor::EncodeString8(SpanFrom(exported.msg), &expected);

  EXPECT_THAT(out, testing::ElementsAreArray(expected));
}
}  // namespace
}  // namespace v8_crdtp
