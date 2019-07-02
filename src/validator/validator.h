// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_VALIDATOR_VALIDATOR_H_
#define V8_VALIDATOR_VALIDATOR_H_

#include "src/utils/vector.h"

namespace v8 {
namespace internal {

class AssemblyValidator {
 public:
  explicit AssemblyValidator(Vector<const uint8_t> bytes) : bytes_(bytes) {}

  bool Validate();

 private:
  const Vector<const uint8_t> bytes_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_VALIDATOR_VALIDATOR_H_
