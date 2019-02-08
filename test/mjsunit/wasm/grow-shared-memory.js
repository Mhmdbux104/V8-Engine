// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-wasm-threads

load("test/mjsunit/wasm/wasm-module-builder.js");

let workerHelpers =
  `function assertTrue(value, msg) {
    if (!value) {
      postMessage("Error: " + msg);
      throw new Error("Exit");  // To stop testing.
    }
   }

   function assertIsWasmSharedMemory(memory) {
     assertTrue(memory instanceof Object,
         "Memory is not an object");
     assertTrue(memory instanceof WebAssembly.Memory,
         "Object is not WebAssembly.Memory" );
     assertTrue(memory.buffer instanceof SharedArrayBuffer,
         "Memory.buffer is not a SharedArrayBuffer");
     assertTrue(Object.isFrozen(memory.buffer),
         "Memory.buffer not frozen");
   }

   function validateMemoryAfterGrow(memory) {
      print("object.buffer.byteLength is " + memory.buffer.byteLength);
   }
`;

(function TestPostMessageWithGrowWithGrow() {
  print(arguments.callee.name);
  let worker = new Worker(workerHelpers +
    `onmessage = function(obj) {
       assertIsWasmSharedMemory(obj.memory);
       assertTrue(1 === obj.memory.grow(1));
       assertTrue(obj.memory.buffer.byteLength === obj.expected_size);
       assertIsWasmSharedMemory(obj.memory);
       postMessage("OK");
     }`, {type: 'string'});

  let memory = new WebAssembly.Memory({initial: 1, maximum: 5, shared: true});
  let obj = {memory: memory, expected_size: 2 * kPageSize};
  assertEquals(obj.memory.buffer.byteLength, kPageSize);
  worker.postMessage(obj);
  assertEquals("OK", worker.getMessage());
  assertEquals(obj.memory.buffer.byteLength, 2 * kPageSize);
  worker.terminate();
})();


// PostMessage from two different workers, and assert that the grow
// operations are performed on the same memory object.
(function TestWorkersWithGrowEarlyWorkerTerminate() {
  print(arguments.callee.name);
  let workerScript = workerHelpers +
    `onmessage = function(obj) {
       assertIsWasmSharedMemory(obj.memory);
       obj.memory.grow(1);
       assertIsWasmSharedMemory(obj.memory);
       assertTrue(obj.memory.buffer.byteLength === obj.expected_size);
       postMessage("OK");
     };`;

  let workers = [new Worker(workerScript, {type: 'string'}),
                 new Worker(workerScript, {type: 'string'})];
  let memory = new WebAssembly.Memory({initial: 1, maximum: 5, shared: true});
  let expected_pages = 1;
  for (let worker of workers) {
    assertEquals(memory.buffer.byteLength, expected_pages++ * kPageSize);
    let obj = {memory: memory, expected_size: expected_pages * kPageSize};
    worker.postMessage(obj);
    assertEquals("OK", worker.getMessage());
    assertEquals(memory.buffer.byteLength, expected_pages * kPageSize);
    worker.terminate();
  }
  assertEquals(memory.buffer.byteLength, expected_pages * kPageSize);
})();

// PostMessage from two different workers, and terminate the workers out
// of order and nothing bad happens.
(function TestWorkersWithGrowOutOfOrderTerminate() {
  print(arguments.callee.name);
  let workerScript = workerHelpers +
    `onmessage = function(obj) {
        assertIsWasmSharedMemory(obj.memory);
       obj.memory.grow(1);
       assertIsWasmSharedMemory(obj.memory);
       assertTrue(obj.memory.buffer.byteLength === obj.expected_size);
       postMessage("OK");
     };`;

  let workers = [new Worker(workerScript, {type: 'string'}),
                 new Worker(workerScript, {type: 'string'})];
  let memory = new WebAssembly.Memory({initial: 1, maximum: 5, shared: true});
  let expected_pages = 1;
  for (let worker of workers) {
    assertEquals(memory.buffer.byteLength, expected_pages++ * kPageSize);
    let obj = {memory: memory, expected_size: expected_pages * kPageSize};
    worker.postMessage(obj);
    assertEquals("OK", worker.getMessage());
    assertEquals(memory.buffer.byteLength, expected_pages * kPageSize);
  }
  // Assert the memory is alive, and has the right size after eact worker
  // terminates, and before the end.
  assertEquals(memory.buffer.byteLength, expected_pages * kPageSize);
  workers[1].terminate();
  assertEquals(memory.buffer.byteLength, expected_pages * kPageSize);
  workers[0].terminate();
  assertEquals(memory.buffer.byteLength, expected_pages * kPageSize);
})();

