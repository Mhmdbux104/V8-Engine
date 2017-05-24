// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/runtime/runtime-utils.h"

#include "src/arguments.h"
#include "src/frames-inl.h"
#include "src/identity-map.h"
#include "src/isolate-inl.h"
#include "src/wasm/interpreter/liftoff.h"
#include "src/wasm/wasm-objects.h"

#include <unordered_map>

namespace v8 {
namespace internal {

using namespace wasm;

namespace {
class ControlTransferTableBuilder {
 public:
  struct ControlTransferEntry {
    uint32_t pc_delta;
    uint32_t pop_count;
    uint32_t target_arity;
  };

  void Add(uint32_t pc_offset, ControlTransferEntry entry) {
    DCHECK_EQ(0, entries_.count(pc_offset));
    entries_.insert(std::make_pair(pc_offset, entry));
  }

  Handle<FixedArray> MakeFixedArray(Factory* factory) {
    using Entries = Liftoff::ControlTransferTableEntries;
    static_assert(Liftoff::kNumControlTransferTableEntries == 4, "mismatch");
    uint32_t num_elems = base::bits::RoundUpToPowerOfTwo32(
        static_cast<uint32_t>(entries_.size()) * 4 / 3);
    uint32_t array_size = num_elems * 4;
    Handle<FixedArray> arr = factory->NewFixedArray(array_size, TENURED);
    for (uint32_t i = 0; i < array_size; ++i) arr->set(i, Smi::kZero);
    for (auto& e : entries_) {
      // Keep this in sync with the lookup logic in
      // LiftoffAssembler::GetControlTransferInfo.
      uint32_t hash = e.first;
      uint32_t idx = (hash & (array_size - 1)) & ~3;
      while (Smi::cast(arr->get(idx + Entries::kPc))->value()) {
        idx = ((idx + 4) & (array_size - 1)) & ~3;
      }
      arr->set(idx + Entries::kPc, Smi::FromInt(e.first));
      arr->set(idx + Entries::kPcDelta, Smi::FromInt(e.second.pc_delta));
      arr->set(idx + Entries::kPopCount, Smi::FromInt(e.second.pop_count));
      arr->set(idx + Entries::kTargetArity,
               Smi::FromInt(e.second.target_arity));
    }
    return arr;
  }

