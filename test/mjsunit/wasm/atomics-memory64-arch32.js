// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-wasm-memory64 --allow-natives-syntax --harmony-sharedarraybuffer

d8.file.execute("test/mjsunit/wasm/wasm-atomics-memory64.js");

const OFFSET = 4000;
const MEM_PAGES = 100;

TestAtomicI32Wait(MEM_PAGES, OFFSET);
TestAtomicI64Wait(MEM_PAGES, OFFSET);

if (this.Worker) {
  TestWasmAtomicsInWorkers(OFFSET, 0, MEM_PAGES);
  TestWasmAtomicsInWorkers(0, OFFSET, MEM_PAGES);
}
