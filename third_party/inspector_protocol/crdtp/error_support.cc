// Copyright 2020 The Chromium Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "error_support.h"

namespace v8_crdtp {

span<uint8_t> ErrorSupport::Errors() const {
  return SpanFrom(errors_);
}

void ErrorSupport::Push() {
  stack_.emplace_back();
}

void ErrorSupport::Pop() {
  stack_.pop_back();
}

void ErrorSupport::SetName(const char* name) {
  stack_.back().name = name;
}

void ErrorSupport::SetIndex(size_t idx) {
  stack_.back().idx = idx;
}

void ErrorSupport::AddError(const char* error) {
  if (!errors_.empty())
    errors_ += "; ";
  for (size_t ii = 0; ii < stack_.size(); ++ii) {
    if (ii)
      errors_ += ".";
    const Segment& s = stack_[ii];
    if (s.name)
      errors_ += s.name;
    else
      errors_ += std::to_string(s.idx);
  }
  errors_ += ": ";
  errors_ += error;
}

}  // namespace v8_crdtp
