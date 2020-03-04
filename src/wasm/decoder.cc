// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/decoder.h"

namespace v8 {
namespace internal {
namespace wasm {

void Decoder::error(const char* msg) { errorf(pc_offset(), "%s", msg); }
void Decoder::error(const uint8_t* pc, const char* msg) {
  errorf(pc_offset(pc), "%s", msg);
}
void Decoder::error(uint32_t offset, const char* msg) {
  errorf(offset, "%s", msg);
}

void Decoder::errorf(uint32_t offset, const char* format, ...) {
  va_list args;
  va_start(args, format);
  verrorf(offset, format, args);
  va_end(args);
}

void Decoder::errorf(const uint8_t* pc, const char* format, ...) {
  va_list args;
  va_start(args, format);
  verrorf(pc_offset(pc), format, args);
  va_end(args);
}

void Decoder::verrorf(uint32_t offset, const char* format, va_list args) {
  // Only report the first error.
  if (!ok()) return;
  constexpr int kMaxErrorMsg = 256;
  EmbeddedVector<char, kMaxErrorMsg> buffer;
  int len = VSNPrintF(buffer, format, args);
  CHECK_LT(0, len);
  error_ = {offset, {buffer.begin(), static_cast<size_t>(len)}};
  onFirstError();
}

// void Decoder::verrorf(uint32_t offset, const char* format, va_list args) {
//   // Only report the first error.
//   if (!ok()) return;
//   constexpr int kMaxErrorMsg = 256;
//   std::string message(kMaxErrorMsg, 0);
//   int len = base::OS::VSNPrintF(&message[0], kMaxErrorMsg, format, args);
//   CHECK_LT(0, len);
//   message.resize(len);
//   error_ = {offset, std::move(message)};
//   onFirstError();
// }

}  // namespace wasm
}  // namespace internal
}  // namespace v8
