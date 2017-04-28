// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_FAST_DOUBLE_ACCESSOR_H_
#define V8_FAST_DOUBLE_ACCESSOR_H_

#include "src/elements.h"
#include "src/elements/fast-accessor.h"

namespace v8 {
namespace internal {

template <typename Subclass, typename KindTraits>
class FastDoubleAccessor : public FastAccessor<Subclass, KindTraits> {
 public:
  explicit FastDoubleAccessor(const char* name)
      : FastAccessor<Subclass, KindTraits>(name) {}

  static Handle<Object> GetImpl(Isolate* isolate, FixedArrayBase* backing_store,
                                uint32_t entry) {
    return FixedDoubleArray::get(FixedDoubleArray::cast(backing_store), entry,
                                 isolate);
  }

  static inline void SetImpl(Handle<JSObject> holder, uint32_t entry,
                             Object* value) {
    SetImpl(holder->elements(), entry, value);
  }

  static inline void SetImpl(FixedArrayBase* backing_store, uint32_t entry,
                             Object* value) {
    FixedDoubleArray::cast(backing_store)->set(entry, value->Number());
  }

  static inline void SetImpl(FixedArrayBase* backing_store, uint32_t entry,
                             Object* value, WriteBarrierMode mode) {
    FixedDoubleArray::cast(backing_store)->set(entry, value->Number());
  }