// PostMessage of Multiple memories and grow
(function TestGrowSharedWithMultipleMemories() {
  print(arguments.callee.name);
  let workerScript = workerHelpers +
    `onmessage = function(obj) {
       let expected_size = 0;
       let kPageSize = 0x10000;
       for (let memory of obj.memories) {
         assertIsWasmSharedMemory(memory);
         assertTrue(expected_size === memory.grow(2));
         expected_size+=2;
         assertIsWasmSharedMemory(memory);
         assertTrue(memory.buffer.byteLength === expected_size * kPageSize);
       }
       postMessage("OK");
     };`;

  let worker = new Worker(workerScript, {type: 'string'});
  let memories = [new WebAssembly.Memory({initial: 0, maximum: 2, shared: true}),
                  new WebAssembly.Memory({initial: 2, maximum: 10, shared: true}),
                  new WebAssembly.Memory({initial: 4, maximum: 12, shared: true})];
  let obj = {memories: memories};
  worker.postMessage(obj);
  assertEquals("OK", worker.getMessage());
  assertEquals(2 * kPageSize, memories[0].buffer.byteLength);
  assertEquals(4 * kPageSize, memories[1].buffer.byteLength);
  assertEquals(6 * kPageSize, memories[2].buffer.byteLength);
  worker.terminate();
})();

// SharedMemory Object shared between different instances
(function TestPostMessageJSAndWasmInterop() {
  print(arguments.callee.name);
  let worker = new Worker(workerHelpers +
    `onmessage = function(obj) {
       let kPageSize = 0x10000;
       assertIsWasmSharedMemory(obj.memory);
       let instance = new WebAssembly.Instance(
           obj.module, {m: {memory: obj.memory}});
       assertTrue(5 === obj.memory.grow(10));
       assertIsWasmSharedMemory(obj.memory);
       assertTrue(obj.memory.buffer.byteLength === 15 * kPageSize);
  //     assertTrue(15 === instance.exports.grow(5));
       assertTrue(15 === obj.memory.grow(5));
       assertIsWasmSharedMemory(obj.memory);
       assertTrue(obj.memory.buffer.byteLength === 20 * kPageSize);
       postMessage("OK");
     }`, {type: 'string'});

  let memory = new WebAssembly.Memory({initial: 5, maximum: 50, shared: true});
  var builder = new WasmModuleBuilder();
  builder.addImportedMemory("m", "memory", 5, 100, "shared");
  builder.addFunction("grow", kSig_i_i)
    .addBody([kExprGetLocal, 0, kExprMemoryGrow, kMemoryZero])
    .exportFunc();
  var module = new WebAssembly.Module(builder.toBuffer());
  let obj = {memory: memory, module: module};
  assertEquals(obj.memory.buffer.byteLength, 5 * kPageSize);
  worker.postMessage(obj);
  assertEquals("OK", worker.getMessage());
  assertEquals(obj.memory.buffer.byteLength, 20 * kPageSize);
})();

(function TestConsecutiveJSAndWasmSharedGrow() {
  print(arguments.callee.name);
  let worker = new Worker(workerHelpers +
    `onmessage = function(obj) {
       let kPageSize = 0x10000;
       assertIsWasmSharedMemory(obj.memory);
       let instance = new WebAssembly.Instance(
           obj.module, {m: {memory: obj.memory}});
       assertTrue(5 === obj.memory.grow(10));
       assertIsWasmSharedMemory(obj.memory);
       assertTrue(obj.memory.buffer.byteLength === 15 * kPageSize);
       assertTrue(15 === instance.exports.grow(5));
       assertIsWasmSharedMemory(obj.memory);
       assertTrue(obj.memory.buffer.byteLength === 20 * kPageSize);
       postMessage("OK");
     }`, {type: 'string'});

  let memory = new WebAssembly.Memory({initial: 5, maximum: 50, shared: true});
  var builder = new WasmModuleBuilder();
  builder.addImportedMemory("m", "memory", 5, 100, "shared");
  builder.addFunction("grow", kSig_i_i)
    .addBody([kExprGetLocal, 0, kExprMemoryGrow, kMemoryZero])
    .exportFunc();
  var module = new WebAssembly.Module(builder.toBuffer());
  let obj = {memory: memory, module: module};
  assertEquals(obj.memory.buffer.byteLength, 5 * kPageSize);
  worker.postMessage(obj);
  assertEquals("OK", worker.getMessage());
  assertEquals(obj.memory.buffer.byteLength, 20 * kPageSize);
})();

// Multiple SharedMemory objects shared between different instances
// SharedMemoryObject Memory.Grow(), grow_memory()
// SharedMemoryObject with Memory.Grow(), grow_memory, current_memory
// NonTrivial function, Load/Store/Grow interations
// Validate memory bounds checks
// Validate compile/Link errors and bounds checks
// Sequential consistency between grow_memory and current_memory
// More multiple worker tests?
