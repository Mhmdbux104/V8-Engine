// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <stddef.h>
#include <stdint.h>

#include "include/v8.h"
#include "src/isolate.h"
#include "src/objects-inl.h"
#include "src/objects.h"
#include "src/utils.h"
#include "src/wasm/wasm-interpreter.h"
#include "src/wasm/wasm-module-builder.h"
#include "src/wasm/wasm-module.h"
#include "test/common/wasm/test-signatures.h"
#include "test/common/wasm/wasm-macro-gen.h"
#include "test/common/wasm/wasm-module-runner.h"
#include "test/fuzzer/fuzzer-support.h"
#include "test/fuzzer/wasm-fuzzer-common.h"

#define MAX_NUM_FUNCTIONS 3
#define MAX_NUM_PARAMS 3

using namespace v8::internal;
using namespace v8::internal::wasm;
using namespace v8::internal::wasm::fuzzer;

class WasmFunCallFuzzer : public WasmExecutionFuzzer {
  template <typename V>
  static inline V read_value(const uint8_t** data, size_t* size, bool* ok) {
    // The status flag {ok} checks that the decoding up until now was okay, and
    // that a value of type V can be read without problems.
    *ok &= (*size > sizeof(V));
    if (!(*ok)) return 0;
    V result = v8::internal::ReadLittleEndianValue<V>(*data);
    *data += sizeof(V);
    *size -= sizeof(V);
    return result;
  }

  virtual bool GenerateModule(
      Isolate* isolate, Zone* zone, const uint8_t* data, size_t size,
      ZoneBuffer& buffer, int32_t& main_index, int32_t& num_args,
      std::unique_ptr<WasmVal[]>& interpreter_args,
      std::unique_ptr<Handle<Object>[]>& compiler_args) override {
    // We don't pass in any parameter. We create two wasm functions which call
    // each other.
    interpreter_args.reset(nullptr);
    compiler_args.reset(nullptr);
    num_args = 0;

    bool ok = true;
    ValueType types[] = {kWasmF32, kWasmF64, kWasmI32, kWasmI64};
    uint8_t return_position = read_value<uint8_t>(&data, &size, &ok) % size;
    if (!ok) {
      return false;
    }
    size_t num_params = size;
    ValueType return_type = types[data[return_position] % 4];
    WasmModuleBuilder builder(zone);
    // Build a function f with an interface defined by the fuzzer data which
    // returns the parameter at index {return_position}.
    v8::internal::wasm::WasmFunctionBuilder* f;
    {
      FunctionSig::Builder sig_builder(zone, 1, num_params);
      sig_builder.AddReturn(return_type);
      for (size_t i = 0; i < num_params; ++i) {
        sig_builder.AddParam(types[data[i] % 4]);
      }

      f = builder.AddFunction(sig_builder.Build());
      f->Emit(kExprGetLocal);
      f->EmitU32V(return_position);
      f->Emit(kExprEnd);
    }
    // Build a function main which calls the previously defined function f and
    // checks if the return value of f is the same as the parameter with index
    // {return_position}.
    v8::internal::wasm::WasmFunctionBuilder* main;
    {
      FunctionSig::Builder sig_builder(zone, 1, 0);
      sig_builder.AddReturn(kWasmI32);
      main = builder.AddFunction(sig_builder.Build());
      int32_t next_i32 = 0;
      int32_t result_i32 = 0;
      int64_t next_i64 = 1024;
      int64_t result_i64 = 0;
      float next_f32 = 2048.0f;
      float result_f32 = 0.0f;
      double next_f64 = 4096.0;
      double result_f64 = 0.0;
      for (size_t i = 0; i < num_params; ++i) {
        ValueType param = types[data[i] % 4];
        switch (param) {
          case kWasmF32:
            next_f32 += 1.0f;
            if (i == return_position) result_f32 = next_f32;
            main->EmitF32Const(next_f32);
            break;
          case kWasmF64:
            next_f64 += 1.0;
            if (i == return_position) result_f64 = next_f64;
            main->EmitF64Const(next_f64);
            break;
          case kWasmI32:
            main->EmitI32Const(++next_i32);
            if (i == return_position) result_i32 = next_i32;
            break;
          case kWasmI64:
            main->EmitI64Const(++next_i64);
            if (i == return_position) result_i64 = next_i64;
            break;
          default:
            UNREACHABLE();
        }
      }
      main->Emit(kExprCallFunction);
      main->EmitDirectCallIndex(f->func_index());

      switch (return_type) {
        case kWasmF32:
          main->EmitF32Const(result_f32);
          break;
        case kWasmF64:
          main->EmitF64Const(result_f64);
          break;
        case kWasmI32:
          main->EmitI32Const(result_i32);
          break;
        case kWasmI64:
          main->EmitI64Const(result_i64);
          break;
        default:
          UNREACHABLE();
      }
      switch (return_type) {
        case kWasmF32:
          main->Emit(kExprF32Eq);
          break;
        case kWasmF64:
          main->Emit(kExprF64Eq);
          break;
        case kWasmI32:
          main->Emit(kExprI32Eq);
          break;
        case kWasmI64:
          main->Emit(kExprI64Eq);
          break;
        default:
          UNREACHABLE();
      }
      main->Emit(kExprEnd);  // end function
      main->ExportAs(v8::internal::CStrVector("main"));
      main_index = main->func_index();
    }
    builder.WriteTo(buffer);

    return true;
  }
};

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  return WasmFunCallFuzzer().FuzzWasmModule(data, size);
}
