// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/regexp/regexp-experimental.h"

#include "src/objects/js-regexp-inl.h"
#include "src/objects/js-regexp.h"
#include "src/objects/string-inl.h"
#include "src/objects/string.h"
#include "src/regexp/regexp-interpreter.h"

namespace v8 {
namespace internal {

#ifndef COMPILING_IRREGEXP_FOR_EXTERNAL_EMBEDDER

RegexpExperimental::Result RegexpExperimental::MatchForCallFromJs(
    Address subject, int32_t start_position, Address addr0, Address addr1,
    int* output_registers, int32_t output_register_count, Address addr3,
    RegExp::CallOrigin call_origin, Isolate* isolate, Address regexp) {
  DCHECK_NOT_NULL(isolate);
  DCHECK_NOT_NULL(output_registers);
  DCHECK(call_origin == RegExp::CallOrigin::kFromJs);

  DisallowHeapAllocation no_gc;
  DisallowJavascriptExecution no_js(isolate);
  DisallowHandleAllocation no_handles;
  DisallowHandleDereference no_deref;

  String subject_string = String::cast(Object(subject));

  JSRegExp regexp_obj = JSRegExp::cast(Object(regexp));

  return Match(regexp_obj, subject_string, output_registers,
               output_register_count, start_position);
}

#endif  // !COMPILING_IRREGEXP_FOR_EXTERNAL_EMBEDDER

RegexpExperimental::Result RegexpExperimental::Match(JSRegExp regexp,
                                                     String subject,
                                                     int* output_registers,
                                                     int output_register_count,
                                                     int subject_index) {
  String needle =
      String::cast(regexp.DataAt(JSRegExp::kExperimentalPatternIndex));

  DCHECK(needle.IsFlat());
  DCHECK(subject.IsFlat());

  int needle_len = needle.length();
  int subject_len = subject.length();

  DCHECK_LT(0, needle_len);

  DCHECK_EQ(output_register_count, 2);

  if (subject_index + needle_len > subject_len) {
    return IrregexpInterpreter::FAILURE;
  }

  int state_num = needle_len + 1;  // TODO(mbid): overflow?
  int accepting_state = needle_len;
  // TODO(mbid): We probably don't want to allocate a new vector here in every
  // execution.
  std::vector<int8_t> in_state(state_num, false);
  in_state[0] = true;

  DisallowHeapAllocation no_gc;
  String::FlatContent needle_content = needle.GetFlatContent(no_gc);
  String::FlatContent subject_content = subject.GetFlatContent(no_gc);

  DCHECK(needle_content.IsFlat());
  DCHECK(subject_content.IsFlat());

  for (; subject_index != subject_len; ++subject_index) {
    uc16 subject_char = subject_content.Get(subject_index);

    for (int needle_index = needle_len - 1; needle_index >= 0; --needle_index) {
      uc16 needle_char = needle_content.Get(needle_index);
      if (in_state[needle_index] && needle_char == subject_char) {
        in_state[needle_index + 1] = true;
      } else {
        in_state[needle_index + 1] = false;
      }
    }
    if (in_state[accepting_state]) {
      int match_end = subject_index + 1;
      int match_begin = match_end - needle_len;
      output_registers[0] = match_begin;
      output_registers[1] = match_end;
      return IrregexpInterpreter::SUCCESS;
    }
  }

  return IrregexpInterpreter::FAILURE;
}

}  // namespace internal
}  // namespace v8
