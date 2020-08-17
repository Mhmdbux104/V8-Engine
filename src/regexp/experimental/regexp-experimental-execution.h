// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_REGEXP_EXPERIMENTAL_REGEXP_EXPERIMENTAL_EXECUTION_H_
#define V8_REGEXP_EXPERIMENTAL_REGEXP_EXPERIMENTAL_EXECUTION_H_

#include "src/regexp/regexp.h"

namespace v8 {
namespace internal {

namespace experimental_regexp {

int32_t MatchForCallFromJs(Address subject, int32_t start_position,
                           Address input_start, Address input_end,
                           int* output_registers, int32_t output_register_count,
                           Address backtrack_stack,
                           RegExp::CallOrigin call_origin, Isolate* isolate,
                           Address regexp);

MaybeHandle<Object> Exec(Isolate* isolate, Handle<JSRegExp> regexp,
                         Handle<String> subject, int index,
                         Handle<RegExpMatchInfo> last_match_info);
int32_t ExecRaw(JSRegExp regexp, String subject, int32_t* output_registers,
                int32_t output_register_count, int32_t subject_index);

}  // namespace experimental_regexp
}  // namespace internal
}  // namespace v8

#endif  // V8_REGEXP_EXPERIMENTAL_REGEXP_EXPERIMENTAL_EXECUTION_H_
