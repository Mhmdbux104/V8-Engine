// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/execution/protectors.h"

#include "src/execution/isolate-inl.h"
#include "src/execution/protectors-inl.h"
#include "src/handles/handles-inl.h"
#include "src/objects/contexts.h"
#include "src/objects/property-cell.h"
#include "src/objects/smi.h"
#include "src/tracing/trace-event.h"
#include "src/utils/utils.h"

namespace v8 {
namespace internal {

namespace {

void TraceProtectorInvalidation(const char* protector_name) {
  DCHECK(FLAG_trace_protector_invalidation);
  static constexpr char kInvalidateProtectorTracingCategory[] =
      "V8.InvalidateProtector";
  static constexpr char kInvalidateProtectorTracingArg[] = "protector-name";

  DCHECK(FLAG_trace_protector_invalidation);

  // TODO(jgruber): Remove the PrintF once tracing can output to stdout.
  i::PrintF("Invalidating protector cell %s\n", protector_name);
  TRACE_EVENT_INSTANT1("v8", kInvalidateProtectorTracingCategory,
                       TRACE_EVENT_SCOPE_THREAD, kInvalidateProtectorTracingArg,
                       protector_name);
}

static constexpr int kIsolateCreationBin = Protectors::kCount;

void AddProtectorBehaviorSample(Isolate* isolate, int bin) {
  // One histogram bin tracks the # of created isolates.
  static constexpr int kIsolateCreationBinCount = 1;
  static constexpr int kBinCount =
      Protectors::kCount + kIsolateCreationBinCount;

  // Sanity check that the histogram has exactly one bin per enum entry.
  Histogram* histogram = isolate->counters()->protector_behavior();
  DCHECK_EQ(0, histogram->min());
  DCHECK_EQ(kBinCount, histogram->max() + 1);
  DCHECK_EQ(kBinCount, histogram->num_buckets());
  DCHECK(base::IsInBounds(bin, 0, kBinCount - 1));

  histogram->AddSample(bin);
}

void CountProtectorInvalidation(Isolate* isolate, Protectors::ProtectorId id) {
  AddProtectorBehaviorSample(isolate, static_cast<int>(id));
}

}  // namespace

// static
void Protectors::CountIsolateCreation(Isolate* isolate) {
  AddProtectorBehaviorSample(isolate, kIsolateCreationBin);
}

#define INVALIDATE_PROTECTOR_ON_NATIVE_CONTEXT_DEFINITION(name, cell)       \
  void Protectors::Invalidate##name(Isolate* isolate,                       \
                                    Handle<NativeContext> native_context) { \
    DCHECK(native_context->cell().value().IsSmi());                         \
    DCHECK(Is##name##Intact(native_context));                               \
    if (FLAG_trace_protector_invalidation) {                                \
      TraceProtectorInvalidation(#name);                                    \
    }                                                                       \
    CountProtectorInvalidation(isolate, k##name);                           \
    Handle<PropertyCell> species_cell(native_context->cell(), isolate);     \
    PropertyCell::SetValueWithInvalidation(                                 \
        isolate, #cell, species_cell,                                       \
        handle(Smi::FromInt(kProtectorInvalid), isolate));                  \
    DCHECK(!Is##name##Intact(native_context));                              \
  }
DECLARED_PROTECTORS_ON_NATIVE_CONTEXT(
    INVALIDATE_PROTECTOR_ON_NATIVE_CONTEXT_DEFINITION)
#undef INVALIDATE_PROTECTOR_ON_NATIVE_CONTEXT_DEFINITION

#define INVALIDATE_PROTECTOR_ON_ISOLATE_DEFINITION(name, unused_index, cell) \
  void Protectors::Invalidate##name(Isolate* isolate) {                      \
    DCHECK(isolate->factory()->cell()->value().IsSmi());                     \
    DCHECK(Is##name##Intact(isolate));                                       \
    if (FLAG_trace_protector_invalidation) {                                 \
      TraceProtectorInvalidation(#name);                                     \
    }                                                                        \
    CountProtectorInvalidation(isolate, k##name);                            \
    PropertyCell::SetValueWithInvalidation(                                  \
        isolate, #cell, isolate->factory()->cell(),                          \
        handle(Smi::FromInt(kProtectorInvalid), isolate));                   \
    DCHECK(!Is##name##Intact(isolate));                                      \
  }
DECLARED_PROTECTORS_ON_ISOLATE(INVALIDATE_PROTECTOR_ON_ISOLATE_DEFINITION)
#undef INVALIDATE_PROTECTOR_ON_ISOLATE_DEFINITION

}  // namespace internal
}  // namespace v8
