// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_V8_OOP_JIT_H_
#define INCLUDE_V8_OOP_JIT_H_

#include "v8config.h"  // NOLINT(build/include_directory)

namespace v8 {

using JitProcessHandle = void*;

using JitServerConnectFn = bool (*)();
using SendJitMessageFn = bool (*)(const void* data, size_t size);
using ReceiveJitMessageFn = bool (*)(void* data, size_t size);

class V8_EXPORT JitServer {
 public:
  static JitServer* Get();

  void Initialize(v8::JitProcessHandle process_handle);
  bool ProcessMessage();
};

class V8_EXPORT OopJit {
 public:
  static void SetConnectToJitServerFn(JitServerConnectFn fn);
  static void SetSendJitMessageFn(SendJitMessageFn fn);
  static void SetReceiveJitMessageFn(ReceiveJitMessageFn fn);
};

}  // namespace v8

#endif  // INCLUDE_V8_OOP_JIT_H_
