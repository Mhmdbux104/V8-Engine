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

class V8DebuggerIdImpl : public V8DebuggerId {
 public:
  V8DebuggerIdImpl() = default;
  explicit V8DebuggerIdImpl(std::pair<int64_t, int64_t>);
  explicit V8DebuggerIdImpl(const String16&);
  V8DebuggerIdImpl(const V8DebuggerIdImpl&) V8_NOEXCEPT = default;
  ~V8DebuggerIdImpl() = default;

  // V8DebuggerId:
  std::unique_ptr<StringBuffer> toString() const override;
  bool isValid() const override;
  std::pair<int64_t, int64_t> pair() const override;

  static V8DebuggerIdImpl generate(V8InspectorImpl*);

  String16 toString16() const;

 private:
  int64_t m_first = 0;
  int64_t m_second = 0;
};

}  // namespace v8_inspector

#endif  // V8_INSPECTOR_V8_DEBUGGER_ID_IMPL_H_
