// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/v8-array-buffer.h"
#include "include/v8-initialization.h"
#include "include/v8-isolate.h"
#include "src/common/globals.h"
#include "src/handles/handles-inl.h"
#include "src/heap/heap.h"
#include "src/heap/read-only-spaces.h"
#include "src/objects/fixed-array-inl.h"
#include "src/objects/fixed-array.h"
#include "src/objects/heap-object.h"
#include "test/cctest/cctest.h"

namespace v8 {
namespace internal {

namespace {
const int kNumIterations = 2000;

template <typename Callback>
void SetupClientIsolateAndRunCallback(v8::Isolate* main_isolate,
                                      Callback callback) {
  std::unique_ptr<v8::ArrayBuffer::Allocator> allocator(
      v8::ArrayBuffer::Allocator::NewDefaultAllocator());

  v8::Isolate::CreateParams create_params;
  create_params.array_buffer_allocator = allocator.get();
  create_params.experimental_attach_to_shared_heap_of = main_isolate;
  v8::Isolate* client_isolate = v8::Isolate::New(create_params);
  Isolate* i_client_isolate = reinterpret_cast<Isolate*>(client_isolate);

  callback(client_isolate, i_client_isolate);

  client_isolate->Dispose();
}

class SharedOldSpaceAllocationThread final : public v8::base::Thread {
 public:
  explicit SharedOldSpaceAllocationThread(v8::Isolate* main)
      : v8::base::Thread(
            base::Thread::Options("SharedOldSpaceAllocationThread")),
        main_(main) {}

  void Run() override {
    SetupClientIsolateAndRunCallback(main_, [](v8::Isolate* client_isolate,
                                               Isolate* i_client_isolate) {
      HandleScope scope(i_client_isolate);

      for (int i = 0; i < kNumIterations; i++) {
        i_client_isolate->factory()->NewFixedArray(10,
                                                   AllocationType::kSharedOld);
      }

      CcTest::CollectGarbage(OLD_SPACE, i_client_isolate);

      v8::platform::PumpMessageLoop(i::V8::GetCurrentPlatform(),
                                    client_isolate);
    });
  }

  v8::Isolate* main_;
};
}  // namespace

UNINITIALIZED_TEST(ConcurrentAllocationInSharedOldSpace) {
  if (!ReadOnlyHeap::IsReadOnlySpaceShared()) return;
  std::unique_ptr<v8::ArrayBuffer::Allocator> allocator(
      v8::ArrayBuffer::Allocator::NewDefaultAllocator());

  v8::Isolate::CreateParams create_params;
  create_params.array_buffer_allocator = allocator.get();
  create_params.experimental_create_shared_heap = true;
  v8::Isolate* main_isolate = v8::Isolate::New(create_params);

  std::vector<std::unique_ptr<SharedOldSpaceAllocationThread>> threads;
  const int kThreads = 4;

  for (int i = 0; i < kThreads; i++) {
    auto thread =
        std::make_unique<SharedOldSpaceAllocationThread>(main_isolate);
    CHECK(thread->Start());
    threads.push_back(std::move(thread));
  }

  for (auto& thread : threads) {
    thread->Join();
  }

  main_isolate->Dispose();
}

namespace {
class SharedLargeOldSpaceAllocationThread final : public v8::base::Thread {
 public:
  explicit SharedLargeOldSpaceAllocationThread(v8::Isolate* main)
      : v8::base::Thread(
            base::Thread::Options("SharedOldSpaceAllocationThread")),
        main_(main) {}

  void Run() override {
    SetupClientIsolateAndRunCallback(
        main_, [](v8::Isolate* client_isolate, Isolate* i_client_isolate) {
          HandleScope scope(i_client_isolate);
          const int kNumIterations = 50;

          for (int i = 0; i < kNumIterations; i++) {
            HandleScope scope(i_client_isolate);
            Handle<FixedArray> fixed_array =
                i_client_isolate->factory()->NewFixedArray(
                    kMaxRegularHeapObjectSize / kTaggedSize,
                    AllocationType::kSharedOld);
            CHECK(MemoryChunk::FromHeapObject(*fixed_array)->IsLargePage());
          }

          CcTest::CollectGarbage(OLD_SPACE, i_client_isolate);

          v8::platform::PumpMessageLoop(i::V8::GetCurrentPlatform(),
                                        client_isolate);
        });
  }

