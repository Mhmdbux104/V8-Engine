// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/factory-base.h"

#include "src/ast/ast.h"
#include "src/handles/handles-inl.h"
#include "src/heap/factory.h"
#include "src/heap/off-thread-factory.h"
#include "src/objects/shared-function-info-inl.h"

namespace v8 {
namespace internal {

template <typename Impl, template <typename T> class Handle>
Handle<SharedFunctionInfo>
FactoryBase<Impl, Handle>::NewSharedFunctionInfoForLiteral(
    FunctionLiteral* literal, Handle<Script> script, bool is_toplevel) {
  FunctionKind kind = literal->kind();
  Handle<SharedFunctionInfo> shared = NewSharedFunctionInfo(
      Impl::GetName(literal),
      typename FactoryTraits<Impl>::template MaybeHandle<Code>(),
      Builtins::kCompileLazy, kind);
  SharedFunctionInfo::InitFromFunctionLiteral(this, shared, literal,
                                              is_toplevel);
  shared->SetScript(impl()->GetReadOnlyRoots(), *script,
                    literal->function_literal_id(), false);
  return shared;
}

template <typename Impl, template <typename T> class Handle>
Handle<PreparseData> FactoryBase<Impl, Handle>::NewPreparseData(
    int data_length, int children_length) {
  int size = PreparseData::SizeFor(data_length, children_length);
  Handle<PreparseData> result =
      impl()->MakeHandle(PreparseData::cast(AllocateRawWithImmortalMap(
          size, AllocationType::kOld,
          impl()->GetReadOnlyRoots().preparse_data_map())));
  result->set_data_length(data_length);
  result->set_children_length(children_length);
  MemsetTagged(result->inner_data_start(),
               impl()->GetReadOnlyRoots().null_value(), children_length);
  result->clear_padding();
  return result;
}

template <typename Impl, template <typename T> class Handle>
Handle<UncompiledDataWithoutPreparseData>
FactoryBase<Impl, Handle>::NewUncompiledDataWithoutPreparseData(
    typename FactoryTraits<Impl>::ConsString inferred_name,
    int32_t start_position, int32_t end_position) {
  Handle<UncompiledDataWithoutPreparseData> result =
      impl()->MakeHandle(UncompiledDataWithoutPreparseData::cast(
          NewWithImmortalMap(impl()
                                 ->GetReadOnlyRoots()
                                 .uncompiled_data_without_preparse_data_map(),
                             AllocationType::kOld)));

  result->Init(impl(), inferred_name, start_position, end_position);
  return result;
}

template <typename Impl, template <typename T> class Handle>
Handle<UncompiledDataWithPreparseData>
FactoryBase<Impl, Handle>::NewUncompiledDataWithPreparseData(
    typename FactoryTraits<Impl>::ConsString inferred_name,
    int32_t start_position, int32_t end_position,
    Handle<PreparseData> preparse_data) {
  Handle<UncompiledDataWithPreparseData> result = impl()->MakeHandle(
      UncompiledDataWithPreparseData::cast(NewWithImmortalMap(
          impl()->GetReadOnlyRoots().uncompiled_data_with_preparse_data_map(),
          AllocationType::kOld)));

  result->Init(impl(), inferred_name, start_position, end_position,
               *preparse_data);

  return result;
}

template <typename Impl, template <typename T> class Handle>
Handle<SharedFunctionInfo> FactoryBase<Impl, Handle>::NewSharedFunctionInfo(
    typename FactoryTraits<Impl>::MaybeConsString maybe_name,
    typename FactoryTraits<Impl>::template MaybeHandle<HeapObject>
        maybe_function_data,
    int maybe_builtin_index, FunctionKind kind) {
  Handle<SharedFunctionInfo> shared = NewSharedFunctionInfo();

  // Function names are assumed to be flat elsewhere.
  typename FactoryTraits<Impl>::ConsString shared_name;
  bool has_shared_name =
      FactoryTraits<Impl>::ToConsString(maybe_name, &shared_name);
  if (has_shared_name) {
    typename FactoryTraits<Impl>::String flat_name =
        impl()->Flatten(shared_name);
    shared->set_name_or_scope_info(flat_name, impl());
  } else {
    DCHECK_EQ(shared->name_or_scope_info(),
              SharedFunctionInfo::kNoSharedNameSentinel);
  }

  Handle<HeapObject> function_data;
  if (maybe_function_data.ToHandle(&function_data)) {
    // If we pass function_data then we shouldn't pass a builtin index, and
    // the function_data should not be code with a builtin.
    DCHECK(!Builtins::IsBuiltinId(maybe_builtin_index));
    DCHECK_IMPLIES(function_data->IsCode(),
                   !Code::cast(*function_data).is_builtin());
    shared->set_function_data(*function_data);
  } else if (Builtins::IsBuiltinId(maybe_builtin_index)) {
    shared->set_builtin_id(maybe_builtin_index);
  } else {
    shared->set_builtin_id(Builtins::kIllegal);
  }

  shared->CalculateConstructAsBuiltin();
  shared->set_kind(kind);

  // #ifdef VERIFY_HEAP
  //   shared->SharedFunctionInfoVerify(isolate());
  // #endif  // VERIFY_HEAP
  return shared;
}

template <typename Impl, template <typename T> class Handle>
Handle<SharedFunctionInfo> FactoryBase<Impl, Handle>::NewSharedFunctionInfo() {
  Map map = impl()->GetReadOnlyRoots().shared_function_info_map();

  Handle<SharedFunctionInfo> shared = impl()->MakeHandle(
      SharedFunctionInfo::cast(NewWithImmortalMap(map, AllocationType::kOld)));
  int unique_id = -1;
#if V8_SFI_HAS_UNIQUE_ID
  unique_id = impl()->GetNextUniqueSharedFunctionInfoId();
#endif  // V8_SFI_HAS_UNIQUE_ID

  shared->Init(impl()->GetReadOnlyRoots(), unique_id);

  // #ifdef VERIFY_HEAP
  //   shared->SharedFunctionInfoVerify(isolate());
  // #endif  // VERIFY_HEAP
  return shared;
}

template <typename Impl, template <typename T> class Handle>
HeapObject FactoryBase<Impl, Handle>::NewWithImmortalMap(
    Map map, AllocationType allocation) {
  return AllocateRawWithImmortalMap(map.instance_size(), allocation, map);
}

template <typename Impl, template <typename T> class Handle>
HeapObject FactoryBase<Impl, Handle>::AllocateRawWithImmortalMap(
    int size, AllocationType allocation, Map map,
    AllocationAlignment alignment) {
  HeapObject result = AllocateRaw(size, allocation, alignment);
  result.set_map_after_allocation(map, SKIP_WRITE_BARRIER);
  return result;
}

template <typename Impl, template <typename T> class Handle>
HeapObject FactoryBase<Impl, Handle>::AllocateRaw(
    int size, AllocationType allocation, AllocationAlignment alignment) {
  return impl()->AllocateRaw(size, allocation, alignment);
}

// Instantiate FactoryBase for the two variants we want.
template class EXPORT_TEMPLATE_DEFINE(V8_BASE_EXPORT) FactoryBase<Factory>;
template class EXPORT_TEMPLATE_DEFINE(V8_BASE_EXPORT)
    FactoryBase<OffThreadFactory>;

}  // namespace internal
}  // namespace v8
