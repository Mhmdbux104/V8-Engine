// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_OFF_THREAD_FACTORY_H_
#define V8_HEAP_OFF_THREAD_FACTORY_H_

#include <map>
#include <vector>
#include "src/common/globals.h"
#include "src/heap/factory-base.h"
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

// A class that behaves like Handle for the purposes of operator->, casting,
// etc., but isn't a GC root and doesn't require storage in the Isolate.
template <typename T>
class OffThreadHandle {
 public:
  OffThreadHandle() = default;
  template <typename U>
  explicit OffThreadHandle(U obj) : obj_(obj) {}
  template <typename U>
  OffThreadHandle<T>(OffThreadHandle<U>&& other) : obj_(*other) {}
  template <typename U>
  OffThreadHandle<T>(const OffThreadHandle<U>& other) : obj_(*other) {}
  template <typename U>
  OffThreadHandle<T>& operator=(OffThreadHandle<U>&& other) {
    obj_ = *other;
    return *this;
  }
  template <typename U>
  OffThreadHandle<T>& operator=(const OffThreadHandle<U>& other) {
    obj_ = *other;
    return *this;
  }

  T operator*() { return obj_; }
  T* operator->() { return &obj_; }

  // Allow OffThreadHandle to act as a MaybeHandle.
  bool ToHandle(OffThreadHandle<T>* out) {
    if (!obj_.is_null()) {
      *out = *this;
      return true;
    }
    return false;
  }

 private:
  T obj_;
};

class OffThreadFactory;

template <>
struct FactoryTraits<OffThreadFactory> {
  template <typename T>
  using HandleType = OffThreadHandle<T>;
  template <typename T>
  using MaybeHandle = OffThreadHandle<T>;
  using String = const AstRawString*;
  using ConsString = const AstConsString*;
  using MaybeConsString = const AstConsString*;

  static bool ToConsString(MaybeConsString maybe, ConsString* out) {
    if (maybe) {
      *out = maybe;
      return true;
    }
    return false;
  }
};

class V8_EXPORT_PRIVATE OffThreadFactory
    : public FactoryBase<OffThreadFactory> {
 public:
  OffThreadFactory(Isolate* isolate, AstValueFactory* ast_value_factory);

  ReadOnlyRoots read_only_roots() const { return roots_; }

  void Publish(Isolate* isolate);

  void RegisterString(ObjectSlot slot, const AstRawString* string);
  void RegisterString(ObjectSlot slot, const AstConsString* string);

  static const AstConsString* GetName(FunctionLiteral* lit);
  static const AstConsString* GetInferredName(FunctionLiteral* lit);

 private:
  friend class FactoryBase<OffThreadFactory>;

  HeapObject New(Map map);

  // ------
  // Customization points for FactoryBase.
  HeapObject AllocateRaw(int size, AllocationType allocation,
                         AllocationAlignment alignment = kWordAligned);
  const AstRawString* Flatten(const AstConsString* string);
  template <typename T>
  OffThreadHandle<T> MakeHandle(T obj) {
    return OffThreadHandle<T>(obj);
  }
#if V8_SFI_HAS_UNIQUE_ID
  int GetNextUniqueSharedFunctionInfoId();
#endif  // V8_SFI_HAS_UNIQUE_ID
  ReadOnlyRoots GetReadOnlyRoots() const { return roots_; }
  // ------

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
