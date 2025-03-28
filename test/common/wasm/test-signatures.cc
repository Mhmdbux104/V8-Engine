// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "test-signatures.h"

#include "src/codegen/signature.h"
#include "src/wasm/value-type.h"
#include "src/wasm/wasm-opcodes.h"

namespace v8::internal::wasm {

// A helper class with many useful signatures in order to simplify tests.
#define SIG_DEF(name, Maker, ...)          \
  FunctionSig* TestSignatures::name() {    \
    static auto kSig = Maker(__VA_ARGS__); \
    return &kSig;                          \
  }

// Empty signature.
FunctionSig* TestSignatures::v_v() {
  static FixedSizeSignature<ValueType, 0, 0> kSig;
  return &kSig;
}

// Signatures with no return value.
SIG_DEF(v_i, MakeSigNoReturn, kWasmI32)
SIG_DEF(v_ii, MakeSigNoReturn, kWasmI32, kWasmI32)
SIG_DEF(v_iii, MakeSigNoReturn, kWasmI32, kWasmI32, kWasmI32)
SIG_DEF(v_a, MakeSigNoReturn, kWasmExternRef)
SIG_DEF(v_c, MakeSigNoReturn, kWasmFuncRef)
SIG_DEF(v_d, MakeSigNoReturn, kWasmF64)

// Returning one i32 value.
SIG_DEF(i_v, MakeSig1Return, kWasmI32)
SIG_DEF(i_i, MakeSig1Return, kWasmI32, kWasmI32)
SIG_DEF(i_ii, MakeSig1Return, kWasmI32, kWasmI32, kWasmI32)
SIG_DEF(i_iii, MakeSig1Return, kWasmI32, kWasmI32, kWasmI32, kWasmI32)
SIG_DEF(i_f, MakeSig1Return, kWasmI32, kWasmF32)
SIG_DEF(i_ff, MakeSig1Return, kWasmI32, kWasmF32, kWasmF32)
SIG_DEF(i_d, MakeSig1Return, kWasmI32, kWasmF64)
SIG_DEF(i_dd, MakeSig1Return, kWasmI32, kWasmF64, kWasmF64)
SIG_DEF(i_ll, MakeSig1Return, kWasmI32, kWasmI64, kWasmI64)
SIG_DEF(i_a, MakeSig1Return, kWasmI32, kWasmExternRef)
SIG_DEF(i_aa, MakeSig1Return, kWasmI32, kWasmExternRef, kWasmExternRef)
SIG_DEF(i_c, MakeSig1Return, kWasmI32, kWasmFuncRef)
SIG_DEF(i_s, MakeSig1Return, kWasmI32, kWasmS128)

// Returning one i64 value.
SIG_DEF(l_v, MakeSig1Return, kWasmI64)
SIG_DEF(l_a, MakeSig1Return, kWasmI64, kWasmExternRef)
SIG_DEF(l_c, MakeSig1Return, kWasmI64, kWasmFuncRef)
SIG_DEF(l_l, MakeSig1Return, kWasmI64, kWasmI64)
SIG_DEF(l_ll, MakeSig1Return, kWasmI64, kWasmI64, kWasmI64)

// Returning one f32 value.
SIG_DEF(f_f, MakeSig1Return, kWasmF32, kWasmF32)
SIG_DEF(f_ff, MakeSig1Return, kWasmF32, kWasmF32, kWasmF32)

// Returning one f64 value.
SIG_DEF(d_d, MakeSig1Return, kWasmF64, kWasmF64)
SIG_DEF(d_dd, MakeSig1Return, kWasmF64, kWasmF64, kWasmF64)

// Returning other values.
SIG_DEF(a_v, MakeSig1Return, kWasmExternRef)
SIG_DEF(c_v, MakeSig1Return, kWasmFuncRef)
SIG_DEF(a_a, MakeSig1Return, kWasmExternRef, kWasmExternRef)
SIG_DEF(c_c, MakeSig1Return, kWasmFuncRef, kWasmFuncRef)
SIG_DEF(s_i, MakeSig1Return, kWasmS128, kWasmI32)
SIG_DEF(s_s, MakeSig1Return, kWasmS128, kWasmS128)
SIG_DEF(s_ss, MakeSig1Return, kWasmS128, kWasmS128, kWasmS128)

// Multi-return.
FunctionSig* TestSignatures::ii_v() {
  static auto kSig = FixedSizeSignature<ValueType>::Returns(kWasmI32, kWasmI32);
  return &kSig;
}
FunctionSig* TestSignatures::iii_v() {
  static auto kSig =
      FixedSizeSignature<ValueType>::Returns(kWasmI32, kWasmI32, kWasmI32);
  return &kSig;
}

FunctionSig* TestSignatures::many(Zone* zone, ValueType ret, ValueType param,
                                  int count) {
  FunctionSig::Builder builder(zone, ret == kWasmVoid ? 0 : 1, count);
  if (ret != kWasmVoid) builder.AddReturn(ret);
  for (int i = 0; i < count; i++) {
    builder.AddParam(param);
  }
  return builder.Get();
}

}  // namespace v8::internal::wasm
