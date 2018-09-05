// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/torque/ast.h"

#include "src/torque/declarations.h"

namespace v8 {
namespace internal {
namespace torque {

#define CLONE_IMPLEMENTATION(T)                                \
  T* T::Clone() const {                                        \
    return Declarations::AddNode(base::make_unique<T>(*this)); \
  }
AST_NODE_KIND_LIST(CLONE_IMPLEMENTATION)
#undef CLONE_IMPLEMENTATION

inline std::ostream& GenericDeclaration::Print(std::ostream& out) const {
  out << name << "<";
  bool first = true;
  for (const TypeVariable* v : generic_parameters) {
    if (!first) out << ", ";
    first = false;
    out << *v << ": type";
  }
  return out << ">" << declaration->signature;
}

}  // namespace torque
}  // namespace internal
}  // namespace v8
