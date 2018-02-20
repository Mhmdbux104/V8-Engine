// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/constants-cache-builder.h"

#include "src/builtins/builtins.h"
#include "src/code-stubs.h"
#include "src/heap/heap-inl.h"
#include "src/objects/code-inl.h"

namespace v8 {
namespace internal {

BuiltinsConstantsCacheBuilder::BuiltinsConstantsCacheBuilder(Isolate* isolate)
    : isolate_(isolate) {
  DCHECK_EQ(isolate_->heap()->empty_fixed_array(),
            isolate_->heap()->builtins_constants_cache());
}

void BuiltinsConstantsCacheBuilder::Finalize() {
  HandleScope handle_scope(isolate_);
  Handle<FixedArray> old_cache(isolate_->heap()->builtins_constants_cache(),
                               isolate_);
  Handle<FixedArray> cache =
      isolate_->factory()->CopyFixedArrayUpTo(old_cache, size_, TENURED);
  isolate_->heap()->SetBuiltinsConstantsCache(*cache);
}

uint32_t BuiltinsConstantsCacheBuilder::AddCodeObject(Handle<Code> code) {
  HandleScope handle_scope(isolate_);

  key_t key = GetKey(code);
  auto iter = map_.find(key);
  if (iter == map_.end()) {
    uint32_t index = AddObject(code);
    map_.emplace(key, index);
    return index;
  } else {
    return iter->second;
  }
}

uint32_t BuiltinsConstantsCacheBuilder::AddObject(Handle<Object> object) {
  HandleScope handle_scope(isolate_);

  const uint32_t index = size_++;

  // Note: The cache must be in old space in order to be treated as a constant
  // in the root set. That in turn is required to generate accesses through
  // the root pointer in CSA.
  Handle<FixedArray> old_cache(isolate_->heap()->builtins_constants_cache(),
                               isolate_);
  Handle<FixedArray> cache =
      FixedArray::SetAndGrow(old_cache, index, object, TENURED);
  isolate_->heap()->SetBuiltinsConstantsCache(*cache);

  return index;
}

// static
BuiltinsConstantsCacheBuilder::key_t BuiltinsConstantsCacheBuilder::GetKey(
    Handle<Code> code) {
  switch (code->kind()) {
    case Code::BUILTIN: {
      STATIC_ASSERT(CodeStub::LAST_CODE_STUB_ID < 0xFFFFFFFFUL);
      return (static_cast<uint64_t>(CodeStub::LAST_CODE_STUB_ID + 1) << 32) |
             code->builtin_index();
    } break;
    case Code::STUB: {
      uint32_t stub_key = code->stub_key();
      auto minor = CodeStub::MinorKeyFromKey(stub_key);
      uint32_t major = CodeStub::MajorKeyFromKey(stub_key);
      STATIC_ASSERT((std::is_same<decltype(minor), uint32_t>::value));
      return (static_cast<uint64_t>(major) << 32) | minor;
    } break;
    default:
      UNREACHABLE();
  }
}

}  // namespace internal
}  // namespace v8