  v8::Isolate* main_;
};
}  // namespace

UNINITIALIZED_TEST(ConcurrentAllocationInSharedLargeOldSpace) {
  if (!ReadOnlyHeap::IsReadOnlySpaceShared()) return;
  std::unique_ptr<v8::ArrayBuffer::Allocator> allocator(
      v8::ArrayBuffer::Allocator::NewDefaultAllocator());

  v8::Isolate::CreateParams create_params;
  create_params.array_buffer_allocator = allocator.get();
  create_params.experimental_create_shared_heap = true;
  v8::Isolate* main_isolate = v8::Isolate::New(create_params);

  std::vector<std::unique_ptr<SharedLargeOldSpaceAllocationThread>> threads;
  const int kThreads = 4;

  for (int i = 0; i < kThreads; i++) {
    auto thread =
        std::make_unique<SharedLargeOldSpaceAllocationThread>(main_isolate);
    CHECK(thread->Start());
    threads.push_back(std::move(thread));
  }

  for (auto& thread : threads) {
    thread->Join();
  }

  main_isolate->Dispose();
}

namespace {
class SharedMapSpaceAllocationThread final : public v8::base::Thread {
 public:
  explicit SharedMapSpaceAllocationThread(v8::Isolate* main)
      : v8::base::Thread(
            base::Thread::Options("SharedMapSpaceAllocationThread")),
        main_(main) {}

  void Run() override {
    SetupClientIsolateAndRunCallback(
        main_, [](v8::Isolate* client_isolate, Isolate* i_client_isolate) {
          HandleScope scope(i_client_isolate);

          for (int i = 0; i < kNumIterations; i++) {
            i_client_isolate->factory()->NewMap(
                NATIVE_CONTEXT_TYPE, kVariableSizeSentinel,
                TERMINAL_FAST_ELEMENTS_KIND, 0, AllocationType::kSharedMap);
          }

          CcTest::CollectGarbage(OLD_SPACE, i_client_isolate);

          v8::platform::PumpMessageLoop(i::V8::GetCurrentPlatform(),
                                        client_isolate);
        });
  }

