// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/inspector/v8-inspector-protocol-encoding.h"

#include "../../third_party/inspector_protocol/crdtp/span.h"
#include "../../third_party/inspector_protocol/crdtp/status.h"
#include "../../third_party/inspector_protocol/crdtp/json.h"

namespace v8_inspector {
namespace {
using v8_crdtp::Status;
using v8_crdtp::span;

class Platform : public v8_crdtp::json::Platform {
  // Parses |str| into |result|. Returns false iff there are
  // leftover characters or parsing errors.
  bool StrToD(const char* str, double* result) const override {
    return false;
  }

  // Prints |value| in a format suitable for JSON.
  std::unique_ptr<char[]> DToStr(double value) const override {
    return nullptr;
  }
};
}  // namespace

Status ConvertCBORToJSON(span<uint8_t> cbor, std::vector<uint8_t>* json) {
  Platform platform;
  return v8_crdtp::json::ConvertCBORToJSON(platform, cbor, json);
}

Status ConvertJSONToCBOR(span<uint8_t> json, std::vector<uint8_t>* cbor) {
  Platform platform;
  return v8_crdtp::json::ConvertJSONToCBOR(platform, json, cbor);
}

Status ConvertJSONToCBOR(span<uint16_t> json, std::vector<uint8_t>* cbor) {
  Platform platform;
  return v8_crdtp::json::ConvertJSONToCBOR(platform, json, cbor);
}
}  // namespace v8_inspector
