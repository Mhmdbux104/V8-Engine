// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_FACTORY_BASE_H_
#define V8_HEAP_FACTORY_BASE_H_

#include "src/common/globals.h"
#include "src/handles/factory-handles.h"
#include "src/objects/function-kind.h"
#include "src/roots/roots.h"

namespace v8 {
namespace internal {

class HeapObject;
class SharedFunctionInfo;
class FunctionLiteral;
class SeqOneByteString;
class SeqTwoByteString;
class PreparseData;
class UncompiledDataWithoutPreparseData;
class UncompiledDataWithPreparseData;

template <typename Impl>
class V8_EXPORT_PRIVATE FactoryBase {
 public:
  // Allocates a fixed array-like object with given map and initialized with
  // undefined values.
  FactoryHandle<Impl, FixedArray> NewFixedArrayWithMap(
      Map map, int length, AllocationType allocation = AllocationType::kYoung);

  FactoryHandle<Impl, SharedFunctionInfo> NewSharedFunctionInfoForLiteral(
      FunctionLiteral* literal, FactoryHandle<Impl, Script> script,
      bool is_toplevel);

  FactoryHandle<Impl, PreparseData> NewPreparseData(int data_length,
                                                    int children_length);

  FactoryHandle<Impl, UncompiledDataWithoutPreparseData>
  NewUncompiledDataWithoutPreparseData(
      FactoryHandle<Impl, String> inferred_name, int32_t start_position,
      int32_t end_position);

  FactoryHandle<Impl, UncompiledDataWithPreparseData>
  NewUncompiledDataWithPreparseData(FactoryHandle<Impl, String> inferred_name,
                                    int32_t start_position,
                                    int32_t end_position,
                                    FactoryHandle<Impl, PreparseData>);

  FactoryHandle<Impl, SeqOneByteString> NewOneByteInternalizedString(
      const Vector<const uint8_t>& str, uint32_t hash_field);
  FactoryHandle<Impl, SeqTwoByteString> NewTwoByteInternalizedString(
      const Vector<const uc16>& str, uint32_t hash_field);

  FactoryHandle<Impl, SeqOneByteString> AllocateRawOneByteInternalizedString(
      int length, uint32_t hash_field);
  FactoryHandle<Impl, SeqTwoByteString> AllocateRawTwoByteInternalizedString(
      int length, uint32_t hash_field);

  // Allocates and partially initializes an one-byte or two-byte String. The
  // characters of the string are uninitialized. Currently used in regexp code
  // only, where they are pretenured.
  V8_WARN_UNUSED_RESULT FactoryMaybeHandle<Impl, SeqOneByteString>
  NewRawOneByteString(int length,
                      AllocationType allocation = AllocationType::kYoung);
  V8_WARN_UNUSED_RESULT FactoryMaybeHandle<Impl, SeqTwoByteString>
  NewRawTwoByteString(int length,
                      AllocationType allocation = AllocationType::kYoung);
  // Create a new cons string object which consists of a pair of strings.
  V8_WARN_UNUSED_RESULT FactoryMaybeHandle<Impl, String> NewConsString(
      FactoryHandle<Impl, String> left, FactoryHandle<Impl, String> right);

  V8_WARN_UNUSED_RESULT FactoryHandle<Impl, String> NewConsString(
      FactoryHandle<Impl, String> left, FactoryHandle<Impl, String> right,
      int length, bool one_byte);

  // Create a serialized scope info.
  FactoryHandle<Impl, ScopeInfo> NewScopeInfo(
      int length, AllocationType type = AllocationType::kOld);

 protected:
  // Allocate memory for an uninitialized array (e.g., a FixedArray or similar).
  HeapObject AllocateRawArray(int size, AllocationType allocation);
  HeapObject AllocateRawFixedArray(int length, AllocationType allocation);
  HeapObject AllocateRawWeakArrayList(int length, AllocationType allocation);

  HeapObject AllocateRawWithImmortalMap(
      int size, AllocationType allocation, Map map,
      AllocationAlignment alignment = kWordAligned);
  HeapObject NewWithImmortalMap(Map map, AllocationType allocation);

  FactoryHandle<Impl, FixedArray> NewFixedArrayWithFiller(
      Map map, int length, Object filler, AllocationType allocation);

  FactoryHandle<Impl, SharedFunctionInfo> NewSharedFunctionInfo();
  FactoryHandle<Impl, SharedFunctionInfo> NewSharedFunctionInfo(
      FactoryMaybeHandle<Impl, String> maybe_name,
      FactoryMaybeHandle<Impl, HeapObject> maybe_function_data,
      int maybe_builtin_index, FunctionKind kind = kNormalFunction);

 private:
  Impl* impl() { return static_cast<Impl*>(this); }
  ReadOnlyRoots read_only_roots() { return impl()->read_only_roots(); }

  HeapObject AllocateRaw(int size, AllocationType allocation,
                         AllocationAlignment alignment = kWordAligned);
};

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_FACTORY_BASE_H_
