// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/wasm-tracing.h"

#include <iomanip>
#include <sstream>
#include <type_traits>

#include "src/base/lazy-instance.h"
#include "src/base/macros.h"
#include "src/base/memory.h"
#include "src/wasm/function-body-decoder.h"
#include "src/wasm/wasm-opcodes-inl.h"

namespace v8::internal::wasm {

static thread_local base::LeakyObject<wasm::WasmTracesForTesting>
    wasm_traces_object;

wasm::WasmTracesForTesting& GetWasmTracesForTesting() {
  return *wasm_traces_object.get();
}

template <typename T, typename BitRepT = T>
static void PrintMemoryTraceValue(uint8_t* ptr, const char* type_str,
                                  std::ostream& outs) {
  static_assert(sizeof(T) == sizeof(BitRepT));
  static_assert(sizeof(T) <= sizeof(MemoryTraceEntry::value_bytes));

  const BitRepT hex_value =
      base::ReadLittleEndianValue<BitRepT>(reinterpret_cast<Address>(ptr));

  T value = base::bit_cast<T>(hex_value);

  outs << std::setw(4) << type_str << ":";

  if constexpr (std::is_same_v<T, uint8_t>) {
    outs << static_cast<uint32_t>(value) << " / 0x" << std::hex
         << static_cast<uint32_t>(hex_value);
  } else {
    outs << value << " / 0x" << std::hex << hex_value;
  }
}

void PrintMemoryTraceString(wasm::MemoryTraceEntry& trace_entry,
                            wasm::NativeModule* native_module,
                            std::ostream& outs) {
  base::Vector<const uint8_t> wire_bytes = native_module->wire_bytes();
  const uint8_t* pc = wire_bytes.begin() + trace_entry.frame_position;
  wasm::WasmOpcode opcode = wasm::WasmOpcode(*pc);
  if (wasm::WasmOpcodes::IsPrefixOpcode(opcode)) {
    opcode = wasm::Decoder(wire_bytes)
                 .read_prefixed_opcode<wasm::Decoder::NoValidationTag>(pc)
                 .first;
  }

  outs << std::left << std::setw(8) << ExecutionTierToString(trace_entry.tier)
       << std::right << " func " << std::setw(5) << trace_entry.function_index
       << ":0x" << std::hex << std::left << std::setw(4)
       << trace_entry.frame_position << std::dec << " mem "
       << trace_entry.mem_index << " " << std::setw(12)
       << wasm::WasmOpcodes::OpcodeName(opcode) << " "
       << (trace_entry.is_store ? "to  " : "from") << " " << std::hex
       << std::right << std::setw(16) << std::setfill('0') << trace_entry.offset
       << std::dec << std::setfill(' ') << " val: ";

  switch (trace_entry.representation) {
    case MachineRepresentation::kWord8: {
      PrintMemoryTraceValue<uint8_t>(trace_entry.value_bytes, "i8", outs);
      break;
    }
    case MachineRepresentation::kWord16:
      PrintMemoryTraceValue<uint16_t>(trace_entry.value_bytes, "i16", outs);
      break;
    case MachineRepresentation::kWord32:
      PrintMemoryTraceValue<uint32_t>(trace_entry.value_bytes, "i32", outs);
      break;
    case MachineRepresentation::kWord64:
      PrintMemoryTraceValue<uint64_t>(trace_entry.value_bytes, "i64", outs);
      break;
    case MachineRepresentation::kFloat32: {
      PrintMemoryTraceValue<float, uint32_t>(trace_entry.value_bytes, "f32",
                                             outs);
      break;
    }
    case MachineRepresentation::kFloat64: {
      PrintMemoryTraceValue<double, uint64_t>(trace_entry.value_bytes, "f64",
                                              outs);
      break;
    }
    case MachineRepresentation::kSimd128: {
      Address addr = reinterpret_cast<Address>(trace_entry.value_bytes);
      const auto a = base::ReadLittleEndianValue<uint32_t>(addr);
      const auto b = base::ReadLittleEndianValue<uint32_t>(addr + 4);
      const auto c = base::ReadLittleEndianValue<uint32_t>(addr + 8);
      const auto d = base::ReadLittleEndianValue<uint32_t>(addr + 12);
      outs << "s128:" << a << " " << b << " " << c << " " << d << " / "
           << std::hex << std::setw(8) << std::setfill('0') << a << " "
           << std::setw(8) << std::setfill('0') << b << " " << std::setw(8)
           << std::setfill('0') << c << " " << std::setw(8) << std::setfill('0')
           << d;
      break;
    }
    default:
      break;
  }
}

void PrintGlobalTraceString(wasm::GlobalTraceEntry& trace_entry,
                            wasm::NativeModule* native_module,
                            std::ostream& outs) {
  const base::Vector<const uint8_t>& wire_bytes = native_module->wire_bytes();
  const uint8_t* pc = wire_bytes.begin() + trace_entry.frame_position;
  wasm::WasmOpcode opcode = wasm::WasmOpcode(*pc);
  if (wasm::WasmOpcodes::IsPrefixOpcode(opcode)) {
    opcode = wasm::Decoder(wire_bytes)
                 .read_prefixed_opcode<wasm::Decoder::NoValidationTag>(pc)
                 .first;
  }

  const wasm::WasmModule* module = native_module->module();
  wasm::CanonicalValueType type =
      module->canonical_type(module->globals[trace_entry.global_index].type);
  wasm::WasmValue value = wasm::WasmValue(trace_entry.value_bytes, type);

  outs << std::left << std::setw(8) << ExecutionTierToString(trace_entry.tier)
       << std::right << " func " << std::setw(5) << trace_entry.function_index
       << ":0x" << std::hex << std::left << std::setw(4)
       << trace_entry.frame_position << std::dec << " "
       << wasm::WasmOpcodes::OpcodeName(opcode) << " "
       << trace_entry.global_index << " val: " << type.name() << ":"
       << value.to_string();
}

void PrintTableTraceString(wasm::TableTraceEntry& trace_entry,
                           wasm::NativeModule* native_module,
                           std::ostream& outs) {
  const wasm::WasmModule* module = native_module->module();
  wasm::ValueType type = module->tables[trace_entry.table_index].type;
  wasm::WasmValue value =
      wasm::WasmValue(trace_entry.value_bytes, module->canonical_type(type));

  outs << std::left << std::setw(8) << ExecutionTierToString(trace_entry.tier)
       << std::right << " func " << std::setw(5) << trace_entry.function_index
       << ":0x" << std::hex << std::left << std::setw(4)
       << trace_entry.frame_position << std::dec << " table "
       << trace_entry.table_index << " "
       << (trace_entry.is_store ? "to  " : "from") << " " << std::right
       << std::setw(4) << trace_entry.entry_index << " val: " << type.name()
       << ":" << value.to_string();
}

template <typename TraceEntry, typename IsMismatchFunc, typename PrintEntryFunc>
uint32_t CompareAndPrintTraces(std::vector<TraceEntry>& trace,
                               std::vector<TraceEntry>& ref_trace,
                               NativeModule* native_module, std::ostream& outs,
                               IsMismatchFunc is_mismatch,
                               PrintEntryFunc print_entry) {
  static constexpr size_t kMaxTracesToPrint = 50;
  static constexpr size_t kFirstMismatchContextSize = 10;

  // If the trace is small enough, just print everything.
  if (trace.size() <= kMaxTracesToPrint) {
    uint32_t mismatches = 0;
    for (size_t i = 0; i < trace.size(); ++i) {
      if (is_mismatch(trace[i], ref_trace[i])) {
        outs << "Mismatch @ " << i << "\n";
        outs << "  Reference: ";
        print_entry(ref_trace[i], native_module, outs);
        outs << "\n  Actual:    ";
        print_entry(trace[i], native_module, outs);
        mismatches++;
      } else {
        print_entry(trace[i], native_module, outs);
      }
      outs << "\n";
    }
    return mismatches;
  }

  // Get the indices of each mismatch.
  std::vector<size_t> mismatch_indices;
  for (size_t i = 0; i < trace.size(); ++i) {
    if (is_mismatch(trace[i], ref_trace[i])) {
      mismatch_indices.push_back(i);
    }
  }

  // If there are no mismatches, print the start and end of the trace.
  if (mismatch_indices.empty()) {
    outs << "Traces are identical (" << trace.size() << " entries).\n";
    size_t half = kMaxTracesToPrint / 2;
    for (size_t i = 0; i < half; ++i) {
      print_entry(trace[i], native_module, outs);
      outs << "\n";
    }
    outs << "...\n";
    for (size_t i = trace.size() - half; i < trace.size(); ++i) {
      print_entry(trace[i], native_module, outs);
      outs << "\n";
    }
    return 0;
  }

  // If there are mismatches, print the first mismatch with context and then the
  // rest of the mismatches.
  outs << "Found " << mismatch_indices.size() << " mismatches in "
       << trace.size() << " entries.\n";

  size_t first_mismatch_idx = mismatch_indices[0];
  outs << "\nContext around the first mismatch at index " << first_mismatch_idx
       << ":\n";
  size_t start_context = (first_mismatch_idx > kFirstMismatchContextSize)
                             ? (first_mismatch_idx - kFirstMismatchContextSize)
                             : 0;
  size_t end_context = std::min(
      trace.size(), first_mismatch_idx + kFirstMismatchContextSize + 1);

  for (size_t i = start_context; i < end_context; ++i) {
    if (is_mismatch(trace[i], ref_trace[i])) {
      outs << "Mismatch @ " << i << "\n";
      outs << "  Reference: ";
      print_entry(ref_trace[i], native_module, outs);
      outs << "\n  Actual:    ";
      print_entry(trace[i], native_module, outs);
      outs << "\n";
    } else {
      outs << "Match    @ " << i << ": ";
      print_entry(trace[i], native_module, outs);
      outs << "\n";
    }
  }

  // Print the rest of mismatches.
  size_t last_printed_idx_in_context = end_context - 1;

  for (size_t i = 1; i < mismatch_indices.size(); ++i) {
    size_t current_mismatch_idx = mismatch_indices[i];

    // Skip if this mismatch was already shown in the initial context.
    if (current_mismatch_idx <= last_printed_idx_in_context) {
      continue;
    }

    // If there's a gap between this mismatch and the previous one, print "...".
    if (current_mismatch_idx > mismatch_indices[i - 1] + 1) {
      outs << "...\n";
    }

    outs << "Mismatch @ " << current_mismatch_idx << "\n";
    outs << "  Reference: ";
    print_entry(ref_trace[current_mismatch_idx], native_module, outs);
    outs << "\n  Actual:    ";
    print_entry(trace[current_mismatch_idx], native_module, outs);
    outs << "\n";
  }

  return static_cast<uint32_t>(mismatch_indices.size());
}

uint32_t CompareAndPrintMemoryTraces(wasm::MemoryTrace& memory_trace,
                                     wasm::MemoryTrace& ref_memory_trace,
                                     NativeModule* native_module,
                                     std::ostream& outs) {
  CHECK_EQ(memory_trace.size(), ref_memory_trace.size());

  auto is_mismatch = [](const wasm::MemoryTraceEntry& a,
                        const wasm::MemoryTraceEntry& b) {
    return (a.function_index != b.function_index) ||
           (a.mem_index != b.mem_index) || (a.is_store != b.is_store) ||
           (a.representation != b.representation) || (a.offset != b.offset) ||
           (memcmp(a.value_bytes, b.value_bytes, sizeof(a.value_bytes)) != 0);
  };

  return CompareAndPrintTraces(memory_trace, ref_memory_trace, native_module,
                               outs, is_mismatch, PrintMemoryTraceString);
}

uint32_t CompareAndPrintGlobalTraces(wasm::GlobalTrace& global_trace,
                                     wasm::GlobalTrace& ref_global_trace,
                                     NativeModule* native_module,
                                     std::ostream& outs) {
  CHECK_EQ(global_trace.size(), ref_global_trace.size());

  auto is_mismatch = [](const wasm::GlobalTraceEntry& a,
                        const wasm::GlobalTraceEntry& b) {
    return (a.function_index != b.function_index) ||
           (a.global_index != b.global_index) || (a.is_store != b.is_store) ||
           (a.kind != b.kind) ||
           (memcmp(a.value_bytes, b.value_bytes, sizeof(a.value_bytes)) != 0);
  };

  return CompareAndPrintTraces(global_trace, ref_global_trace, native_module,
                               outs, is_mismatch, PrintGlobalTraceString);
}

V8_EXPORT_PRIVATE uint32_t CompareAndPrintTableTraces(
    wasm::TableTrace& table_trace, wasm::TableTrace& ref_table_trace,
    NativeModule* native_module, std::ostream& outs) {
  CHECK_EQ(table_trace.size(), ref_table_trace.size());

  auto is_mismatch = [](const wasm::TableTraceEntry& a,
                        const wasm::TableTraceEntry& b) {
    return (a.function_index != b.function_index) ||
           (a.table_index != b.table_index) ||
           (a.entry_index != b.entry_index) || (a.is_store != b.is_store) ||
           (memcmp(a.value_bytes, b.value_bytes, sizeof(a.value_bytes)) != 0);
  };

  return CompareAndPrintTraces(table_trace, ref_table_trace, native_module,
                               outs, is_mismatch, PrintTableTraceString);
}  // namespace v8::internal::wasm
