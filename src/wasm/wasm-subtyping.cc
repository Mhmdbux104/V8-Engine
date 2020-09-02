// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/wasm-subtyping.h"

#include "src/base/platform/mutex.h"
#include "src/wasm/wasm-module.h"
#include "src/zone/zone-containers.h"

namespace v8 {
namespace internal {
namespace wasm {

namespace {

using CacheKey =
    std::tuple<uint32_t, uint32_t, const WasmModule*, const WasmModule*>;

struct CacheKeyHasher {
  size_t operator()(CacheKey key) const {
    size_t large_prime = 14887;
    return std::get<0>(key) + (std::get<1>(key) * large_prime) +
           (reinterpret_cast<size_t>(std::get<2>(key)) * large_prime *
            large_prime) +
           (reinterpret_cast<size_t>(std::get<3>(key)) * large_prime *
            large_prime * large_prime);
  }
};

class TypeJudgementCache {
 public:
  // Static-only class.
  TypeJudgementCache() = delete;

  static base::RecursiveMutex* type_cache_mutex() { return type_cache_mutex_; }
  static bool is_cached_subtype(uint32_t subtype, uint32_t supertype,
                                const WasmModule* sub_module,
                                const WasmModule* super_module) {
    return subtyping_cache_->count(std::make_tuple(
               subtype, supertype, sub_module, super_module)) == 1;
  }
  static void cache_subtype(uint32_t subtype, uint32_t supertype,
                            const WasmModule* sub_module,
                            const WasmModule* super_module) {
    subtyping_cache_->emplace(subtype, supertype, sub_module, super_module);
  }
  static void uncache_subtype(uint32_t subtype, uint32_t supertype,
                              const WasmModule* sub_module,
                              const WasmModule* super_module) {
    subtyping_cache_->erase(
        std::make_tuple(subtype, supertype, sub_module, super_module));
  }
  static bool is_cached_equivalent_type(uint32_t type1, uint32_t type2,
                                        const WasmModule* module1,
                                        const WasmModule* module2) {
    if (type1 > type2) std::swap(type1, type2);
    if (module1 > module2) std::swap(module1, module2);
    return type_equivalence_cache_->count(
               std::make_tuple(type1, type2, module1, module2)) == 1;
  }
  static void cache_type_equivalence(uint32_t type1, uint32_t type2,
                                     const WasmModule* module1,
                                     const WasmModule* module2) {
    if (type1 > type2) std::swap(type1, type2);
    if (module1 > module2) std::swap(module1, module2);
    type_equivalence_cache_->emplace(type1, type2, module1, module2);
  }
  static void uncache_type_equivalence(uint32_t type1, uint32_t type2,
                                       const WasmModule* module1,
                                       const WasmModule* module2) {
    if (type1 > type2) std::swap(type1, type2);
    if (module1 > module2) std::swap(module1, module2);
    type_equivalence_cache_->erase(
        std::make_tuple(type1, type2, module1, module2));
  }

