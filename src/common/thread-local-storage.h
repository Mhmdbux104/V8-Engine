// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMMON_THREAD_LOCAL_STORAGE_H_
#define V8_COMMON_THREAD_LOCAL_STORAGE_H_

#include "include/v8config.h"

#if defined(BUILDING_V8_SHARED)
#define V8_TLS_HIDE_IN_LIBRARY 1
#else
#define V8_TLS_HIDE_IN_LIBRARY 0
#endif

#if V8_TLS_HIDE_IN_LIBRARY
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

#if V8_TLS_HIDE_IN_LIBRARY

#define V8_TLS_DECLARE_GETTER(Name, Type, Member) \
  static V8_NOINLINE Type Name();
#define V8_TLS_DEFINE_GETTER(Name, Type, Member) \
  V8_NOINLINE Type Name() { return Member; }

#else  // !V8_TLS_HIDE_IN_LIBRARY

#define V8_TLS_DECLARE_GETTER(Name, Type, Member) \
  static V8_NOINLINE Type Name() { return Member; }
#define V8_TLS_DEFINE_GETTER(Name, Type, Member)

#endif  // V8_TLS_HIDE_IN_LIBRARY

#endif  // V8_COMMON_THREAD_LOCAL_STORAGE_H_
