// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/serializer-for-background-compilation.h"

#include "src/compiler/js-heap-broker.h"
// #include "src/feedback-vector.h"
#include "src/handles-inl.h"
#include "src/interpreter/bytecode-array-iterator.h"
#include "src/objects/code.h"
#include "src/objects/shared-function-info-inl.h"
// #include "src/source-position-table.h"
// #include "src/vector-slot-pair.h"
#include "src/zone/zone.h"

namespace v8 {
namespace internal {
namespace compiler {

class SerializerForBackgroundCompilation::Environment : public ZoneObject {
 public:
  explicit Environment(SerializerForBackgroundCompilation* serializer,
                       Isolate* isolate, int register_count,
                       int parameter_count, MaybeHandle<JSFunction> closure);

 private:
  Zone* zone() const { return serializer_->local_zone(); }

  SerializerForBackgroundCompilation* serializer_;

  int register_count_;
  int parameter_count_;

  MaybeHandle<JSFunction> closure_;
};

SerializerForBackgroundCompilation::Environment::Environment(
    SerializerForBackgroundCompilation* serializer, Isolate* isolate,
    int register_count, int parameter_count, MaybeHandle<JSFunction> closure)
    : serializer_(serializer),
      register_count_(register_count),
      parameter_count_(parameter_count),
      closure_(closure) {
  USE(isolate);
  USE(register_count_);
  USE(parameter_count_);
}

SerializerForBackgroundCompilation::SerializerForBackgroundCompilation(
    JSHeapBroker* broker, Zone* local_zone, Handle<JSFunction> closure)
    : broker_(broker),
      local_zone_(local_zone),
      environment_(nullptr),
      closure_(closure),
      bytecode_array_(
          handle(closure->shared()->GetBytecodeArray(), broker->isolate())) {}

void SerializerForBackgroundCompilation::Run() {
  Environment env(this, broker_->isolate(), bytecode_array()->register_count(),
                  bytecode_array()->parameter_count(), closure_);
  set_environment(&env);

  TraverseBytecode();
}

void SerializerForBackgroundCompilation::TraverseBytecode() {
  interpreter::BytecodeArrayIterator iterator(bytecode_array());
  set_bytecode_iterator(&iterator);

  for (; !iterator.done(); iterator.Advance()) {
    VisitBytecode();
  }

  set_bytecode_iterator(nullptr);
}

void SerializerForBackgroundCompilation::VisitBytecode() {
  switch (bytecode_iterator().current_bytecode()) {
#define DEFINE_BYTECODE_CASE(name)     \
  case interpreter::Bytecode::k##name: \
    Visit##name();                     \
    break;
    SUPPORTED_BYTECODE_LIST(DEFINE_BYTECODE_CASE)
#undef DEFINE_BYTECODE_CASE
    default:
      break;
  }
}

void SerializerForBackgroundCompilation::VisitIllegal() {}

}  // namespace compiler
}  // namespace internal
}  // namespace v8
