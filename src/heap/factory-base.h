// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_FACTORY_BASE_H_
#define V8_HEAP_FACTORY_BASE_H_

#include "src/common/globals.h"
#include "src/objects/function-kind.h"
#include "src/objects/heap-object.h"

namespace v8 {
namespace internal {

class PreparseData;
class UncompiledDataWithoutPreparseData;
class UncompiledDataWithPreparseData;

template <typename Impl>
struct FactoryTraits;

template <typename Impl,
          // Pass the Handle type as another template parameter, with a default
          // template argument defining it in terms of Impl. We do it this way
          // to avoid polluting the unqualified name lookup of subclasses of
          // FactoryBase with something called Handle, and get the added benefit
          // that return types of defined functions can simply be 'Handle'
          // rather than 'typename FactoryBase<Impl>::Handle'.
          template <typename T> class Handle =
              FactoryTraits<Impl>::template HandleType>
class V8_EXPORT_PRIVATE FactoryBase {
 public:
  Handle<SharedFunctionInfo> NewSharedFunctionInfoForLiteral(
      FunctionLiteral* literal, Handle<Script> script, bool is_toplevel);

  Handle<PreparseData> NewPreparseData(int data_length, int children_length);

  Handle<UncompiledDataWithoutPreparseData>
  NewUncompiledDataWithoutPreparseData(
      typename FactoryTraits<Impl>::ConsString inferred_name,
      int32_t start_position, int32_t end_position);

  Handle<UncompiledDataWithPreparseData> NewUncompiledDataWithPreparseData(
      typename FactoryTraits<Impl>::ConsString inferred_name,
      int32_t start_position, int32_t end_position, Handle<PreparseData>);

 protected:
  HeapObject AllocateRawWithImmortalMap(
      int size, AllocationType allocation, Map map,
      AllocationAlignment alignment = kWordAligned);
  HeapObject NewWithImmortalMap(Map map, AllocationType allocation);

  Handle<SharedFunctionInfo> NewSharedFunctionInfo();
  Handle<SharedFunctionInfo> NewSharedFunctionInfo(
      typename FactoryTraits<Impl>::MaybeConsString maybe_name,
      typename FactoryTraits<Impl>::template MaybeHandle<HeapObject>
          maybe_function_data,
      int maybe_builtin_index, FunctionKind kind = kNormalFunction);

 private:
  Impl* impl() { return static_cast<Impl*>(this); }

  HeapObject AllocateRaw(int size, AllocationType allocation,
                         AllocationAlignment alignment = kWordAligned);
};

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_FACTORY_BASE_H_
