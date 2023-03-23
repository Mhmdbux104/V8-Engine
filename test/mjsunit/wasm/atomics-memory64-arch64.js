// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-wasm-memory64 --allow-natives-syntax --harmony-sharedarraybuffer

d8.file.execute("test/mjsunit/wasm/wasm-atomics-memory64.js");

const GB = 1024 * 1024 * 1024;
const BIG_OFFSET = 4294970000;
const BIG_MEM_PAGES = 5 * GB / kPageSize;

TestAtomicI32Wait(BIG_MEM_PAGES, BIG_OFFSET);
TestAtomicI64Wait(BIG_MEM_PAGES, BIG_OFFSET);

if (this.Worker) {
  TestWasmAtomicsInWorkers(BIG_OFFSET, 0, BIG_MEM_PAGES);
  TestWasmAtomicsInWorkers(0, BIG_OFFSET, BIG_MEM_PAGES);
}