  v8::Isolate* main_;
};
}  // namespace

UNINITIALIZED_TEST(ConcurrentAllocationInSharedMapSpace) {
  if (!ReadOnlyHeap::IsReadOnlySpaceShared()) return;
  std::unique_ptr<v8::ArrayBuffer::Allocator> allocator(
      v8::ArrayBuffer::Allocator::NewDefaultAllocator());

  v8::Isolate::CreateParams create_params;
  create_params.array_buffer_allocator = allocator.get();
  create_params.experimental_create_shared_heap = true;
  v8::Isolate* main_isolate = v8::Isolate::New(create_params);

  std::vector<std::unique_ptr<SharedMapSpaceAllocationThread>> threads;
  const int kThreads = 4;

  for (int i = 0; i < kThreads; i++) {
    auto thread =
        std::make_unique<SharedMapSpaceAllocationThread>(main_isolate);
    CHECK(thread->Start());
    threads.push_back(std::move(thread));
  }

  for (auto& thread : threads) {
    thread->Join();
  }

  main_isolate->Dispose();
}

UNINITIALIZED_TEST(SharedCollectionWithoutClients) {
  if (!ReadOnlyHeap::IsReadOnlySpaceShared()) return;
  std::unique_ptr<v8::ArrayBuffer::Allocator> allocator(
      v8::ArrayBuffer::Allocator::NewDefaultAllocator());

  v8::Isolate::CreateParams create_params;
  create_params.array_buffer_allocator = allocator.get();
  create_params.experimental_create_shared_heap = true;
  v8::Isolate* main_isolate = v8::Isolate::New(create_params);
  Isolate* shared_isolate =
      reinterpret_cast<Isolate*>(main_isolate)->shared_isolate();

  DCHECK_NULL(shared_isolate->heap()->new_space());
  DCHECK_NULL(shared_isolate->heap()->new_lo_space());

  CcTest::CollectGarbage(OLD_SPACE, shared_isolate);
  main_isolate->Dispose();
}

void AllocateInSharedHeap(v8::Isolate* main_isolate, int iterations = 100) {
  SetupClientIsolateAndRunCallback(
      main_isolate,
      [iterations](v8::Isolate* client_isolate, Isolate* i_client_isolate) {
        HandleScope outer_scope(i_client_isolate);
        std::vector<Handle<FixedArray>> arrays_in_handles;
        const int kKeptAliveInHandle = 1000;
        const int kKeptAliveInHeap = 100;
        Handle<FixedArray> arrays_in_heap =
            i_client_isolate->factory()->NewFixedArray(kKeptAliveInHeap,
                                                       AllocationType::kYoung);

        for (int i = 0; i < kNumIterations * iterations; i++) {
          HandleScope scope(i_client_isolate);
          Handle<FixedArray> array = i_client_isolate->factory()->NewFixedArray(
              100, AllocationType::kSharedOld);
          if (i < kKeptAliveInHandle) {
            // Keep some of those arrays alive across GCs through handles.
            arrays_in_handles.push_back(scope.CloseAndEscape(array));
          }

          if (i < kKeptAliveInHeap) {
            // Keep some of those arrays alive across GCs through client heap
            // references.
            arrays_in_heap->set(i, *array);
          }

          i_client_isolate->factory()->NewFixedArray(100,
                                                     AllocationType::kYoung);
        }

        for (Handle<FixedArray> array : arrays_in_handles) {
          CHECK_EQ(array->length(), 100);
        }

        for (int i = 0; i < kKeptAliveInHeap; i++) {
          FixedArray array = FixedArray::cast(arrays_in_heap->get(i));
          CHECK_EQ(array.length(), 100);
        }
      });
}

UNINITIALIZED_TEST(SharedCollectionWithOneClient) {
  FLAG_max_old_space_size = 8;
  if (!ReadOnlyHeap::IsReadOnlySpaceShared()) return;
  std::unique_ptr<v8::ArrayBuffer::Allocator> allocator(
      v8::ArrayBuffer::Allocator::NewDefaultAllocator());

  v8::Isolate::CreateParams create_params;
  create_params.array_buffer_allocator = allocator.get();
  create_params.experimental_create_shared_heap = true;
  v8::Isolate* main_isolate = v8::Isolate::New(create_params);

  AllocateInSharedHeap(main_isolate);

  main_isolate->Dispose();
}

namespace {
class SharedFixedArrayAllocationThread final : public v8::base::Thread {
 public:
  explicit SharedFixedArrayAllocationThread(v8::Isolate* main)
      : v8::base::Thread(
            base::Thread::Options("SharedFixedArrayAllocationThread")),
        main_(main) {}

  void Run() override { AllocateInSharedHeap(main_, 5); }

  v8::Isolate* main_;
};
}  // namespace

UNINITIALIZED_TEST(SharedCollectionWithMultipleClients) {
  FLAG_max_old_space_size = 8;
  if (!ReadOnlyHeap::IsReadOnlySpaceShared()) return;
  std::unique_ptr<v8::ArrayBuffer::Allocator> allocator(
      v8::ArrayBuffer::Allocator::NewDefaultAllocator());

  v8::Isolate::CreateParams create_params;
  create_params.array_buffer_allocator = allocator.get();
  create_params.experimental_create_shared_heap = true;
  v8::Isolate* main_isolate = v8::Isolate::New(create_params);

  std::vector<std::unique_ptr<SharedFixedArrayAllocationThread>> threads;
  const int kThreads = 4;

  for (int i = 0; i < kThreads; i++) {
    auto thread =
        std::make_unique<SharedFixedArrayAllocationThread>(main_isolate);
    CHECK(thread->Start());
    threads.push_back(std::move(thread));
  }

  for (auto& thread : threads) {
    thread->Join();
  }

  main_isolate->Dispose();
}

}  // namespace internal
}  // namespace v8
