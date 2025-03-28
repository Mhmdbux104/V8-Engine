// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef TEST_SIG_DECLNATURES_H
#define TEST_SIG_DECLNATURES_H

#include "src/codegen/signature.h"
#include "src/wasm/value-type.h"
#include "src/wasm/wasm-opcodes.h"

namespace v8::internal::wasm {

// A helper class with many useful signatures in order to simplify tests.
class TestSignatures {
 public:
#define SIG_DECL(name, ...) static FunctionSig* name();

  // Empty signature.
  static FunctionSig* v_v();

  // Signatures with no return value.
  SIG_DECL(v_i, MakeSigNoReturn, kWasmI32)
  SIG_DECL(v_ii, MakeSigNoReturn, kWasmI32, kWasmI32)
  SIG_DECL(v_iii, MakeSigNoReturn, kWasmI32, kWasmI32, kWasmI32)
  SIG_DECL(v_a, MakeSigNoReturn, kWasmExternRef)
  SIG_DECL(v_c, MakeSigNoReturn, kWasmFuncRef)
  SIG_DECL(v_d, MakeSigNoReturn, kWasmF64)

  // Returning one i32 value.
  SIG_DECL(i_v, MakeSig1Return, kWasmI32)
  SIG_DECL(i_i, MakeSig1Return, kWasmI32, kWasmI32)
  SIG_DECL(i_ii, MakeSig1Return, kWasmI32, kWasmI32, kWasmI32)
  SIG_DECL(i_iii, MakeSig1Return, kWasmI32, kWasmI32, kWasmI32, kWasmI32)
  SIG_DECL(i_f, MakeSig1Return, kWasmI32, kWasmF32)
  SIG_DECL(i_ff, MakeSig1Return, kWasmI32, kWasmF32, kWasmF32)
  SIG_DECL(i_d, MakeSig1Return, kWasmI32, kWasmF64)
  SIG_DECL(i_dd, MakeSig1Return, kWasmI32, kWasmF64, kWasmF64)
  SIG_DECL(i_ll, MakeSig1Return, kWasmI32, kWasmI64, kWasmI64)
  SIG_DECL(i_a, MakeSig1Return, kWasmI32, kWasmExternRef)
  SIG_DECL(i_aa, MakeSig1Return, kWasmI32, kWasmExternRef, kWasmExternRef)
  SIG_DECL(i_c, MakeSig1Return, kWasmI32, kWasmFuncRef)
  SIG_DECL(i_s, MakeSig1Return, kWasmI32, kWasmS128)

  // Returning one i64 value.
  SIG_DECL(l_v, MakeSig1Return, kWasmI64)
  SIG_DECL(l_a, MakeSig1Return, kWasmI64, kWasmExternRef)
  SIG_DECL(l_c, MakeSig1Return, kWasmI64, kWasmFuncRef)
  SIG_DECL(l_l, MakeSig1Return, kWasmI64, kWasmI64)
  SIG_DECL(l_ll, MakeSig1Return, kWasmI64, kWasmI64, kWasmI64)

  // Returning one f32 value.
  SIG_DECL(f_f, MakeSig1Return, kWasmF32, kWasmF32)
  SIG_DECL(f_ff, MakeSig1Return, kWasmF32, kWasmF32, kWasmF32)

  // Returning one f64 value.
  SIG_DECL(d_d, MakeSig1Return, kWasmF64, kWasmF64)
  SIG_DECL(d_dd, MakeSig1Return, kWasmF64, kWasmF64, kWasmF64)

  // Returning other values.
  SIG_DECL(a_v, MakeSig1Return, kWasmExternRef)
  SIG_DECL(c_v, MakeSig1Return, kWasmFuncRef)
  SIG_DECL(a_a, MakeSig1Return, kWasmExternRef, kWasmExternRef)
  SIG_DECL(c_c, MakeSig1Return, kWasmFuncRef, kWasmFuncRef)
  SIG_DECL(s_i, MakeSig1Return, kWasmS128, kWasmI32)
  SIG_DECL(s_s, MakeSig1Return, kWasmS128, kWasmS128)
  SIG_DECL(s_ss, MakeSig1Return, kWasmS128, kWasmS128, kWasmS128)

  // Multi-return.
  static FunctionSig* ii_v();
  static FunctionSig* iii_v();

  static FunctionSig* many(Zone* zone, ValueType ret, ValueType param,
                           int count);

 private:
  template <typename... ParamTypes>
  static FixedSizeSignature<ValueType, 0, sizeof...(ParamTypes)>
  MakeSigNoReturn(ParamTypes... param_types) {
    return FixedSizeSignature<ValueType>::Params(param_types...);
  }

  template <typename... ParamTypes>
  static FixedSizeSignature<ValueType, 1, sizeof...(ParamTypes)> MakeSig1Return(
      ValueType return_type, ParamTypes... param_types) {
    return FixedSizeSignature<ValueType>::Returns(return_type)
        .Params(param_types...);
  }
};

}  // namespace v8::internal::wasm

#endif  // TEST_SIG_DECLNATURES_H
