// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_TORQUE_TORQUE_COMPILER_H_
#define V8_TORQUE_TORQUE_COMPILER_H_

#include "src/torque/ast.h"
#include "src/torque/contextual.h"
#include "src/torque/source-positions.h"
#include "src/torque/utils.h"

namespace v8 {
namespace internal {
namespace torque {

struct TorqueCompilerOptions {
  std::string output_directory;
  bool verbose;

  static TorqueCompilerOptions Default() { return {"", false}; }
};

class TorqueCompiler {
 public:
  explicit TorqueCompiler(
      TorqueCompilerOptions options = TorqueCompilerOptions::Default())
      : options_(options),
        source_file_map_scope_(),
        unknown_source_file_scope_(SourceFileMap::AddSource("<unknown>")),
        ast_scope_(),
        lint_error_status_scope_() {}

  void Compile(std::vector<std::string> files);

 private:
  TorqueCompilerOptions options_;

  SourceFileMap::Scope source_file_map_scope_;
  CurrentSourceFile::Scope unknown_source_file_scope_;
  CurrentAst::Scope ast_scope_;
  LintErrorStatus::Scope lint_error_status_scope_;
};

}  // namespace torque
}  // namespace internal
}  // namespace v8

#endif  // V8_TORQUE_TORQUE_COMPILER_H_
