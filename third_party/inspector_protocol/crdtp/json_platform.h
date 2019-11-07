// Copyright 2019 The Chromium Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_CRDTP_JSON_PLATFORM_H_
#define V8_CRDTP_JSON_PLATFORM_H_

#include <memory>
#include <string>

namespace v8_crdtp {
namespace json {
// These routines are implemented in json_platform.cc. The reference
// implementation is for single-threaded use only; clients of this library
// (Chromium, V8, ...) may want to replace it with their own implementation,
// by tweaking json_platform.cc.
namespace platform {
// Parses |str| into |result|. Returns false iff there are
// leftover characters or parsing errors.
bool StrToD(const char* str, double* result);

// Prints |value| in a format suitable for JSON.
std::string DToStr(double value);
}  // namespace platform
}  // namespace json
}  // namespace v8_crdtp

#endif  // V8_CRDTP_JSON_PLATFORM_H_
