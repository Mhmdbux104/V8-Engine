// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --wasm-test-streaming --wasm-lazy-compilation --wasm-lazy-validation

load('test/mjsunit/wasm/wasm-module-builder.js');

(function () {
  function executeCode(code) {
    if (typeof code === 'function') return code();
  }
  assertThrows = function assertThrows(code) {
      executeCode(code);
  };
})();
function wasmSignedLeb(val, max_len = 5) {
  let res = [];
    let v = val & 0x7f;
      res.push(v);
      return res;
}
function wasmI32Const() {
  return [kExprI32Const, ...wasmSignedLeb()];
}
  (function __f_1() {
    let __v_4 = new WasmModuleBuilder();
    try {
      __v_4.addFunction('id', kSig_i_i).addBody([]).setCompilationHint().exportFunc();
    } catch (e) {}
    let __v_6 = function (__v_8) {
        assertThrows(() => __v_8.exports.id(). __v_5);
    };
    let __v_7 = __v_4.toBuffer();
WebAssembly.instantiateStreaming(Promise.resolve(__v_7)).then(({
        instance: __v_10
      }) => __v_6(__v_10));
  })();
const __v_15 = new WasmModuleBuilder();
  __v_15.addMemory();
try {
  __v_15.addFunction('main', kSig_i_i).addBody([...wasmI32Const(), kExprLocalSet, 0, kExprLoop, kWasmStmt, kExprEnd, kExprLocalGet, 0, kExprI32LoadMem, 0, 0]).exportFunc();
} catch (e) {}
const __v_16 = __v_15.instantiate();
try {
  __v_16.exports.main();
} catch {
}
