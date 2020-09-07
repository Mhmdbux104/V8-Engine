// Copyright 2014 the V8 project authors. All rights reserved. Use of this
// source code is governed by a BSD-style license that can be found in the
// LICENSE file.

#include "src/codegen/external-reference.h"
#include "src/objects/objects-inl.h"
#include "src/wasm/wasm-external-refs.h"
#include "test/cctest/cctest.h"
#include "test/cctest/compiler/codegen-tester.h"
#include "test/cctest/compiler/value-helper.h"

namespace v8 {
namespace internal {
namespace compiler {

template <typename InType, typename OutType, typename Iterable>
void TestExternalReference_ConvertOp(
    BufferedRawMachineAssemblerTester<int32_t>* m, ExternalReference ref,
    void (*wrapper)(Address), Iterable inputs) {
  constexpr size_t kBufferSize = Max(sizeof(InType), sizeof(OutType));
  uint8_t buffer[kBufferSize] = {0};
  Address buffer_addr = reinterpret_cast<Address>(buffer);

  Node* function = m->ExternalConstant(ref);
  m->CallCFunction(
      function, MachineType::Pointer(),
      std::make_pair(MachineType::Pointer(), m->PointerConstant(buffer)));
  m->Return(m->Int32Constant(4356));

  for (InType input : inputs) {
    WriteUnalignedValue<InType>(buffer_addr, input);

    CHECK_EQ(4356, m->Call());
    OutType output = ReadUnalignedValue<OutType>(buffer_addr);

    WriteUnalignedValue<InType>(buffer_addr, input);
    wrapper(buffer_addr);
    OutType expected_output = ReadUnalignedValue<OutType>(buffer_addr);

    CHECK_EQ(expected_output, output);
  }
}

template <typename InType, typename OutType, typename Iterable>
void TestExternalReference_ConvertOpWithOutputAndReturn(
    BufferedRawMachineAssemblerTester<int32_t>* m, ExternalReference ref,
    int32_t (*wrapper)(Address), Iterable inputs) {
  constexpr size_t kBufferSize = Max(sizeof(InType), sizeof(OutType));
  uint8_t buffer[kBufferSize] = {0};
  Address buffer_addr = reinterpret_cast<Address>(buffer);

  Node* function = m->ExternalConstant(ref);
  m->Return(m->CallCFunction(
      function, MachineType::Int32(),
      std::make_pair(MachineType::Pointer(), m->PointerConstant(buffer))));

  for (InType input : inputs) {
    WriteUnalignedValue<InType>(buffer_addr, input);

    int32_t ret = m->Call();
    OutType output = ReadUnalignedValue<OutType>(buffer_addr);

    WriteUnalignedValue<InType>(buffer_addr, input);
    int32_t expected_ret = wrapper(buffer_addr);
    OutType expected_output = ReadUnalignedValue<OutType>(buffer_addr);

    CHECK_EQ(expected_ret, ret);
    CHECK_EQ(expected_output, output);
  }
}

template <typename InType, typename OutType, typename Iterable>
void TestExternalReference_ConvertOpWithReturn(
    BufferedRawMachineAssemblerTester<OutType>* m, ExternalReference ref,
    OutType (*wrapper)(Address), Iterable inputs) {
  constexpr size_t kBufferSize = sizeof(InType);
  uint8_t buffer[kBufferSize] = {0};
  Address buffer_addr = reinterpret_cast<Address>(buffer);

  Node* function = m->ExternalConstant(ref);
  m->Return(m->CallCFunction(
      function, MachineType::Int32(),
      std::make_pair(MachineType::Pointer(), m->PointerConstant(buffer))));

  for (InType input : inputs) {
    WriteUnalignedValue<InType>(buffer_addr, input);

    OutType ret = m->Call();

    WriteUnalignedValue<InType>(buffer_addr, input);
    OutType expected_ret = wrapper(buffer_addr);

    CHECK_EQ(expected_ret, ret);
  }
}

template <typename Type>
bool isnan(Type value) {
  return false;
}
template <>
bool isnan<float>(float value) {
  return std::isnan(value);
}
template <>
bool isnan<double>(double value) {
  return std::isnan(value);
}

template <typename Type, typename Iterable>
void TestExternalReference_UnOp(BufferedRawMachineAssemblerTester<int32_t>* m,
                                ExternalReference ref, void (*wrapper)(Address),
                                Iterable inputs) {
  constexpr size_t kBufferSize = sizeof(Type);
  uint8_t buffer[kBufferSize] = {0};
  Address buffer_addr = reinterpret_cast<Address>(buffer);

  Node* function = m->ExternalConstant(ref);
  m->CallCFunction(
      function, MachineType::Int32(),
      std::make_pair(MachineType::Pointer(), m->PointerConstant(buffer)));
  m->Return(m->Int32Constant(4356));

  for (Type input : inputs) {
    WriteUnalignedValue<Type>(buffer_addr, input);
    CHECK_EQ(4356, m->Call());
    Type output = ReadUnalignedValue<Type>(buffer_addr);

    WriteUnalignedValue<Type>(buffer_addr, input);
    wrapper(buffer_addr);
    Type expected_output = ReadUnalignedValue<Type>(buffer_addr);

    if (isnan(expected_output) && isnan(output)) continue;
    CHECK_EQ(expected_output, output);
  }
}

template <typename Type, typename Iterable>
void TestExternalReference_BinOp(BufferedRawMachineAssemblerTester<int32_t>* m,
                                 ExternalReference ref,
                                 void (*wrapper)(Address), Iterable inputs) {
  constexpr size_t kBufferSize = 2 * sizeof(Type);
  uint8_t buffer[kBufferSize] = {0};
  Address buffer_addr = reinterpret_cast<Address>(buffer);

  Node* function = m->ExternalConstant(ref);
  m->CallCFunction(
      function, MachineType::Int32(),
      std::make_pair(MachineType::Pointer(), m->PointerConstant(buffer)));
  m->Return(m->Int32Constant(4356));

  for (Type input1 : inputs) {
    for (Type input2 : inputs) {
      WriteUnalignedValue<Type>(buffer_addr, input1);
      WriteUnalignedValue<Type>(buffer_addr + sizeof(Type), input2);
      CHECK_EQ(4356, m->Call());
      Type output = ReadUnalignedValue<Type>(buffer_addr);

      WriteUnalignedValue<Type>(buffer_addr, input1);
      WriteUnalignedValue<Type>(buffer_addr + sizeof(Type), input2);
      wrapper(buffer_addr);
      Type expected_output = ReadUnalignedValue<Type>(buffer_addr);

      if (isnan(expected_output) && isnan(output)) continue;
      CHECK_EQ(expected_output, output);
    }
  }
}

template <typename Type, typename Iterable>
void TestExternalReference_BinOpWithReturn(
    BufferedRawMachineAssemblerTester<int32_t>* m, ExternalReference ref,
    int32_t (*wrapper)(Address), Iterable inputs) {
  constexpr size_t kBufferSize = 2 * sizeof(Type);
  uint8_t buffer[kBufferSize] = {0};
  Address buffer_addr = reinterpret_cast<Address>(buffer);

  Node* function = m->ExternalConstant(ref);
  m->Return(m->CallCFunction(
      function, MachineType::Int32(),
      std::make_pair(MachineType::Pointer(), m->PointerConstant(buffer))));

  for (Type input1 : inputs) {
    for (Type input2 : inputs) {
      WriteUnalignedValue<Type>(buffer_addr, input1);
      WriteUnalignedValue<Type>(buffer_addr + sizeof(Type), input2);
      int32_t ret = m->Call();
      Type output = ReadUnalignedValue<Type>(buffer_addr);

      WriteUnalignedValue<Type>(buffer_addr, input1);
      WriteUnalignedValue<Type>(buffer_addr + sizeof(Type), input2);
      int32_t expected_ret = wrapper(buffer_addr);
      Type expected_output = ReadUnalignedValue<Type>(buffer_addr);

      CHECK_EQ(expected_ret, ret);
      if (isnan(expected_output) && isnan(output)) continue;
      CHECK_EQ(expected_output, output);
    }
  }
}

TEST(RunCallF32Trunc) {
  BufferedRawMachineAssemblerTester<int32_t> m;
  ExternalReference ref = ExternalReference::wasm_f32_trunc();
  TestExternalReference_UnOp<float>(&m, ref, wasm::f32_trunc_wrapper,
                                    ValueHelper::float32_vector());
}

TEST(RunCallF32Floor) {
  BufferedRawMachineAssemblerTester<int32_t> m;
  ExternalReference ref = ExternalReference::wasm_f32_floor();
  TestExternalReference_UnOp<float>(&m, ref, wasm::f32_floor_wrapper,
                                    ValueHelper::float32_vector());
}

TEST(RunCallF32Ceil) {
  BufferedRawMachineAssemblerTester<int32_t> m;
  ExternalReference ref = ExternalReference::wasm_f32_ceil();
  TestExternalReference_UnOp<float>(&m, ref, wasm::f32_ceil_wrapper,
                                    ValueHelper::float32_vector());
}

TEST(RunCallF32RoundTiesEven) {
  BufferedRawMachineAssemblerTester<int32_t> m;
  ExternalReference ref = ExternalReference::wasm_f32_nearest_int();
  TestExternalReference_UnOp<float>(&m, ref, wasm::f32_nearest_int_wrapper,
                                    ValueHelper::float32_vector());
}

TEST(RunCallF64Trunc) {
  BufferedRawMachineAssemblerTester<int32_t> m;
  ExternalReference ref = ExternalReference::wasm_f64_trunc();
  TestExternalReference_UnOp<double>(&m, ref, wasm::f64_trunc_wrapper,
                                     ValueHelper::float64_vector());
}

TEST(RunCallF64Floor) {
  BufferedRawMachineAssemblerTester<int32_t> m;
  ExternalReference ref = ExternalReference::wasm_f64_floor();
  TestExternalReference_UnOp<double>(&m, ref, wasm::f64_floor_wrapper,
                                     ValueHelper::float64_vector());
}

TEST(RunCallF64Ceil) {
  BufferedRawMachineAssemblerTester<int32_t> m;
  ExternalReference ref = ExternalReference::wasm_f64_ceil();
  TestExternalReference_UnOp<double>(&m, ref, wasm::f64_ceil_wrapper,
                                     ValueHelper::float64_vector());
}

TEST(RunCallF64RoundTiesEven) {
  BufferedRawMachineAssemblerTester<int32_t> m;
  ExternalReference ref = ExternalReference::wasm_f64_nearest_int();
  TestExternalReference_UnOp<double>(&m, ref, wasm::f64_nearest_int_wrapper,
                                     ValueHelper::float64_vector());
}

TEST(RunCallInt64ToFloat32) {
  BufferedRawMachineAssemblerTester<int32_t> m;
  ExternalReference ref = ExternalReference::wasm_int64_to_float32();
  TestExternalReference_ConvertOp<int64_t, float>(
      &m, ref, wasm::int64_to_float32_wrapper, ValueHelper::int64_vector());
}

TEST(RunCallUint64ToFloat32) {
  BufferedRawMachineAssemblerTester<int32_t> m;
  ExternalReference ref = ExternalReference::wasm_uint64_to_float32();
  TestExternalReference_ConvertOp<uint64_t, float>(
      &m, ref, wasm::uint64_to_float32_wrapper, ValueHelper::uint64_vector());
}

TEST(RunCallInt64ToFloat64) {
  BufferedRawMachineAssemblerTester<int32_t> m;
  ExternalReference ref = ExternalReference::wasm_int64_to_float64();
  TestExternalReference_ConvertOp<int64_t, double>(
      &m, ref, wasm::int64_to_float64_wrapper, ValueHelper::int64_vector());
}

TEST(RunCallUint64ToFloat64) {
  BufferedRawMachineAssemblerTester<int32_t> m;
  ExternalReference ref = ExternalReference::wasm_uint64_to_float64();
  TestExternalReference_ConvertOp<uint64_t, double>(
      &m, ref, wasm::uint64_to_float64_wrapper, ValueHelper::uint64_vector());
}

TEST(RunCallFloat32ToInt64) {
  BufferedRawMachineAssemblerTester<int32_t> m;
  ExternalReference ref = ExternalReference::wasm_float32_to_int64();
  TestExternalReference_ConvertOpWithOutputAndReturn<float, int64_t>(
      &m, ref, wasm::float32_to_int64_wrapper, ValueHelper::float32_vector());
}

TEST(RunCallFloat32ToUint64) {
  BufferedRawMachineAssemblerTester<int32_t> m;
  ExternalReference ref = ExternalReference::wasm_float32_to_uint64();
  TestExternalReference_ConvertOpWithOutputAndReturn<float, uint64_t>(
      &m, ref, wasm::float32_to_uint64_wrapper, ValueHelper::float32_vector());
}

TEST(RunCallFloat64ToInt64) {
  BufferedRawMachineAssemblerTester<int32_t> m;
  ExternalReference ref = ExternalReference::wasm_float64_to_int64();
  TestExternalReference_ConvertOpWithOutputAndReturn<double, int64_t>(
      &m, ref, wasm::float64_to_int64_wrapper, ValueHelper::float64_vector());
}

TEST(RunCallFloat64ToUint64) {
  BufferedRawMachineAssemblerTester<int32_t> m;
  ExternalReference ref = ExternalReference::wasm_float64_to_uint64();
  TestExternalReference_ConvertOpWithOutputAndReturn<double, uint64_t>(
      &m, ref, wasm::float64_to_uint64_wrapper, ValueHelper::float64_vector());
}

TEST(RunCallInt64Div) {
  BufferedRawMachineAssemblerTester<int32_t> m;
  ExternalReference ref = ExternalReference::wasm_int64_div();
  TestExternalReference_BinOpWithReturn<int64_t>(
      &m, ref, wasm::int64_div_wrapper, ValueHelper::int64_vector());
}

TEST(RunCallInt64Mod) {
  BufferedRawMachineAssemblerTester<int32_t> m;
  ExternalReference ref = ExternalReference::wasm_int64_mod();
  TestExternalReference_BinOpWithReturn<int64_t>(
      &m, ref, wasm::int64_mod_wrapper, ValueHelper::int64_vector());
}

TEST(RunCallUint64Div) {
  BufferedRawMachineAssemblerTester<int32_t> m;
  ExternalReference ref = ExternalReference::wasm_uint64_div();
  TestExternalReference_BinOpWithReturn<uint64_t>(
      &m, ref, wasm::uint64_div_wrapper, ValueHelper::uint64_vector());
}

TEST(RunCallUint64Mod) {
  BufferedRawMachineAssemblerTester<int32_t> m;
  ExternalReference ref = ExternalReference::wasm_uint64_mod();
  TestExternalReference_BinOpWithReturn<uint64_t>(
      &m, ref, wasm::uint64_mod_wrapper, ValueHelper::uint64_vector());
}

TEST(RunCallWord32Ctz) {
  BufferedRawMachineAssemblerTester<uint32_t> m;
  ExternalReference ref = ExternalReference::wasm_word32_ctz();
  TestExternalReference_ConvertOpWithReturn<int32_t, uint32_t>(
      &m, ref, wasm::word32_ctz_wrapper, ValueHelper::int32_vector());
}

TEST(RunCallWord64Ctz) {
  BufferedRawMachineAssemblerTester<uint32_t> m;
  ExternalReference ref = ExternalReference::wasm_word64_ctz();
  TestExternalReference_ConvertOpWithReturn<int64_t, uint32_t>(
      &m, ref, wasm::word64_ctz_wrapper, ValueHelper::int64_vector());
}

TEST(RunCallWord32Popcnt) {
  BufferedRawMachineAssemblerTester<uint32_t> m;
  ExternalReference ref = ExternalReference::wasm_word32_popcnt();
  TestExternalReference_ConvertOpWithReturn<uint32_t, uint32_t>(
      &m, ref, wasm::word32_popcnt_wrapper, ValueHelper::int32_vector());
}

TEST(RunCallWord64Popcnt) {
  BufferedRawMachineAssemblerTester<uint32_t> m;
  ExternalReference ref = ExternalReference::wasm_word64_popcnt();
  TestExternalReference_ConvertOpWithReturn<int64_t, uint32_t>(
      &m, ref, wasm::word64_popcnt_wrapper, ValueHelper::int64_vector());
}

TEST(RunCallFloat64Pow) {
  BufferedRawMachineAssemblerTester<int32_t> m;
  ExternalReference ref = ExternalReference::wasm_float64_pow();
  TestExternalReference_BinOp<double>(&m, ref, wasm::float64_pow_wrapper,
                                      ValueHelper::float64_vector());
}

#ifdef V8_ENABLE_FP_PARAMS_IN_C_LINKAGE
int64_t test_api_func_simple(int64_t arg0, double arg1, int64_t arg2) {
  CHECK_EQ(arg0, 0);
  CHECK_EQ(arg1, 1.5);
  CHECK_EQ(arg2, 2);

  return 42;
}

TEST(RunCallWithMixedSignatureSimple) {
  RawMachineAssemblerTester<int64_t> m(
      MachineType::Int64(), MachineType::Float64(), MachineType::Int64());
  Address func_address = FUNCTION_ADDR(&test_api_func_simple);
  ExternalReference::Type func_type = ExternalReference::BUILTIN_CALL;
  ApiFunction func(func_address);
  ExternalReference ref = ExternalReference::Create(&func, func_type);

#if defined(USE_SIMULATOR) && defined(V8_TARGET_ARCH_ARM64)
  Simulator::EncodedCSignature sig =
      Simulator::EncodeSignature(m.call_descriptor());
  if (sig.bitfield != 0) {
    m.main_isolate()
        ->CurrentPerIsolateThreadData()
        ->simulator()
        ->AddSignatureForTarget(func_address, sig);
  }
#endif

  Node* function = m.ExternalConstant(ref);
  m.Return(
      m.CallCFunction(function, MachineType::Int64(),
                      std::make_pair(MachineType::Int64(), m.Parameter(0)),
                      std::make_pair(MachineType::Float64(), m.Parameter(1)),
                      std::make_pair(MachineType::Int64(), m.Parameter(2))));

  int64_t c = m.Call(static_cast<int64_t>(0), 1.5, static_cast<int64_t>(2));
  CHECK_EQ(c, 42);
}

int64_t test_api_func(int64_t arg0, double arg1, int64_t arg2, double arg3,
                      int64_t arg4, double arg5, int64_t arg6, double arg7,
                      int64_t arg8, double arg9, int64_t arg10) {
  CHECK_EQ(arg0, 0);
  CHECK_EQ(arg1, 1.5);
  CHECK_EQ(arg2, 2);
  CHECK_EQ(arg3, 3.5);
  CHECK_EQ(arg4, 4);
  CHECK_EQ(arg5, 5.5);
  CHECK_EQ(arg6, 6);
  CHECK_EQ(arg7, 7.5);
  CHECK_EQ(arg8, 8);
  CHECK_EQ(arg9, 9.5);
  CHECK_EQ(arg10, 10);

  return 42;
}

TEST(RunCallWithMixedSignature) {
  RawMachineAssemblerTester<int64_t> m(
      MachineType::Int64(), MachineType::Float64(), MachineType::Int64(),
      MachineType::Float64(), MachineType::Int64(), MachineType::Float64(),
      MachineType::Int64(), MachineType::Float64(), MachineType::Int64(),
      MachineType::Float64(), MachineType::Int64());
  Address func_address = FUNCTION_ADDR(&test_api_func);
  ExternalReference::Type func_type = ExternalReference::BUILTIN_CALL;
  ApiFunction func(func_address);
  ExternalReference ref = ExternalReference::Create(&func, func_type);

#if defined(USE_SIMULATOR) && defined(V8_TARGET_ARCH_ARM64)
  Simulator::EncodedCSignature sig =
      Simulator::EncodeSignature(m.call_descriptor());
  if (sig.bitfield != 0) {
    m.main_isolate()
        ->CurrentPerIsolateThreadData()
        ->simulator()
        ->AddSignatureForTarget(func_address, sig);
  }
#endif

  Node* function = m.ExternalConstant(ref);
  m.Return(
      m.CallCFunction(function, MachineType::Int64(),
                      std::make_pair(MachineType::Int64(), m.Parameter(0)),
                      std::make_pair(MachineType::Float64(), m.Parameter(1)),
                      std::make_pair(MachineType::Int64(), m.Parameter(2)),
                      std::make_pair(MachineType::Float64(), m.Parameter(3)),
                      std::make_pair(MachineType::Int64(), m.Parameter(4)),
                      std::make_pair(MachineType::Float64(), m.Parameter(5)),
                      std::make_pair(MachineType::Int64(), m.Parameter(6)),
                      std::make_pair(MachineType::Float64(), m.Parameter(7)),
                      std::make_pair(MachineType::Int64(), m.Parameter(8)),
                      std::make_pair(MachineType::Float64(), m.Parameter(9)),
                      std::make_pair(MachineType::Int64(), m.Parameter(10))));

  int64_t c = m.Call(static_cast<int64_t>(0), 1.5, static_cast<int64_t>(2), 3.5,
                     static_cast<int64_t>(4), 5.5, static_cast<int64_t>(6), 7.5,
                     static_cast<int64_t>(8), 9.5, static_cast<int64_t>(10));
  CHECK_EQ(c, 42);
}

int64_t func_mixed_double_int(double d0, double d1, double d2, double d3,
                              double d4, double d5, double d6, double d7,
                              double d8, double d9, int64_t i0, int64_t i1,
                              int64_t i2, int64_t i3, int64_t i4, int64_t i5,
                              int64_t i6, int64_t i7, int64_t i8, int64_t i9) {
  CHECK_EQ(d0, 0.5);
  CHECK_EQ(d1, 1.5);
  CHECK_EQ(d2, 2.5);
  CHECK_EQ(d3, 3.5);
  CHECK_EQ(d4, 4.5);
  CHECK_EQ(d5, 5.5);
  CHECK_EQ(d6, 6.5);
  CHECK_EQ(d7, 7.5);
  CHECK_EQ(d8, 8.5);
  CHECK_EQ(d9, 9.5);
  CHECK_EQ(i0, 0);
  CHECK_EQ(i1, 1);
  CHECK_EQ(i2, 2);
  CHECK_EQ(i3, 3);
  CHECK_EQ(i4, 4);
  CHECK_EQ(i5, 5);
  CHECK_EQ(i6, 6);
  CHECK_EQ(i7, 7);
  CHECK_EQ(i8, 8);
  CHECK_EQ(i9, 9);

  return 42;
}

TEST(RunCallWithMixedSignatureDoubleInt) {
  RawMachineAssemblerTester<int64_t> m(
      MachineType::Float64(), MachineType::Float64(), MachineType::Float64(),
      MachineType::Float64(), MachineType::Float64(), MachineType::Float64(),
      MachineType::Float64(), MachineType::Float64(), MachineType::Float64(),
      MachineType::Float64(), MachineType::Int64(), MachineType::Int64(),
      MachineType::Int64(), MachineType::Int64(), MachineType::Int64(),
      MachineType::Int64(), MachineType::Int64(), MachineType::Int64(),
      MachineType::Int64(), MachineType::Int64());
  Address func_address = FUNCTION_ADDR(&func_mixed_double_int);
  ExternalReference::Type func_type = ExternalReference::BUILTIN_CALL;
  ApiFunction func(func_address);
  ExternalReference ref = ExternalReference::Create(&func, func_type);

#if defined(USE_SIMULATOR) && defined(V8_TARGET_ARCH_ARM64)
  Simulator::EncodedCSignature sig =
      Simulator::EncodeSignature(m.call_descriptor());
  if (sig.bitfield != 0) {
    m.main_isolate()
        ->CurrentPerIsolateThreadData()
        ->simulator()
        ->AddSignatureForTarget(func_address, sig);
  }
#endif

  Node* function = m.ExternalConstant(ref);
  m.Return(m.CallCFunction(
      function, MachineType::Int64(),
      std::make_pair(MachineType::Float64(), m.Float64Constant(0.5)),
      std::make_pair(MachineType::Float64(), m.Float64Constant(1.5)),
      std::make_pair(MachineType::Float64(), m.Float64Constant(2.5)),
      std::make_pair(MachineType::Float64(), m.Float64Constant(3.5)),
      std::make_pair(MachineType::Float64(), m.Float64Constant(4.5)),
      std::make_pair(MachineType::Float64(), m.Float64Constant(5.5)),
      std::make_pair(MachineType::Float64(), m.Float64Constant(6.5)),
      std::make_pair(MachineType::Float64(), m.Float64Constant(7.5)),
      std::make_pair(MachineType::Float64(), m.Float64Constant(8.5)),
      std::make_pair(MachineType::Float64(), m.Float64Constant(9.5)),
      std::make_pair(MachineType::Int64(), m.Int64Constant(0)),
      std::make_pair(MachineType::Int64(), m.Int64Constant(1)),
      std::make_pair(MachineType::Int64(), m.Int64Constant(2)),
      std::make_pair(MachineType::Int64(), m.Int64Constant(3)),
      std::make_pair(MachineType::Int64(), m.Int64Constant(4)),
      std::make_pair(MachineType::Int64(), m.Int64Constant(5)),
      std::make_pair(MachineType::Int64(), m.Int64Constant(6)),
      std::make_pair(MachineType::Int64(), m.Int64Constant(7)),
      std::make_pair(MachineType::Int64(), m.Int64Constant(8)),
      std::make_pair(MachineType::Int64(), m.Int64Constant(9))));
  int64_t c = m.Call();
  CHECK_EQ(c, 42);
}

double func_only_double(double d0, double d1, double d2, double d3, double d4,
                        double d5, double d6, double d7, double d8, double d9) {
  CHECK_EQ(d0, 0.5);
  CHECK_EQ(d1, 1.5);
  CHECK_EQ(d2, 2.5);
  CHECK_EQ(d3, 3.5);
  CHECK_EQ(d4, 4.5);
  CHECK_EQ(d5, 5.5);
  CHECK_EQ(d6, 6.5);
  CHECK_EQ(d7, 7.5);
  CHECK_EQ(d8, 8.5);
  CHECK_EQ(d9, 9.5);

  return 3.14;
}

TEST(RunCallWithMixedSignatureOnlyDouble) {
  RawMachineAssemblerTester<double> m(
      MachineType::Float64(), MachineType::Float64(), MachineType::Float64(),
      MachineType::Float64(), MachineType::Float64(), MachineType::Float64(),
      MachineType::Float64(), MachineType::Float64(), MachineType::Float64(),
      MachineType::Float64());
  Address func_address = FUNCTION_ADDR(&func_only_double);
  ExternalReference::Type func_type = ExternalReference::BUILTIN_CALL;
  ApiFunction func(func_address);
  ExternalReference ref = ExternalReference::Create(&func, func_type);

#if defined(USE_SIMULATOR) && defined(V8_TARGET_ARCH_ARM64)
  Simulator::EncodedCSignature sig =
      Simulator::EncodeSignature(m.call_descriptor());
  if (sig.bitfield != 0) {
    m.main_isolate()
        ->CurrentPerIsolateThreadData()
        ->simulator()
        ->AddSignatureForTarget(func_address, sig);
  }
#endif

  Node* function = m.ExternalConstant(ref);
  m.Return(
      m.CallCFunction(function, MachineType::Float64(),
                      std::make_pair(MachineType::Float64(), m.Parameter(0)),
                      std::make_pair(MachineType::Float64(), m.Parameter(1)),
                      std::make_pair(MachineType::Float64(), m.Parameter(2)),
                      std::make_pair(MachineType::Float64(), m.Parameter(3)),
                      std::make_pair(MachineType::Float64(), m.Parameter(4)),
                      std::make_pair(MachineType::Float64(), m.Parameter(5)),
                      std::make_pair(MachineType::Float64(), m.Parameter(6)),
                      std::make_pair(MachineType::Float64(), m.Parameter(7)),
                      std::make_pair(MachineType::Float64(), m.Parameter(8)),
                      std::make_pair(MachineType::Float64(), m.Parameter(9))));

  double c = m.Call(0.5, 1.5, 2.5, 3.5, 4.5, 5.5, 6.5, 7.5, 8.5, 9.5);
  CHECK_EQ(c, 3.14);
}

int64_t func_only_int(int64_t i0, int64_t i1, int64_t i2, int64_t i3,
                      int64_t i4, int64_t i5, int64_t i6, int64_t i7,
                      int64_t i8, int64_t i9) {
  CHECK_EQ(i0, 0);
  CHECK_EQ(i1, 1);
  CHECK_EQ(i2, 2);
  CHECK_EQ(i3, 3);
  CHECK_EQ(i4, 4);
  CHECK_EQ(i5, 5);
  CHECK_EQ(i6, 6);
  CHECK_EQ(i7, 7);
  CHECK_EQ(i8, 8);
  CHECK_EQ(i9, 9);

  return 42;
}

TEST(RunCallWithMixedSignatureOnlyInt) {
  RawMachineAssemblerTester<int64_t> m(
      MachineType::Int64(), MachineType::Int64(), MachineType::Int64(),
      MachineType::Int64(), MachineType::Int64(), MachineType::Int64(),
      MachineType::Int64(), MachineType::Int64(), MachineType::Int64(),
      MachineType::Int64());
  Address func_address = FUNCTION_ADDR(&func_only_int);
  ExternalReference::Type func_type = ExternalReference::BUILTIN_CALL;
  ApiFunction func(func_address);
  ExternalReference ref = ExternalReference::Create(&func, func_type);

  Node* function = m.ExternalConstant(ref);
  m.Return(
      m.CallCFunction(function, MachineType::Int64(),
                      std::make_pair(MachineType::Int64(), m.Parameter(0)),
                      std::make_pair(MachineType::Int64(), m.Parameter(1)),
                      std::make_pair(MachineType::Int64(), m.Parameter(2)),
                      std::make_pair(MachineType::Int64(), m.Parameter(3)),
                      std::make_pair(MachineType::Int64(), m.Parameter(4)),
                      std::make_pair(MachineType::Int64(), m.Parameter(5)),
                      std::make_pair(MachineType::Int64(), m.Parameter(6)),
                      std::make_pair(MachineType::Int64(), m.Parameter(7)),
                      std::make_pair(MachineType::Int64(), m.Parameter(8)),
                      std::make_pair(MachineType::Int64(), m.Parameter(9))));

  int64_t c = m.Call(static_cast<int64_t>(0), static_cast<int64_t>(1),
                     static_cast<int64_t>(2), static_cast<int64_t>(3),
                     static_cast<int64_t>(4), static_cast<int64_t>(5),
                     static_cast<int64_t>(6), static_cast<int64_t>(7),
                     static_cast<int64_t>(8), static_cast<int64_t>(9));
  CHECK_EQ(c, 42);
}
#endif  // V8_ENABLE_FP_PARAMS_IN_C_LINKAGE

}  // namespace compiler
}  // namespace internal
}  // namespace v8
