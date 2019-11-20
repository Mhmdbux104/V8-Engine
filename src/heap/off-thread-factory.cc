// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/off-thread-factory.h"

#include "src/ast/ast-value-factory.h"
#include "src/ast/ast.h"
#include "src/execution/isolate.h"
#include "src/heap/spaces-inl.h"
#include "src/objects/map-inl.h"
#include "src/objects/shared-function-info.h"
#include "src/roots/roots-inl.h"

namespace v8 {
namespace internal {

OffThreadFactory::OffThreadFactory(Isolate* isolate,
                                   AstValueFactory* ast_value_factory)
    :
#if V8_SFI_HAS_UNIQUE_ID
      isolate_(isolate),
#endif
      ast_value_factory_(ast_value_factory),
      roots_(isolate),
      space_(isolate->heap()),
      lo_space_(isolate->heap()) {
}

void OffThreadFactory::Publish(Isolate* isolate) {
  ast_value_factory_->Internalize(isolate);
  for (const auto& string_slots : strings_slots_) {
    Handle<String> string = string_slots.first->string();
    for (const auto& slot : string_slots.second) {
      slot.Relaxed_Store(*string);
    }
  }
  for (const auto& string_slots : cons_strings_slots_) {
    Handle<String> string = string_slots.first->string();
    for (const auto& slot : string_slots.second) {
      slot.Relaxed_Store(*string);
    }
  }

  isolate->heap()->old_space()->MergeLocalSpace(&space_);
  isolate->heap()->lo_space()->MergeOffThreadSpace(&lo_space_);
}

void OffThreadFactory::RegisterString(ObjectSlot slot,
                                      const AstRawString* string) {
  strings_slots_[string].push_back(slot);

  // Placeholder value.
  slot.Relaxed_Store(roots_.empty_string());
}

void OffThreadFactory::RegisterString(ObjectSlot slot,
                                      const AstConsString* string) {
  cons_strings_slots_[string].push_back(slot);

  // Placeholder value.
  slot.Relaxed_Store(roots_.empty_string());
}

PreparseData OffThreadFactory::NewPreparseData(int data_length,
                                               int children_length) {
  int size = PreparseData::SizeFor(data_length, children_length);
  PreparseData result = PreparseData::cast(
      AllocateRawWithImmortalMap(size, roots_.preparse_data_map()));

  result.set_data_length(data_length);
  result.set_children_length(children_length);
  MemsetTagged(result.inner_data_start(), roots_.null_value(), children_length);
  result.clear_padding();
  return result;
}

UncompiledDataWithoutPreparseData
OffThreadFactory::NewUncompiledDataWithoutPreparseData(
    const AstConsString* inferred_name, int32_t start_position,
    int32_t end_position) {
  UncompiledDataWithoutPreparseData result =
      UncompiledDataWithoutPreparseData::cast(
          New(roots_.uncompiled_data_without_preparse_data_map()));

  result.Init(roots_.empty_string(), start_position, end_position);
  RegisterString(result.RawField(UncompiledData::kInferredNameOffset),
                 inferred_name);
  return result;
}

UncompiledDataWithPreparseData
OffThreadFactory::NewUncompiledDataWithPreparseData(
    const AstConsString* inferred_name, int32_t start_position,
    int32_t end_position, PreparseData preparse_data) {
  UncompiledDataWithPreparseData result = UncompiledDataWithPreparseData::cast(
      New(roots_.uncompiled_data_with_preparse_data_map()));

  result.Init(roots_.empty_string(), start_position, end_position,
              preparse_data);
  RegisterString(result.RawField(UncompiledData::kInferredNameOffset),
                 inferred_name);
  return result;
}

SharedFunctionInfo OffThreadFactory::NewSharedFunctionInfoForLiteral(
    FunctionLiteral* literal, Script script, bool is_toplevel) {
  SharedFunctionInfo shared = NewSharedFunctionInfo();

  const AstConsString* raw_name = literal->raw_name();
  if (raw_name) {
    const AstRawString* flat_name = ast_value_factory_->Flatten(raw_name);
    RegisterString(shared.RawField(SharedFunctionInfo::kNameOrScopeInfoOffset),
                   flat_name);
  }

  shared.set_builtin_id(Builtins::kCompileLazy);
  shared.CalculateConstructAsBuiltin();
  shared.set_kind(literal->kind());

  SharedFunctionInfo::InitFromFunctionLiteral(this, shared, literal,
                                              is_toplevel);
  shared.SetScript(roots_, script, literal->function_literal_id(), false);
  return shared;
}

SharedFunctionInfo OffThreadFactory::NewSharedFunctionInfo() {
  SharedFunctionInfo shared =
      SharedFunctionInfo::cast(New(roots_.shared_function_info_map()));
  int unique_id = -1;
#if V8_SFI_HAS_UNIQUE_ID
  unique_id = isolate_->GetNextUniqueSharedFunctionInfoId();
#endif

  shared.Init(roots_, unique_id);
  return shared;
}

HeapObject OffThreadFactory::New(Map map) {
  return AllocateRawWithImmortalMap(map.instance_size(), map);
}

HeapObject OffThreadFactory::AllocateRawWithImmortalMap(int size, Map map) {
  HeapObject result = AllocateRaw(size);
  result.set_map_after_allocation(map, SKIP_WRITE_BARRIER);
  return result;
}

HeapObject OffThreadFactory::AllocateRaw(int size,
                                         AllocationAlignment alignment) {
  AllocationResult result;
  if (size > kMaxRegularHeapObjectSize) {
    result = lo_space_.AllocateRaw(size);
  } else {
    result = space_.AllocateRaw(size, alignment);
  }
  return result.ToObjectChecked();
}

}  // namespace internal
}  // namespace v8
