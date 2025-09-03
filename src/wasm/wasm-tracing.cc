// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/wasm-tracing.h"

#include <iomanip>
#include <sstream>

#include "src/base/lazy-instance.h"
#include "src/base/macros.h"
#include "src/wasm/function-body-decoder.h"
#include "src/wasm/wasm-opcodes-inl.h"

namespace v8::internal::wasm {

static thread_local base::LeakyObject<wasm::WasmTracesForTesting>
    wasm_traces_object;

wasm::WasmTracesForTesting* GetWasmTracesForTesting() {
  return wasm_traces_object.get();
}

std::string BuildMemoryTraceString(wasm::MemoryTraceEntry& trace_entry,
                                   wasm::NativeModule* native_module) {
  std::ostringstream ss;

  const base::Vector<const uint8_t>& wire_bytes = native_module->wire_bytes();
  const uint8_t* pc = wire_bytes.begin() + trace_entry.frame_position;
  wasm::WasmOpcode opcode = wasm::WasmOpcode(*pc);
  if (wasm::WasmOpcodes::IsPrefixOpcode(opcode)) {
    opcode = wasm::Decoder(wire_bytes)
                 .read_prefixed_opcode<wasm::Decoder::NoValidationTag>(pc)
                 .first;
  }

  ss << std::left << std::setw(8) << ExecutionTierToString(trace_entry.tier)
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
      uint32_t val = static_cast<uint32_t>(trace_entry.i8_val);
      ss << "  i8:" << val << " / 0x" << std::hex << val;
      break;
    }
    case MachineRepresentation::kWord16:
      ss << " i16:" << trace_entry.i16_val << " / 0x" << std::hex
         << trace_entry.i16_val;
      break;
    case MachineRepresentation::kWord32:
      ss << " i32:" << trace_entry.i32_val << " / 0x" << std::hex
         << trace_entry.i32_val;
      break;
    case MachineRepresentation::kWord64:
      ss << " i64:" << trace_entry.i64_val << " / 0x" << std::hex
         << trace_entry.i64_val;
      break;
    case MachineRepresentation::kFloat32: {
      uint32_t float_bits = base::bit_cast<uint32_t>(trace_entry.f32_val);
      ss << " f32:" << trace_entry.f32_val << " / 0x" << std::hex << float_bits;
      break;
    }
    case MachineRepresentation::kFloat64: {
      uint64_t float_bits = base::bit_cast<uint64_t>(trace_entry.f64_val);
      ss << " f64:" << trace_entry.f64_val << " / 0x" << std::hex << float_bits;
      break;
    }
    case MachineRepresentation::kSimd128: {
      uint32_t* p = reinterpret_cast<uint32_t*>(trace_entry.simd_val);
      ss << "s128:" << std::hex << p[0] << p[1] << p[2] << p[3] << std::dec;
      break;
    }
    default:
      break;
  }

  return ss.str();
}

std::string BuildGlobalTraceString(wasm::GlobalTraceEntry& trace_entry,
                                   wasm::NativeModule* native_module) {
  std::ostringstream ss;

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

  ss << std::left << std::setw(8) << ExecutionTierToString(trace_entry.tier)
     << std::right << " func " << std::setw(5) << trace_entry.function_index
     << ":0x" << std::hex << std::left << std::setw(4)
     << trace_entry.frame_position << std::dec << " "
     << wasm::WasmOpcodes::OpcodeName(opcode) << " " << trace_entry.global_index
     << " val: " << type.name() << ":" << value.to_string();

  return ss.str();
}

template <typename TraceEntry, typename IsMismatchFunc,
          typename BuildStringFunc>
uint32_t CompareAndPrintTraces(std::vector<TraceEntry>& trace,
                               std::vector<TraceEntry>& ref_trace,
                               NativeModule* native_module, std::ostream& outs,
                               IsMismatchFunc is_mismatch,
                               BuildStringFunc build_string) {
  static constexpr size_t kMaxTracesToPrint = 50;
  static constexpr size_t kFirstMismatchContextSize = 10;

  // If the trace is small enough, just print everything.
  if (trace.size() <= kMaxTracesToPrint) {
    uint32_t mismatches = 0;
    for (size_t i = 0; i < trace.size(); ++i) {
      if (is_mismatch(trace[i], ref_trace[i])) {
        outs << "Mismatch @ " << i << "\n";
        outs << "  Reference: " << build_string(ref_trace[i], native_module);
        outs << "\n  Actual:    " << build_string(trace[i], native_module);
        mismatches++;
      } else {
        outs << build_string(trace[i], native_module);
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
      outs << build_string(trace[i], native_module) << "\n";
    }
    outs << "...\n";
    for (size_t i = trace.size() - half; i < trace.size(); ++i) {
      outs << build_string(trace[i], native_module) << "\n";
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
      outs << "  Reference: " << build_string(ref_trace[i], native_module)
           << "\n";
      outs << "  Actual:    " << build_string(trace[i], native_module) << "\n";
    } else {
      outs << "Match    @ " << i << ": "
           << build_string(trace[i], native_module) << "\n";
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
    outs << "  Reference: "
         << build_string(ref_trace[current_mismatch_idx], native_module)
         << "\n";
    outs << "  Actual:    "
         << build_string(trace[current_mismatch_idx], native_module) << "\n";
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
                               outs, is_mismatch, BuildMemoryTraceString);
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
                               outs, is_mismatch, BuildGlobalTraceString);
}

}  // namespace v8::internal::wasm
