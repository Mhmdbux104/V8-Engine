// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <fstream>
#include <iostream>

#include "src/torque/types.h"

namespace v8 {
namespace internal {
namespace torque {

std::ostream& operator<<(std::ostream& os, const ParameterList& parameters) {
  bool first = true;
  size_t i = 0;
  os << "(";
  for (auto p : (*parameters.names)) {
    if (first) {
      first = false;
    } else {
      os << ", ";
    }
    Type t = (*parameters.types)[i++];
    os << p << ": " << t;
  }
  os << ")";
  return os;
}

}  // namespace torque
}  // namespace internal
}  // namespace v8
