// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

function Module(global, env, buffer) {
  "use asm";
  var HEAPF64 = new global.Float64Array(buffer);
  var Math_fround = global.Math.fround;
  function main() {
    HEAPF64[0] = Math_fround(+HEAPF64[0]);
  }
  return {main: main};
};
let buffer = new ArrayBuffer(16*1024*1024);
let module = Module(this, undefined, buffer);
let view = new Float64Array(buffer);
assertEquals(view[0] = 2.3, view[0]);
module.main();
assertTrue(%IsAsmWasmCode(Module));
assertEquals(Math.fround(2.3), view[0]);
