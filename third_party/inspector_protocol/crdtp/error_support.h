// Copyright 2020 The Chromium Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_CRDTP_ERROR_SUPPORT_H_
#define V8_CRDTP_ERROR_SUPPORT_H_

#include <cstdint>
#include <string>
#include "export.h"
#include "span.h"

namespace v8_crdtp {
// =============================================================================
// ErrorSupport - For tracking errors in tree structures.
// =============================================================================

class ErrorSupport {
 public:
  void Push();
  void Pop();
  void SetName(const char* name);
  void SetIndex(size_t idx);
  void AddError(const char* error);
  span<uint8_t> Errors() const;

 private:
  struct Segment {
    const char* name = nullptr;
    size_t idx = 0;
  };
  std::vector<Segment> stack_;
  std::string errors_;
};

}  // namespace v8_crdtp

#endif  // V8_CRDTP_ERROR_SUPPORT_H_
