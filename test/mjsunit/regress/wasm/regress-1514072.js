// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --wasm-staging

d8.file.execute('test/mjsunit/wasm/wasm-module-builder.js');

const builder = new WasmModuleBuilder();
builder.addStruct([]);
builder.addArray(kWasmI32, true);
// Generate function 1 (out of 1).
builder.addFunction(undefined, makeSig([kWasmI32, kWasmI32, kWasmI32], [kWasmI32]))
  .addBodyWithEnd([
// signature: i_iii
// body:
kExprLoop, 0x7f,  // loop @1 i32
  kExprLoop, 0x7f,  // loop @3 i32
    kExprLoop, 0x7f,  // loop @5 i32
      kExprLoop, 0x7f,  // loop @7 i32
        kExprI32Const, 0x11,  // i32.const
        kExprRefNull, 0x6f,  // ref.null
        kGCPrefix, kExprAnyConvertExtern,  // any.convert_extern
        kGCPrefix, kExprRefCastNull, 0x01,  // ref.cast null
        kExprI32Const, 0x12,  // i32.const
        kExprI32Const, 0x13,  // i32.const
        kGCPrefix, kExprArraySet, 0x01,  // array.set
        kExprI32Const, 0x14,  // i32.const
        kExprI32Const, 0x15,  // i32.const
        kExprCallFunction, 0x00,  // call function #0: i_iii
        kExprLocalSet, 0x02,  // local.set
        kExprRefNull, 0x02,  // ref.null
        kGCPrefix, kExprRefCastNull, 0x02,  // ref.cast null
        kExprBrOnNull, 0x01,  // br_on_null
        kExprDrop,  // drop
        kExprRefNull, 0x6e,  // ref.null
        kExprBrOnNull, 0x02,  // br_on_null
        kExprDrop,  // drop
        kExprRefNull, 0x6e,  // ref.null
        kExprBrOnNull, 0x03,  // br_on_null
        kExprDrop,  // drop
        kExprBr, 0x01,  // br
        kExprEnd,  // end @115
      kExprEnd,  // end @116
    kExprEnd,  // end @117
  kExprEnd,  // end @118
kExprEnd,  // end @119
]);
builder.addExport('main', 0);
const instance = builder.instantiate();
try {
  print(instance.exports.main(1, 2, 3));
} catch (e) {
  print('caught exception', e);
}
