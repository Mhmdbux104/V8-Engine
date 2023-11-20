// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_SANDBOX_ISOLATE_H_
#define V8_SANDBOX_ISOLATE_H_

#include "src/sandbox/code-pointer-table.h"
#include "src/sandbox/external-pointer-table.h"
#include "src/sandbox/trusted-pointer-table.h"

namespace v8 {
namespace internal {

class Isolate;

// A reference to an Isolate that only provides access to the pointer tables
// owned by that Isolate, and therefore exposes only the parts of an Isolate
// that are related to the sandbox. Can be used off-thread and implicitly
// constructed from both an Isolate* and a LocalIsolate*.
class V8_EXPORT_PRIVATE IsolateForSandbox final {
 public:
  template <typename IsolateT>
  IsolateForSandbox(IsolateT* isolate);  // NOLINT(runtime/explicit)

#ifdef V8_COMPRESS_POINTERS
  inline ExternalPointerTable& external_pointer_table();

  inline const ExternalPointerTable& external_pointer_table() const;

  inline ExternalPointerTable::Space* read_only_external_pointer_space();

  inline ExternalPointerTable::Space* external_pointer_space();

  inline ExternalPointerTable& shared_external_pointer_table();

  inline const ExternalPointerTable& shared_external_pointer_table() const;

  inline ExternalPointerTable::Space* shared_external_pointer_space();

  inline CodePointerTable::Space* read_only_code_pointer_space();

  inline CodePointerTable::Space* code_pointer_space();

  inline TrustedPointerTable& trusted_pointer_table() const;

  inline TrustedPointerTable::Space* trusted_pointer_space() const;
#endif  // V8_COMPRESS_POINTERS

#ifdef V8_ENABLE_SANDBOX
  // TODO add GetTableForTag etc. here
#endif  // V8_ENABLE_SANDBOX

 private:
  Isolate* const isolate_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_SANDBOX_ISOLATE_H_
