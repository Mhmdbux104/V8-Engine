#ifndef V8_THIRD_PARTY_HEAP_IMPL
#define V8_THIRD_PARTY_HEAP_IMPL

#include "third_party/heap/heap-api.h"

namespace v8 {

namespace third_party_heap {

class HeapImpl {
 public:
  HeapImpl(v8::Isolate* isolate);
  ~HeapImpl();

  // Implementation of the Heap interface.
  Result Allocate(int space_id, size_t size_in_bytes);
  void CollectGarbage(int generation);

 private:
  v8::Isolate* isolate_;
  // Pointer to the external allocator.
  // Pointer to the external GC.
  // Bump-pointer area for fast allocation.
};

}  // namespace third_party_heap

}  // namespace v8

#endif  // V8_THIRD_PARTY_HEAP