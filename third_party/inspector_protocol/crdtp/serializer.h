// Copyright 2019 The Chromium Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_CRDTP_SERIALIZER_H_
#define V8_CRDTP_SERIALIZER_H_

#include <memory>
#include <string>
#include <vector>
#include "cbor.h"
#include "serializable.h"
#include "span.h"

namespace v8_crdtp {
// =============================================================================
// Serializer - Helps encode field values of protocol objects in CBOR.
// =============================================================================
//
// A family of serialization functions which are used by the code generator
// for the inspector protocol bindings to encode field values in CBOR.
// Conceptually, it's this:
//
// Serialize(bool value, std::vector<uint8_t>* out);
// Serialize(int32_t value, std::vector<uint8_t>* out);
// Serialize(double value, std::vector<uint8_t>* out);
// ...
//
// However, if this was to use straight-forward overloading, implicit
// type conversions would lead to ambiguity - e.g., a bool could be
// represented as an int32_t, but it should really be encoded as a bool.
// The template parameterized / specialized structs accomplish this.
//
// Serializer<bool>::Serialize(bool value, std::vector<uint8_t>* out);
// Serializer<int32>::Serialize(int32_t value, std::vector<uint8_t>* out);
// Serializer<double>::Serialize(double value, std::vector<uint8_t>* out);
//
// Includes convenience methods for dereferencing raw and unique_ptr's.
template <typename T>
struct Serializer {
  // |Serializable| (defined in serializable.h) already knows how to serialize
  // to CBOR, so we can just delegate. This covers domain specific types,
  // protocol::Binary, etc.
  static void Serialize(const Serializable& value, std::vector<uint8_t>* out) {
    value.AppendSerialized(out);
  }

  // Convenience.
  static void Serialize(const T* value, std::vector<uint8_t>* out) {
    Serializer<T>::Serialize(*value, out);
  }

  // Convenience.
  static void Serialize(const std::unique_ptr<T>& value,
                        std::vector<uint8_t>* out) {
    Serializer<T>::Serialize(*value, out);
  }

  // This method covers std::string, which the serializer assumes to be UTF-8.
  // Though std::string is in the standard library, we only want to
  // define this function for when the template parameter T is actually
  // std::string, to avoid accidentally serializing anything else as STRING8.
  template <typename UTF8String,
            typename std::enable_if_t<std::is_same<UTF8String, T>{} &&
                                          std::is_same<std::string, T>{},
                                      int> = 0>
  static void Serialize(const UTF8String& str, std::vector<uint8_t>* out) {
    cbor::EncodeString8(SpanFrom(str), out);
  }

  // This method covers WTF::String, which is part of Chromium's Blink.
  // WTF::String allows NULL values, which we encode as empty strings,
  // as well as Latin1 and UTF16 (allowing unbalanced surrogate pairs).
  template <
      typename WTFString,
      typename std::enable_if_t<
          std::is_member_pointer<decltype(&WTFString::Is8Bit)>{} &&
              std::is_member_pointer<decltype(&WTFString::Characters8)>{} &&
              std::is_member_pointer<decltype(&WTFString::Characters16)>{} &&
              std::is_member_pointer<decltype(&WTFString::length)>{},
          int> = 0>
  static void Serialize(const WTFString& str, std::vector<uint8_t>* out) {
    if (str.length() == 0) {
      cbor::EncodeString8(span<uint8_t>(nullptr, 0), out);  // Empty string.
      return;
    }
    if (str.Is8Bit()) {
      cbor::EncodeFromLatin1(
          span<uint8_t>(reinterpret_cast<const uint8_t*>(str.Characters8()),
                        str.length()),
          out);
      return;
    }
    cbor::EncodeFromUTF16(
        span<uint16_t>(reinterpret_cast<const uint16_t*>(str.Characters16()),
                       str.length()),
        out);
  }

  // This method covers src/inspector/string-16.h in V8, which represents
  // all strings as UTF16 (allowing unbalanced surrogate pairs).
  template <
      typename InspectorString,
      typename std::enable_if_t<
          std::is_member_pointer<decltype(&InspectorString::characters16)>{} &&
              std::is_member_pointer<decltype(&InspectorString::length)>{},
          int> = 0>
  static void Serialize(const InspectorString& str, std::vector<uint8_t>* out) {
    cbor::EncodeFromUTF16(
        span<uint16_t>(reinterpret_cast<const uint16_t*>(str.characters16()),
                       str.length()),
        out);
  }

  // This method covers the Exported types, e.g. from V8 into Chromium.
  // TODO(johannes): Change Exported signature to AppendSerialized
  // for consistency with Serializable; this is why we explicitly
  // disable this template for Serializable here.
  template <typename Exported,
            typename std::enable_if_t<
                std::is_member_pointer<decltype(&Exported::writeBinary)>{} &&
                    !std::is_same<Serializable, T>{},
                int> = 0>
  static void Serialize(const Exported& value, std::vector<uint8_t>* out) {
    value.writeBinary(out);
  }
};

template <>
struct Serializer<bool> {
  static void Serialize(bool value, std::vector<uint8_t>* out) {
    out->push_back(value ? cbor::EncodeTrue() : cbor::EncodeFalse());
  }
};

template <>
struct Serializer<int32_t> {
  static void Serialize(int32_t value, std::vector<uint8_t>* out) {
    cbor::EncodeInt32(value, out);
  }
};

template <>
struct Serializer<double> {
  static void Serialize(double value, std::vector<uint8_t>* out) {
    cbor::EncodeDouble(value, out);
  }
};

template <typename T>
struct Serializer<std::vector<T>> {
  static void Serialize(const std::vector<T>& value,
                        std::vector<uint8_t>* out) {
    out->push_back(cbor::EncodeIndefiniteLengthArrayStart());
    for (const T& element : value)
      Serializer<T>::Serialize(element, out);
    out->push_back(cbor::EncodeStop());
  }

  // Convenience.
  static void Serialize(const std::vector<T>* value,
                        std::vector<uint8_t>* out) {
    Serializer<std::vector<T>>::Serialize(*value, out);
  }

  // Convenience.
  static void Serialize(const std::unique_ptr<std::vector<T>>& value,
                        std::vector<uint8_t>* out) {
    Serializer<std::vector<T>>::Serialize(*value, out);
  }
};

// Convenience, esp. for elements of std::vector<std::unique_ptr<T>>.
template <typename T>
struct Serializer<std::unique_ptr<T>> {
  static void Serialize(const std::unique_ptr<T>& value,
                        std::vector<uint8_t>* out) {
    Serializer<T>::Serialize(*value, out);
  }
};
}  // namespace v8_crdtp

#endif  // V8_CRDTP_SERIALIZER_H_
