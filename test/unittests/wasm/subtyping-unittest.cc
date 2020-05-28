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
using FieldInit = std::pair<ValueType, bool>;

inline ValueType kWasmRef(uint32_t index) {
  return ValueType(ValueType::kRef, index);
}
inline ValueType kWasmOptRef(uint32_t index) {
  return ValueType(ValueType::kOptRef, index);
}

inline FieldInit mut(ValueType type) { return FieldInit(type, true); }
inline FieldInit immut(ValueType type) { return FieldInit(type, false); }

void DefineStruct(WasmModule* module, std::initializer_list<FieldInit> fields) {
  auto builder = StructType::Builder(module->signature_zone.get(),
                                     static_cast<uint32_t>(fields.size()));
  for (FieldInit field : fields) {
    builder.AddField(field.first, field.second);
  }
  return module->add_struct_type(builder.Build());
}

void DefineArray(WasmModule* module, FieldInit element_type) {
  module->add_array_type(new (module->signature_zone.get()) ArrayType(
      element_type.first, element_type.second));
}

TEST_F(WasmSubtypingTest, Subtyping) {
  v8::internal::AccountingAllocator allocator;

  WasmModule module_(std::make_unique<Zone>(*(zone())));

  WasmModule* module = &module_;

  /* 0 */ DefineStruct(module, {mut(kWasmRef(2)), immut(kWasmOptRef(2))});
  /* 1 */ DefineStruct(module, {mut(kWasmRef(2)), immut(kWasmRef(2))});
  /* 2 */ DefineArray(module, immut(kWasmRef(0)));
  /* 3 */ DefineArray(module, immut(kWasmRef(1)));
  /* 4 */ DefineStruct(
      module, {mut(kWasmRef(2)), immut(kWasmOptRef(2)), immut(kWasmF64)});
  /* 5 */ DefineStruct(module, {mut(kWasmOptRef(2)), immut(kWasmRef(2))});
  /* 6 */ DefineArray(module, mut(kWasmI32));
  /* 7 */ DefineArray(module, {immut(kWasmI32)});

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