  static void CopyElementsImpl(FixedArrayBase* from, uint32_t from_start,
                               FixedArrayBase* to, ElementsKind from_kind,
                               uint32_t to_start, int packed_size,
                               int copy_size) {
    DisallowHeapAllocation no_allocation;
    switch (from_kind) {
      case FAST_SMI_ELEMENTS:
        CopyPackedSmiToDoubleElements(from, from_start, to, to_start,
                                      packed_size, copy_size);
        break;
      case FAST_HOLEY_SMI_ELEMENTS:
        CopySmiToDoubleElements(from, from_start, to, to_start, copy_size);
        break;
      case FAST_DOUBLE_ELEMENTS:
      case FAST_HOLEY_DOUBLE_ELEMENTS:
        CopyDoubleToDoubleElements(from, from_start, to, to_start, copy_size);
        break;
      case FAST_ELEMENTS:
      case FAST_HOLEY_ELEMENTS:
        CopyObjectToDoubleElements(from, from_start, to, to_start, copy_size);
        break;
      case DICTIONARY_ELEMENTS:
        CopyDictionaryToDoubleElements(from, from_start, to, to_start,
                                       copy_size);
        break;
      case FAST_SLOPPY_ARGUMENTS_ELEMENTS:
      case SLOW_SLOPPY_ARGUMENTS_ELEMENTS:
      case FAST_STRING_WRAPPER_ELEMENTS:
      case SLOW_STRING_WRAPPER_ELEMENTS:
      case NO_ELEMENTS:
#define TYPED_ARRAY_CASE(Type, type, TYPE, ctype, size) case TYPE##_ELEMENTS:
        TYPED_ARRAYS(TYPED_ARRAY_CASE)
#undef TYPED_ARRAY_CASE
        // This function is currently only used for JSArrays with non-zero
        // length.
        UNREACHABLE();
        break;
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

    length = std::min(static_cast<uint32_t>(elements_base->length()), length);

    if (start_from >= length) return Just<int64_t>(-1);

    if (!value->IsNumber()) {
      return Just<int64_t>(-1);
    }
    if (value->IsNaN()) {
      return Just<int64_t>(-1);
    }
    double numeric_search_value = value->Number();
    FixedDoubleArray* elements = FixedDoubleArray::cast(receiver->elements());

    for (uint32_t k = start_from; k < length; ++k) {
      if (elements->is_the_hole(k)) {
        continue;
      }
      if (elements->get_scalar(k) == numeric_search_value) {
        return Just<int64_t>(k);
      }
    }
    return Just<int64_t>(-1);
  }

 private:
  static void CopyPackedSmiToDoubleElements(FixedArrayBase* from_base,
                                            uint32_t from_start,
                                            FixedArrayBase* to_base,
                                            uint32_t to_start, int packed_size,
                                            int raw_copy_size) {
    DisallowHeapAllocation no_allocation;
    int copy_size = raw_copy_size;
    uint32_t to_end;
    if (raw_copy_size < 0) {
      DCHECK(raw_copy_size == ElementsAccessor::kCopyToEnd ||
             raw_copy_size == ElementsAccessor::kCopyToEndAndInitializeToHole);
      copy_size = packed_size - from_start;
      if (raw_copy_size == ElementsAccessor::kCopyToEndAndInitializeToHole) {
        to_end = to_base->length();
        for (uint32_t i = to_start + copy_size; i < to_end; ++i) {
          FixedDoubleArray::cast(to_base)->set_the_hole(i);
        }
      } else {
        to_end = to_start + static_cast<uint32_t>(copy_size);
      }
    } else {
      to_end = to_start + static_cast<uint32_t>(copy_size);
    }
    DCHECK(static_cast<int>(to_end) <= to_base->length());
    DCHECK(packed_size >= 0 && packed_size <= copy_size);
    DCHECK((copy_size + static_cast<int>(to_start)) <= to_base->length() &&
           (copy_size + static_cast<int>(from_start)) <= from_base->length());
    if (copy_size == 0) return;
    FixedArray* from = FixedArray::cast(from_base);
    FixedDoubleArray* to = FixedDoubleArray::cast(to_base);
    for (uint32_t from_end = from_start + static_cast<uint32_t>(packed_size);
         from_start < from_end; from_start++, to_start++) {
      Object* smi = from->get(from_start);
      DCHECK(!smi->IsTheHole(from->GetIsolate()));
      to->set(to_start, Smi::cast(smi)->value());
    }
  }

  static void CopySmiToDoubleElements(FixedArrayBase* from_base,
                                      uint32_t from_start,
                                      FixedArrayBase* to_base,
                                      uint32_t to_start, int raw_copy_size) {
    DisallowHeapAllocation no_allocation;
    int copy_size = raw_copy_size;
    if (raw_copy_size < 0) {
      DCHECK(raw_copy_size == ElementsAccessor::kCopyToEnd ||
             raw_copy_size == ElementsAccessor::kCopyToEndAndInitializeToHole);
      copy_size = from_base->length() - from_start;
      if (raw_copy_size == ElementsAccessor::kCopyToEndAndInitializeToHole) {
        for (int i = to_start + copy_size; i < to_base->length(); ++i) {
          FixedDoubleArray::cast(to_base)->set_the_hole(i);
        }
      }
    }
    DCHECK((copy_size + static_cast<int>(to_start)) <= to_base->length() &&
           (copy_size + static_cast<int>(from_start)) <= from_base->length());
    if (copy_size == 0) return;
    FixedArray* from = FixedArray::cast(from_base);
    FixedDoubleArray* to = FixedDoubleArray::cast(to_base);
    Object* the_hole = from->GetHeap()->the_hole_value();
    for (uint32_t from_end = from_start + static_cast<uint32_t>(copy_size);
         from_start < from_end; from_start++, to_start++) {
      Object* hole_or_smi = from->get(from_start);
      if (hole_or_smi == the_hole) {
        to->set_the_hole(to_start);
      } else {
        to->set(to_start, Smi::cast(hole_or_smi)->value());
      }
    }
  }

  static void CopyDoubleToDoubleElements(FixedArrayBase* from_base,
                                         uint32_t from_start,
                                         FixedArrayBase* to_base,
                                         uint32_t to_start, int raw_copy_size) {
    DisallowHeapAllocation no_allocation;
    int copy_size = raw_copy_size;
    if (raw_copy_size < 0) {
      DCHECK(raw_copy_size == ElementsAccessor::kCopyToEnd ||
             raw_copy_size == ElementsAccessor::kCopyToEndAndInitializeToHole);
      copy_size =
          Min(from_base->length() - from_start, to_base->length() - to_start);
      if (raw_copy_size == ElementsAccessor::kCopyToEndAndInitializeToHole) {
        for (int i = to_start + copy_size; i < to_base->length(); ++i) {
          FixedDoubleArray::cast(to_base)->set_the_hole(i);
        }
      }
    }
    DCHECK((copy_size + static_cast<int>(to_start)) <= to_base->length() &&
           (copy_size + static_cast<int>(from_start)) <= from_base->length());
    if (copy_size == 0) return;
    FixedDoubleArray* from = FixedDoubleArray::cast(from_base);
    FixedDoubleArray* to = FixedDoubleArray::cast(to_base);
    Address to_address = to->address() + FixedDoubleArray::kHeaderSize;
    Address from_address = from->address() + FixedDoubleArray::kHeaderSize;
    to_address += kDoubleSize * to_start;
    from_address += kDoubleSize * from_start;
    int words_per_double = (kDoubleSize / kPointerSize);
    CopyWords(reinterpret_cast<Object**>(to_address),
              reinterpret_cast<Object**>(from_address),
              static_cast<size_t>(words_per_double * copy_size));
  }

  static void CopyObjectToDoubleElements(FixedArrayBase* from_base,
                                         uint32_t from_start,
                                         FixedArrayBase* to_base,
                                         uint32_t to_start, int raw_copy_size) {
    DisallowHeapAllocation no_allocation;
    int copy_size = raw_copy_size;
    if (raw_copy_size < 0) {
      DCHECK(raw_copy_size == ElementsAccessor::kCopyToEnd ||
             raw_copy_size == ElementsAccessor::kCopyToEndAndInitializeToHole);
      copy_size = from_base->length() - from_start;
      if (raw_copy_size == ElementsAccessor::kCopyToEndAndInitializeToHole) {
        for (int i = to_start + copy_size; i < to_base->length(); ++i) {
          FixedDoubleArray::cast(to_base)->set_the_hole(i);
        }
      }
    }
    DCHECK((copy_size + static_cast<int>(to_start)) <= to_base->length() &&
           (copy_size + static_cast<int>(from_start)) <= from_base->length());
    if (copy_size == 0) return;
    FixedArray* from = FixedArray::cast(from_base);
    FixedDoubleArray* to = FixedDoubleArray::cast(to_base);
    Object* the_hole = from->GetHeap()->the_hole_value();
    for (uint32_t from_end = from_start + copy_size; from_start < from_end;
         from_start++, to_start++) {
      Object* hole_or_object = from->get(from_start);
      if (hole_or_object == the_hole) {
        to->set_the_hole(to_start);
      } else {
        to->set(to_start, hole_or_object->Number());
      }
    }
  }

  static void CopyDictionaryToDoubleElements(FixedArrayBase* from_base,
                                             uint32_t from_start,
                                             FixedArrayBase* to_base,
                                             uint32_t to_start,
                                             int raw_copy_size) {
    DisallowHeapAllocation no_allocation;
    SeededNumberDictionary* from = SeededNumberDictionary::cast(from_base);
    int copy_size = raw_copy_size;
    if (copy_size < 0) {
      DCHECK(copy_size == ElementsAccessor::kCopyToEnd ||
             copy_size == ElementsAccessor::kCopyToEndAndInitializeToHole);
      copy_size = from->max_number_key() + 1 - from_start;
      if (raw_copy_size == ElementsAccessor::kCopyToEndAndInitializeToHole) {
        for (int i = to_start + copy_size; i < to_base->length(); ++i) {
          FixedDoubleArray::cast(to_base)->set_the_hole(i);
        }
      }
    }
    if (copy_size == 0) return;
    FixedDoubleArray* to = FixedDoubleArray::cast(to_base);
    uint32_t to_length = to->length();
    if (to_start + copy_size > to_length) {
      copy_size = to_length - to_start;
    }
    Isolate* isolate = from->GetIsolate();
    for (int i = 0; i < copy_size; i++) {
      int entry = from->FindEntry(isolate, i + from_start);
      if (entry != SeededNumberDictionary::kNotFound) {
        to->set(i + to_start, from->ValueAt(entry)->Number());
      } else {
        to->set_the_hole(i + to_start);
      }
    }
  }
};

}  // namespace internal
}  // namespace v8

#endif  // V8_FAST_DOUBLE_ACCESSOR_H_
