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
}  // namespace v8::internal::wasm
