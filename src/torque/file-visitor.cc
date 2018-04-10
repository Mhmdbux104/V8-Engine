// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/torque/file-visitor.h"

#include "src/torque/declarable.h"

namespace v8 {
namespace internal {
namespace torque {

Signature FileVisitor::MakeSignature(
    const ParameterList& parameters, const std::string& return_type,
    const std::vector<std::string>& label_names) {
  Signature result{parameters.names,
                   {GetTypeVector(parameters.types), parameters.has_varargs},
                   GetType(return_type),
                   label_names,
                   {}};
  for (const std::string& label : label_names) {
    result.labels.push_back(new Label(GetLabelDeclarationName(label)));
  }
  return result;
}

}  // namespace torque
}  // namespace internal
}  // namespace v8
