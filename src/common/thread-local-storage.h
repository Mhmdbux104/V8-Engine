// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMMON_THREAD_LOCAL_STORAGE_H_
#define V8_COMMON_THREAD_LOCAL_STORAGE_H_

#include "include/v8config.h"

// On component builds, always hide the thread_local variable behind a call.
// This avoids complexity with "global-dyn" and allows to use "local-dyn"
// instead, across all platforms. On non-component (release) builds, don't hide
// the variable behind the call (to improve performance in access time), but use
// different tls models on different platforms. On Windows, since chrome is
// linked into the chrome.dll which is always linked to chrome.exe at static
// link time (DT_NEEDED in ELF terms), use "init-exec". On Android, since the
// library can be opened with "dlopen" (through JNI), use "local-dyn". On other
// systems (Linux/ChromeOS/MacOS) use the fastest "local-exec".

//         |_____component_____|___non-component___|
// ________|_tls_model__|_hide_|_tls_model__|_hide_|
// Windows | local-dyn  | yes  | init-exec  |  no  |
// Android | local-dyn  | yes  | local-dyn  |  no  |
// Other   | local-dyn  | yes  | local-exec |  no  |

// The call is still cheaper than multiple calls through WTF/base/pthread*
// layers.
#if defined(COMPONENT_BUILD)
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

#if defined(V8_TLS_HIDE_IN_LIBRARY)

#define V8_TLS_DECLARE_GETTER(Name, Type, Member) \
  static V8_NOINLINE Type Name();
#define V8_TLS_DEFINE_GETTER(Name, Type, Member) \
  V8_NOINLINE Type Name() { return Member; }

#else  // !defined(V8_TLS_HIDE_IN_LIBRARY)

#define V8_TLS_DECLARE_GETTER(Name, Type, Member) \
  static ALWAYS_INLINE Type Name() { return Member; }
#define V8_TLS_DEFINE_GETTER(Name, Type, Member)

#endif  // defined(V8_TLS_HIDE_IN_LIBRARY)

#endif  // V8_COMMON_THREAD_LOCAL_STORAGE_H_
