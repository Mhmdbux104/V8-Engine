// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

load("test/mjsunit/wasm/wasm-constants.js");
load("test/mjsunit/wasm/wasm-module-builder.js");

// This test verifies that when we have too many outstanding memories to get
// another fast memory, we fall back on bounds checking rather than failing.
(function TrapHandlerFallbackTest() {
  let builder = new WasmModuleBuilder();
  builder.addImportedMemory("mod", "imported_mem", 1);
  builder.addFunction("foo", kSig_v_v)
    .addBody([])
    .exportFunc();
  let memory;
  let instance;
  let instances = [];
  let fallback_occurred = false;
  // Create 200 instances. V8 limits wasm to slightly more than 1 TiB of address
  // space per isolate (see kAddressSpaceLimit in wasm-memory.cc), which allows
  // up to 128 fast memories. As long as we create more than that, we should
  // trigger the fallback behavior.
  for (var i = 0; i < 200; i++) {
    memory = new WebAssembly.Memory({initial: 1});
    instance = builder.instantiate({mod: {imported_mem: memory}});
    instances.push(instance);

    if (%WasmInstanceUsesTrapHandler(instance)) {
      assertTrue(%WasmMemoryHasFullGuardRegion(memory));
    } else {
      fallback_occurred = true;
    }
  }
  assertTrue(fallback_occurred);
})();

(function TrapHandlerFallbackTestZeroInitialMemory() {
  let builder = new WasmModuleBuilder();
  builder.addImportedMemory("mod", "imported_mem", 0);
  builder.addFunction("foo", kSig_v_v)
    .addBody([])
    .exportFunc();
  let memory;
  let instance;
  let instances = [];
  let fallback_occurred = false;
  // Create 200 instances. V8 limits wasm to slightly more than 1 TiB of address
  // space per isolate (see kAddressSpaceLimit in wasm-memory.cc), which allows
  // up to 128 fast memories. As long as we create more than that, we should
  // trigger the fallback behavior.
  for (var i = 0; i < 200; i++) {
    memory = new WebAssembly.Memory({initial: 1});
    instance = builder.instantiate({mod: {imported_mem: memory}});
    instances.push(instance);

    if (%WasmInstanceUsesTrapHandler(instance)) {
      assertTrue(%WasmMemoryHasFullGuardRegion(memory));
    } else {
      fallback_occurred = true;
    }
  }
  assertTrue(fallback_occurred);
})();
