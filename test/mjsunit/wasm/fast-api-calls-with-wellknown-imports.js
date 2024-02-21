// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --turbo-fast-api-calls --expose-fast-api --no-liftoff --wasm-fast-api

load('test/mjsunit/wasm/wasm-module-builder.js');

const iterations = 10;
// const iterations = 1000_000_000;

(function TestFastApiCallFromWasm() {
  const fast_c_api = new d8.test.FastCAPI();
  const boundImport = Function.prototype.call.bind(fast_c_api.add_all);

  const builder = new WasmModuleBuilder();
  const sig = makeSig(
      [
        kWasmExternRef, kWasmI32, kWasmI32, kWasmI32, kWasmI64, kWasmI64,
        kWasmF32, kWasmF64
      ],
      [kWasmF64],
  );
  const imp_index = builder.addImport('mod', 'foo', sig);
  builder.addFunction('main', sig)
      .addBody([
        kExprLocalGet, 0, // receiver
        kExprLocalGet, 1, // fallback
        kExprLocalGet, 2, // param int32
        kExprLocalGet, 3, // param uint32
        kExprLocalGet, 4, // param int64
        kExprLocalGet, 5, // param uint64
        kExprLocalGet, 6, // param float32
        kExprLocalGet, 7, // param float64
        kExprCallFunction, imp_index
      ])
      .exportFunc();

  const instance = builder.instantiate({'mod': {'foo': boundImport}});

  const fallback = true;
  instance.exports.main(fast_c_api, !fallback, 1, 2, 3n, 4n, 5, 6);
  instance.exports.main(fast_c_api, fallback, 1, 2, 3n, 4n, 5, 6);
  assertThrows(
      _ => instance.exports.main(12, false, 1, 2, 3n, 4n, 5, 6), TypeError);
  assertThrows(
      _ => instance.exports.main({}, false, 1, 2, 3n, 4n, 5, 6), TypeError);
})();

function measure(label, target) {
  console.log("Start measuring", label);
  let start = performance.now();
  target();
  let end = performance.now();
  console.log(label, (end - start));
}

(function measureJavaScript() {
  const fast_c_api = new d8.test.FastCAPI();
  measure("Pure JavaScript loop:", () => {
    for (let i = 0; i < iterations; ++i) {
      fast_c_api.add_all(false, 1, 2, 3, 4, 5, 6);
    }
  });
})();

(function measureWebAssembly1() {
  const builder = new WasmModuleBuilder();
  builder.addTable(kWasmExternRef, 1);
  builder.addExportOfKind("table", kExternalTable, 0);
  const sig = makeSig(
    [
      kWasmExternRef, kWasmI32, kWasmI32, kWasmI32, kWasmI64, kWasmI64,
      kWasmF32, kWasmF64
    ],
    [kWasmF64],
  );
  builder.addImport("mod", "api", sig);
  builder.addImport("mod", "print", kSig_v_i);
  builder.addFunction("main", kSig_v_v).addLocals(kWasmI32, 1).addBody([
      kExprI32Const, ...wasmSignedLeb(iterations),
      kExprLocalSet, 0,
    ...[kExprLoop, kWasmVoid,
      ...[
        kExprI32Const, 0,
        kExprTableGet, 0,
        kExprI32Const, 0, // fallback
        kExprI32Const, 1,
        kExprI32Const, 2,
        kExprI64Const, 3,
        kExprI64Const, 4,
        ...wasmF32Const(5),
        ...wasmF64Const(6),
        kExprCallFunction, 0,
        kExprDrop,
      ],
      kExprLocalGet, 0,
      kExprI32Const, 1,
      kExprI32Sub,
      kExprLocalSet, 0,
      kExprLocalGet, 0,
      kExprBrIf, 0,
      kExprEnd]
  ]).exportFunc();

  const fast_c_api = new d8.test.FastCAPI();
  const boundImport = Function.prototype.call.bind(fast_c_api.add_all);
  const instance = builder.instantiate(
      {mod: {api: boundImport, print: (a) => console.log(a)}});
  instance.exports.table.set(0, fast_c_api);
  measure("WebAssembly, table.get in the loop:", instance.exports.main);
})();

(function measureWebAssembly2() {
  const builder = new WasmModuleBuilder();
  builder.addTable(kWasmExternRef, 1);
  builder.addExportOfKind("table", kExternalTable, 0);
  const sig = makeSig(
    [
      kWasmExternRef, kWasmI32, kWasmI32, kWasmI32, kWasmI64, kWasmI64,
      kWasmF32, kWasmF64
    ],
    [kWasmF64],
  );
  builder.addImport("mod", "api", sig);
  builder.addFunction("main", kSig_v_v).addLocals(kWasmI32, 1)
     .addLocals(kWasmExternRef, 1).addBody([
      kExprI32Const, ...wasmSignedLeb(iterations),
      kExprLocalSet, 0,
      kExprI32Const, 0,
      kExprTableGet, 0,
      kExprLocalSet, 1,
    ...[kExprLoop, kWasmVoid,
      ...[
        kExprLocalGet, 1,
        kExprI32Const, 0, // fallback
        kExprI32Const, 1,
        kExprI32Const, 2,
        kExprI64Const, 3,
        kExprI64Const, 4,
        ...wasmF32Const(5),
        ...wasmF64Const(6),
        kExprCallFunction, 0,
        kExprDrop,
      ],
      kExprLocalGet, 0,
      kExprI32Const, 1,
      kExprI32Sub,
      kExprLocalSet, 0,
      kExprLocalGet, 0,
      kExprBrIf, 0,
      kExprEnd]
  ]).exportFunc();

  const fast_c_api = new d8.test.FastCAPI();
  const boundImport = Function.prototype.call.bind(fast_c_api.add_all);
  const instance = builder.instantiate({mod: {api: boundImport}});
  instance.exports.table.set(0, fast_c_api);
  measure("WebAssembly, table.get outside the loop:", instance.exports.main);
})();

(function TestTaggedParam() {
  const fast_c_api = new d8.test.FastCAPI();
  const boundImport =
      Function.prototype.call.bind(fast_c_api.is_fast_c_api_object);

  const builder = new WasmModuleBuilder();
  const sig = makeSig(
      [kWasmExternRef, kWasmI32, kWasmExternRef],
      [kWasmI32],
  );
  const imp_index = builder.addImport('mod', 'foo', sig);
  builder.addFunction('main', sig)
      .addBody([
        kExprLocalGet, 0, // receiver
        kExprLocalGet, 1, // fallback
        kExprLocalGet, 2, // param
        kExprCallFunction, imp_index
      ])
      .exportFunc();

  const instance = builder.instantiate({'mod': {'foo': boundImport}});

  const fallback = true;
  assertEquals(1, instance.exports.main(fast_c_api, !fallback, fast_c_api));
  assertEquals(1, instance.exports.main(fast_c_api, fallback, fast_c_api));
  assertEquals(0, instance.exports.main(fast_c_api, !fallback, {}));
  assertEquals(0, instance.exports.main(fast_c_api, fallback, {}));
  assertEquals(0, instance.exports.main(fast_c_api, !fallback, 16));
  assertEquals(0, instance.exports.main(fast_c_api, fallback, 16));
})();
