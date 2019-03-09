// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-wasm-type-reflection

load('test/mjsunit/wasm/wasm-module-builder.js');

let Memory = WebAssembly.Memory;
let mem = new Memory({initial: 1});
let mem_type = Memory.type(mem);
assertSame(1, mem_type.minimum);
assertSame(undefined, mem_type.maximum);
mem = new Memory({initial: 2, maximum: 15});
mem_type = Memory.type(mem);
assertSame(2, mem_type.minimum);
assertSame(15, mem_type.maximum);
assertThrows(
  () => Memory.type(new WebAssembly.Table({initial:1, element: "anyfunc"})),
  TypeError,
  "WebAssembly.Memory.type(): Argument 0 must be a WebAssembly.Memory");

let Table = WebAssembly.Table;
let table = new Table({initial: 1, element: "anyfunc"});
let table_type = Table.type(table);
assertSame(1, table_type.minimum);
assertSame("anyfunc", table_type.element);
assertSame(undefined, table_type.maximum);
table = new Table({initial: 2, maximum: 15, element: "anyfunc"});
table_type = Table.type(table);
assertSame(2, table_type.minimum);
assertSame(15, table_type.maximum);
assertSame("anyfunc", table_type.element);
assertThrows(
  () => Table.type(new Memory({initial:1})), TypeError,
  "WebAssembly.Table.type(): Argument 0 must be a WebAssembly.Table");
