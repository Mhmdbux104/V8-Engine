// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BASE_VLQ_BASE64_H_
#define V8_BASE_VLQ_BASE64_H_

#include <string>

namespace v8 {
namespace base {
int charToDigitDecode(unsigned char c);
int VLQBase64Decode(const std::string& s, std::size_t& pos);
}  // namespace base
}  // namespace v8
#endif  // V8_BASE_VLQ_BASE64_H_
