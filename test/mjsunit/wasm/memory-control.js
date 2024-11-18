// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-wasm-memory-control

d8.file.execute("test/mjsunit/wasm/wasm-module-builder.js");

const descriptor = d8.file.create_wasm_memory_map_descriptor(
    "test/mjsunit/wasm/wasm-module-builder.js");

const memory = new WebAssembly.Memory({initial: 10});
console.log(memory.map(descriptor, 0));

const view = new Uint8Array(memory.buffer);

const expected = '// Copyright 2016 the V8 project authors.';
for (let i = 0; i < expected.length; ++i) {
  assertEquals(view[i], expected.charCodeAt(i));
}
