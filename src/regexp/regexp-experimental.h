// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_REGEXP_REGEXP_EXPERIMENTAL_H_
#define V8_REGEXP_REGEXP_EXPERIMENTAL_H_

#include "src/regexp/regexp-interpreter.h"
#include "src/regexp/regexp.h"

namespace v8 {
namespace internal {

class V8_EXPORT_PRIVATE RegexpExperimental : public AllStatic {
 public:
  using Result = IrregexpInterpreter::Result;

  static Result MatchForCallFromJs(Address subject, int32_t start_position,
                                   Address input_start, Address input_end,
                                   int* output_registers,
                                   int32_t output_register_count,
                                   Address backtrack_stack,
                                   RegExp::CallOrigin call_origin,
                                   Isolate* isolate, Address regexp);

  static Result Match(JSRegExp regexp, String subject, int* output_registers,
                      int output_register_count, int start_position);
};

}  // namespace internal
}  // namespace v8

#endif  // V8_REGEXP_REGEXP_EXPERIMENTAL_H_
