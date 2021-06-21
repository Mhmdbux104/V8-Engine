// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMMON_TORQUE_H_
#define V8_COMMON_TORQUE_H_

#include "src/common/globals.h"

namespace v8 {
namespace internal {
namespace tq {

template <typename...>
class Torque {};

template <typename>
class Field {
 public:
  using Offset = const int;
};

// Class annotations.
struct Export {};
struct CustomCppClass {};
struct CustomMap {};
template <std::size_t I>
struct ApiExposedInstanceTypeValue {};
struct HighestInstanceTypeWithinParentClassRange {};
struct NoTorque {};
struct NoVerifier {};

}  // namespace tq
}  // namespace internal
}  // namespace v8

#endif  // V8_COMMON_TORQUE_H_
