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
#include "src/heap/read-only-heap.h"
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
//
// TODO(leszeks): Extract to a separate file maybe.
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

  T operator*() const { return obj_; }
  T* operator->() { return &obj_; }
  const T* operator->() const { return &obj_; }

  template <typename U>
  static OffThreadHandle<T> cast(OffThreadHandle<U> other) {
    return OffThreadHandle<T>(T::cast(*other));
  }

  // Allow OffThreadHandle to act as a MaybeHandle.
  bool is_null() const { return obj_.is_null(); }
  bool ToHandle(OffThreadHandle<T>* out) {
    if (is_null()) return false;

    *out = *this;
    return true;
  }
  OffThreadHandle<T> ToHandleChecked() {
    DCHECK(!is_null());
    return *this;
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
  using MaybeHandleType = OffThreadHandle<T>;
};

struct RelativeSlot {
  RelativeSlot() = default;
  RelativeSlot(Address object_address, int slot_offset)
      : object_address(object_address), slot_offset(slot_offset) {}

  Address object_address;
  int slot_offset;
};

class V8_EXPORT_PRIVATE OffThreadFactory
    : public FactoryBase<OffThreadFactory> {
 public:
  OffThreadFactory(Isolate* isolate, AstValueFactory* ast_value_factory);

  ReadOnlyRoots read_only_roots() const { return roots_; }
  template <typename T>
  OffThreadHandle<T> MakeHandle(T obj) {
    return OffThreadHandle<T>(obj);
  }
  template <typename T>
  OffThreadHandle<T> MakeHandle(Handle<T> handle) {
    // DCHECK(ReadOnlyHeap::Contains(*handle) || space_.Contains(*handle) ||
    //        lo_space_.Contains(*handle));
    return OffThreadHandle<T>(*handle);
  }
  template <typename T>
  OffThreadHandle<T> MakeMaybeHandle(MaybeHandle<T> maybe_handle) {
    Handle<T> handle;
    if (maybe_handle.ToHandle(&handle)) {
      return MakeHandle(handle);
    }
    return OffThreadHandle<T>();
  }
  template <typename T>
  Handle<T> MakeRealHandle(OffThreadHandle<T> handle, Zone* zone) {
    Address* handle_storage = static_cast<Address*>(zone->New(sizeof(Address)));
    *handle_storage = handle->ptr();
    return Handle<T>(handle_storage);
  }

  void FinishOffThread();
  void Publish(Isolate* isolate);

  OffThreadHandle<Object> NewInvalidStringLengthError();

 private:
  friend class FactoryBase<OffThreadFactory>;

  HeapObject New(Map map);

  // ------
  // Customization points for FactoryBase.
  HeapObject AllocateRaw(int size, AllocationType allocation,
                         AllocationAlignment alignment = kWordAligned);
  template <typename T>
  OffThreadHandle<T> Throw(OffThreadHandle<Object> exception) {
    // TODO(leszeks): Figure out what to do here.
    return OffThreadHandle<T>();
  }
  [[noreturn]] void FatalProcessOutOfHeapMemory(const char* location);
  inline bool CanAllocateInReadOnlySpace() { return false; }
#if V8_SFI_HAS_UNIQUE_ID
  int GetNextUniqueSharedFunctionInfoId();
#endif  // V8_SFI_HAS_UNIQUE_ID
  // ------

  OffThreadHandle<String> MakeOrFindTwoCharacterString(uint16_t c1,
                                                       uint16_t c2);

#if V8_SFI_HAS_UNIQUE_ID
  // We need the isolate to generate unique ids for SFIs. This is safe because
  // of atomics -- any other access should be considered illegal.
  Isolate* isolate_;
#endif

  ReadOnlyRoots roots_;
  OffThreadSpace space_;
  OffThreadLargeObjectSpace lo_space_;
  std::vector<RelativeSlot> string_slots_;
  bool is_finished = false;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_OFF_THREAD_FACTORY_H_
