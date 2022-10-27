// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --expose-wasm --allow-natives-syntax

d8.file.execute("test/mjsunit/wasm/wasm-module-builder.js");

// Test that empty try/catch blocks work.
(function Regress1377816() {
  print(arguments.callee.name);
  let builder = new WasmModuleBuilder();
  let thrower_index = builder.addImport('mod', 'thrower', kSig_v_v);
  builder.addImportedMemory('mod', 'mem', 1);
  builder.addFunction('bad', kSig_i_v)
      .addBody([
        kExprI32Const, 0,
        kExprI32Const, 43,
        kExprI32StoreMem, 0, 0,
        kExprTry, kWasmVoid,
          kExprCallFunction, thrower_index,
        kExprCatchAll,
          kExprI32Const, 0,
          kExprI32Const, 42,
          kExprI32StoreMem, 0, 0,
        kExprEnd,
        kExprI32Const, 0,
        kExprI32LoadMem, 0, 0
      ]).exportFunc();
  sprays = [];
  function spray() {
    sprays.push(new WebAssembly.Memory({initial: 1, maximum: 65536}));
  }
  let mem = new WebAssembly.Memory({initial: 1, maximum: 65536});
  function thrower() {
    let sz = 65535;
    while (1) {
      try {
        mem.grow(sz);
        break;
      } catch {
        sz >>= 1;
      }
    }
    throw 'bleh';
  }
  let mod;
  let inst;
  function mkinst(thrower) {
    mem = new WebAssembly.Memory({initial: 1, maximum: 65536});
    inst = new WebAssembly.Instance(mod, {mod: {thrower: thrower, mem: mem}});
  }
  function mkmod() {
    mod = new WebAssembly.Module(builder.toBuffer());
    mkinst(function() {});
    for (let i = 0; i < 100000; i++)
      inst.exports.bad();
  }

  mkmod();
  while (true) {
    mkinst(thrower);
    if (inst.exports.bad() != 42) {
      console.log('bad ret');
      break;
    }
    spray();
  }

})();
