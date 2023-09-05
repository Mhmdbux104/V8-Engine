// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --no-liftoff

'use strict';

// This is a microbenchmark to tests the performance of our WebAssembly
// memory.atomic.wait and memory.atomic.notify implementations.
// It still tries to not use them in a "too naiive" way, but instead how
// "competent" userspace code should, e.g., the libc implementation and futex
// syscall emulation that Emscripten provides.
// In particular, similar to a typical native pthread mutex implementation,
// not every failed lock acquire should cause a futex/wait syscall (instead one
// should spin for a limited amount of time), and not every unlock should cause
// a futex/notify syscall (only if there are actually waiters on that mutex).

// Increase the number of workers to cause more lock contention and excerbate
// the effect of our implementation. 8 web workers sounds realistic.
const kWorkers = 8;
// Increase the number of iterations to make results less noisy, but not so much
// that we stress our infrastructure (i.e., wall time should be <1s).
const kIterationsPerWorker = 10_000;
const kTotalLocks = BigInt(kIterationsPerWorker) * BigInt(kWorkers);

// The critical section/fake work is to increase the counter at this address.
const kSharedCounterAddress = 0;
// Increase to make the critical section longer, which increases contention.
const kCriticalSectionLength = 100;

// 100 seems to be a common value, see
// https://github.com/emscripten-core/emscripten/blob/0566a76b500bd2bbd535e108f657fce1db7f6f75/system/lib/libc/musl/src/thread/pthread_mutex_timedlock.c#L74
// 1 effectively means no fastpath, which would stress test wait/notify more.
const kSpinlockMaxRetries = 100;

const kLockAddress = 8;
const kWaitingCounterAddress = 16;

const kLocked = 1;
const kUnlocked = 0;

const kWaitNoTimeout = -1;
const kNotifyOne = 1;
const kNotifyAll = 2^32 - 1;

