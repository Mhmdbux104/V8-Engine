// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_ISOLATE_DATA_H_
#define V8_ISOLATE_DATA_H_

#include <cstddef>
#include <type_traits>

#include "src/builtins/builtins.h"
#include "src/external-reference-table.h"
#include "src/roots.h"

namespace v8 {
namespace internal {

class Isolate;

// This class contains a collection of data accessible from both C++ runtime
// and compiled code (including assembly stubs, builtins, interpreter bytecode
// handlers and optimized code).
// In particular, it contains pointer to the respective Isolate object, V8 heap
// roots table, external reference table and builtins array.
// The compiled code accesses the isolate data fields indirectly via the root
// register.
class IsolateData final {
 public:
  IsolateData() : roots_{}, builtins_{} {}

// Define offsets of the tables from the heap header object address.
#define DEFINE_FIELD_OFFSETS(field_name)                        \
  static int field_name##offset() {                             \
    return static_cast<int>(offsetof(IsolateData, field_name)); \
  }                                                             \
  static int field_name##size() {                               \
    return static_cast<int>(sizeof(field_name));                \
  }                                                             \
  static int field_name##end_offset() {                         \
    return field_name##offset() + field_name##size();           \
  }

  DEFINE_FIELD_OFFSETS(roots_)
  DEFINE_FIELD_OFFSETS(external_reference_table_)
  DEFINE_FIELD_OFFSETS(builtins_)

#undef DEFINE_FIELD_OFFSETS

  // Returns true if this address points to data stored in this instance.
  // If it's the case then the value can be accessed indirectly through the
  // root register.
  bool contains(Address address) const {
    STATIC_ASSERT(std::is_unsigned<Address>::value);
    Address start = reinterpret_cast<Address>(this);
    return (address - start) < sizeof(*this);
  }

  RootsTable& roots() { return roots_; }
  const RootsTable& roots() const { return roots_; }

  ExternalReferenceTable* external_reference_table() {
    return &external_reference_table_;
  }

  Object** builtins() { return &builtins_[0]; }

 private:
  RootsTable roots_;

  ExternalReferenceTable external_reference_table_;

  Object* builtins_[Builtins::builtin_count];

  friend class Isolate;

  DISALLOW_COPY_AND_ASSIGN(IsolateData);
};

// This check guarantees that the layout of the IsolateData object stays
// "predictable" even when cross-compiling to another architecture.
// Otherwise there may be compatibility issues because of different compilers
// used for snapshot generator and actual V8 code.
STATIC_ASSERT(std::is_standard_layout<IsolateData>::value);

}  // namespace internal
}  // namespace v8

#endif  // V8_ISOLATE_DATA_H_
