// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/interpreter/prototype-assignment-sequence-builder.h"

#include "src/base/logging.h"
#include "src/objects/literal-objects-inl.h"
#include "src/objects/literal-objects.h"

namespace v8 {
namespace internal {
// Populate the boilerplate description.
template <typename IsolateT>
void ProtoAssignmentSeqBuilder::BuildBoilerplateDescription(IsolateT* isolate) {
  if (!boilerplate_description_.is_null()) return;
  int prop_sz = static_cast<int>(properties_.size());
  Handle<ObjectBoilerplateDescription> boilerplate_description =
      isolate->factory()->NewObjectBoilerplateDescription(prop_sz, prop_sz, 0,
                                                          false);

  int position = 0;
  for (size_t i = 0; i < properties_.size(); i++) {
    auto pair = properties_.at(i);

    Literal* key_literal = pair.first->key()->AsLiteral();
    // Add CONSTANT and COMPUTED properties to boilerplate. Use the
    // 'uninitialized' Oddball for COMPUTED properties, the real value is
    // filled in at runtime. The enumeration order is maintained.
    uint32_t element_index = 0;
    DirectHandle<Object> key =
        key_literal->AsArrayIndex(&element_index)
            ? isolate->factory()
                  ->template NewNumberFromUint<AllocationType::kOld>(
                      element_index)
            : Cast<Object>(key_literal->AsRawPropertyName()->string());
    DirectHandle<Object> value = GetBoilerplateValue(pair.second, isolate);
    boilerplate_description->set_key_value(position++, *key, *value);
  }

  boilerplate_description->set_flags(AggregateLiteral::kNoFlags);

  boilerplate_description_ = boilerplate_description;
}

template EXPORT_TEMPLATE_DEFINE(V8_BASE_EXPORT) void ProtoAssignmentSeqBuilder::
    BuildBoilerplateDescription(Isolate* isolate);
template EXPORT_TEMPLATE_DEFINE(V8_BASE_EXPORT) void ProtoAssignmentSeqBuilder::
    BuildBoilerplateDescription(LocalIsolate* isolate);

// static
template <typename IsolateT>
DirectHandle<Object> ProtoAssignmentSeqBuilder::GetBoilerplateValue(
    Expression* expression, IsolateT* isolate) {
  if (expression->IsLiteral()) {
    return expression->AsLiteral()->BuildValue(isolate);
  }
  if (expression->IsFunctionLiteral()) {
    FunctionLiteral* func_literal = expression->AsFunctionLiteral();
    return func_literal->shared_function_info();
  }

  UNREACHABLE();
}
template EXPORT_TEMPLATE_DEFINE(V8_EXPORT_PRIVATE)
    DirectHandle<Object> ProtoAssignmentSeqBuilder::GetBoilerplateValue(
        Expression* expression, Isolate* isolate);
template EXPORT_TEMPLATE_DEFINE(V8_EXPORT_PRIVATE)
    DirectHandle<Object> ProtoAssignmentSeqBuilder::GetBoilerplateValue(
        Expression* expression, LocalIsolate* isolate);
}  // namespace internal
}  // namespace v8
