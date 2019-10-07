#ifndef V8_THIRD_PARTY_HEAP
#define V8_THIRD_PARTY_HEAP

#include "include/v8.h"

namespace v8 {

namespace third_party_heap {

struct SpaceDescription {
  int id;
  int generation;
  bool large;
  bool immovable;
  bool executable;
};

// Allocation result is either an address or a retry generation.
class Result {
 public:
  static Result Success(uintptr_t address) {
    // assert(address >= kMaxGenerations);
    return Result(address);
  }

  static Result Retry(int generation) {
    // assert(generation < kMaxGenerations);
    return Result(generation);
  }

  bool ToAddress(uintptr_t* address) {
    if (value_ >= kMaxGenerations) {
      *address = value_;
      return true;
    }
    return false;
  }

  bool ToRetryGeneration(int* generation) {
    if (value_ < kMaxGenerations) {
      *generation = static_cast<int>(value_);
      return true;
    }
    return false;
  }

 private:
  const uintptr_t kMaxGenerations = 2;
  Result(uintptr_t value) : value_(value) {}
  uintptr_t value_;
};

// PIMPL interface to third_party heap implementation.
class Heap {
 public:
  // Constructor.
  static std::unique_ptr<Heap> New(v8::Isolate* isolate,
                                   int number_of_generations,
                                   std::vector<SpaceDescription> spaces);
  ~Heap();

  Result Allocate(int space_id, size_t size_in_bytes);

  void CollectGarbage(int generation);

  static v8::Isolate* GetIsolate(uintptr_t address);

  // TODO: write barrier interface

  // Override {operator delete} to avoid implicit instantiation of {operator
  // delete} with {size_t} argument. The {size_t} argument would be incorrect.
  void operator delete(void* ptr) { ::operator delete(ptr); }
};

}  // namespace third_party_heap

}  // namespace v8

#endif  // V8_THIRD_PARTY_HEAP