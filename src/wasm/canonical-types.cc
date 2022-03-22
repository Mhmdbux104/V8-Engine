// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/canonical-types.h"

namespace v8 {
namespace internal {
namespace wasm {

void TypeCanonicalizer::add_recursive_group(const WasmModule* module,
                                            uint32_t size) {
  // Multiple threads could try to register recursive groups concurrently.
  // TODO(manoskouk): Investigate if we can fine-grain the synchronization.
  base::MutexGuard mutex_guard(&mutex_);
  DCHECK_GE(module->types.size(), size);
  uint32_t start_index = static_cast<uint32_t>(module->types.size()) - size;
  CanonicalGroup group;
  group.types.resize(size);
  for (uint32_t i = 0; i < size; i++) {
    group.types[i] = canonicalize_type_def(
        module, module->types[start_index + i], start_index);
  }
  int canonical_index = find_canonical_group(group);
  if (canonical_index >= 0) {
    // Identical group found. Map new types to the old types's canonical
    // representatives.
    for (uint32_t i = 0; i < size; i++) {
      canonical_identifiers_[{module, start_index + i}] = canonical_index + i;
    }
  } else {
    // Identical group not found. Add new canonical representatives for the new
    // types.
    uint32_t initial_canonical_types_count =
        static_cast<uint32_t>(canonical_types_.size());
    canonical_types_.resize(initial_canonical_types_count + size);
    for (uint32_t i = 0; i < size; i++) {
      canonical_types_[initial_canonical_types_count + i] = group.types[i];
      canonical_identifiers_[{module, start_index + i}] =
          initial_canonical_types_count + i;
    }
    canonical_groups_.emplace(group, initial_canonical_types_count);
  }
}

uint32_t TypeCanonicalizer::canonical_identifier(const WasmModule* module,
                                                 uint32_t index) {
  // Multiple threads could try to register and access recursive groups
  // concurrently.
  // TODO(manoskouk): Investigate if we can improve this synchronization.
  base::MutexGuard mutex_guard(&mutex_);
  DCHECK_NE(canonical_identifiers_.count({module, index}), 0);
  return canonical_identifiers_.at({module, index});
}

// An index in a type gets mapped to a relative index if it is inside the new
// canonical group, or the canonical representative if it is not.
ValueType TypeCanonicalizer::canonicalize_value_type(
    const WasmModule* module, ValueType type,
    uint32_t recursive_group_start) const {
  return type.has_index()
             ? type.ref_index() >= recursive_group_start
                   ? ValueType::CanonicalWithRelativeIndex(
                         type.kind(), type.ref_index() - recursive_group_start)
                   : ValueType::FromIndex(
                         type.kind(),
                         canonical_identifiers_.at({module, type.ref_index()}))
             : type;
}

bool TypeCanonicalizer::is_canonical_subtype(uint32_t sub_index,
                                             uint32_t super_index,
                                             const WasmModule* sub_module,
                                             const WasmModule* super_module) {
  // Multiple threads could try to register and access recursive groups
  // concurrently.
  // TODO(manoskouk): Investigate if we can improve this synchronization.
  base::MutexGuard mutex_guard(&mutex_);
  uint32_t canonical_super =
      canonical_identifiers_.at({super_module, super_index});
  uint32_t canonical_sub = canonical_identifiers_.at({sub_module, sub_index});
  while (canonical_sub != kNoSuperType) {
    if (canonical_sub == canonical_super) return true;
    CanonicalType current = canonical_types_[canonical_sub];
    // We have to resolve the supertype based on whether the supertype of
    // {current} is a relative or absolute index.
    canonical_sub =
        current.is_relative_supertype
            ? current.type_def.supertype + current.recursive_group_start
            : current.type_def.supertype;
  }
  return false;
}

// Map all type indices (including supertype) inside {type} to indices relative
// to {recursive_group_start}.
TypeCanonicalizer::CanonicalType TypeCanonicalizer::canonicalize_type_def(
    const WasmModule* module, TypeDefinition type,
    uint32_t recursive_group_start) {
  uint32_t canonical_supertype = kNoSuperType;
  bool is_relative_supertype = false;
  if (type.supertype < recursive_group_start) {
    canonical_supertype = canonical_identifiers_[{module, type.supertype}];
  } else if (type.supertype != kNoSuperType) {
    canonical_supertype = type.supertype - recursive_group_start;
    is_relative_supertype = true;
  }
  TypeDefinition result;
  switch (type.kind) {
    case TypeDefinition::kFunction: {
      const FunctionSig* original_sig = type.function_sig;
      FunctionSig::Builder builder(&zone_, original_sig->return_count(),
                                   original_sig->parameter_count());
      for (ValueType ret : original_sig->returns()) {
        builder.AddReturn(
            canonicalize_value_type(module, ret, recursive_group_start));
      }
      for (ValueType param : original_sig->parameters()) {
        builder.AddParam(
            canonicalize_value_type(module, param, recursive_group_start));
      }
      result = TypeDefinition(builder.Build(), canonical_supertype);
      break;
    }
    case TypeDefinition::kStruct: {
      const StructType* original_type = type.struct_type;
      StructType::Builder builder(&zone_, original_type->field_count());
      for (uint32_t i = 0; i < original_type->field_count(); i++) {
        builder.AddField(
            canonicalize_value_type(module, original_type->field(i),
                                    recursive_group_start),
            original_type->mutability(i));
      }
      result = TypeDefinition(builder.Build(), canonical_supertype);
      break;
    }
    case TypeDefinition::kArray: {
      ValueType element_type = canonicalize_value_type(
          module, type.array_type->element_type(), recursive_group_start);
      result = TypeDefinition(
          zone_.New<ArrayType>(element_type, type.array_type->mutability()),
          canonical_supertype);
      break;
    }
  }

  return {result, is_relative_supertype,
          static_cast<uint32_t>(canonical_types_.size())};
}

// Returns the index of the canonical representative of the first type in this
// group, or -1 if an identical group does not exist.
int TypeCanonicalizer::find_canonical_group(CanonicalGroup& group) const {
  auto element = canonical_groups_.find(group);
  return element == canonical_groups_.end() ? -1 : element->second;
}

}  // namespace wasm
}  // namespace internal
}  // namespace v8
