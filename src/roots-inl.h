// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_ROOTS_INL_H_
#define V8_ROOTS_INL_H_

#include "src/roots.h"

#include "src/heap/heap-inl.h"
#include "src/objects/api-callbacks.h"

namespace v8 {

namespace internal {

ReadOnlyRoots::ReadOnlyRoots(Isolate* isolate) : heap_(isolate->heap()) {}

#define ROOT_ACCESSOR(type, name, camel_name)                              \
  Handle<type> ReadOnlyRoots::name() {                                     \
    return Handle<type>(                                                   \
        bit_cast<type**>(&heap_->roots_[Heap::k##camel_name##RootIndex])); \
  }
STRONG_READ_ONLY_ROOT_LIST(ROOT_ACCESSOR)
#undef ROOT_ACCESSOR

#define STRING_ACCESSOR(name, str)                                     \
  Handle<String> ReadOnlyRoots::name() {                               \
    return Handle<String>(                                             \
        bit_cast<String**>(&heap_->roots_[Heap::k##name##RootIndex])); \
  }
INTERNALIZED_STRING_LIST(STRING_ACCESSOR)
#undef STRING_ACCESSOR

#define SYMBOL_ACCESSOR(name)                                          \
  Handle<Symbol> ReadOnlyRoots::name() {                               \
    return Handle<Symbol>(                                             \
        bit_cast<Symbol**>(&heap_->roots_[Heap::k##name##RootIndex])); \
  }
PRIVATE_SYMBOL_LIST(SYMBOL_ACCESSOR)
#undef SYMBOL_ACCESSOR

#define SYMBOL_ACCESSOR(name, description)                             \
  Handle<Symbol> ReadOnlyRoots::name() {                               \
    return Handle<Symbol>(                                             \
        bit_cast<Symbol**>(&heap_->roots_[Heap::k##name##RootIndex])); \
  }
PUBLIC_SYMBOL_LIST(SYMBOL_ACCESSOR)
WELL_KNOWN_SYMBOL_LIST(SYMBOL_ACCESSOR)
#undef SYMBOL_ACCESSOR

#define STRUCT_MAP_ACCESSOR(NAME, Name, name)                          \
  Handle<Map> ReadOnlyRoots::name##_map() {                            \
    return Handle<Map>(                                                \
        bit_cast<Map**>(&heap_->roots_[Heap::k##Name##MapRootIndex])); \
  }
STRUCT_LIST(STRUCT_MAP_ACCESSOR)
#undef STRUCT_MAP_ACCESSOR

#define ALLOCATION_SITE_MAP_ACCESSOR(NAME, Name, Size, name)                 \
  Handle<Map> ReadOnlyRoots::name##_map() {                                  \
    return Handle<Map>(                                                      \
        bit_cast<Map**>(&heap_->roots_[Heap::k##Name##Size##MapRootIndex])); \
  }
ALLOCATION_SITE_LIST(ALLOCATION_SITE_MAP_ACCESSOR)
#undef ALLOCATION_SITE_MAP_ACCESSOR

}  // namespace internal

}  // namespace v8

#endif  // V8_ROOTS_INL_H_
