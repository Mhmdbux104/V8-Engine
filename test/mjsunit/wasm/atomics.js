// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-wasm-threads

load("test/mjsunit/wasm/wasm-constants.js");
load("test/mjsunit/wasm/wasm-module-builder.js");

function VerifyBoundsCheck(buffer, funcs, memtype_sizes, max) {
  kPageSize = 65536
  // Test out of bounds at boundary
  for (j = 0; j < funcs.length; j++) {
    for (i = buffer.byteLength - memtype_sizes[j] + 1;
         i < buffer.byteLength + memtype_sizes[j] + 4; i++) {
      assertTraps(kTrapMemOutOfBounds, () => funcs[j](i, 5));
    }
    // Test out of bounds at ~maximum
    assertTraps(kTrapMemOutOfBounds, () =>
        funcs[j]((max + 1) * kPageSize, 5));
  }
}

(function TestAtomicAdd() {
  print("TestAtomicAdd");
  let memory = new WebAssembly.Memory({initial: 1, maximum: 10, shared: true});
  let builder = new WasmModuleBuilder();
  builder.addImportedMemory("m", "imported_mem");
  builder.addFunction("atomic_add", kSig_i_ii)
    .addBody([
      kExprGetLocal, 0,
      kExprGetLocal, 1,
      kAtomicPrefix,
      kExprI32AtomicAdd])
    .exportAs("atomic_add");
  builder.addFunction("atomic_add_16", kSig_i_ii)
    .addBody([
      kExprGetLocal, 0,
      kExprGetLocal, 1,
      kAtomicPrefix,
      kExprI32AtomicAdd16U])
    .exportAs("atomic_add_16");
  builder.addFunction("atomic_add_8", kSig_i_ii)
    .addBody([
      kExprGetLocal, 0,
      kExprGetLocal, 1,
      kAtomicPrefix,
      kExprI32AtomicAdd8U])
    .exportAs("atomic_add_8");

  // Instantiate module, get function exports
  let module = new WebAssembly.Module(builder.toBuffer());
  let instance = (new WebAssembly.Instance(module,
        {m: {imported_mem: memory}}));

  var adds = [], memtype_sizes = [];
  adds[0] = instance.exports.atomic_add; memtype_sizes[0] = 4;
  adds[1] = instance.exports.atomic_add_8; memtype_sizes[1] = 1;
  adds[2] = instance.exports.atomic_add_16; memtype_sizes[2] = 2;

  // 32-bit Add
  let i32 = new Uint32Array(memory.buffer);
  for (i = 0; i < i32.length; i++) {
    i32[i] = i;
    assertEquals(i, adds[0](i * memtype_sizes[0], 0xACEDACED));
    assertEquals(i + 0xACEDACED, i32[i]);
  }

  // 8-bit Add
  let i8 = new Uint8Array(memory.buffer);
  for (i = 0; i < i8.length; i++) {
    i8[i] = 0x11;
    assertEquals(0x11, adds[1](i, 0xee));
    assertEquals(0x11 + 0xee, i8[i]);
  }

  // 16-bit Add
  let i16 = new Uint16Array(memory.buffer);
  for (i = 0; i < i16.length; i++) {
    i16[i] = i;
    assertEquals(i, adds[2](i*memtype_sizes[2], 0x1234));
    assertEquals(i + 0x1234, i16[i]);
  }

  VerifyBoundsCheck(memory.buffer, adds, memtype_sizes, 10);
})();

(function TestAtomicSub() {
  print("TestAtomicSub");
  let memory = new WebAssembly.Memory({initial: 5, maximum: 20, shared: true});
  let builder = new WasmModuleBuilder();
  builder.addImportedMemory("m", "imported_mem");
  builder.addFunction("atomic_sub", kSig_i_ii)
    .addBody([
      kExprGetLocal, 0,
      kExprGetLocal, 1,
      kAtomicPrefix,
      kExprI32AtomicSub])
    .exportAs("atomic_sub");
  builder.addFunction("atomic_sub_16", kSig_i_ii)
    .addBody([
      kExprGetLocal, 0,
      kExprGetLocal, 1,
      kAtomicPrefix,
      kExprI32AtomicSub16U])
    .exportAs("atomic_sub_16");
  builder.addFunction("atomic_sub_8", kSig_i_ii)
    .addBody([
      kExprGetLocal, 0,
      kExprGetLocal, 1,
      kAtomicPrefix,
      kExprI32AtomicSub8U])
    .exportAs("atomic_sub_8");

  let module = new WebAssembly.Module(builder.toBuffer());
  let instance = (new WebAssembly.Instance(module,
        {m: {imported_mem: memory}}));

  var subs = [], memtype_sizes = [];
  subs[0] = instance.exports.atomic_sub; memtype_sizes[0] = 4;
  subs[1] = instance.exports.atomic_sub_8; memtype_sizes[1] = 1;
  subs[2] = instance.exports.atomic_sub_16; memtype_sizes[2] = 2;

  // 32-bit Sub
  let i32 = new Uint32Array(memory.buffer);
  for (i = 0; i < i32.length; i++) {
    i32[i] = i32.length;
    assertEquals(i32.length, subs[0](i * memtype_sizes[0], i));
    assertEquals(i32.length - i, i32[i]);
  }

  // 8-bit Sub
  let i8 = new Uint8Array(memory.buffer);
  for (i = 0; i < i8.length; i++) {
    i8[i] = 0xff;
    assertEquals(0xff, subs[1](i, i % 0xff));
    assertEquals(0xff - i % 0xff, i8[i]);
  }

  // 16-bit Sub
  let i16 = new Uint16Array(memory.buffer);
  for (i = 0; i < i16.length; i++) {
    i16[i] = 0xffff;
    assertEquals(0xffff, subs[2](i * memtype_sizes[2], 0x1234));
    assertEquals(0xffff - 0x1234, i16[i]);
  }

  VerifyBoundsCheck(memory.buffer, subs, memtype_sizes, 10);

})();
