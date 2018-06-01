// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --wasm-trap-handler-fallback

load("test/mjsunit/wasm/wasm-constants.js");
load("test/mjsunit/wasm/wasm-module-builder.js");

// This test verifies that when we have too many outstanding memories to get
// another fast memory, we fall back on bounds checking rather than failing.
(function TrapHandlerFallbackTest() {
  let builder = new WasmModuleBuilder();
  builder.addImportedMemory("mod", "imported_mem", 1);
  builder.addFunction("load", kSig_i_i)
    .addBody([kExprGetLocal, 0, kExprI32LoadMem, 0, 0])
    .exportFunc();
  let memory;
  let instance;
  let instances = [];
  let fallback_occurred = false;
  // Create 135 instances. V8 limits wasm to slightly more than 1 TiB of address
  // space per isolate (see kAddressSpaceLimit in wasm-memory.cc), which allows
  // up to 128 fast memories. As long as we create more than that, we should
  // trigger the fallback behavior.
  for (var i = 0; i < 135; i++) {
    memory = new WebAssembly.Memory({initial: 1});
    instance = builder.instantiate({mod: {imported_mem: memory}});
    instances.push(instance);

    assertTraps(kTrapMemOutOfBounds, () => instance.exports.load(1 << 20));

    fallback_occurred = fallback_occurred || !%WasmMemoryHasFullGuardRegion(memory);
    if (fallback_occurred) {
      break;
    }
  }
  assertTrue(fallback_occurred);
})();

(function TrapHandlerFallbackTestZeroInitialMemory() {
  let builder = new WasmModuleBuilder();
  builder.addImportedMemory("mod", "imported_mem", 0);
  builder.addFunction("load", kSig_i_i)
    .addBody([kExprGetLocal, 0, kExprI32LoadMem, 0, 0])
    .exportFunc();
  let memory;
  let instance;
  let instances = [];
  let fallback_occurred = false;
  // Create 135 instances. V8 limits wasm to slightly more than 1 TiB of address
  // space per isolate (see kAddressSpaceLimit in wasm-memory.cc), which allows
  // up to 128 fast memories. As long as we create more than that, we should
  // trigger the fallback behavior.
  for (var i = 0; i < 135; i++) {
    memory = new WebAssembly.Memory({initial: 1});
    instance = builder.instantiate({mod: {imported_mem: memory}});
    instances.push(instance);

    assertTraps(kTrapMemOutOfBounds, () => instance.exports.load(1 << 20));

    fallback_occurred = fallback_occurred || !%WasmMemoryHasFullGuardRegion(memory);
    if (fallback_occurred) {
      break;
    }
  }
  assertTrue(fallback_occurred);
})();

(function TrapHandlerFallbackTestGrowFromZero() {
  // Create a zero-length memory to make sure the empty backing store is created.
  const zero_memory = new WebAssembly.Memory({initial: 0});

  // Create enough memories to overflow the address space limit
  let memories = []
  for (var i = 0; i < 135; i++) {
    memories.push(new WebAssembly.Memory({initial: 1}));
  }

  // Create a memory for the module. We'll grow this later.
  let memory = new WebAssembly.Memory({initial: 0});

  let builder = new WasmModuleBuilder();
  builder.addImportedMemory("mod", "imported_mem", 0);
  builder.addFunction("load", kSig_i_i)
    .addBody([kExprGetLocal, 0, kExprI32LoadMem, 0, 0])
    .exportFunc();

  instance = builder.instantiate({mod: {imported_mem: memory}});

  assertTraps(kTrapMemOutOfBounds, () => instance.exports.load(1 << 20));

  try {
    memory.grow(1);
  } catch(e) {
    if (typeof e == typeof new RangeError) {
      return;
    }
    throw e;
  }

  assertTraps(kTrapMemOutOfBounds, () => instance.exports.load(1 << 20));
})();

// Like TrapHandlerFallbackTest, but allows the module to be reused, so we only
// have to recompile once.
(function TrapHandlerFallbackTestReuseModule() {
  let builder = new WasmModuleBuilder();
  builder.addImportedMemory("mod", "imported_mem", 1);
  builder.addFunction("load", kSig_i_i)
    .addBody([kExprGetLocal, 0, kExprI32LoadMem, 0, 0])
    .exportFunc();
  let memory;
  let instance;
  let instances = [];
  let fallback_occurred = false;
  // Create 135 instances. V8 limits wasm to slightly more than 1 TiB of address
  // space per isolate (see kAddressSpaceLimit in wasm-memory.cc), which allows
  // up to 128 fast memories. As long as we create more than that, we should
  // trigger the fallback behavior.
  const module = builder.toModule();
  for (var i = 0; i < 135; i++) {
    memory = new WebAssembly.Memory({initial: 1});
    instance = new WebAssembly.Instance(module, {mod: {imported_mem: memory}});
    instances.push(instance);

    assertTraps(kTrapMemOutOfBounds, () => instance.exports.load(1 << 20));

    fallback_occurred = fallback_occurred || !%WasmMemoryHasFullGuardRegion(memory);
    if (fallback_occurred) {
      break;
    }
  }
  assertTrue(fallback_occurred);
})();
