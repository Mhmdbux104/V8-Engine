// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-wasm-type-reflection

load('test/mjsunit/wasm/wasm-module-builder.js');

let Memory = WebAssembly.Memory;
assertTrue(new Memory({minimum: 1}) instanceof Memory);
assertTrue(new Memory({initial: 2, minimum: 1}) instanceof Memory);

let Table = WebAssembly.Table;
assertTrue(new Table({minimum: 1, element: 'anyfunc'}) instanceof Table);
assertTrue(
    new Table({initial: 1, minimum: 1, element: 'anyfunc'}) instanceof Table);
assertTrue(new Table({minimum: 1.5, element: 'anyfunc'}) instanceof Table);
assertTrue(
    new Table({minimum: 1, maximum: 1.5, element: 'anyfunc'}) instanceof Table);
