// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_HEAP_H_
#define V8_WASM_HEAP_H_

#include <list>
#include <map>

#include "src/base/macros.h"
#include "src/objects.h"
#include "src/vector.h"

namespace v8 {
namespace internal {

struct CodeDesc;
class WasmCompiledModule;

namespace wasm {

typedef Address GlobalHandleAddress;
class WasmSpecialization;
struct WasmModule;

// Sorted, disjoint and non-overlapping memory ranges. A range is of the
// form [start, end). So there's no [start, end), [end, other_end),
// because that should have been reduced to [start, other_end).
using AddressRange = std::pair<Address, Address>;
class V8_EXPORT_PRIVATE DisjointAllocationPool final {
 public:
  enum ExtractionMode : bool { kAny = false, kContiguous = true };
  DisjointAllocationPool() {}

  explicit DisjointAllocationPool(Address, Address);

  DisjointAllocationPool(DisjointAllocationPool&& other) = default;
  DisjointAllocationPool& operator=(DisjointAllocationPool&& other) = default;

  // Merge the ranges of the parameter into this object. Ordering is
  // preserved. The assumption is that the passed parameter is
  // not intersecting this object - for example, it was obtained
  // from a previous Allocate{Pool}.
  void Merge(DisjointAllocationPool&&);

  // Allocate a contiguous range of size {size}. Return an empty pool on
  // failure.
  DisjointAllocationPool Allocate(size_t size) {
    return Extract(size, kContiguous);
  }

  // Allocate a sub-pool of size {size}. Return an empty pool on failure.
  DisjointAllocationPool AllocatePool(size_t size) {
    return Extract(size, kAny);
  }

  bool IsEmpty() const { return ranges_.empty(); }
  const std::list<AddressRange>& ranges() const { return ranges_; }

 private:
  // Extract out a total of {size}. By default, the return may
  // be more than one range. If kContiguous is passed, the return
  // will be one range. If the operation fails, this object is
  // unchanged, and the return {IsEmpty()}
  DisjointAllocationPool Extract(size_t size, ExtractionMode mode);

  std::list<AddressRange> ranges_;

  DISALLOW_COPY_AND_ASSIGN(DisjointAllocationPool)
};

class V8_EXPORT_PRIVATE WasmCode final {
 public:
  enum Kind { Function, Wrapper, LazyStub, InterpreterStub };

  Vector<byte> instructions() const { return instructions_; }
  Vector<const byte> reloc_info() const {
    return {reloc_info_.get(), reloc_size_};
  }

  uint32_t index() const { return index_; }
  Kind kind() const { return kind_; }
  WasmSpecialization* owner() const { return owner_; }
  Address constant_pool() const;

  int32_t trap_handler_index = -1;

 private:
  friend class WasmSpecialization;
  // A constructor used for lookup.
  WasmCode(Address pc) : instructions_(pc, 0) {}

  WasmCode(Vector<byte> instructions,
           std::unique_ptr<const byte[]>&& reloc_info, size_t reloc_size,
           WasmSpecialization* owner, uint32_t index, Kind kind,
           size_t constant_pool_offset = 0)
      : instructions_(instructions),
        reloc_info_(std::move(reloc_info)),
        reloc_size_(reloc_size),
        index_(index),
        kind_(kind),
        constant_pool_offset_(constant_pool_offset) {}
  WasmCode(const WasmCode&) = delete;
  WasmCode& operator=(const WasmCode&) = delete;

  Vector<byte> instructions_;
  std::unique_ptr<const byte[]> reloc_info_;
  WasmSpecialization* owner_;
  size_t reloc_size_;
  uint32_t index_;
  Kind kind_;
  size_t constant_pool_offset_;
};

class WasmHeap;

class V8_EXPORT_PRIVATE WasmSpecialization final {
 public:
  WasmCode* AddCode(const CodeDesc& desc, uint32_t index);
  WasmCode* CopyAndAdd(const Code* code, uint32_t index);
  void Link();
  void Link(uint32_t index);

  // We can't use std::unique_ptr because we may share WasmCode
  // objects, for example lazy compile stubs.
  std::vector<WasmCode*> code_table;
  std::vector<GlobalHandleAddress> function_tables;
  std::vector<GlobalHandleAddress> signature_tables;
  std::vector<GlobalHandleAddress> empty_function_tables;
  std::vector<GlobalHandleAddress> empty_signature_tables;

  Handle<WasmCompiledModule> js_compiled_module;

  Address embedded_mem_start = nullptr;
  Address globals_start = nullptr;
  uint32_t embedded_mem_size = 0;
  uint32_t initial_pages = 0;
  const uint32_t num_imported_functions = 0;

  const size_t instance_id = 0;
  ~WasmSpecialization();

 private:
  friend class WasmHeap;
  struct WasmCodeUniquePtrComparer {
    bool operator()(const std::unique_ptr<WasmCode>& a,
                    const std::unique_ptr<WasmCode>& b) {
      DCHECK(a);
      DCHECK(b);
      return a->instructions().start() < b->instructions().start();
    }
  };

  static base::AtomicNumber<uint32_t> next_id_;
  WasmSpecialization(const WasmSpecialization&) = default;
  WasmSpecialization& operator=(const WasmSpecialization&) = default;

  WasmSpecialization(const WasmModule*, DisjointAllocationPool&&, WasmHeap*);
  Address AllocateForCode(size_t size);
  void AddOwnedCode(std::unique_ptr<WasmCode>&&);
  WasmCode* Lookup(Address);

  std::vector<std::unique_ptr<WasmCode>> owned_code_;
  WasmCodeUniquePtrComparer owned_code_comparer_;

  DisjointAllocationPool free_memory_;
  DisjointAllocationPool allocated_memory_;
  WasmHeap* wasm_heap_;
};

class V8_EXPORT_PRIVATE WasmHeap final {
 public:
  explicit WasmHeap(VirtualMemory* vmem);
  // Create a new WasmSpecialization. The caller is responsible for its
  // lifetime. The specialization will be given some memory for code,
  // which will be page size aligned. The size of the initial memory
  // is determined with a heuristic based on the total size of wasm
  // code. The specialization may later request more memory.
  std::unique_ptr<WasmSpecialization> NewSpecialization(
      const WasmModule* module);
  std::unique_ptr<WasmSpecialization> Clone(const WasmSpecialization*);
  WasmCode* Lookup(Address pc) const;

  VirtualMemory* virtual_memory() { return &vmem_; }

 private:
  friend class WasmSpecialization;
  static std::unique_ptr<WasmHeap> instance_;

  WasmHeap(const WasmHeap&) = delete;
  WasmHeap& operator=(const WasmHeap&) = delete;

  DisjointAllocationPool RequestMoreMemory(WasmSpecialization*, size_t);
  void OnSpecializationCleanup(WasmSpecialization*);
  void CommitAndAssignRanges(const DisjointAllocationPool&,
                             WasmSpecialization*);

  std::map<Address, std::pair<Address, WasmSpecialization*>> lookup_map_;
  // We currently don't release this virtual memory, and instead
  // let CodeRange do that.
  VirtualMemory vmem_;
  DisjointAllocationPool free_memory_;
};

}  // namespace wasm
}  // namespace internal
}  // namespace v8
#endif
