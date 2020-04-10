// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_CPPGC_VISITOR_H_
#define INCLUDE_CPPGC_VISITOR_H_

#include "include/cppgc/garbage-collected.h"
#include "include/cppgc/heap.h"
#include "include/cppgc/internal/pointer-policies.h"
#include "include/cppgc/member.h"
#include "include/cppgc/source-location.h"
#include "include/cppgc/trace-trait.h"

namespace cppgc {
namespace internal {
class Heap;
class VisitorBase;
}  // namespace internal

class Visitor;

/**
 * Info broker passed to weak callback to check whether objects are alive.
 */
class V8_EXPORT WeakCallbackInfo final {
 public:
  template <typename T>
  bool IsHeapObjectAlive(const T*) const;
  template <typename T>
  bool IsHeapObjectAlive(const WeakMember<T>&) const;
  template <typename T>
  bool IsHeapObjectAlive(const UntracedMember<T>&) const;

 private:
  WeakCallbackInfo() = default;
  friend class Visitor;
};

template <typename T>
bool WeakCallbackInfo::IsHeapObjectAlive(const T* object) const {
  return object &&
         Heap::IsHeapObjectAlive(
             TraceTrait<T>::GetTraceDescriptor(object).base_object_payload);
}

template <typename T>
bool WeakCallbackInfo::IsHeapObjectAlive(
    const WeakMember<T>& weak_member) const {
  return (weak_member != kSentinelPointer) &&
         IsHeapObjectAlive<T>(weak_member.Get());
}

template <typename T>
bool WeakCallbackInfo::IsHeapObjectAlive(
    const UntracedMember<T>& untraced_member) const {
  return (untraced_member != kSentinelPointer) &&
         IsHeapObjectAlive<T>(untraced_member.Get());
}

using WeakCallback = void (*)(const WeakCallbackInfo&, const void*);

/**
 * Visitor passed to trace methods. All managed pointers must have called the
 * visitor's trace method on them.
 */
class Visitor {
 public:
  template <typename T>
  void Trace(const Member<T>& member) {
    const T* value = member.GetRawAtomic();
    // TODO(chromium:1056170): DCHECK (or similar) for deleted values as they
    // should come in at a different path.
    Trace(value);
  }

  template <typename T>
  void Trace(const WeakMember<T>& weak_member) {
    static_assert(sizeof(T), "T must be fully defined");
    static_assert(internal::IsGarbageCollectedType<T>::value,
                  "T must be GarabgeCollected or GarbageCollectedMixin type");

    const T* value = weak_member.GetRawAtomic();

    // Bailout assumes that WeakMember emits write barrier.
    if (!value) {
      return;
    }

    // TODO(chromium:1056170): DCHECK (or similar) for deleted values as they
    // should come in at a different path.
    VisitWeak(value, TraceTrait<T>::GetTraceDescriptor(value),
              &HandleWeakMember<T>, &weak_member);
  }

  template <typename T>
  void TraceRoot(const T* t, const SourceLocation& loc) {
    static_assert(sizeof(T), "T must be fully defined");
    static_assert(internal::IsGarbageCollectedType<T>::value,
                  "T must be GarabgeCollected or GarbageCollectedMixin type");
    if (!t) {
      return;
    }
    VisitRoot(t, TraceTrait<T>::GetTraceDescriptor(t), loc);
  }

  virtual void RegisterWeakCallback(WeakCallback callback,
                                    const void* parameter) {}

 protected:
  virtual void Visit(const void* self, TraceDescriptor) {}
  virtual void VisitWeak(const void* self, TraceDescriptor, WeakCallback,
                         const void* weak_member) {}
  virtual void VisitRoot(const void*, TraceDescriptor,
                         const SourceLocation& loc) {}

 private:
  static WeakCallbackInfo CreateWeakCallbackInfo() {
    return WeakCallbackInfo();
  }

  template <typename T>
  static void HandleWeakMember(const WeakCallbackInfo& info,
                               const void* object) {
    const WeakMember<T>* weak_member =
        reinterpret_cast<const WeakMember<T>*>(object);
    if (!info.IsHeapObjectAlive(*weak_member)) {
      // Object is passed down through the marker as const. Alternatives are
      // - non-const Trace method;
      // - mutable pointer in MemberBase;
      const_cast<WeakMember<T>*>(weak_member)->Clear();
    }
  }

  Visitor() = default;

  template <typename T>
  void Trace(const T* t) {
    static_assert(sizeof(T), "T must be fully defined");
    static_assert(internal::IsGarbageCollectedType<T>::value,
                  "T must be GarabgeCollected or GarbageCollectedMixin type");
    if (!t) {
      return;
    }
    Visit(t, TraceTrait<T>::GetTraceDescriptor(t));
  }

  friend class internal::VisitorBase;
};

}  // namespace cppgc

#endif  // INCLUDE_CPPGC_VISITOR_H_
