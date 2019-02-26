// Copyright 2014 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_BACKEND_REGISTER_ALLOCATOR_VERIFIER_H_
#define V8_COMPILER_BACKEND_REGISTER_ALLOCATOR_VERIFIER_H_

namespace v8 {
namespace internal {

class Zone;
class RegisterConfiguration;

namespace compiler {

class InstructionSequence;

void VerifyRegisterAssignment(Zone* zone, const RegisterConfiguration* config,
                              const InstructionSequence* sequence,
                              bool verify_gap_moves, const char* caller_info);

}  // namespace compiler
}  // namespace internal
}  // namespace v8

#endif  // V8_COMPILER_BACKEND_REGISTER_ALLOCATOR_VERIFIER_H_
