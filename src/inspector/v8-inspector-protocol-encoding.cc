// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/inspector/v8-inspector-protocol-encoding.h"

#include "third_party/inspector_protocol/crdtp/json.h"

namespace v8_inspector {
namespace {
using IPEStatus = v8_crdtp::Status;
using v8_crdtp::span;

class Platform : public v8_crdtp::json::Platform {
 public:
  bool StrToD(const char* str, double* result) const override {
    return false;
  }
  std::unique_ptr<char[]> DToStr(double value) const override {
    return nullptr;
  }
};
}  // namespace

IPEStatus ConvertCBORToJSON(span<uint8_t> cbor, std::vector<uint8_t>* json) {
  Platform platform;
  return ConvertCBORToJSON(platform, cbor, json);
}

IPEStatus ConvertJSONToCBOR(span<uint8_t> json, std::vector<uint8_t>* cbor) {
  Platform platform;
  return ConvertJSONToCBOR(platform, json, cbor);
}

IPEStatus ConvertJSONToCBOR(span<uint16_t> json, std::vector<uint8_t>* cbor) {
  Platform platform;
  return ConvertJSONToCBOR(platform, json, cbor);
}

}  // namespace v8_inspector
