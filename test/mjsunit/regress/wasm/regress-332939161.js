// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --wasm-memory64-trap-handling --experimental-wasm-memory64

d8.file.execute('test/mjsunit/wasm/wasm-module-builder.js');

(function testMemory64TrapHandlingLargeAddress() {
    const builder = new WasmModuleBuilder();
    let memory = builder.addMemory64(1, 1);
    builder.addFunction('load64', kSig_i_l).addBody(
      [kExprLocalGet, 0, kExprI32LoadMem, 0x40, memory, 0]).exportFunc();
    const instance = builder.instantiate();
    load64 = instance.exports.load64;
    const huge_address = 1n << 50n;
    assertTraps(kTrapMemOutOfBounds, () => load64(huge_address));
})();