function BuildModuleAndMemory() {
  d8.file.execute("test/mjsunit/wasm/wasm-module-builder.js");
  const builder = new WasmModuleBuilder();

  const kInitialSize = 1;
  const kMaximumSize = 1;
  const kShared = true;
  builder.addImportedMemory("env", "memory", kInitialSize, kMaximumSize, kShared);

  const kMutable = true;
  let waitCount = builder.addGlobal(kWasmI64, kMutable).exportAs("waitCount");
  let notifyCount = builder.addGlobal(kWasmI64, kMutable).exportAs("notifyCount");

  // Typical hybrid mutex implementation: Spin first for a few iterations,
  // then fall back to waiting (i.e., de-scheduling this thread).
  // The number of spin lock retries is a trade-off between wasting cycles and
  // how expensive the futex/wait syscall (in V8: the runtime function) is.
  let lock = builder.addFunction("lock", kSig_v_v)
    // Spin lock loop counter.
    .addLocals(kWasmI32, 1)
    .addBody([
      kExprLoop, kWasmVoid,  // Outer mutex loop.

      ...wasmI32Const(kSpinlockMaxRetries),
      kExprLocalSet, 0,
      kExprLoop, kWasmVoid,  // Inner spin lock loop.

      // Try to acquite the lock with a CAS.
      ...wasmI32Const(kLockAddress),
      ...wasmI32Const(kUnlocked),  // Expected value.
      ...wasmI32Const(kLocked),  // Replacement value.
      kAtomicPrefix, kExprI32AtomicCompareExchange, 0, 0,
      // Exit the mutex block if we could acquire the lock (i.e., the old value
      // of the lock was `kUnlocked`, which is 0).
      kExprI32Eqz,
      kExprBrIf, /* return from the function */ 2,

      // Decrement counter and continue spinning while it is not zero.
      kExprLocalGet, 0,
      ...wasmI32Const(1),
      kExprI32Sub,
      kExprLocalTee, 0,
      kExprBrIf, /* spin lock loop */ 0,
      kExprEnd,  // Spin lock loop.

      // Acquiring the lock via spinning was not successful, so wait now.

      // Increment the wait counter. (See notify optimization below.)
      ...wasmI32Const(kWaitingCounterAddress),
      ...wasmI32Const(1),
      kAtomicPrefix, kExprI32AtomicAdd, 0, 0,
      kExprDrop,

      // Count the waits (just for reporting/benchmarking).
      kExprGlobalGet, waitCount.index,
      ...wasmI64Const(1),
      kExprI64Add,
      kExprGlobalSet, waitCount.index,

      ...wasmI32Const(kLockAddress),
      ...wasmI32Const(kLocked),  // Expected value.
      ...wasmI64Const(kWaitNoTimeout),
      kAtomicPrefix, kExprI32AtomicWait, 0, 0,
      // The reason returned by wait doesn't really matter:
      // If we were woken up, try to re-acquire the lock in the next iteration.
      // If the lock was not `kLocked` to begin with, also try to re-acquire.
      kExprDrop,

      // Decrement the wait counter.
      ...wasmI32Const(kWaitingCounterAddress),
      ...wasmI32Const(1),
      kAtomicPrefix, kExprI32AtomicSub, 0, 0,
      kExprDrop,

      // Continue the outer mutex loop.
      kExprBr, /* outer mutex loop */ 0,
      kExprEnd,  // Outer mutex loop.
    ]);

  // Unlock the mutex and notify waiting threads.
  let unlock = builder.addFunction("unlock", kSig_v_v)
    .addBody([
      // Optimization: Only notify (after unlocking the mutex),
      // if there is a non-zero number of waiters.
      // Get the waiter count already now while we still have the mutex
      // (so the waiter count can in the worst case increase, but not decrease).
      ...wasmI32Const(kWaitingCounterAddress),
      kAtomicPrefix, kExprI32AtomicLoad, 0, 0,

      // Unlock the mutex.
      ...wasmI32Const(kLockAddress),
      ...wasmI32Const(kUnlocked),
      kAtomicPrefix, kExprI32AtomicStore, 0, 0,

      // Notify the waiting threads, if the waiter count was non-zero.
      kExprIf, kWasmVoid,  // Pops the waiter count from the stack.

      // Count the notifys (just for reporting/benchmarking).
      kExprGlobalGet, notifyCount.index,
      ...wasmI64Const(1),
      kExprI64Add,
      kExprGlobalSet, notifyCount.index,

      ...wasmI32Const(kLockAddress),
      // One could also `kNotifyAll`, which would be even slower.
      ...wasmI32Const(kNotifyOne),
      kAtomicPrefix, kExprAtomicNotify, 0, 0,
      kExprDrop,

      kExprEnd,
    ]);

  let criticalSection = builder.addFunction("work", kSig_v_v)
    // Work loop counter
    .addLocals(kWasmI32, 1)
    .addBody([
      // Increment a counter in shared memory.
      ...wasmI32Const(kSharedCounterAddress),
      ...wasmI32Const(kSharedCounterAddress),
      kExprI64LoadMem, 0, 0,
      ...wasmI64Const(1),
      kExprI64Add,
      kExprI64StoreMem, 0, 0,

      // Simulate "more work" by spinning.
      ...wasmI32Const(kCriticalSectionLength),
      kExprLocalSet, 0,
      kExprLoop, kWasmVoid,
      kExprLocalGet, 0,
      ...wasmI32Const(1),
      kExprI32Sub,
      kExprLocalTee, 0,
      kExprBrIf, 0,
      kExprEnd,
    ])

  builder.addFunction("main", kSig_v_v)
    // Iteration loop counter.
    .addLocals(kWasmI32, 1)
    .addBody([
      ...wasmI32Const(kIterationsPerWorker),
      kExprLocalSet, 0,
      kExprLoop, kWasmVoid,

      kExprCallFunction, lock.index,
      kExprCallFunction, criticalSection.index,
      kExprCallFunction, unlock.index,

      // Decrement the iteration loop counter and continue while it is non-zero.
      kExprLocalGet, 0,
      ...wasmI32Const(1),
      kExprI32Sub,
      kExprLocalTee, 0,
      kExprBrIf, 0,
      kExprEnd,
    ])
    .exportAs("main");

  const module = new WebAssembly.Module(builder.toBuffer());
  const sharedMemory = new WebAssembly.Memory({
    initial: kInitialSize, maximum: kMaximumSize, shared: kShared
  });
  return [module, sharedMemory];
}

function WorkerScript() {
  onmessage = function ([module, memory]) {
    const instance = new WebAssembly.Instance(module, { env: { memory } });
    instance.exports.main();
    postMessage({
      waitCount: instance.exports.waitCount.valueOf(),
      notifyCount: instance.exports.notifyCount.valueOf()
    });
  }
}

const [module, sharedMemory] = BuildModuleAndMemory();

// Create workers...
console.log("workers              ", kWorkers);
const workers = [];
for (let i = 0; i<kWorkers; i++) {
  workers[i] = new Worker(WorkerScript, {type: 'function'});
}
// ...start them, such that they are all thrashing on the same lock...
console.log("iterations per worker", kIterationsPerWorker);
console.log("total locks/unlocks  ", kTotalLocks);
for (const worker of workers) {
  worker.postMessage([module, sharedMemory]);
}
// ... wait until all are finished.
let totalWaitCount = 0n;
let totalNotifyCount = 0n;
for (const worker of workers) {
  // Blocks on the outgoing message queue of the worker, i.e., joins the worker.
  let { waitCount, notifyCount } = worker.getMessage();
  totalWaitCount += waitCount;
  totalNotifyCount += notifyCount;
}
function percent(count) {
  const percent = Number(count) / Number(kTotalLocks) * 100.0;
  return `(${percent.toFixed(1)}% of locks/unlocks)`;
}
console.log("calls to wait        ", totalWaitCount, percent(totalWaitCount));
console.log("calls to notify      ", totalNotifyCount, percent(totalNotifyCount));

assertEquals(kTotalLocks, new BigInt64Array(sharedMemory.buffer)[kSharedCounterAddress]);
