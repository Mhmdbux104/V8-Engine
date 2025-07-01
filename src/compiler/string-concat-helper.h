// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_STRING_CONCAT_HELPER_H_
#define V8_COMPILER_STRING_CONCAT_HELPER_H_

#include "src/handles/handles.h"
#include "src/objects/string.h"

namespace v8::internal::compiler {

class JSHeapBroker;

class StringConcatHelper {
 public:
  StringConcatHelper(const StringConcatHelper&) = delete;
  StringConcatHelper& operator=(const StringConcatHelper&) = delete;

  static Handle<String> Concatenate(Handle<String> left, Handle<String> right,
                                    JSHeapBroker* broker);
};

}  // namespace v8::internal::compiler

#endif  // V8_COMPILER_STRING_CONCAT_HELPER_H_
