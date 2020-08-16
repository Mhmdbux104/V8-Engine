// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/regexp/experimental/regexp-experimental-compilation.h"

#include "src/objects/js-regexp-inl.h"

namespace v8 {
namespace internal {
namespace experimental_regexp {

void Initialize(Isolate* isolate, Handle<JSRegExp> re, Handle<String> source,
                JSRegExp::Flags flags, int capture_count) {
  // TODO(mbid,v8:10765): Actually compile here (we're currently only dealing
  // with string searches here, no operators)
  if (FLAG_trace_experimental_regexp_engine) {
    std::cout << "Using experimental regexp engine for: " << *source
              << std::endl;
  }

  isolate->factory()->SetRegExpExperimentalData(re, source, flags,
                                                capture_count);
}

bool IsCompiled(Handle<JSRegExp> re) {
  return re->DataAt(JSRegExp::kExperimentalPatternIndex).IsString();
}

void Compile(Isolate* isolate, Handle<JSRegExp> re) {
  // TODO(mbid,v8:10765): Actually compile here.
  Handle<FixedArray> data =
      Handle<FixedArray>(FixedArray::cast(re->data()), isolate);
  Handle<Code> trampoline = BUILTIN_CODE(isolate, RegExpExperimentalTrampoline);

  data->set(JSRegExp::kIrregexpLatin1CodeIndex, *trampoline);
  data->set(JSRegExp::kIrregexpUC16CodeIndex, *trampoline);

  data->set(JSRegExp::kExperimentalPatternIndex,
            data->get(JSRegExp::kSourceIndex));
}

}  // namespace experimental_regexp
}  // namespace internal
}  // namespace v8
