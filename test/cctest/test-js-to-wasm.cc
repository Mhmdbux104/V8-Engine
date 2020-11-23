// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/v8.h"
#include "src/api/api.h"
#include "src/wasm/wasm-module-builder.h"
#include "test/cctest/cctest.h"
#include "test/cctest/test-api.h"
#include "test/common/wasm/test-signatures.h"
#include "test/common/wasm/wasm-macro-gen.h"

template <>
struct ConvertJSValue<v8::BigInt> {
  static v8::Maybe<v8::Local<v8::BigInt>> Get(v8::Local<v8::Value> value,
                                              v8::Local<v8::Context> context) {
    if (value->IsBigInt()) {
      return v8::Just(value.As<v8::BigInt>());
    }
    return v8::Nothing<v8::Local<v8::BigInt>>();
  }
};

namespace v8 {
namespace internal {
namespace wasm {

static const int kDeoptLoopCount = 1e4;

#define EMIT_CODE_WITH_END(f, code)                               \
  do {                                                            \
    f->EmitCode(code.data(), static_cast<uint32_t>(code.size())); \
    f->Emit(kExprEnd);                                            \
  } while (false)

// Convert the code of a Wasm module into a string that represents the content
// of a JavaScript Uint8Array, that can be loaded with WebAssembly.Module(buf).
std::string ModuleToString(Zone* zone, WasmModuleBuilder* builder) {
  ZoneBuffer buffer(zone);
  builder->WriteTo(&buffer);

  std::stringstream string_stream;
  string_stream << "[";
  auto it = buffer.begin();
  if (it != buffer.end()) {
    string_stream << "0x" << std::setfill('0') << std::setw(2) << std::hex
                  << static_cast<int>(*it++);
  }
  while (it != buffer.end()) {
    string_stream << ", 0x" << std::setfill('0') << std::setw(2) << std::hex
                  << static_cast<int>(*it++);
  }
  string_stream << "]";
  return string_stream.str();
}

// Format a string that represents the set of arguments passed to a test
// function, in the form 'arg0, arg1, ..., argN-1'.
// The value of these args is set by GetJSTestCodeWithLazyDeopt.
std::string ArgsToString(size_t arity) {
  std::stringstream string_stream;
  for (size_t i = 0; i < arity; i++) {
    if (i > 0) string_stream << ", ";
    string_stream << "arg" << i;
  }
  return string_stream.str();
}

// Validates the type of the result returned by a test function.
template <typename T>
bool CheckType(v8::Local<v8::Value> result) {
  return result->IsNumber();
}
template <>
bool CheckType<void>(v8::Local<v8::Value> result) {
  return result->IsUndefined();
}
template <>
bool CheckType<int>(v8::Local<v8::Value> result) {
  return result->IsInt32();
}
template <>
bool CheckType<int64_t>(v8::Local<v8::Value> result) {
  return result->IsBigInt();
}
template <>
bool CheckType<v8::Local<v8::BigInt>>(v8::Local<v8::Value> result) {
  return result->IsBigInt();
}

// Format the JS test code that loads and instantiates a Wasm module and
// calls a Wasm exported function, making sure that it is compiled by TurboFan:
//
// function test() {"
//   var result = exported_func(arg0, arg1, ..., argN-1);
//   return result;"
// }
std::string GetJSTestCode(const std::string& wasm_module,
                          const std::string& wasm_exported_function_name,
                          size_t arity) {
  std::string js_args = ArgsToString(arity);
  return "const importObj = {"
         "  env: {"
         "    memory:"
         "      new WebAssembly.Memory({initial : 256, maximum : 256}),"
         "        __memory_base : 1024, table : new WebAssembly.Table({"
         "          initial : 2, maximum : 2, element : 'anyfunc',"
         "      }),"
         "    callback : function(num) {}"
         "  }"
         "};"
         "let buf = new Uint8Array(" +
         wasm_module +
         ");"
         "var module = new WebAssembly.Module(buf);"
         "let instance = new WebAssembly.Instance(module, importObj);"
         "let " +
         wasm_exported_function_name + " = instance.exports." +
         wasm_exported_function_name +
         ";"
         "function test() {"
         "  var result = " +
         wasm_exported_function_name + "(" + js_args +
         ");"
         "  return result;"
         "}"
         "%PrepareFunctionForOptimization(test);"
         "test(" +
         js_args +
         ");"
         "%OptimizeFunctionOnNextCall(test);"
         "test(" +
         js_args + ");";
}

// Format the JS test code that loads and instantiates a Wasm module and
// calls a Wasm exported function in a loop, and it's compiled with TurboFan:
//
// var b = false;"
// var n = 0;"
// function test() {"
//   var result = 0;
//   for(var i = 0; i < 1e5; i++) {
//     result = exported_func(arg0 + b) + n;
//   }
//   return result;"
// }
//
// Here the Wasm function calls back into a JavaScript function that modifies
// the values of 'b' and 'n', triggering the lazy deoptimization of the 'test'
// function.

std::string GetJSTestCodeWithLazyDeopt(
    LocalContext& env, const std::string& wasm_module,
    const std::string& wasm_exported_function_name, size_t arity) {
  DCHECK_LE(arity, 1);
  bool bigint_arg = false;
  if (arity == 1) {
    v8::Local<v8::Value> arg0 =
        (*env)->Global()->Get(env.local(), v8_str("arg0")).ToLocalChecked();
    bigint_arg = arg0->IsBigInt();
  }

  std::string js_args = ArgsToString(arity);
  std::string code =
      "const importObj = {"
      "  env: {"
      "    memory:"
      "      new WebAssembly.Memory({initial : 256, maximum : 256}),"
      "        __memory_base : 1024, table : new WebAssembly.Table({"
      "          initial : 2, maximum : 2, element : 'anyfunc',"
      "      }),"
      "    callback : function(num) {"
      "      n = 1;  b = true;"
      "    }"
      "  }"
      "};"
      "let buf = new Uint8Array(" +
      wasm_module +
      ");"
      "var module = new WebAssembly.Module(buf);"
      "let instance = new WebAssembly.Instance(module, importObj);"
      "let " +
      wasm_exported_function_name + " = instance.exports." +
      wasm_exported_function_name +
      ";"
      "var b = false;"
      "var n = 0;"
      "function test(" +
      js_args +
      ") {"
      "  var result = 0;"
      "  for(var i = 0; i < " +
      std::to_string(kDeoptLoopCount) + " + 5; i++) {";
  code += bigint_arg ? "    result = " + wasm_exported_function_name + "(" +
                           js_args + "+ BigInt(b)) + BigInt(n);"
                     : "    result = " + wasm_exported_function_name + "(" +
                           js_args + "+ b) + n;";
  code +=
      "  }"
      "  return result;"
      "}"
      "test(" +
      js_args + ");";

  return code;
}

v8::Local<v8::Value> DoCallAndCheckWasmFunction(
    LocalContext& env, const std::string& wasm_module,
    const std::string& wasm_exported_function_name,
    const std::vector<v8::Local<v8::Value>>& args,
    bool test_lazy_deopt = false) {
  for (size_t i = 0; i < args.size(); i++) {
    CHECK((*env)
              ->Global()
              ->Set(env.local(), v8_str(("arg" + std::to_string(i)).c_str()),
                    args[i])
              .FromJust());
  }

  std::string js_code =
      test_lazy_deopt
          ? GetJSTestCodeWithLazyDeopt(env, wasm_module,
                                       wasm_exported_function_name, args.size())
          : GetJSTestCode(wasm_module, wasm_exported_function_name,
                          args.size());
  return CompileRun(js_code.c_str());
}

// Executes a test function that returns a value of type T.
template <typename T>
void CallAndCheckWasmFunction(const std::string& wasm_module,
                              const std::string& wasm_exported_function_name,
                              const std::vector<v8::Local<v8::Value>>& args,
                              const T& expected_result,
                              bool test_lazy_deopt = false) {
  LocalContext env;
  v8::Local<v8::Value> result_value = DoCallAndCheckWasmFunction(
      env, wasm_module, wasm_exported_function_name, args, test_lazy_deopt);

  CHECK(CheckType<T>(result_value));
  T result = ConvertJSValue<T>::Get(result_value, env.local()).ToChecked();
  CHECK_EQ(result, expected_result);
}

// Executes a test function that throws an exception.
void CallAndCheckExceptionCaught(const std::string& wasm_module,
                                 const std::string& wasm_exported_function_name,
                                 const v8::Local<v8::Value> arg) {
  LocalContext env;
  CHECK((*env)->Global()->Set(env.local(), v8_str("arg"), arg).FromJust());

  v8::Isolate* isolate = CcTest::isolate();
  v8::TryCatch try_catch(isolate);

  std::string js_code =
      "const importObj = {"
      "  env: {"
      "    memory:"
      "      new WebAssembly.Memory({initial : 256, maximum : 256}),"
      "        __memory_base : 1024, table : new WebAssembly.Table({"
      "          initial : 2, maximum : 2, element : 'anyfunc',"
      "      }),"
      "    callback : function(num) {}"
      "  }"
      "};"
      "let buf = new Uint8Array(" +
      wasm_module +
      ");"
      "var module = new WebAssembly.Module(buf);"
      "let instance = new WebAssembly.Instance(module, importObj);"
      "let " +
      wasm_exported_function_name + " = instance.exports." +
      wasm_exported_function_name +
      ";"
      "function test() {"
      "  return " +
      wasm_exported_function_name +
      "(arg);"
      "}"
      "%PrepareFunctionForOptimization(test);"
      "test();";

  CompileRun(js_code.c_str());
  CHECK(try_catch.HasCaught());

  try_catch.Reset();
  CompileRun("%OptimizeFunctionOnNextCall(test); test();");
  CHECK(try_catch.HasCaught());
}

// Executes a test function that returns NaN.
void CallAndCheckWasmFunctionNaN(const std::string& wasm_module,
                                 const std::string& wasm_exported_function_name,
                                 const std::vector<v8::Local<v8::Value>>& args,
                                 bool test_lazy_deopt = false) {
  LocalContext env;
  v8::Local<v8::Value> result_value = DoCallAndCheckWasmFunction(
      env, wasm_module, wasm_exported_function_name, args, test_lazy_deopt);

  CHECK(CheckType<double>(result_value));
  double result =
      ConvertJSValue<double>::Get(result_value, env.local()).ToChecked();
  CHECK(std::isnan(result));
}

// Executes a test function that returns a BigInt.
void CallAndCheckWasmFunctionBigInt(
    const std::string& wasm_module,
    const std::string& wasm_exported_function_name,
    const std::vector<v8::Local<v8::Value>>& args,
    const v8::Local<v8::BigInt> expected_result, bool test_lazy_deopt = false) {
  LocalContext env;
  v8::Local<v8::Value> result_value = DoCallAndCheckWasmFunction(
      env, wasm_module, wasm_exported_function_name, args, test_lazy_deopt);

  CHECK(CheckType<v8::Local<v8::BigInt>>(result_value));
  auto result =
      ConvertJSValue<v8::BigInt>::Get(result_value, env.local()).ToChecked();
  CHECK_EQ(result->Uint64Value(), expected_result->Uint64Value());
}

// Executes a test function that returns void.
void CallAndCheckWasmFunction(const std::string& wasm_module,
                              const std::string& wasm_exported_function_name,
                              const std::vector<v8::Local<v8::Value>>& args,
                              bool test_lazy_deopt = false) {
  LocalContext env;
  v8::Local<v8::Value> result_value = DoCallAndCheckWasmFunction(
      env, wasm_module, wasm_exported_function_name, args, test_lazy_deopt);

  CHECK(test_lazy_deopt ? result_value->IsNumber() /* NaN */
                        : result_value->IsUndefined());
}

struct ExportedFunction {
  std::string name;
  FunctionSig* signature;
  std::vector<uint8_t> code;
};

WasmFunctionBuilder* AddExportedFunctionToModule(
    WasmModuleBuilder* builder, const ExportedFunction& exported_function) {
  WasmFunctionBuilder* func = builder->AddFunction(exported_function.signature);
  EMIT_CODE_WITH_END(func, exported_function.code);
  builder->AddExport(CStrVector(exported_function.name.c_str()),
                     kExternalFunction, func->func_index());
  return func;
}

#define WASM_CODE(...) __VA_ARGS__
#define DECLARE_EXPORTED_FUNCTION(builder, name, sig, code) \
  static ExportedFunction k_##name = {#name, sig, code};    \
  AddExportedFunctionToModule(builder, k_##name);

#define DECLARE_EXPORTED_FUNCTION_WITH_LOCALS(builder, name, sig, locals, \
                                              code)                       \
  static ExportedFunction k_##name = {#name, sig, code};                  \
  WasmFunctionBuilder* name##_builder =                                   \
      AddExportedFunctionToModule(builder, k_##name);                     \
  for (auto& wasm_type : std::vector<ValueType>{locals})                  \
    name##_builder->AddLocal(wasm_type);

TEST(FastJSWasmCalls) {
#ifndef V8_LITE_MODE
  if (i::FLAG_jitless) return;
  if (i::FLAG_turboprop) return;

  i::FLAG_allow_natives_syntax = true;
  i::FLAG_experimental_inline_js_wasm_calls = true;

  TestSignatures sigs;
  AccountingAllocator allocator;
  Zone zone(&allocator, ZONE_NAME);

  WasmModuleBuilder* builder = zone.New<WasmModuleBuilder>(&zone);
  builder->AddImport(CStrVector("callback"), sigs.v_d(), CStrVector("env"));

  DECLARE_EXPORTED_FUNCTION(
      builder, i32_square, sigs.i_i(),
      WASM_CODE({WASM_GET_LOCAL(0), WASM_GET_LOCAL(0), kExprI32Mul}));

  DECLARE_EXPORTED_FUNCTION(
      builder, i64_square, sigs.l_l(),
      WASM_CODE({WASM_GET_LOCAL(0), WASM_GET_LOCAL(0), kExprI64Mul}));

  DECLARE_EXPORTED_FUNCTION(
      builder, f32_square, sigs.f_f(),
      WASM_CODE({WASM_GET_LOCAL(0), WASM_GET_LOCAL(0), kExprF32Mul}));

  DECLARE_EXPORTED_FUNCTION(
      builder, f64_square, sigs.d_d(),
      WASM_CODE({WASM_GET_LOCAL(0), WASM_GET_LOCAL(0), kExprF64Mul}));

  DECLARE_EXPORTED_FUNCTION(builder, void_square, sigs.v_i(),
                            WASM_CODE({WASM_GET_LOCAL(0), WASM_GET_LOCAL(0),
                                       kExprI32Mul, kExprDrop}));

  DECLARE_EXPORTED_FUNCTION(
      builder, add, sigs.i_ii(),
      WASM_CODE({WASM_GET_LOCAL(0), WASM_GET_LOCAL(1), kExprI32Add}));

  DECLARE_EXPORTED_FUNCTION(
      builder, sum3, sigs.i_iii(),
      WASM_CODE({WASM_GET_LOCAL(0), WASM_GET_LOCAL(1), WASM_GET_LOCAL(2),
                 kExprI32Add, kExprI32Add}));

  DECLARE_EXPORTED_FUNCTION(builder, no_args, sigs.i_v(),
                            WASM_CODE({WASM_I32V(42)}));

  // double test(int32_t v0, int32_t v1, int32_t v2, int32_t v3, int32_t v4,
  //             int32_t v5, int32_t v6, int32_t v7, int32_t v8, int32_t v9) {
  //   return v0 + v1 + v2 + v3 + v4 + v5 + v6 + v7 + v8 + v9;
  // }
  static const ValueType kIntTypes11[11] = {
      kWasmI32, kWasmI32, kWasmI32, kWasmI32, kWasmI32, kWasmI32,
      kWasmI32, kWasmI32, kWasmI32, kWasmI32, kWasmI32};
  static FunctionSig i_iiiiiiiiii(1, 10, kIntTypes11);
  DECLARE_EXPORTED_FUNCTION(
      builder, sum10, &i_iiiiiiiiii,
      WASM_CODE({WASM_GET_LOCAL(0), WASM_GET_LOCAL(1), WASM_GET_LOCAL(2),
                 WASM_GET_LOCAL(3), WASM_GET_LOCAL(4), WASM_GET_LOCAL(5),
                 WASM_GET_LOCAL(6), WASM_GET_LOCAL(7), WASM_GET_LOCAL(8),
                 WASM_GET_LOCAL(9), kExprI32Add, kExprI32Add, kExprI32Add,
                 kExprI32Add, kExprI32Add, kExprI32Add, kExprI32Add,
                 kExprI32Add, kExprI32Add}));

  // double test(int32_t i32, int64_t i64, float f32, double f64) {
  //   return i32 + i64 + f32 + f64;
  // }
  static const ValueType kMixedTypes5[5] = {kWasmF64, kWasmI32, kWasmI64,
                                            kWasmF32, kWasmF64};
  static FunctionSig d_ilfd(1, 4, kMixedTypes5);
  DECLARE_EXPORTED_FUNCTION(
      builder, sum_mixed, &d_ilfd,
      WASM_CODE({WASM_GET_LOCAL(2), kExprF64ConvertF32, WASM_GET_LOCAL(3),
                 kExprF64Add, WASM_GET_LOCAL(0), kExprF64UConvertI32,
                 kExprF64Add, WASM_GET_LOCAL(1), kExprF64UConvertI64,
                 kExprF64Add}));

  // float f32_square(float f32) {
  //   static int count = 0;
  //   if (++count == kDeoptLoopCount) {
  //      callback(f32);
  //   }
  //   return f32 * f32;
  // }
  DECLARE_EXPORTED_FUNCTION_WITH_LOCALS(
      builder, f32_square_deopt, sigs.f_f(), {kWasmI32},
      WASM_CODE(
          {WASM_STORE_MEM_ALIGNMENT_OFFSET(
               MachineType::Int32(), U32V_5(1024), WASM_ZERO, 2,
               WASM_TEE_LOCAL(1, WASM_I32_ADD(WASM_LOAD_MEM_ALIGNMENT_OFFSET(
                                                  MachineType::Int32(),
                                                  U32V_5(1024), WASM_ZERO, 2),
                                              WASM_ONE))),
           WASM_BLOCK(
               WASM_BR_IF(0, WASM_I32_NE(WASM_GET_LOCAL(1),
                                         WASM_I32V(kDeoptLoopCount))),
               WASM_CALL_FUNCTION(0, WASM_F64_CONVERT_F32(WASM_GET_LOCAL(0)))),
           WASM_F32_MUL(WASM_GET_LOCAL(0), WASM_GET_LOCAL(0))}));

  // double f64_square(double f64) {
  //   static int count = 0;
  //   if (++count == kDeoptLoopCount) {
  //      callback(f64);
  //   }
  //   return f64 * f64;
  // }
  DECLARE_EXPORTED_FUNCTION_WITH_LOCALS(
      builder, f64_square_deopt, sigs.d_d(), {kWasmI32},
      WASM_CODE(
          {WASM_STORE_MEM_ALIGNMENT_OFFSET(
               MachineType::Int32(), U32V_5(1028), WASM_ZERO, 2,
               WASM_TEE_LOCAL(1, WASM_I32_ADD(WASM_LOAD_MEM_ALIGNMENT_OFFSET(
                                                  MachineType::Int32(),
                                                  U32V_5(1028), WASM_ZERO, 2),
                                              WASM_ONE))),
           WASM_BLOCK(WASM_BR_IF(0, WASM_I32_NE(WASM_GET_LOCAL(1),
                                                WASM_I32V(kDeoptLoopCount))),
                      WASM_CALL_FUNCTION(0, WASM_GET_LOCAL(0))),
           WASM_F64_MUL(WASM_GET_LOCAL(0), WASM_GET_LOCAL(0))}));

  // int32_t i32_square(int32_t i32) {
  //   static int count = 0;
  //   if (++count == kDeoptLoopCount) {
  //      callback(i32);
  //   }
  //   return i32 * i32;
  // }
  DECLARE_EXPORTED_FUNCTION_WITH_LOCALS(
      builder, i32_square_deopt, sigs.i_i(), {kWasmI32},
      WASM_CODE(
          {WASM_STORE_MEM_ALIGNMENT_OFFSET(
               MachineType::Int32(), U32V_5(1032), WASM_ZERO, 2,
               WASM_TEE_LOCAL(1, WASM_I32_ADD(WASM_LOAD_MEM_ALIGNMENT_OFFSET(
                                                  MachineType::Int32(),
                                                  U32V_5(1032), WASM_ZERO, 2),
                                              WASM_ONE))),
           WASM_BLOCK(
               WASM_BR_IF(0, WASM_I32_NE(WASM_GET_LOCAL(1),
                                         WASM_I32V(kDeoptLoopCount))),
               WASM_CALL_FUNCTION(0, WASM_F64_SCONVERT_I32(WASM_GET_LOCAL(0)))),
           WASM_I32_MUL(WASM_GET_LOCAL(0), WASM_GET_LOCAL(0))}));

  // int64_t i64_square(int64_t i64) {
  //   static int count = 0;
  //   if (++count == kDeoptLoopCount) {
  //      callback(i64);
  //   }
  //   return i64 * i64;
  // }
  DECLARE_EXPORTED_FUNCTION_WITH_LOCALS(
      builder, i64_square_deopt, sigs.l_l(), {kWasmI32},
      WASM_CODE(
          {WASM_STORE_MEM_ALIGNMENT_OFFSET(
               MachineType::Int32(), U32V_5(1036), WASM_ZERO, 2,
               WASM_TEE_LOCAL(1, WASM_I32_ADD(WASM_LOAD_MEM_ALIGNMENT_OFFSET(
                                                  MachineType::Int32(),
                                                  U32V_5(1036), WASM_ZERO, 2),
                                              WASM_ONE))),
           WASM_BLOCK(
               WASM_BR_IF(0, WASM_I32_NE(WASM_GET_LOCAL(1),
                                         WASM_I32V(kDeoptLoopCount))),
               WASM_CALL_FUNCTION(0, WASM_F64_SCONVERT_I64(WASM_GET_LOCAL(0)))),
           WASM_I64_MUL(WASM_GET_LOCAL(0), WASM_GET_LOCAL(0))}));

  // void v_i32_square(int32_t i32) {
  //   static int count = 0;
  //   if (++count == kDeoptLoopCount) {
  //     console_log(i32);
  //   }
  // }
  DECLARE_EXPORTED_FUNCTION_WITH_LOCALS(
      builder, void_square_deopt, sigs.v_i(), {kWasmI32},
      WASM_CODE(
          {WASM_STORE_MEM_ALIGNMENT_OFFSET(
               MachineType::Int32(), U32V_5(1040), WASM_ZERO, 2,
               WASM_TEE_LOCAL(1, WASM_I32_ADD(WASM_LOAD_MEM_ALIGNMENT_OFFSET(
                                                  MachineType::Int32(),
                                                  U32V_5(1040), WASM_ZERO, 2),
                                              WASM_ONE))),
           WASM_BLOCK(WASM_BR_IF(0, WASM_I32_NE(WASM_GET_LOCAL(1),
                                                WASM_I32V(kDeoptLoopCount))),
                      WASM_CALL_FUNCTION(
                          0, WASM_F64_SCONVERT_I32(WASM_GET_LOCAL(0))))}));

  std::string wasm_code = ModuleToString(&zone, builder);

  v8::Isolate* isolate = CcTest::isolate();
  v8::HandleScope scope(isolate);

  // i32
  CallAndCheckWasmFunction<int32_t>(wasm_code, "i32_square", {v8_num(42)},
                                    42 * 42);

  // i32 not Smi
  CallAndCheckWasmFunction<int32_t>(
      wasm_code, "add", {v8_num(0x7fffffff), v8_int(1)}, 0x80000000);

  // f32
  CallAndCheckWasmFunction<float>(wasm_code, "f32_square", {v8_num(42.0)},
                                  42.0 * 42.0);

  // f64
  CallAndCheckWasmFunction<double>(wasm_code, "f64_square", {v8_num(42.0)},
                                   42.0 * 42.0);

  // i64
  CallAndCheckWasmFunctionBigInt(wasm_code, "i64_square",
                                 {v8_bigint(1234567890ll)},
                                 v8_bigint(1234567890ll * 1234567890ll));

  // i64 expects a BigInt
  CallAndCheckExceptionCaught(wasm_code, "i64_square", v8_int(42));

  // f32 and f64 don't expect a BigInt
  CallAndCheckExceptionCaught(wasm_code, "f64_square", v8_bigint(42ll));
  CallAndCheckExceptionCaught(wasm_code, "f32_square", v8_bigint(42ll));

  // i32 doesn't expect a BigInt
  CallAndCheckExceptionCaught(wasm_code, "i32_square", v8_bigint(42ll));

  // Multiple args
  CallAndCheckWasmFunction<int32_t>(
      wasm_code, "sum10",
      {v8_num(1), v8_num(2), v8_num(3), v8_num(4), v8_num(5), v8_num(6),
       v8_num(7), v8_num(8), v8_num(9), v8_num(10)},
      55);

  // Mixed args
  CallAndCheckWasmFunction<double>(
      wasm_code, "sum_mixed",
      {v8_num(1), v8_bigint(0x80000000), v8_num(42.0), v8_num(.5)},
      1 + 0x80000000 + 42 + .5);

  // Mistyped argument
  CallAndCheckWasmFunction<int32_t>(wasm_code, "i32_square", {v8_str("test")},
                                    0);
  CallAndCheckWasmFunctionNaN(wasm_code, "sum_mixed",
                              {v8_str("alpha"), v8_bigint(0x80000000),
                               v8_str("beta"), v8_str("gamma")});

  // No args
  CallAndCheckWasmFunction<int32_t>(wasm_code, "no_args", {}, 42);

  // No return types
  CallAndCheckWasmFunction(wasm_code, "void_square", {v8_num(42)});

  // Mismatched arity
  CallAndCheckWasmFunction<int32_t>(wasm_code, "sum3", {v8_num(1), v8_num(2)},
                                    3);
  CallAndCheckWasmFunction<int32_t>(
      wasm_code, "sum3", {v8_num(1), v8_num(2), v8_num(3), v8_num(4)}, 6);

  // Lazy deoptimization tests

  // StressBackgroundCompileThread can hang with lazy deoptimization.
  i::FLAG_stress_background_compile = false;

  // Lazy deopt - i32 result
  CallAndCheckWasmFunction<int32_t>(wasm_code, "i32_square_deopt", {v8_num(42)},
                                    43 * 43 + 1, true);

  // Lazy deopt - i64 result
  CallAndCheckWasmFunctionBigInt(wasm_code, "i64_square_deopt", {v8_bigint(42)},
                                 v8_bigint(43 * 43 + 1), true);

  // Lazy deopt - i64-BigInt result
  // This test would fail if the result was converted into a HeapNumber through
  // a double, losing precision.
  CallAndCheckWasmFunctionBigInt(
      wasm_code, "i64_square_deopt", {v8_bigint(1234567890ll)},
      v8_bigint(1524157877488187882ll),  // (1234567890 + 1)*(1234567890 + 1)+1
      true);

  // Lazy deopt - f32 result
  CallAndCheckWasmFunction<float>(wasm_code, "f32_square_deopt", {v8_num(42.0)},
                                  43 * 43 + 1, true);

  // Lazy deopt - f64 result
  CallAndCheckWasmFunction<double>(wasm_code, "f64_square_deopt",
                                   {v8_num(42.0)}, 43 * 43 + 1, true);

  // Lazy deopt - void result
  CallAndCheckWasmFunction(wasm_code, "void_square_deopt", {v8_num(42.0)},
                           true);

#endif  // V8_LITE_MODE
}

}  // namespace wasm
}  // namespace internal
}  // namespace v8
