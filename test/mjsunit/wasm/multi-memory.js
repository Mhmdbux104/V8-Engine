// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-wasm-multi-memory

d8.file.execute("test/mjsunit/wasm/wasm-module-builder.js");

(function testBasicMultiMemory() {
  print(arguments.callee.name);
  const builder = new WasmModuleBuilder();
  builder.addMemory(1, 1);
  builder.addMemory(1, 1);
  builder.addFunction('load0', kSig_i_i)
      .addBody([kExprLocalGet, 0, kExprI32LoadMem, 0, 0])
      .exportFunc();
  builder.addFunction('load1', kSig_i_i)
      .addBody([kExprLocalGet, 0, kExprI32LoadMem, 0x40, 1, 0])
      .exportFunc();
  builder.addFunction('store0', kSig_v_ii)
      .addBody([kExprLocalGet, 1, kExprLocalGet, 0, kExprI32StoreMem, 0, 0])
      .exportFunc();
  builder.addFunction('store1', kSig_v_ii)
      .addBody(
          [kExprLocalGet, 1, kExprLocalGet, 0, kExprI32StoreMem, 0x40, 1, 0])
      .exportFunc();

  const module = builder.instantiate();

  const load0 = offset => module.exports.load0(offset);
  const load1 = offset => module.exports.load1(offset);
  const store0 = (value, offset) =>  module.exports.store0(value, offset);
  const store1 = (value, offset) =>  module.exports.store1(value, offset);

  assertEquals(0, load0(0));
  assertEquals(0, load1(0));

  store0(47, 0);
  assertEquals(47, load0(0));
  assertEquals(0, load1(0));

  store1(11, 0);
  assertEquals(47, load0(0));
  assertEquals(11, load1(0));

  store1(22, 1);
  assertEquals(47, load0(0));
  assertEquals(22 , load1(1));
  // The 22 is in the second byte when loading from 0.
  assertEquals(22 * 256 + 11, load1(0));

  for (const offset of [-3, -1, kPageSize - 3, kPageSize - 1, kPageSize]) {
    assertTraps(kTrapMemOutOfBounds, () => load0(offset));
    assertTraps(kTrapMemOutOfBounds, () => load1(offset));
    assertTraps(kTrapMemOutOfBounds, () => store0(0, offset));
    assertTraps(kTrapMemOutOfBounds, () => store1(0, offset));
  }
})();
