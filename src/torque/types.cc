// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <fstream>
#include <iostream>

#include "src/torque/types.h"

namespace v8 {
namespace internal {
namespace torque {

std::ostream& operator<<(std::ostream& os, const TypeVector& types) {
  bool first = true;
  for (auto t : types) {
    if (first) {
      first = false;
    } else {
      os << ", ";
    }
    os << t;
  }
  return os;
}

std::ostream& operator<<(std::ostream& os, const ParameterList& parameters) {
  bool first = true;
  size_t i = 0;
  os << "(";
  for (auto p : parameters.names_) {
    if (first) {
      first = false;
    } else {
      os << ", ";
    }
    Type t = parameters.types_[i++];
    os << p << ": " << t;
  }
  os << ")";
  return os;
}

std::ostream& operator<<(std::ostream& os, const FullSignature& sig) {
  bool first = true;
  size_t i = 0;
  os << "(";
  for (auto p : sig.GetParameterNames()) {
    if (first) {
      first = false;
    } else {
      os << ", ";
    }
    Type t = sig.GetParameterTypes()[i++];
    os << p << ": " << t;
  }
  os << ")";
  if (!sig.GetReturnType().IsVoid()) {
    os << ": " << sig.GetReturnType();
  }
  if (sig.exceptions.size() != 0) {
    os << " throws ";
    first = true;
    for (auto e : sig.exceptions) {
      if (first) {
        first = false;
      } else {
        os << ", ";
      }
      os << e;
    }
  }
  return os;
}

}  // namespace torque
}  // namespace internal
}  // namespace v8
