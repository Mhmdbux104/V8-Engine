// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/regexp/regexp-experimental.h"

#include "src/regexp/regexp-interpreter.h"

namespace v8 {
namespace internal {

RegexpExperimental::Result RegexpExperimental::MatchForCallFromRuntime(
    Isolate* isolate, Handle<JSRegExp> regexp, Handle<String> subject_string,
    int* output_registers, int output_register_count, int start_position) {
  return IrregexpInterpreter::MatchForCallFromRuntime(
      isolate, regexp, subject_string, output_registers, output_register_count,
      start_position);
}

#ifndef COMPILING_IRREGEXP_FOR_EXTERNAL_EMBEDDER

RegexpExperimental::Result RegexpExperimental::MatchForCallFromJs(
    Address subject, int32_t start_position, Address addr0, Address addr1,
    int* output_registers, int32_t output_register_count, Address addr3,
    RegExp::CallOrigin call_origin, Isolate* isolate, Address regexp) {
  return IrregexpInterpreter::MatchForCallFromJs(
      subject, start_position, addr0, addr1, output_registers,
      output_register_count, addr3, call_origin, isolate, regexp);
}

#endif  // !COMPILING_IRREGEXP_FOR_EXTERNAL_EMBEDDER

}  // namespace internal
}  // namespace v8
