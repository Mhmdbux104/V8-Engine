// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/wasm-subtyping.h"

namespace v8 {
namespace internal {
namespace wasm {

// TODO(7748): Extend this with function subtyping.
//             Keep up to date with funcref vs. anyref subtyping.
bool IsSubTypeOf(ValueType subtype, ValueType supertype,
                 const WasmModule* module) {
  if (subtype == supertype) return true;

  bool both_reference_types =
      subtype.IsReferenceType() && supertype.IsReferenceType();
  if (!both_reference_types) return false;

  bool trivial_reference_subtyping = (supertype.kind() == ValueType::kAnyRef) ||
                                     (subtype.kind() == ValueType::kNullRef &&
                                      supertype.kind() != ValueType::kRef);
  if (trivial_reference_subtyping) return true;

  bool eq_ref_subtyping = (supertype.kind() == ValueType::kEqRef &&
                           (subtype.kind() == ValueType::kExnRef ||
                            subtype.kind() == ValueType::kOptRef ||
                            subtype.kind() == ValueType::kRef ||
                            subtype.kind() == ValueType::kNullRef));
  if (eq_ref_subtyping) return true;

  bool compatible_ref_types = (((subtype.kind() == ValueType::kOptRef &&
                                 supertype.kind() == ValueType::kOptRef) ||
                                ((subtype.kind() == ValueType::kRef) &&
                                 (supertype.kind() == ValueType::kOptRef ||
                                  supertype.kind() == ValueType::kRef))));
  if (!compatible_ref_types) return false;

  return StructSubtype(subtype.ref_index(), supertype.ref_index(), module) ||
         ArraySubtype(subtype.ref_index(), supertype.ref_index(), module);
}

// TODO(7748): Extend this with function subtyping.
//             Keep up to date with funcref vs. anyref subtyping.
ValueType CommonSubType(ValueType a, ValueType b, const WasmModule* module) {
  if (a == b) return a;
  // The only sub type of any value type is {bot}.
  if (!a.IsReferenceType() || !b.IsReferenceType()) {
    return kWasmBottom;
  }
  if (IsSubTypeOf(a, b, module)) return a;
  if (IsSubTypeOf(b, a, module)) return b;
  // {a} and {b} are not each other's subtype.
  // If one of them is not nullable, their greatest subtype is bottom,
  // otherwise null.
  if (a.kind() == ValueType::kRef || b.kind() == ValueType::kRef)
    return kWasmBottom;
  return kWasmNullRef;
}

bool StructSubtype(uint32_t subtype_index, uint32_t supertype_index,
                   const WasmModule* module) {
  if (module->type_kinds[subtype_index] != kWasmStructTypeCode ||
      module->type_kinds[supertype_index] != kWasmStructTypeCode) {
    return false;
  }
  const StructType* sub_struct = module->types[subtype_index].struct_type;
  const StructType* super_struct = module->types[supertype_index].struct_type;

  if (sub_struct->field_count() > super_struct->field_count()) {
    return false;
  }

  for (uint32_t i = 0; i < sub_struct->field_count(); i++) {
    bool sub_mut = sub_struct->mutability(i);
    bool super_mut = super_struct->mutability(i);
    if (sub_mut != super_mut) return false;
    if (sub_mut && sub_struct->field(i) != super_struct->field(i)) return false;
    if (!sub_mut &&
        !IsSubTypeOf(sub_struct->field(i), super_struct->field(i), module))
      return false;
  }
  return true;
}

bool ArraySubtype(uint32_t subtype_index, uint32_t supertype_index,
                  const WasmModule* module) {
  if (module->type_kinds[subtype_index] != kWasmArrayTypeCode ||
      module->type_kinds[supertype_index] != kWasmArrayTypeCode) {
    return false;
  }
  const ArrayType* sub_array = module->types[subtype_index].array_type;
  const ArrayType* super_array = module->types[supertype_index].array_type;
  bool sub_mut = sub_array->mutability();
  bool super_mut = super_array->mutability();
  if (sub_mut != super_mut)
    return false;
  else if (sub_mut)
    return sub_array->element_type() == super_array->element_type();
  else
    return IsSubTypeOf(sub_array->element_type(), super_array->element_type(),
                       module);
}

}  // namespace wasm
}  // namespace internal
}  // namespace v8
