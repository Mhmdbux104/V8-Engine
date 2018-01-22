// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/assembler-inl.h"
#include "src/factory.h"
// #include "src/heap/mark-compact.h"
#include "src/isolate.h"
// #include "src/objects-inl.h"
#include "test/cctest/cctest.h"
// #include "test/cctest/heap/heap-tester.h"
// #include "test/cctest/heap/heap-utils.h"

namespace v8 {
namespace internal {
namespace heap {

TEST(WeakReferences) {
  CcTest::InitializeVM();
  Isolate* isolate = CcTest::i_isolate();
  Factory* factory = isolate->factory();
  HandleScope outer_scope(isolate);
  Handle<ScopeInfo> scope_info = factory->NewScopeInfo(1);
  Handle<SharedFunctionInfo> sfi = factory->NewSharedFunctionInfo(Handle<String>::null(), kNormalFunction, Handle<Code>::null(), scope_info);
  Handle<FeedbackVector> fv = factory->NewFeedbackVector(sfi);

  MaybeObject* code_object = fv->optimized_code_weak_or_smi();
  CcTest::CollectAllGarbage();
  CHECK_EQ(code_object, fv->optimized_code_weak_or_smi());

  {
    HandleScope inner_scope(isolate);

    // Create a new Code.
    Assembler assm(isolate, nullptr, 0);
    assm.nop();  // supported on all architectures
    CodeDesc desc;
    assm.GetCode(isolate, &desc);
    Handle<Code> code =
        isolate->factory()->NewCode(desc, Code::STUB, Handle<Code>());
    CHECK(code->IsCode());

    fv->set_optimized_code_weak_or_smi(WeakHeapObject::FromHeapObject(*code));
    code_object = fv->optimized_code_weak_or_smi();
    HeapObject* code_heap_object;
    CHECK(fv->optimized_code_weak_or_smi()->IsWeakHeapObject(&code_heap_object));
    CHECK_EQ(*code, code_heap_object);

    CcTest::CollectAllGarbage();

    CHECK(fv->optimized_code_weak_or_smi()->IsWeakHeapObject(&code_heap_object));
    CHECK_EQ(*code, code_heap_object);

    // Drop the last reference.
    code = Handle<Code>::null();
  }
  CcTest::CollectAllGarbage();

  WeakHeapObject* weak_code = fv->optimized_code_weak_or_smi()->ToWeakHeapObject();
  CHECK(weak_code->IsCleared());
}

}  // namespace heap
}  // namespace internal
}  // namespace v8
