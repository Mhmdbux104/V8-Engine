// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_FAST_SMI_OR_OBJECT_ACCESSOR_H_
#define V8_FAST_SMI_OR_OBJECT_ACCESSOR_H_

#include "src/elements.h"
#include "src/elements/fast-accessor.h"

namespace v8 {
namespace internal {

template <typename Subclass, typename KindTraits>
class FastSmiOrObjectAccessor : public FastAccessor<Subclass, KindTraits> {
 public:
  explicit FastSmiOrObjectAccessor(const char* name)
      : FastAccessor<Subclass, KindTraits>(name) {}

  static inline void SetImpl(Handle<JSObject> holder, uint32_t entry,
                             Object* value) {
    SetImpl(holder->elements(), entry, value);
  }

  static inline void SetImpl(FixedArrayBase* backing_store, uint32_t entry,
                             Object* value) {
    FixedArray::cast(backing_store)->set(entry, value);
  }

  static inline void SetImpl(FixedArrayBase* backing_store, uint32_t entry,
                             Object* value, WriteBarrierMode mode) {
    FixedArray::cast(backing_store)->set(entry, value, mode);
  }

  static Object* GetRaw(FixedArray* backing_store, uint32_t entry) {
    uint32_t index = Subclass::GetIndexForEntryImpl(backing_store, entry);
    return backing_store->get(index);
  }

  // NOTE: this method violates the handlified function signature convention:
  // raw pointer parameters in the function that allocates.
  // See ElementsAccessor::CopyElements() for details.
  // This method could actually allocate if copying from double elements to
  // object elements.
  static void CopyElementsImpl(FixedArrayBase* from, uint32_t from_start,
                               FixedArrayBase* to, ElementsKind from_kind,
                               uint32_t to_start, int packed_size,
                               int copy_size) {
    DisallowHeapAllocation no_gc;
    ElementsKind to_kind = KindTraits::Kind;
    switch (from_kind) {
      case FAST_SMI_ELEMENTS:
      case FAST_HOLEY_SMI_ELEMENTS:
      case FAST_ELEMENTS:
      case FAST_HOLEY_ELEMENTS:
        ElementsAccessor::CopyObjectToObjectElements(
            from, from_kind, from_start, to, to_kind, to_start, copy_size);
        break;
      case FAST_DOUBLE_ELEMENTS:
      case FAST_HOLEY_DOUBLE_ELEMENTS: {
        AllowHeapAllocation allow_allocation;
        DCHECK(IsFastObjectElementsKind(to_kind));
        CopyDoubleToObjectElements(from, from_start, to, to_start, copy_size);
        break;
      }
      case DICTIONARY_ELEMENTS:
        ElementsAccessor::CopyDictionaryToObjectElements(
            from, from_start, to, to_kind, to_start, copy_size);
        break;
      case FAST_SLOPPY_ARGUMENTS_ELEMENTS:
      case SLOW_SLOPPY_ARGUMENTS_ELEMENTS:
      case FAST_STRING_WRAPPER_ELEMENTS:
      case SLOW_STRING_WRAPPER_ELEMENTS:
#define TYPED_ARRAY_CASE(Type, type, TYPE, ctype, size) case TYPE##_ELEMENTS:
        TYPED_ARRAYS(TYPED_ARRAY_CASE)
#undef TYPED_ARRAY_CASE
        // This function is currently only used for JSArrays with non-zero
        // length.
        UNREACHABLE();
        break;
      case NO_ELEMENTS:
        break;  // Nothing to do.
    }
  }

  static Maybe<int64_t> IndexOfValueImpl(Isolate* isolate,
                                         Handle<JSObject> receiver,
                                         Handle<Object> search_value,
                                         uint32_t start_from, uint32_t length) {
    DCHECK(JSObject::PrototypeHasNoElements(isolate, *receiver));
    DisallowHeapAllocation no_gc;
    FixedArrayBase* elements_base = receiver->elements();
    Object* value = *search_value;

    if (start_from >= length) return Just<int64_t>(-1);

    length = std::min(static_cast<uint32_t>(elements_base->length()), length);

    // Only FAST_{,HOLEY_}ELEMENTS can store non-numbers.
    if (!value->IsNumber() && !IsFastObjectElementsKind(Subclass::kind())) {
      return Just<int64_t>(-1);
    }
    // NaN can never be found by strict equality.
    if (value->IsNaN()) return Just<int64_t>(-1);

    FixedArray* elements = FixedArray::cast(receiver->elements());
    for (uint32_t k = start_from; k < length; ++k) {
      if (value->StrictEquals(elements->get(k))) return Just<int64_t>(k);
    }
    return Just<int64_t>(-1);
  }

 private:
  // NOTE: this method violates the handlified function signature convention:
  // raw pointer parameters in the function that allocates.
  // See ElementsAccessorBase::CopyElements() for details.
  static void CopyDoubleToObjectElements(FixedArrayBase* from_base,
                                         uint32_t from_start,
                                         FixedArrayBase* to_base,
                                         uint32_t to_start, int raw_copy_size) {
    int copy_size = raw_copy_size;
    if (raw_copy_size < 0) {
      DisallowHeapAllocation no_allocation;
      DCHECK(raw_copy_size == ElementsAccessor::kCopyToEnd ||
             raw_copy_size == ElementsAccessor::kCopyToEndAndInitializeToHole);
      copy_size =
          Min(from_base->length() - from_start, to_base->length() - to_start);
      if (raw_copy_size == ElementsAccessor::kCopyToEndAndInitializeToHole) {
        // Also initialize the area that will be copied over since HeapNumber
        // allocation below can cause an incremental marking step, requiring all
        // existing heap objects to be propertly initialized.
        int start = to_start;
        int length = to_base->length() - start;
        if (length > 0) {
          Heap* heap = from_base->GetHeap();
          MemsetPointer(FixedArray::cast(to_base)->data_start() + start,
                        heap->the_hole_value(), length);
        }
      }
    }

    DCHECK((copy_size + static_cast<int>(to_start)) <= to_base->length() &&
           (copy_size + static_cast<int>(from_start)) <= from_base->length());
    if (copy_size == 0) return;

    // From here on, the code below could actually allocate. Therefore the raw
    // values are wrapped into handles.
    Isolate* isolate = from_base->GetIsolate();
    Handle<FixedDoubleArray> from(FixedDoubleArray::cast(from_base), isolate);
    Handle<FixedArray> to(FixedArray::cast(to_base), isolate);

    // Use an outer loop to not waste too much time on creating HandleScopes.
    // On the other hand we might overflow a single handle scope depending on
    // the copy_size.
    int offset = 0;
    while (offset < copy_size) {
      HandleScope scope(isolate);
      offset += 100;
      for (int i = offset - 100; i < offset && i < copy_size; ++i) {
        Handle<Object> value =
            FixedDoubleArray::get(*from, i + from_start, isolate);
        to->set(i + to_start, *value, UPDATE_WRITE_BARRIER);
      }
    }
  }
};

}  // namespace internal
}  // namespace v8

#endif  // V8_FAST_SMI_OR_OBJECT_ACCESSOR_H_
