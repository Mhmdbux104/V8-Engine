// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-wasm-threads

load("test/mjsunit/wasm/wasm-constants.js");
load("test/mjsunit/wasm/wasm-module-builder.js");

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

  let add = builder.instantiate({m: {imported_mem: memory}}).exports.atomic_add;
  let add16 = builder.instantiate(
      {m: {imported_mem: memory}}).exports.atomic_add_16;
  let add8 = builder.instantiate(
      {m: {imported_mem: memory}}).exports.atomic_add_8;

  // 32-bit Add
  let i32 = new Uint32Array(memory.buffer);
  for (i = 0; i < i32.length; i++) {
    i32[i] = i;
    assertEquals(i, add(i*4, 0xACEDACED));
    assertEquals(i + 0xACEDACED, i32[i]);
  }

  // 16-bit Add
  let i16 = new Uint16Array(memory.buffer);
  for (i = 0; i < i16.length; i++) {
    i16[i] = i;
    assertEquals(i, add16(i*2, 0x1234));
    assertEquals(i + 0x1234, i16[i]);
  }

  // 8-bit Add
  let i8 = new Uint8Array(memory.buffer);
  for (i = 0; i < i8.length; i++) {
    i8[i] = 0x11;
    assertEquals(0x11, add8(i, 0xee));
    assertEquals(0x11 + 0xee, i8[i]);
  }

  // Test out of bounds at boundary
  for (i = i32.byteLength - 3; i < i32.byteLength + 3; i++) {
    assertTraps(kTrapMemOutOfBounds, () => add(i, 5));
  }
  for (i = i16.byteLength - 1; i < i16.byteLength + 3; i++) {
    assertTraps(kTrapMemOutOfBounds, () => add(i, 5));
  }
  for (i = i8.byteLength; i < i8.byteLength + 3; i++) {
    assertTraps(kTrapMemOutOfBounds, () => add(i, 5));
  }

  // Test out of bounds
  assertTraps(kTrapMemOutOfBounds, () => add(4*i32.byteLength, 5));
  assertTraps(kTrapMemOutOfBounds, () => add8(8*i16.byteLength, 5));
  assertTraps(kTrapMemOutOfBounds, () => add16(16*i8.byteLength, 5));
})();

(function TestAtomicSub() {
  print("TestAtomicSub");
  let memory = new WebAssembly.Memory({initial: 1, maximum: 10, shared: true});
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

  let sub = builder.instantiate({m: {imported_mem: memory}}).exports.atomic_sub;
  let sub16 = builder.instantiate(
      {m: {imported_mem: memory}}).exports.atomic_sub_16;
  let sub8 = builder.instantiate(
      {m: {imported_mem: memory}}).exports.atomic_sub_8;
  let kPageSize = 65536;

  // 32-bit Sub
  let i32 = new Uint32Array(memory.buffer);
  for (i = 0; i < i32.length; i++) {
    i32[i] = kPageSize;
    assertEquals(kPageSize, sub(i*4, i));
    assertEquals(kPageSize - i, i32[i]);
  }

  // 16-bit Sub
  let i16 = new Uint16Array(memory.buffer);
  for (i = 0; i < i16.length; i++) {
    i16[i] = i16.length;
    assertEquals(i16.length, sub16(i*2, 0x1234));
    assertEquals(i16.length - 0x1234, i16[i]);
  }

  // 8-bit Sub
  let i8 = new Uint8Array(memory.buffer);
  for (i = 0; i < i8.length; i++) {
    i8[i] = 0xff;
    assertEquals(0xff, sub8(i, i % 0xff));
    assertEquals(0xff - i % 0xff, i8[i]);
  }

  // Test out of bounds at boundary
  for (i = i32.byteLength - 3; i < i32.byteLength + 3; i++) {
    assertTraps(kTrapMemOutOfBounds, () => sub(i, 5));
  }
  for (i = i16.byteLength - 1; i < i16.byteLength + 3; i++) {
    assertTraps(kTrapMemOutOfBounds, () => sub16(i, 5));
  }
  for (i = i8.byteLength; i < i8.byteLength + 3; i++) {
    assertTraps(kTrapMemOutOfBounds, () => sub8(i, 5));
  }

  // Test out of bounds
  assertTraps(kTrapMemOutOfBounds, () => sub(3*i32.byteLength, 5));
  assertTraps(kTrapMemOutOfBounds, () => sub16(7*i16.byteLength, 5));
  assertTraps(kTrapMemOutOfBounds, () => sub8(15*i8.byteLength, 5));
})();
