#include "third_party/heap/heap-impl.h"

namespace v8 {

namespace third_party_heap {

HeapImpl::HeapImpl(v8::Isolate* isolate) : isolate_(isolate) {
  // Initialize the external allocator and GC.
}

HeapImpl::~HeapImpl() {
  // Destroy the external allocator and GC.
  isolate_ = nullptr;
}

Result HeapImpl::Allocate(int space_id, size_t size_in_bytes) {
  // Allocator inline from the bump pointer area
  // or redirect to the external allocator.
  return Result::Retry(0);
}

void HeapImpl::CollectGarbage(int generation) {
  // Redirect to the external GC.
}

// PIMPL implementation of Heap
namespace {

HeapImpl* Impl(Heap* heap) { return reinterpret_cast<HeapImpl*>(heap); }

}  // anonymous namespace

std::unique_ptr<Heap> Heap::New(v8::Isolate* isolate, int number_of_generations,
                                std::vector<SpaceDescription> spaces) {
  return std::unique_ptr<Heap>(reinterpret_cast<Heap*>(new HeapImpl(isolate)));
}

Heap::~Heap() { Impl(this)->~HeapImpl(); }

Result Heap::Allocate(int space_id, size_t size_in_bytes) {
  return Impl(this)->Allocate(space_id, size_in_bytes);
}

void Heap::CollectGarbage(int generation) {
  return Impl(this)->CollectGarbage(generation);
}

v8::Isolate* Heap::GetIsolate(uintptr_t address) { return nullptr; }

}  // namespace third_party_heap

}  // namespace v8
