// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_SANDBOX_ISOLATE_INL_H_
#define V8_SANDBOX_ISOLATE_INL_H_

#include "src/execution/isolate.h"

namespace v8 {
namespace internal {

template <typename IsolateT>
IsolateForSandbox::IsolateForSandbox(IsolateT* isolate)
    : isolate_(isolate->ForSandbox()) {}

#ifdef V8_COMPRESS_POINTERS
ExternalPointerTable& IsolateForSandbox::external_pointer_table() {
  return isolate_->external_pointer_table();
}

const ExternalPointerTable& IsolateForSandbox::external_pointer_table() const {
  return isolate_->external_pointer_table();
}

ExternalPointerTable::Space*
IsolateForSandbox::read_only_external_pointer_space() {
  // TODO(saelo): maybe also expose this on Isolate for consistency?
  return isolate_->heap()->read_only_external_pointer_space();
}

ExternalPointerTable::Space* IsolateForSandbox::external_pointer_space() {
  // TODO(saelo): maybe also expose this on Isolate for consistency?
  return isolate_->heap()->external_pointer_space();
}

ExternalPointerTable& IsolateForSandbox::shared_external_pointer_table() {
  return isolate_->shared_external_pointer_table();
}

const ExternalPointerTable& IsolateForSandbox::shared_external_pointer_table()
    const {
  return isolate_->shared_external_pointer_table();
}

ExternalPointerTable::Space*
IsolateForSandbox::shared_external_pointer_space() {
  return isolate_->shared_external_pointer_space();
}

CodePointerTable::Space* IsolateForSandbox::read_only_code_pointer_space() {
  return isolate_->read_only_heap()->code_pointer_space();
}

CodePointerTable::Space* IsolateForSandbox::code_pointer_space() {
  return isolate_->heap()->code_pointer_space();
}

TrustedPointerTable& IsolateForSandbox::trusted_pointer_table() const {
  return isolate_->trusted_pointer_table();
}

TrustedPointerTable::Space* IsolateForSandbox::trusted_pointer_space() const {
  return isolate_->heap()->trusted_pointer_space();
}
#endif  // V8_COMPRESS_POINTERS

}  // namespace internal
}  // namespace v8

#endif  // V8_SANDBOX_ISOLATE_INL_H_