 private:
  std::map<uint32_t, ControlTransferEntry> entries_;
};
}  // namespace

RUNTIME_FUNCTION(Runtime_GetLiftoffSideTable) {
  DCHECK_EQ(2, args.length());
  HandleScope scope(isolate);
  CONVERT_ARG_HANDLE_CHECKED(JSObject, instance_obj, 0);
  CONVERT_NUMBER_CHECKED(int32_t, func_index, Int32, args[1]);
  CHECK(WasmInstanceObject::IsWasmInstanceObject(*instance_obj));
  Handle<WasmInstanceObject> instance =
      Handle<WasmInstanceObject>::cast(instance_obj);

  // Set the current isolate's context.
  DCHECK_NULL(isolate->context());
  isolate->set_context(instance->compiled_module()->ptr_to_native_context());

  // Generate the control transfer table.
  // We currently just add all values needed for executing our tests.
  // Make sure that pc offsets do not collide ;)
  ControlTransferTableBuilder builder;
  // For test-run-liftoff/CountDownLoop:
  builder.Add(43, {-19, 0, 0});
  Handle<FixedArray> control_transfer_table =
      builder.MakeFixedArray(isolate->factory());

  // TODO(clemensh): Replace by proper (calculated) stack size.
  constexpr int kArtificialStackSize = 64;

  // Generate the side table.
  Handle<FixedArray> side_table =
      isolate->factory()->NewFixedArray(Liftoff::kNumSideTableEntries, TENURED);
  side_table->set(Liftoff::kModuleBytes,
                  instance->compiled_module()->module_bytes());
  side_table->set(Liftoff::kControlTransferTable, *control_transfer_table);
  side_table->set(
      Liftoff::kFunctionOffset,
      Smi::FromInt(instance->compiled_module()->GetFunctionOffset(func_index)));
  side_table->set(Liftoff::kStackSize, Smi::FromInt(kArtificialStackSize));
  side_table->set(Liftoff::kInstance, *instance);
  side_table->set(Liftoff::kContext,
                  instance->compiled_module()->ptr_to_native_context());

  return *side_table;
}

namespace {
void TraceLiftoffExecution(bool is_exit, Isolate* isolate, Arguments& args) {
  HandleScope scope(isolate);
  DCHECK_EQ(4, args.length());
  CONVERT_SMI_ARG_CHECKED(pc_offset, 0);
  CONVERT_ARG_HANDLE_CHECKED(FixedArray, side_table, 1);
  CONVERT_SMI_ARG_CHECKED(handler_index, 2);
  CONVERT_SMI_ARG_CHECKED(variant, 3);

  CHECK_EQ(Liftoff::kNumSideTableEntries, side_table->length());
  CHECK(side_table->get(Liftoff::kModuleBytes)->IsSeqOneByteString());
  Handle<SeqOneByteString> module_bytes(
      SeqOneByteString::cast(side_table->get(Liftoff::kModuleBytes)), isolate);
  CHECK_LE(pc_offset, module_bytes->length());
  uint8_t opcode = module_bytes->GetChars()[pc_offset];

  char variant_c = variant == Liftoff::kFpAccumulator
                       ? 'f'
                       : variant == Liftoff::kGpAccumulator ? 'i' : '-';

  char handler_name[16];
  WasmOpcode handler_opcode = static_cast<WasmOpcode>(handler_index & 0xff);
  Liftoff::HandlerVariant handler_variant =
      static_cast<Liftoff::HandlerVariant>(handler_index >> 8);
  CHECK(Liftoff::GetOpcodeHandlerName(handler_opcode, handler_variant,
                                      ArrayVector(handler_name)));
  for (size_t i = strlen(handler_name); i < arraysize(handler_name); ++i) {
    handler_name[i] = ' ';
  }

  printf("%s %.16s [%c] @%-4d (0x%02x == %s)\n", is_exit ? "<--" : "-->",
         handler_name, variant_c, pc_offset, opcode,
         WasmOpcodes::OpcodeName(static_cast<WasmOpcode>(opcode)));
}

void TraceLiftoffStackOperation(bool is_push, Isolate* isolate,
                                Arguments& args) {
  HandleScope scope(isolate);
  DCHECK_EQ(2, args.length());
  // The 1st argument is the sp. To the GC, it looks like a Smi (untagged), but
  // it's a raw pointer to the stack.
  uint8_t* sp = reinterpret_cast<uint8_t*>(args[0]);
  // The stack pointer is always 8-byte aligned.
  CHECK_EQ(0, reinterpret_cast<intptr_t>(sp) & 7);
  CONVERT_SMI_ARG_CHECKED(type, 1);

  const char* op = is_push ? "push" : "pop";
  switch (static_cast<ValueType>(type)) {
    case kWasmI32: {
      int32_t val = *reinterpret_cast<uint32_t*>(sp);
      printf("  %s i32:%d/0x%x\n", op, val, val);
    } break;
    case kWasmI64: {
      int64_t val = *reinterpret_cast<uint64_t*>(sp);
      printf("  %s i64:%" PRIi64 "/0x%" PRIx64 "\n", op, val, val);
    } break;
    default:
      printf("  %s ??\n", op);
  }
}
}

RUNTIME_FUNCTION(Runtime_LiftoffTraceOpcodeEntry) {
  TraceLiftoffExecution(false, isolate, args);
  return isolate->heap()->undefined_value();
}

RUNTIME_FUNCTION(Runtime_LiftoffTraceOpcodeExit) {
  TraceLiftoffExecution(true, isolate, args);
  return isolate->heap()->undefined_value();
}

RUNTIME_FUNCTION(Runtime_LiftoffTracePush) {
  TraceLiftoffStackOperation(true, isolate, args);
  return isolate->heap()->undefined_value();
}

RUNTIME_FUNCTION(Runtime_LiftoffTracePop) {
  TraceLiftoffStackOperation(false, isolate, args);
  return isolate->heap()->undefined_value();
}

}  // namespace internal
}  // namespace v8
