// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/off-thread-factory.h"

#include "src/ast/ast-value-factory.h"
#include "src/ast/ast.h"
#include "src/common/globals.h"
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

#if V8_SFI_HAS_UNIQUE_ID
int OffThreadFactory::GetNextUniqueSharedFunctionInfoId() {
  return isolate_->GetNextUniqueSharedFunctionInfoId();
}
#endif  // V8_SFI_HAS_UNIQUE_ID

// static
const AstConsString* OffThreadFactory::GetName(FunctionLiteral* lit) {
  return lit->raw_name();
}
// static
const AstConsString* OffThreadFactory::GetInferredName(FunctionLiteral* lit) {
  return lit->raw_inferred_name();
}

HeapObject OffThreadFactory::AllocateRaw(int size, AllocationType allocation,
                                         AllocationAlignment alignment) {
  DCHECK_EQ(allocation, AllocationType::kOld);
  AllocationResult result;
  if (size > kMaxRegularHeapObjectSize) {
    result = lo_space_.AllocateRaw(size);
  } else {
    result = space_.AllocateRaw(size, alignment);
  }
  return result.ToObjectChecked();
}

const AstRawString* OffThreadFactory::Flatten(const AstConsString* string) {
  return ast_value_factory_->Flatten(string);
}

}  // namespace internal
}  // namespace v8
