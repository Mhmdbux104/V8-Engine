// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_INSPECTOR_V8_DEBUGGER_ID_IMPL_H_
#define V8_INSPECTOR_V8_DEBUGGER_ID_IMPL_H_

#include <memory>
#include <utility>

#include "include/v8-inspector.h"
#include "src/base/macros.h"
#include "src/inspector/protocol/Forward.h"

namespace v8_inspector {

class StringBuffer;
class V8InspectorImpl;

class V8DebuggerIdImpl {
 public:
  V8DebuggerIdImpl() = default;
  explicit V8DebuggerIdImpl(std::pair<int64_t, int64_t>);
  explicit V8DebuggerIdImpl(const String16&);
  V8DebuggerIdImpl(const V8DebuggerIdImpl&) V8_NOEXCEPT = default;
  V8DebuggerIdImpl& operator=(const V8DebuggerIdImpl&) V8_NOEXCEPT = default;

  static V8DebuggerIdImpl generate(V8InspectorImpl*);

  V8DebuggerId toV8DebuggerId() const;
  String16 toString() const;
  bool isValid() const;
  std::pair<int64_t, int64_t> pair() const;

 private:
  V8DebuggerId m_debugger_id;
};

}  // namespace v8_inspector

#endif  // V8_INSPECTOR_V8_DEBUGGER_ID_IMPL_H_
