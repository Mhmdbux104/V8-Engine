// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "test/fuzzer/wasm-fuzzer-common.h"

#include "include/v8.h"
#include "src/isolate.h"
#include "src/objects-inl.h"
#include "src/wasm/wasm-engine.h"
#include "src/wasm/wasm-module-builder.h"
#include "src/wasm/wasm-module.h"
#include "src/wasm/wasm-objects-inl.h"
#include "src/zone/accounting-allocator.h"
#include "src/zone/zone.h"
#include "test/common/wasm/flag-utils.h"
#include "test/common/wasm/wasm-module-runner.h"
#include "test/fuzzer/fuzzer-support.h"

namespace v8 {
namespace internal {
namespace wasm {
namespace fuzzer {

namespace {

static constexpr const char* kNameString = "name";
static constexpr size_t kNameStringLength = 4;

struct PrintSig {
  const size_t num;
  const std::function<ValueType(size_t)> getter;
};
PrintSig PrintParameters(const FunctionSig* sig) {
  return {sig->parameter_count(), [=](size_t i) { return sig->GetParam(i); }};
}
PrintSig PrintReturns(const FunctionSig* sig) {
  return {sig->return_count(), [=](size_t i) { return sig->GetReturn(i); }};
}
const char* ValueTypeToConstantName(ValueType type) {
  switch (type) {
    case kWasmI32:
      return "kWasmI32";
    case kWasmI64:
      return "kWasmI64";
    case kWasmF32:
      return "kWasmF32";
    case kWasmF64:
      return "kWasmF64";
    default:
      UNREACHABLE();
  }
}
std::ostream& operator<<(std::ostream& os, const PrintSig& print) {
  os << "[";
  for (size_t i = 0; i < print.num; ++i) {
    os << (i == 0 ? "" : ", ") << ValueTypeToConstantName(print.getter(i));
  }
  return os << "]";
}

struct PrintName {
  WasmName name;
  PrintName(ModuleWireBytes wire_bytes, WireBytesRef ref)
      : name(wire_bytes.GetNameOrNull(ref)) {}
};
std::ostream& operator<<(std::ostream& os, const PrintName& name) {
  return os.write(name.name.start(), name.name.size());
}

void GenerateTestCase(Isolate* isolate, ModuleWireBytes wire_bytes,
                      bool compiles) {
  constexpr bool kVerifyFunctions = false;
  ModuleResult module_res =
      SyncDecodeWasmModule(isolate, wire_bytes.start(), wire_bytes.end(),
                           kVerifyFunctions, ModuleOrigin::kWasmOrigin);
  CHECK(module_res.ok());
  WasmModule* module = module_res.val.get();
  CHECK_NOT_NULL(module);

  OFStream os(stdout);

  os << "// Copyright 2018 the V8 project authors. All rights reserved.\n"
        "// Use of this source code is governed by a BSD-style license that "
        "can be\n"
        "// found in the LICENSE file.\n"
        "\n"
        "load('test/mjsunit/wasm/wasm-constants.js');\n"
        "load('test/mjsunit/wasm/wasm-module-builder.js');\n"
        "\n"
        "(function() {\n"
        "  var builder = new WasmModuleBuilder();\n";

  if (module->has_memory) {
    os << "  builder.addMemory(" << module->initial_pages;
    if (module->has_maximum_pages) {
      os << ", " << module->maximum_pages << ");\n";
    } else {
      os << ");\n";
    }
  }

  for (WasmGlobal& glob : module->globals) {
    os << "  builder.addGlobal(" << ValueTypeToConstantName(glob.type) << ", "
       << glob.mutability << ");\n";
  }

  Zone tmp_zone(isolate->allocator(), ZONE_NAME);

  for (const WasmFunction& func : module->functions) {
    Vector<const uint8_t> func_code = wire_bytes.GetFunctionBytes(&func);
    os << "  // Generate function " << func.func_index << " (out of "
       << module->functions.size() << ").\n";
    // Generate signature.
    os << "  sig" << func.func_index << " = makeSig("
       << PrintParameters(func.sig) << ", " << PrintReturns(func.sig) << ");\n";

    // Add function.
    os << "  builder.addFunction(undefined, sig" << func.func_index << ")\n";

    // Add locals.
    BodyLocalDecls decls(&tmp_zone);
    DecodeLocalDecls(&decls, func_code.start(), func_code.end());
    if (!decls.type_list.empty()) {
      os << "    ";
      for (size_t pos = 0, count = 1, locals = decls.type_list.size();
           pos < locals; pos += count, count = 1) {
        ValueType type = decls.type_list[pos];
        while (pos + count < locals && decls.type_list[pos + count] == type)
          ++count;
        os << ".addLocals({" << WasmOpcodes::TypeName(type)
           << "_count: " << count << "})";
      }
      os << "\n";
    }

    // Add body.
    os << "    .addBodyWithEnd([\n";

    FunctionBody func_body(func.sig, func.code.offset(), func_code.start(),
                           func_code.end());
    PrintRawWasmCode(isolate->allocator(), func_body, module, kOmitLocals);
    os << "            ]);\n";
  }

  for (WasmExport& exp : module->export_table) {
    if (exp.kind != kExternalFunction) continue;
    os << "  builder.addExport('" << PrintName(wire_bytes, exp.name) << "', "
       << exp.index << ");\n";
  }

  if (compiles) {
    os << "  var module = builder.instantiate();\n"
          "  module.exports.main(1, 2, 3);\n";
  } else {
    os << "  assertThrows(function() { builder.instantiate(); }, "
          "WebAssembly.CompileError);\n";
  }
  os << "})();\n";
}

WasmValue GetWasmValue(ValueType type, size_t value) {
  switch (type) {
    case MachineRepresentation::kWord32:
      return WasmValue(static_cast<int32_t>(value));
    case MachineRepresentation::kWord64:
      return WasmValue(static_cast<int64_t>(value));
    case MachineRepresentation::kFloat32:
      return WasmValue(static_cast<float>(value));
    case MachineRepresentation::kFloat64:
      return WasmValue(static_cast<double>(value));
    default:
      UNREACHABLE();
  }
}

}  // namespace

int FuzzWasmSection(SectionCode section, const uint8_t* data, size_t size) {
  v8_fuzzer::FuzzerSupport* support = v8_fuzzer::FuzzerSupport::Get();
  v8::Isolate* isolate = support->GetIsolate();
  i::Isolate* i_isolate = reinterpret_cast<Isolate*>(isolate);

  // Clear any pending exceptions from a prior run.
  i_isolate->clear_pending_exception();

  v8::Isolate::Scope isolate_scope(isolate);
  v8::HandleScope handle_scope(isolate);
  v8::Context::Scope context_scope(support->GetContext());
  v8::TryCatch try_catch(isolate);

  AccountingAllocator allocator;
  Zone zone(&allocator, ZONE_NAME);

  ZoneBuffer buffer(&zone);
  buffer.write_u32(kWasmMagic);
  buffer.write_u32(kWasmVersion);
  if (section == kNameSectionCode) {
    buffer.write_u8(kUnknownSectionCode);
    buffer.write_size(size + kNameStringLength + 1);
    buffer.write_u8(kNameStringLength);
    buffer.write(reinterpret_cast<const uint8_t*>(kNameString),
                 kNameStringLength);
    buffer.write(data, size);
  } else {
    buffer.write_u8(section);
    buffer.write_size(size);
    buffer.write(data, size);
  }

  ErrorThrower thrower(i_isolate, "decoder");

  std::unique_ptr<const WasmModule> module(testing::DecodeWasmModuleForTesting(
      i_isolate, &thrower, buffer.begin(), buffer.end(), kWasmOrigin));

  return 0;
}

void InterpretAndExecuteWireBytes(i::Isolate* isolate,
                                  ModuleWireBytes wire_bytes,
                                  bool require_valid) {
  testing::SetupIsolateForWasmModule(isolate);

  ErrorThrower thrower(isolate, "InterpretAndExecuteWireBytes");

  // Compile with Turbofan here. Liftoff will be tested later.
  MaybeHandle<WasmModuleObject> compiled_module;
  {
    FlagScope<bool> no_liftoff(&FLAG_liftoff, false);
    compiled_module =
        isolate->wasm_engine()->SyncCompile(isolate, &thrower, wire_bytes);
  }
  bool compiles = !compiled_module.is_null();
  CHECK_EQ(compiles, !thrower.error());

  if (FLAG_wasm_fuzzer_gen_test) {
    GenerateTestCase(isolate, wire_bytes, compiles);
  }

  bool validates = isolate->wasm_engine()->SyncValidate(isolate, wire_bytes);

  CHECK_EQ(compiles, validates);
  CHECK_IMPLIES(require_valid, validates);

  if (!compiles) return;

  InterpretAndExecuteModule(isolate, compiled_module.ToHandleChecked(),
                            wire_bytes);
}

void InterpretAndExecuteModule(i::Isolate* isolate,
                               Handle<WasmModuleObject> module_object,
                               ModuleWireBytes wire_bytes) {
  ErrorThrower thrower(isolate, "InterpretAndExecuteModule");

  int32_t result_interpreter;
  bool possible_nondeterminism = false;
  MaybeHandle<WasmInstanceObject> interpreter_instance =
      isolate->wasm_engine()->SyncInstantiate(isolate, &thrower, module_object,
                                              MaybeHandle<JSReceiver>(),
                                              MaybeHandle<JSArrayBuffer>());

  // Ignore instantiation failure.
  if (thrower.error()) {
    thrower.Reset();
    isolate->clear_pending_exception();
    return;
  }

  // Potentially extend the given arguments to match the expected number of
  // arguments for function 0.
  wasm::WasmModule* module = interpreter_instance.ToHandleChecked()->module();
  DCHECK(!module->functions.empty());
  FunctionSig* sig = module->functions[0].sig;
  size_t num_args = module->functions[0].sig->parameter_count();
  std::unique_ptr<WasmValue[]> interpreter_args(new WasmValue[num_args]);
  std::unique_ptr<Handle<Object>[]> compiler_args(new Handle<Object>[num_args]);
  for (size_t i = 0; i < num_args; ++i) {
    interpreter_args[i] = GetWasmValue(sig->GetParam(i), i);
    compiler_args[i] = handle(Smi::FromInt(static_cast<int>(i)), isolate);
  }

  result_interpreter = testing::InterpretWasmModule(
      isolate, interpreter_instance.ToHandleChecked(), &thrower, 0,
      interpreter_args.get(), &possible_nondeterminism);

  // Do not execute the generated code if the interpreter did not finished after
  // a bounded number of steps.
  if (thrower.error()) {
    thrower.Reset();
    isolate->clear_pending_exception();
    return;
  }

  const bool expect_exception =
      result_interpreter == static_cast<int32_t>(0xDEADBEEF);

  // Only check the return value if the return type is i32.
  const bool check_return =
      sig->return_count() > 0 && sig->GetReturn() == kWasmI32;

  int32_t result_turbofan;
  {
    ErrorThrower compiler_thrower(isolate, "Turbofan");
    MaybeHandle<WasmInstanceObject> compiled_instance =
        isolate->wasm_engine()->SyncInstantiate(
            isolate, &compiler_thrower, module_object,
            MaybeHandle<JSReceiver>(), MaybeHandle<JSArrayBuffer>());

    DCHECK(!compiler_thrower.error());
    result_turbofan = testing::CallWasmFunctionForTesting(
        isolate, compiled_instance.ToHandleChecked(), &compiler_thrower, "main",
        static_cast<int>(num_args), compiler_args.get());
  }

  // The WebAssembly spec allows the sign bit of NaN to be non-deterministic.
  // This sign bit may cause result_interpreter to be different than
  // result_turbofan. Therefore we do not check the equality of the results
  // if the execution may have produced a NaN at some point.
  if (!possible_nondeterminism) {
    CHECK_EQ(expect_exception, isolate->has_pending_exception());

    if (!expect_exception) CHECK_EQ(result_interpreter, result_turbofan);
  }

  // Clear any pending exceptions for the next run.
  isolate->clear_pending_exception();

  int32_t result_liftoff;
  {
    FlagScope<bool> liftoff(&FLAG_liftoff, true);
    ErrorThrower compiler_thrower(isolate, "Liftoff");
    // Re-compile with Liftoff.
    MaybeHandle<WasmInstanceObject> compiled_instance =
        testing::CompileAndInstantiateForTesting(isolate, &compiler_thrower,
                                                 wire_bytes);
    DCHECK(!compiler_thrower.error());
    result_liftoff = testing::CallWasmFunctionForTesting(
        isolate, compiled_instance.ToHandleChecked(), &compiler_thrower, "main",
        static_cast<int>(num_args), compiler_args.get());
  }
  if (!possible_nondeterminism) {
    CHECK_EQ(expect_exception, isolate->has_pending_exception());

    if (!expect_exception && check_return)
      CHECK_EQ(result_interpreter, result_liftoff);
  }

  // Cleanup any pending exception.
  isolate->clear_pending_exception();
  thrower.Reset();
}

void WasmExecutionFuzzer::FuzzWasmModule(const uint8_t* data, size_t size,
                                         bool require_valid) {
  v8_fuzzer::FuzzerSupport* support = v8_fuzzer::FuzzerSupport::Get();
  v8::Isolate* isolate = support->GetIsolate();
  i::Isolate* i_isolate = reinterpret_cast<Isolate*>(isolate);

  // Clear any pending exceptions from a prior run.
  i_isolate->clear_pending_exception();

  v8::Isolate::Scope isolate_scope(isolate);
  v8::HandleScope handle_scope(isolate);
  v8::Context::Scope context_scope(support->GetContext());
  v8::TryCatch try_catch(isolate);
  HandleScope scope(i_isolate);

  AccountingAllocator allocator;
  Zone zone(&allocator, ZONE_NAME);

  ZoneBuffer buffer(&zone);
  if (!GenerateModule(i_isolate, &zone, data, size, buffer)) {
    return;
  }

  ModuleWireBytes wire_bytes(buffer.begin(), buffer.end());
  InterpretAndExecuteWireBytes(i_isolate, wire_bytes, require_valid);
}

}  // namespace fuzzer
}  // namespace wasm
}  // namespace internal
}  // namespace v8
