// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/torque/type-oracle.h"

namespace v8 {
namespace internal {
namespace torque {

DEFINE_CONTEXTUAL_VARIABLE(TypeOracle)

// static
bool TypeOracle::IsImplicitlyConvertableFrom(const Type* to, const Type* from) {
  TypeOracle& self = Get();
  std::string name = GetGeneratedCallableName(kFromConstexprMacroName, {to});
  return Declarations::TryLookupMacro(name, {from}) != nullptr;
}

}  // namespace torque
}  // namespace internal
}  // namespace v8
