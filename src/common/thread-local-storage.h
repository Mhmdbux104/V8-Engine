// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMMON_THREAD_LOCAL_STORAGE_H_
#define V8_COMMON_THREAD_LOCAL_STORAGE_H_

#include "include/v8config.h"

#if defined(COMPONENT_BUILD) || defined(V8_TLS_USED_IN_LIBRARY)
#define V8_TLS_LIBRARY_MODE 1
#else
#define V8_TLS_LIBRARY_MODE 0
#endif

// This is the same logic as in
// third_party/blink/renderer/platform/heap/thread_local.h in the Chromium repo.
// It also gives explanations why we use each model here.
#if V8_TLS_LIBRARY_MODE
#define V8_TLS_MODEL "local-dynamic"
#else
#if defined(OS_WIN)
#define V8_TLS_MODEL "initial-exec"
#elif defined(OS_ANDROID)
#define V8_TLS_MODEL "local-dynamic"
#else
#define V8_TLS_MODEL "local-exec"
#endif
#endif

#if V8_TLS_LIBRARY_MODE

#define V8_TLS_DECLARE_GETTER(Name, Type, Member) \
  static V8_NOINLINE Type Name();
#define V8_TLS_DEFINE_GETTER(Name, Type, Member) \
  V8_NOINLINE Type Name() { return Member; }

#else  // !V8_TLS_LIBRARY_MODE

#define V8_TLS_DECLARE_GETTER(Name, Type, Member) \
  static V8_NOINLINE Type Name() { return Member; }
#define V8_TLS_DEFINE_GETTER(Name, Type, Member)

#endif  // V8_TLS_LIBRARY_MODE

#endif  // V8_COMMON_THREAD_LOCAL_STORAGE_H_
