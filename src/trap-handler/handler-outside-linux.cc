// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <signal.h>

#include "src/trap-handler/trap-handler-internal.h"

namespace v8 {
namespace internal {
namespace trap_handler {

V8_EXPORT_PRIVATE bool RegisterDefaultSignalHandler() {
#if !V8_OS_ANDROID
  struct sigaction action;
  action.sa_sigaction = HandleSignal;
  action.sa_flags = SA_SIGINFO;
  sigemptyset(&action.sa_mask);
  // {sigaction} installs a new custom segfault handler. On success, it returns
  // 0. If we get a nonzero value, we report an error to the caller by returning
  // false.
  if (sigaction(SIGSEGV, &action, nullptr) != 0) {
    return false;
  }

  return true;
#else
  return false;
#endif
}

}  // namespace trap_handler
}  // namespace internal
}  // namespace v8
