// Copyright 2019 The Chromium project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// This file is V8 specific; it's not rolled from upstream.
// v8_crdtp::json::platform allows us to inject the string<->double conversion
// routines from V8 into the inspector_protocol JSON parser / serializer.

#include "json_platform.h"

#include <cmath>
#include "../../../src/numbers/conversions.h"
#include "../../../src/utils/vector.h"

namespace v8_crdtp {
namespace json {
namespace platform {
// Parses |str| into |result|. Returns false iff there are
// leftover characters or parsing errors.
bool StrToD(const char* str, double* result) {
  *result = v8::internal::StringToDouble(str, v8::internal::NO_FLAGS);
  return std::isfinite(*result);
}

// Prints |value| in a format suitable for JSON.
std::unique_ptr<char[]> DToStr(double value) {
  v8::internal::ScopedVector<char> buffer(
      v8::internal::kDoubleToCStringMinBufferSize);
  const char* str = v8::internal::DoubleToCString(value, buffer);
  if (str == nullptr)
    return nullptr;
  std::unique_ptr<char[]> result(new char[strlen(str) + 1]);
  memcpy(result.get(), str, strlen(str) + 1);
  DCHECK_EQ(0, result[strlen(str)]);
  return result;
}
}  // namespace platform
}  // namespace json
}  // namespace v8_crdtp
