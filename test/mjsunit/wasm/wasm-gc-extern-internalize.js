// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-wasm-gc
// FIXME(mliedtke): Run with and without --no-liftoff --wasm-gc-js-interop

d8.file.execute('test/mjsunit/wasm/wasm-module-builder.js');

let instance = (() => {
  let builder = new WasmModuleBuilder();
  let struct = builder.addStruct([makeField(kWasmI32, true)]);

  builder.addFunction('struct_producer', makeSig([kWasmI32], [kWasmDataRef]))
    .addBody([
      kExprLocalGet, 0,
      kGCPrefix, kExprStructNew, struct])
    .exportFunc();

  builder.addFunction('struct_consumer', makeSig([kWasmExternRef], [kWasmI32, kWasmI32]))
    .addBody([
      kExprLocalGet, 0,
      kExprRefIsNull,
      kExprBlock, kWasmVoid,
        kExprLocalGet, 0,
        kGCPrefix, kExprExternInternalize,
        kExprBrOnNull, 0,
        kGCPrefix, kExprRefAsData,
        kGCPrefix, kExprRefCastStatic, struct,
        kGCPrefix, kExprStructGet, struct, 0, // value
        kExprI32Const, 0, // isNull
        kExprReturn,
      kExprEnd,
      kExprDrop,
      kExprI32Const, 0, // value (placeholder)
      kExprI32Const, 1, // isNull
    ])
    .exportFunc();

  return builder.instantiate({});
})();

assertEquals([0, 1], instance.exports.struct_consumer(null));
struct42 = instance.exports.struct_producer(42);
assertEquals([42, 0], instance.exports.struct_consumer(struct42));
struct11 = instance.exports.struct_producer(11);
assertEquals([11, 0], instance.exports.struct_consumer(struct11));
assertTraps(kTrapIllegalCast, () => instance.exports.struct_consumer({}));
