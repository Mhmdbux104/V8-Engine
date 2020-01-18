// Copyright 2019 The Chromium Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "serializable.h"

#include <cstdio>
#include "json.h"

namespace v8_crdtp {
// =============================================================================
// Serializable - An object to be emitted as a sequence of bytes.
// =============================================================================

std::vector<uint8_t> Serializable::TakeSerialized() && {
  std::vector<uint8_t> out;
  AppendSerialized(&out);
  return out;
}

std::vector<uint8_t> Serializable::ToJSON() const {
  std::vector<uint8_t> cbor;
  AppendSerialized(&cbor);
  std::vector<uint8_t> json;
#if defined(DEBUG)
  v8_crdtp::Status status =
      crdtp::json::ConvertCBORToJSON(v8_crdtp::SpanFrom(cbor), &json);
  if (!status.ok()) {
    fprintf(stderr, "crdtp::Serializable::ToJSON failed: %s\n",
            status.ToASCIIString().c_str());
  }
#else
  crdtp::json::ConvertCBORToJSON(SpanFrom(cbor), &json);
#endif
  return json;
}
}  // namespace v8_crdtp
