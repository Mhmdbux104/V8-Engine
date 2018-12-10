// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_PTR_COMPR_INL_H_
#define V8_PTR_COMPR_INL_H_

#if V8_TARGET_ARCH_64_BIT

#include "src/ptr-compr.h"

//#include "src/base/atomic-utils.h"
//#include "src/base/platform/platform.h"

namespace v8 {
namespace internal {

V8_INLINE Tagged_t CompressTagged(Address tagged) {
  // The compression is no-op while we are using checked decompression.
  STATIC_ASSERT(kTaggedSize == kSystemPointerSize);
  return tagged;
}

V8_INLINE Address DecompressTaggedPointerImpl(Address location, int32_t value) {
  Address root_mask = Address{0xffffffff} << 32;
  Address masked_root = root_mask & (location + kPtrComprIsolateRootBias);
  return masked_root + static_cast<Address>(value);
}

// Decompresses weak or strong heap object pointer or forwarding pointer,
// preserving both weak- and smi- tags.
V8_INLINE Address DecompressTaggedPointer(Address location,
                                          Tagged_t full_value) {
  // Use only lower 32-bits of the value for decompression.
  int32_t compressed = static_cast<int32_t>(full_value);
  STATIC_ASSERT(kTaggedSize == kSystemPointerSize);
  Address result = DecompressTaggedPointerImpl(location, compressed);
#ifdef DEBUG
  if (full_value != result) {
    base::OS::DebugBreak();
    result = DecompressTaggedPointerImpl(location, compressed);
  }
#endif
  DCHECK_EQ(full_value, result);
  return result;
}

V8_INLINE Address DecompressTaggedAnyImpl(Address location, int32_t value) {
  Address root_mask = (-static_cast<Address>(value & kSmiTagMask)) << 32;
  Address masked_root = root_mask & (location + kPtrComprIsolateRootBias);
  return masked_root + static_cast<Address>(value);
}

// Decompresses weak or strong heap object pointer or Smi, preserving both
// weak- and smi- tags.
V8_INLINE Address DecompressTaggedAny(Address location, Tagged_t full_value) {
  // Use only lower 32-bits of the value for decompression.
  int32_t compressed = static_cast<int32_t>(full_value);
  STATIC_ASSERT(kTaggedSize == kSystemPointerSize);
  Address result = DecompressTaggedAnyImpl(location, compressed);
#ifdef DEBUG
  if (full_value != result) {
    base::OS::DebugBreak();
    result = DecompressTaggedAnyImpl(location, compressed);
  }
#endif
  DCHECK_EQ(full_value, result);
  return result;
}

//
// CompressedObjectSlot implementation.
//

CompressedObjectSlot::CompressedObjectSlot(ObjectPtr* object)
    : SlotBase(reinterpret_cast<Address>(&object->ptr_)) {}

Object* CompressedObjectSlot::operator*() const {
  Tagged_t value = *location();
  return reinterpret_cast<Object*>(DecompressTaggedAny(address(), value));
}

ObjectPtr CompressedObjectSlot::load() const {
  Tagged_t value = *location();
  return ObjectPtr(DecompressTaggedAny(address(), value));
}

void CompressedObjectSlot::store(Object* value) const {
  *location() = CompressTagged(value->ptr());
}

ObjectPtr CompressedObjectSlot::Acquire_Load() const {
  AtomicTagged_t value = AsAtomicTagged::Acquire_Load(location());
  return ObjectPtr(DecompressTaggedAny(address(), value));
}

Object* CompressedObjectSlot::Acquire_Load1() const {
  AtomicTagged_t value = AsAtomicTagged::Acquire_Load(location());
  return reinterpret_cast<Object*>(DecompressTaggedAny(address(), value));
}

ObjectPtr CompressedObjectSlot::Relaxed_Load() const {
  AtomicTagged_t value = AsAtomicTagged::Relaxed_Load(location());
  return ObjectPtr(DecompressTaggedAny(address(), value));
}

void CompressedObjectSlot::Relaxed_Store(ObjectPtr value) const {
  Tagged_t ptr = CompressTagged(value->ptr());
  AsAtomicTagged::Relaxed_Store(location(), ptr);
}

void CompressedObjectSlot::Relaxed_Store1(Object* value) const {
  Tagged_t ptr = CompressTagged(value->ptr());
  AsAtomicTagged::Relaxed_Store(location(), ptr);
}

void CompressedObjectSlot::Release_Store1(Object* value) const {
  Tagged_t ptr = CompressTagged(value->ptr());
  AsAtomicTagged::Release_Store(location(), ptr);
}

void CompressedObjectSlot::Release_Store(ObjectPtr value) const {
  Tagged_t ptr = CompressTagged(value->ptr());
  AsAtomicTagged::Release_Store(location(), ptr);
}

ObjectPtr CompressedObjectSlot::Release_CompareAndSwap(ObjectPtr old,
                                                       ObjectPtr target) const {
  Tagged_t old_ptr = CompressTagged(old->ptr());
  Tagged_t target_ptr = CompressTagged(target->ptr());
  Tagged_t result =
      AsAtomicTagged::Release_CompareAndSwap(location(), old_ptr, target_ptr);
  return ObjectPtr(DecompressTaggedAny(address(), result));
}

//
// CompressedMapWordSlot implementation.
//

bool CompressedMapWordSlot::contains_value(Address raw_value) const {
  Tagged_t value = *location();
  return value == static_cast<Tagged_t>(raw_value);
}

ObjectPtr CompressedMapWordSlot::load() const {
  Tagged_t value = *location();
  return ObjectPtr(DecompressTaggedPointer(address(), value));
}

void CompressedMapWordSlot::store(ObjectPtr value) const {
  *location() = CompressTagged(value.ptr());
}

ObjectPtr CompressedMapWordSlot::Relaxed_Load() const {
  AtomicTagged_t value = AsAtomicTagged::Relaxed_Load(location());
  return ObjectPtr(DecompressTaggedPointer(address(), value));
}

void CompressedMapWordSlot::Relaxed_Store(ObjectPtr value) const {
  Tagged_t ptr = CompressTagged(value.ptr());
  AsAtomicTagged::Relaxed_Store(location(), ptr);
}

ObjectPtr CompressedMapWordSlot::Acquire_Load() const {
  AtomicTagged_t value = AsAtomicTagged::Acquire_Load(location());
  return ObjectPtr(DecompressTaggedPointer(address(), value));
}

void CompressedMapWordSlot::Release_Store(ObjectPtr value) const {
  Tagged_t ptr = CompressTagged(value->ptr());
  AsAtomicTagged::Release_Store(location(), ptr);
}

ObjectPtr CompressedMapWordSlot::Release_CompareAndSwap(
    ObjectPtr old, ObjectPtr target) const {
  Tagged_t old_ptr = CompressTagged(old->ptr());
  Tagged_t target_ptr = CompressTagged(target->ptr());
  Tagged_t result =
      AsAtomicTagged::Release_CompareAndSwap(location(), old_ptr, target_ptr);
  return ObjectPtr(DecompressTaggedPointer(address(), result));
}

//
// CompressedMaybeObjectSlot implementation.
//

MaybeObject CompressedMaybeObjectSlot::operator*() const {
  Tagged_t value = *location();
  return MaybeObject(DecompressTaggedAny(address(), value));
}

MaybeObject CompressedMaybeObjectSlot::load() const {
  Tagged_t value = *location();
  return MaybeObject(DecompressTaggedAny(address(), value));
}

void CompressedMaybeObjectSlot::store(MaybeObject value) const {
  *location() = CompressTagged(value->ptr());
}

MaybeObject CompressedMaybeObjectSlot::Relaxed_Load() const {
  AtomicTagged_t value = AsAtomicTagged::Relaxed_Load(location());
  return MaybeObject(DecompressTaggedAny(address(), value));
}

void CompressedMaybeObjectSlot::Relaxed_Store(MaybeObject value) const {
  Tagged_t ptr = CompressTagged(value->ptr());
  AsAtomicTagged::Relaxed_Store(location(), ptr);
}

void CompressedMaybeObjectSlot::Release_CompareAndSwap(
    MaybeObject old, MaybeObject target) const {
  Tagged_t old_ptr = CompressTagged(old->ptr());
  Tagged_t target_ptr = CompressTagged(target->ptr());
  AsAtomicTagged::Release_CompareAndSwap(location(), old_ptr, target_ptr);
}

//
// CompressedHeapObjectSlot implementation.
//

HeapObjectReference CompressedHeapObjectSlot::operator*() const {
  Tagged_t value = *location();
  return HeapObjectReference(DecompressTaggedPointer(address(), value));
}

void CompressedHeapObjectSlot::store(HeapObjectReference value) const {
  *location() = CompressTagged(value.ptr());
}

}  // namespace internal
}  // namespace v8

#endif  // V8_TARGET_ARCH_64_BIT

#endif  // V8_PTR_COMPR_INL_H_
