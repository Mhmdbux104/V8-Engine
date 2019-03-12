// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-wasm-type-reflection

load('test/mjsunit/wasm/wasm-module-builder.js');

(function TestInvalidArgumentToType() {
  assertThrows(
    () => WebAssembly.Memory.type(
      new WebAssembly.Table({initial:1, element: "anyfunc"})),
    TypeError,
    "WebAssembly.Memory.type(): Argument 0 must be a WebAssembly.Memory");
})();

(function TestMemoryType() {
  let Memory = WebAssembly.Memory;
  let mem = new Memory({initial: 1});
  let type = WebAssembly.Memory.type(mem);
  assertSame(1, type.minimum);
  assertSame(1, Object.keys(type).length);
  mem = new Memory({initial: 2, maximum: 15});
  type = WebAssembly.Memory.type(mem);
  assertSame(2, type.minimum);
  assertSame(15, type.maximum);
  assertSame(2, Object.keys(type).length);
})();
