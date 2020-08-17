// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_REGEXP_EXPERIMENTAL_REGEXP_EXPERIMENTAL_COMPILATION_H_
#define V8_REGEXP_EXPERIMENTAL_REGEXP_EXPERIMENTAL_COMPILATION_H_

#include "src/objects/js-regexp.h"

namespace v8 {
namespace internal {
namespace experimental_regexp {

void Initialize(Isolate* isolate, Handle<JSRegExp> re, Handle<String> pattern,
                JSRegExp::Flags flags, int capture_count);

bool IsCompiled(Handle<JSRegExp> re);

void Compile(Isolate* isolate, Handle<JSRegExp> re);

}  // namespace experimental_regexp
}  // namespace internal
}  // namespace v8

#endif  // V8_REGEXP_EXPERIMENTAL_REGEXP_EXPERIMENTAL_COMPILATION_H_
