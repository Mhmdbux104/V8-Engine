// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_UTILS_TRACE_OSR_H_
#define V8_UTILS_TRACE_OSR_H_

#include "src/flags/flags.h"
#include "src/utils/utils.h"

namespace v8 {
namespace internal {

#define OSR_EVENT_LIST(V) \
  V(AttemptOptimization)  \
  V(CodeUnavailable)      \
  V(EnterCode)            \
  V(RequestInstallation)  \
  V(SetUrgency)           \
  V(SynchronousFallbackOnCacheMiss)

class TraceOsr final : public AllStatic {
 public:
#define V(Name)                    \
  template <class... Args>         \
  static void Name(Args... args) { \
    Trace<k##Name>(args...);       \
  }
  OSR_EVENT_LIST(V)
#undef V

 private:
  enum Event {
#define V(Name) k##Name,
    OSR_EVENT_LIST(V)
#undef V
  };

  template <Event kEvent, class... Args>
  V8_INLINE static void Trace(Args... args) {
    if (V8_LIKELY(!FLAG_trace_osr)) return;
    TraceImpl<kEvent>(args...);
  }

  template <Event kEvent, class... Args>
  V8_NOINLINE static void TraceImpl(Args... args);
};

#undef OSR_EVENT_LIST

}  // namespace internal
}  // namespace v8

#endif  // V8_UTILS_TRACE_OSR_H_
