// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/wasm-subtyping.h"
#include "test/unittests/test-utils.h"

namespace v8 {
namespace internal {
namespace wasm {
namespace subtyping_unittest {

class WasmSubtypingTest : public TestWithZone {};

#define STRUCT(fields...)                                       \
  do {                                                          \
    FieldInit fds[] = {fields};                                 \
    auto builder = StructType::Builder(zone(), arraysize(fds)); \
    for (FieldInit pair : fds) {                                \
      builder.AddField(pair.first, pair.second);                \
    }                                                           \
    StructType* str = builder.Build();                          \
    module_.add_struct_type(str);                               \
  } while (false);
#define ARRAY(pair) \
  module_.add_array_type(new (zone()) ArrayType(pair.first, pair.second));
#define MUT(type) FieldInit(type, true)
#define IMMUT(type) FieldInit(type, false)

TEST_F(WasmSubtypingTest, Subtyping) {
  using FieldInit = std::pair<ValueType, bool>;
  v8::internal::AccountingAllocator allocator;

  WasmModule module_(std::make_unique<Zone>(*(zone())));

  WasmModule* module = &module_;

  /* 0 */ STRUCT(MUT(kWasmRef(2)), IMMUT(kWasmOptRef(2)));
  /* 1 */ STRUCT(MUT(kWasmRef(2)), IMMUT(kWasmRef(2)));
  /* 2 */ ARRAY(IMMUT(kWasmRef(0)));
  /* 3 */ ARRAY(IMMUT(kWasmRef(1)));
  /* 4 */ STRUCT(MUT(kWasmRef(2)), IMMUT(kWasmOptRef(2)), IMMUT(kWasmF64));
  /* 5 */ STRUCT(MUT(kWasmOptRef(2)), IMMUT(kWasmRef(2)));
  /* 6 */ ARRAY(MUT(kWasmI32));
  /* 7 */ ARRAY(IMMUT(kWasmI32));

  ValueType value_types[] = {kWasmI32, kWasmI64, kWasmF32, kWasmF64};
  ValueType ref_types[] = {kWasmAnyRef, kWasmFuncRef,   kWasmNullRef,
                           kWasmExnRef, kWasmEqRef,     kWasmOptRef(0),
                           kWasmRef(0), kWasmOptRef(2), kWasmRef(2)};

  // Value types are unrelated, except if they are equal
  for (ValueType subtype : value_types) {
    for (ValueType supertype : value_types) {
      CHECK_EQ(IsSubTypeOf(subtype, supertype, module), subtype == supertype);
    }
  }

  // Value types are unrelated with reference types
  for (ValueType value_type : value_types) {
    for (ValueType ref_type : ref_types) {
      CHECK(!IsSubTypeOf(value_type, ref_type, module));
      CHECK(!IsSubTypeOf(ref_type, value_type, module));
    }
  }

  for (ValueType ref_type : ref_types) {
    // Reference types are a subtype of anyref
    CHECK(IsSubTypeOf(ref_type, kWasmAnyRef, module));
    // Reference types are a supertype of nullref, except kRef
    CHECK_NE(IsSubTypeOf(kWasmNullRef, ref_type, module),
             ref_type.kind() == ValueType::kRef);
    // Reference types are a subtype of eqref, except funcref and anyref
    CHECK_NE(IsSubTypeOf(ref_type, kWasmEqRef, module),
             ref_type == kWasmFuncRef || ref_type == kWasmAnyRef);
    // Each reference type is a subtype of itself
    CHECK(IsSubTypeOf(ref_type, ref_type, module));
  }

  // Unrelated refs are unrelated
  CHECK(!IsSubTypeOf(kWasmRef(0), kWasmRef(2), module));
  CHECK(!IsSubTypeOf(kWasmOptRef(3), kWasmOptRef(1), module));
  // ref is a subtype of optref for the same struct/array
  CHECK(IsSubTypeOf(kWasmRef(0), kWasmOptRef(0), module));
  CHECK(IsSubTypeOf(kWasmRef(2), kWasmOptRef(2), module));
  // optref is not a subtype of ref for the same struct/array
  CHECK(!IsSubTypeOf(kWasmOptRef(0), kWasmRef(0), module));
  CHECK(!IsSubTypeOf(kWasmOptRef(2), kWasmRef(2), module));
  // prefix subtyping for structs
  CHECK(IsSubTypeOf(kWasmOptRef(0), kWasmOptRef(4), module));
  // mutable fields are invariant
  CHECK(!IsSubTypeOf(kWasmRef(0), kWasmRef(5), module));
  // immutable fields are covariant
  CHECK(IsSubTypeOf(kWasmRef(1), kWasmRef(0), module));
  // prefix subtyping + immutable field covariance for structs
  CHECK(IsSubTypeOf(kWasmOptRef(1), kWasmOptRef(4), module));
  // ref is a subtype of optref if the same is true for the underlying
  // structs/arrays
  CHECK(IsSubTypeOf(kWasmRef(1), kWasmOptRef(4), module));
  CHECK(IsSubTypeOf(kWasmRef(3), kWasmOptRef(2), module));
  // No subtyping between mutable/immutable fields
  CHECK(!IsSubTypeOf(kWasmRef(7), kWasmRef(6), module));
  CHECK(!IsSubTypeOf(kWasmRef(6), kWasmRef(7), module));
}

}  // namespace subtyping_unittest
}  // namespace wasm
}  // namespace internal
}  // namespace v8
