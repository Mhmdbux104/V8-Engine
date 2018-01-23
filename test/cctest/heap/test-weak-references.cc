// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/assembler-inl.h"
#include "src/factory.h"
#include "src/isolate.h"
#include "test/cctest/cctest.h"
#include "test/cctest/heap/heap-utils.h"

namespace v8 {
namespace internal {
namespace heap {

// FIXME: the tests don't work in debug, only in optdebug, because the object
// structure is too hacky.
TEST(WeakReferencesBasic) {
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

TEST(WeakReferencesOldToOld) {
  // Like WeakReferencesBasic, but the updated weak slot is in the old space,
  // and referring to an old space object.
  ManualGCScope manual_gc_scope;
  FLAG_manual_evacuation_candidates_selection = true;
  CcTest::InitializeVM();
  Isolate* isolate = CcTest::i_isolate();
  Factory* factory = isolate->factory();
  Heap* heap = isolate->heap();

  HandleScope outer_scope(isolate);
  Handle<ScopeInfo> scope_info = factory->NewScopeInfo(1);
  Handle<SharedFunctionInfo> sfi = factory->NewSharedFunctionInfo(Handle<String>::null(), kNormalFunction, Handle<Code>::null(), scope_info);
  Handle<FeedbackVector> fv = factory->NewFeedbackVector(sfi, TENURED);

  // Create a new FixedArray which the FeedbackVector will point to.
  Handle<FixedArray> fixed_array = factory->NewFixedArray(1, TENURED);
  CHECK(heap->InOldSpaceSlow(reinterpret_cast<Address>(*fixed_array)));
  fv->set_optimized_code_weak_or_smi(WeakHeapObject::FromHeapObject(*fixed_array));

  Page* page_before_gc = Page::FromAddress(fixed_array->address());
  heap::ForceEvacuationCandidate(page_before_gc);
  CcTest::CollectAllGarbage();
  CHECK(heap->InOldSpaceSlow(reinterpret_cast<Address>(*fixed_array)));

  WeakHeapObject* weak_code = fv->optimized_code_weak_or_smi()->ToWeakHeapObject();
  HeapObject* heap_object;
  CHECK(weak_code->IsWeakHeapObject(&heap_object));
  CHECK_EQ(heap_object, *fixed_array);
}

// FIXME: add NewToOld.

}  // namespace heap
}  // namespace internal
}  // namespace v8
