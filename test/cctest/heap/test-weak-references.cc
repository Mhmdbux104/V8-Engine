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
  //CcTest::InitializeVM();
  Isolate* isolate = CcTest::i_isolate();

  // Factory* factory = isolate->factory();

  HandleScope scope(isolate);
  LocalContext env;
  fprintf(stderr, "trying to get new code\n");

  Assembler assm(isolate, nullptr, 0);
  assm.nop();  // supported on all architectures
  CodeDesc desc;
  assm.GetCode(isolate, &desc);
  Handle<Code> code =
      isolate->factory()->NewCode(desc, Code::STUB, Handle<Code>());
  CHECK(code->IsCode());



  fprintf(stderr, "done %d\n", code.is_null());

  // Handle<ScopeInfo> scope_info = factory->NewScopeInfo(1);
  // Handle<SharedFunctionInfo> sfi = factory->NewSharedFunctionInfo(Handle<String>::null(), kNormalFunction, Handle<Code>::null(), scope_info);
  // Handle<FeedbackVector> fv = factory->NewFeedbackVector(sfi);
  // fv.is_null();
  // MaybeObject* code_object = fv->optimized_code_weak_or_smi();
  // printf("code is %p\n", fv->optimized_code_weak_or_smi());
  // CcTest::CollectAllGarbage();
  // printf("code is %p\n", fv->optimized_code_weak_or_smi());
  // CHECK_EQ(code_object, fv->optimized_code_weak_or_smi());

  // // Slightly misuse this function to create a new Code.
  // fv->set_optimized_code_weak_or_smi(WeakHeapObject::FromHeapObject(*code));
  // code_object = fv->optimized_code_weak_or_smi();
  // printf("code is %p\n", fv->optimized_code_weak_or_smi());
  // HeapObject* code_heap_object;
  // CHECK(fv->optimized_code_weak_or_smi()->IsWeakHeapObject(&code_heap_object));
  // CHECK_EQ(*code, code_heap_object);

  // CcTest::CollectAllGarbage();

  // printf("code is %p\n", fv->optimized_code_weak_or_smi());
  // CHECK(fv->optimized_code_weak_or_smi()->IsWeakHeapObject(&code_heap_object));
  // CHECK_EQ(*code, code_heap_object);

  // // Drop the last reference.
  // code = Handle<Code>::null();

  // CcTest::CollectAllGarbage();

  // WeakHeapObject* weak_code = fv->optimized_code_weak_or_smi()->ToWeakHeapObject();
  // CHECK(weak_code->IsCleared());








  // if (FLAG_never_compact) return;
  // // Test the scenario where we reach OOM during compaction and the whole page
  // // is aborted.

  // // Disable concurrent sweeping to ensure memory is in an expected state, i.e.,
  // // we can reach the state of a half aborted page.
  // ManualGCScope manual_gc_scope;
  // FLAG_manual_evacuation_candidates_selection = true;
  // CcTest::InitializeVM();
  // Isolate* isolate = CcTest::i_isolate();
  // Heap* heap = isolate->heap();
  // {
  //   HandleScope scope1(isolate);

  //   heap::SealCurrentObjects(heap);

  //   {
  //     HandleScope scope2(isolate);
  //     CHECK(heap->old_space()->Expand());
  //     auto compaction_page_handles =
  //         heap::CreatePadding(heap, Page::kAllocatableMemory, TENURED);
  //     Page* to_be_aborted_page =
  //         Page::FromAddress(compaction_page_handles.front()->address());
  //     to_be_aborted_page->SetFlag(
  //         MemoryChunk::FORCE_EVACUATION_CANDIDATE_FOR_TESTING);
  //     CheckAllObjectsOnPage(compaction_page_handles, to_be_aborted_page);

  //     heap->set_force_oom(true);
  //     CcTest::CollectAllGarbage();
  //     heap->mark_compact_collector()->EnsureSweepingCompleted();

  //     // Check that all handles still point to the same page, i.e., compaction
  //     // has been aborted on the page.
  //     for (Handle<FixedArray> object : compaction_page_handles) {
  //       CHECK_EQ(to_be_aborted_page, Page::FromAddress(object->address()));
  //     }
  //     CheckInvariantsOfAbortedPage(to_be_aborted_page);
  //   }
  // }
}

}  // namespace heap
}  // namespace internal
}  // namespace v8