 private:
  static AccountingAllocator* allocator_;
  static Zone* zone_;
  static ZoneUnorderedSet<CacheKey, CacheKeyHasher>
      // Cache for discovered subtyping pairs.
      *subtyping_cache_,
      // Cache for discovered equivalent type pairs.
      // Indexes and modules are stored in increasing order.
      *type_equivalence_cache_;
  // The above two caches are used from background compile jobs, so they
  // must be protected from concurrent modifications:
  static base::RecursiveMutex* type_cache_mutex_;
};

// TypeJudgementCache initialization
AccountingAllocator* TypeJudgementCache::allocator_ = new AccountingAllocator();
Zone* TypeJudgementCache::zone_ = new Zone(allocator_, "type judgement zone");
ZoneUnorderedSet<CacheKey, CacheKeyHasher>*
    TypeJudgementCache::subtyping_cache_ =
        new ZoneUnorderedSet<CacheKey, CacheKeyHasher>(zone_);
ZoneUnorderedSet<CacheKey, CacheKeyHasher>*
    TypeJudgementCache::type_equivalence_cache_ =
        new ZoneUnorderedSet<CacheKey, CacheKeyHasher>(zone_);
base::RecursiveMutex* TypeJudgementCache::type_cache_mutex_ =
    new base::RecursiveMutex();

bool EquivalentTypes(ValueType type1, ValueType type2,
                     const WasmModule* module1, const WasmModule* module2);

bool ArrayEquivalentIndices(uint32_t type_index_1, uint32_t type_index_2,
                            const WasmModule* module1,
                            const WasmModule* module2) {
  const ArrayType* sub_array = module1->types[type_index_1].array_type;
  const ArrayType* super_array = module2->types[type_index_2].array_type;
  if (sub_array->mutability() != super_array->mutability()) return false;

  // Temporarily cache type equivalence for the recursive call.
  TypeJudgementCache::cache_type_equivalence(type_index_1, type_index_2,
                                             module1, module2);
  if (EquivalentTypes(sub_array->element_type(), super_array->element_type(),
                      module1, module2)) {
    return true;
  } else {
    TypeJudgementCache::uncache_type_equivalence(type_index_1, type_index_2,
                                                 module1, module2);
    // TODO(7748): Consider caching negative results as well.
    return false;
  }
}

bool StructEquivalentIndices(uint32_t type_index_1, uint32_t type_index_2,
                             const WasmModule* module1,
                             const WasmModule* module2) {
  const StructType* sub_struct = module1->types[type_index_1].struct_type;
  const StructType* super_struct = module2->types[type_index_2].struct_type;

  if (sub_struct->field_count() != super_struct->field_count()) {
    return false;
  }

  // Temporarily cache type equivalence for the recursive call.
  TypeJudgementCache::cache_type_equivalence(type_index_1, type_index_2,
                                             module1, module2);
  for (uint32_t i = 0; i < sub_struct->field_count(); i++) {
    if (sub_struct->mutability(i) != super_struct->mutability(i) ||
        !EquivalentTypes(sub_struct->field(i), super_struct->field(i), module1,
                         module2)) {
      TypeJudgementCache::uncache_type_equivalence(type_index_1, type_index_2,
                                                   module1, module2);
      return false;
    }
  }
  return true;
}

bool FunctionEquivalentIndices(uint32_t type_index_1, uint32_t type_index_2,
                               const WasmModule* module1,
                               const WasmModule* module2) {
  const FunctionSig* sig1 = module1->types[type_index_1].function_sig;
  const FunctionSig* sig2 = module2->types[type_index_2].function_sig;

  if (sig1->parameter_count() != sig2->parameter_count() ||
      sig1->return_count() != sig2->return_count()) {
    return false;
  }

  auto iter1 = sig1->all();
  auto iter2 = sig2->all();

  // Temporarily cache type equivalence for the recursive call.
  TypeJudgementCache::cache_type_equivalence(type_index_1, type_index_2,
                                             module1, module2);
  for (int i = 0; i < iter1.size(); i++) {
    if (iter1[i] != iter2[i]) {
      TypeJudgementCache::uncache_type_equivalence(type_index_1, type_index_2,
                                                   module1, module2);
      return false;
    }
  }
  return true;
}

V8_INLINE bool EquivalentIndices(uint32_t index1, uint32_t index2,
                                 const WasmModule* module1,
                                 const WasmModule* module2) {
  DCHECK(index1 != index2 || module1 != module2);
  uint8_t kind1 = module1->type_kinds[index1];

  if (kind1 != module2->type_kinds[index2]) return false;

  if (kind1 == kWasmStructTypeCode) {
    return StructEquivalentIndices(index1, index2, module1, module2);
  } else if (kind1 == kWasmArrayTypeCode) {
    return ArrayEquivalentIndices(index1, index2, module1, module2);
  } else {
    DCHECK_EQ(kind1, kWasmFunctionTypeCode);
    return FunctionEquivalentIndices(index1, index2, module1, module2);
  }
}

bool EquivalentTypes(ValueType type1, ValueType type2,
                     const WasmModule* module1, const WasmModule* module2) {
  if (TriviallyIdentical(type1, type2, module1, module2)) return true;
  if (type1.kind() != type2.kind()) return false;
  // At this point, the types can only be both rtts, refs, or optrefs,
  // but with different indexed types.

  // Rtts need to have the same depth.
  if (type1.has_depth() && type1.depth() != type2.depth()) return false;
  // In all three cases, the indexed types have to be equivalent.
  if (TypeJudgementCache::is_cached_equivalent_type(
          type1.ref_index(), type2.ref_index(), module1, module2)) {
    return true;
  }
  return EquivalentIndices(type1.ref_index(), type2.ref_index(), module1,
                           module2);
}

bool StructIsSubtypeOf(uint32_t subtype_index, uint32_t supertype_index,
                       const WasmModule* sub_module,
                       const WasmModule* super_module) {
  const StructType* sub_struct = sub_module->types[subtype_index].struct_type;
  const StructType* super_struct =
      super_module->types[supertype_index].struct_type;

  if (sub_struct->field_count() < super_struct->field_count()) {
    return false;
  }

  TypeJudgementCache::cache_subtype(subtype_index, supertype_index, sub_module,
                                    super_module);
  for (uint32_t i = 0; i < super_struct->field_count(); i++) {
    bool sub_mut = sub_struct->mutability(i);
    bool super_mut = super_struct->mutability(i);
    if (sub_mut != super_mut ||
        (sub_mut &&
         !EquivalentTypes(sub_struct->field(i), super_struct->field(i),
                          sub_module, super_module)) ||
        (!sub_mut && !IsSubtypeOf(sub_struct->field(i), super_struct->field(i),
                                  sub_module, super_module))) {
      TypeJudgementCache::uncache_subtype(subtype_index, supertype_index,
                                          sub_module, super_module);
      return false;
    }
  }
  return true;
}

bool ArrayIsSubtypeOf(uint32_t subtype_index, uint32_t supertype_index,
                      const WasmModule* sub_module,
                      const WasmModule* super_module) {
  const ArrayType* sub_array = sub_module->types[subtype_index].array_type;
  const ArrayType* super_array =
      super_module->types[supertype_index].array_type;
  bool sub_mut = sub_array->mutability();
  bool super_mut = super_array->mutability();
  TypeJudgementCache::cache_subtype(subtype_index, supertype_index, sub_module,
                                    super_module);
  if (sub_mut != super_mut ||
      (sub_mut &&
       !EquivalentTypes(sub_array->element_type(), super_array->element_type(),
                        sub_module, super_module)) ||
      (!sub_mut &&
       !IsSubtypeOf(sub_array->element_type(), super_array->element_type(),
                    sub_module, super_module))) {
    TypeJudgementCache::uncache_subtype(subtype_index, supertype_index,
                                        sub_module, super_module);
    return false;
  } else {
    return true;
  }
}

// TODO(7748): Expand this with function subtyping.
bool FunctionIsSubtypeOf(uint32_t subtype_index, uint32_t supertype_index,
                         const WasmModule* sub_module,
                         const WasmModule* super_module) {
  return FunctionEquivalentIndices(subtype_index, supertype_index, sub_module,
                                   super_module);
}

}  // namespace

// TODO(7748): Extend this with any-heap subtyping.
V8_NOINLINE V8_EXPORT_PRIVATE bool IsSubtypeOfImpl(
    ValueType subtype, ValueType supertype, const WasmModule* sub_module,
    const WasmModule* super_module) {
  DCHECK(!TriviallyIdentical(subtype, supertype, sub_module, super_module));

  // Rtts are related iff they are equivalent.
  if (subtype.kind() == ValueType::kRtt) {
    return subtype.heap_type().is_generic()
               ? subtype == supertype
               : (supertype.kind() == ValueType::kRtt &&
                  subtype.depth() == supertype.depth() &&
                  EquivalentIndices(subtype.ref_index(), supertype.ref_index(),
                                    sub_module, super_module));
  }

  bool compatible_references = (subtype.kind() == ValueType::kOptRef &&
                                supertype.kind() == ValueType::kOptRef) ||
                               (subtype.kind() == ValueType::kRef &&
                                (supertype.kind() == ValueType::kOptRef ||
                                 supertype.kind() == ValueType::kRef));
  if (!compatible_references) return false;

  HeapType sub_heap = subtype.heap_type();
  HeapType super_heap = supertype.heap_type();

  // Now check that sub_heap and super_heap are related.

  DCHECK_IMPLIES(sub_heap.is_index(),
                 sub_module->has_type(sub_heap.ref_index()));
  DCHECK_IMPLIES(super_heap.is_index(),
                 super_module->has_type(super_heap.ref_index()));

  // Trivially identical heap types.
  if (sub_heap == super_heap &&
      (sub_module == super_module || sub_heap.is_generic())) {
    return true;
  }

  // eqref is a supertype of i31ref, array, and struct types.
  if (super_heap.representation() == HeapType::kEq) {
    return (sub_heap.is_index() &&
            !sub_module->has_signature(sub_heap.ref_index())) ||
           sub_heap.representation() == HeapType::kI31;
  }

  // funcref is a supertype of all function types.
  if (super_heap.representation() == HeapType::kFunc) {
    return sub_heap.is_index() &&
           sub_module->has_signature(sub_heap.ref_index());
  }

  // At the moment, generic heap types are not subtyping-related otherwise.
  if (sub_heap.is_generic() || super_heap.is_generic()) {
    return false;
  }

  uint32_t sub_index = sub_heap.ref_index();
  uint32_t super_index = super_heap.ref_index();

  // Accessing the caches for subtyping and equivalence from multiple background
  // threads is protected by a lock.
  base::RecursiveMutexGuard type_cache_access(
      TypeJudgementCache::type_cache_mutex());
  if (TypeJudgementCache::is_cached_subtype(sub_index, super_index, sub_module,
                                            super_module)) {
    return true;
  }

  uint8_t sub_kind = sub_module->type_kinds[sub_index];

  if (sub_kind != super_module->type_kinds[super_index]) return false;

  if (sub_kind == kWasmStructTypeCode) {
    return StructIsSubtypeOf(sub_index, super_index, sub_module, super_module);
  } else if (sub_kind == kWasmArrayTypeCode) {
    return ArrayIsSubtypeOf(sub_index, super_index, sub_module, super_module);
  } else {
    DCHECK_EQ(sub_kind, kWasmFunctionTypeCode);
    return FunctionIsSubtypeOf(sub_index, super_index, sub_module,
                               super_module);
  }
}

ValueType CommonSubtype(ValueType a, ValueType b, const WasmModule* module) {
  if (a == b) return a;
  if (IsSubtypeOf(a, b, module)) return a;
  if (IsSubtypeOf(b, a, module)) return b;
  return kWasmBottom;
}

}  // namespace wasm
}  // namespace internal
}  // namespace v8
