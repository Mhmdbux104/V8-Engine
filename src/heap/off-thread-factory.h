// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_OFF_THREAD_FACTORY_H_
#define V8_HEAP_OFF_THREAD_FACTORY_H_

#include <map>
#include <vector>
#include "src/common/globals.h"
#include "src/heap/heap.h"
#include "src/heap/spaces.h"
#include "src/objects/heap-object.h"
#include "src/objects/map.h"
#include "src/objects/objects.h"
#include "src/objects/shared-function-info.h"
#include "src/roots/roots.h"

namespace v8 {
namespace internal {

class AstValueFactory;
class AstRawString;
class AstConsString;

class V8_EXPORT_PRIVATE OffThreadFactory {
 public:
  OffThreadFactory(Isolate* isolate, AstValueFactory* ast_value_factory);

  ReadOnlyRoots read_only_roots() const { return roots_; }

  void Publish(Isolate* isolate);

  void RegisterString(ObjectSlot slot, const AstRawString* string);
  void RegisterString(ObjectSlot slot, const AstConsString* string);

  PreparseData NewPreparseData(int data_length, int children_length);

  UncompiledDataWithoutPreparseData NewUncompiledDataWithoutPreparseData(
      const AstConsString* inferred_name, int32_t start_position,
      int32_t end_position);

  UncompiledDataWithPreparseData NewUncompiledDataWithPreparseData(
      const AstConsString* inferred_name, int32_t start_position,
      int32_t end_position, PreparseData preparse_data);

  SharedFunctionInfo NewSharedFunctionInfoForLiteral(FunctionLiteral* literal,
                                                     Script script,
                                                     bool is_toplevel);
  SharedFunctionInfo NewSharedFunctionInfo();

 private:
  HeapObject New(Map map);
  HeapObject AllocateRawWithImmortalMap(int size, Map map);

  // This should be the single bottleneck for all allocations.
  HeapObject AllocateRaw(int size,
                         AllocationAlignment alignment = kWordAligned);

#if V8_SFI_HAS_UNIQUE_ID
  // We need the isolate to generate unique ids for SFIs. This is safe because
  // of atomics -- any other access should be considered illegal.
  Isolate* isolate_;
#endif

  AstValueFactory* ast_value_factory_;
  ReadOnlyRoots roots_;
  OffThreadSpace space_;
  OffThreadLargeObjectSpace lo_space_;
  std::map<const AstRawString*, std::vector<ObjectSlot>> strings_slots_;
  std::map<const AstConsString*, std::vector<ObjectSlot>> cons_strings_slots_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_OFF_THREAD_FACTORY_H_
