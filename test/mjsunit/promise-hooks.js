// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --allow-natives-syntax --opt --no-always-opt --expose-async-hooks --no-stress-opt --deopt-every-n-times=0

let parent;
let init;
let resolve;
let before;
let after;

let initCount = 0;
let resolveCount = 0;
let beforeCount = 0;
let afterCount = 0;

function reset() {
  parent = undefined;
  init = undefined;
  resolve = undefined;
  before = undefined;
  after = undefined;
  initCount = 0;
  beforeCount = 0;
  afterCount = 0;
  resolveCount = 0;
}

let asyncId = 0;
function initHook(promise, _parent) {
  assertTrue(promise instanceof Promise);
  assertTrue(_parent instanceof Promise || typeof _parent === 'undefined');

  promise.asyncId = ++asyncId;
  print(`init ${promise.asyncId}`);
  init = promise;
  parent = _parent;
  initCount++;
}
function resolveHook(promise) {
  assertEquals(arguments.length, 1);
  assertTrue(promise instanceof Promise);

  print(`resolve ${promise.asyncId}`);
  resolve = promise;
  resolveCount++;
}
function beforeHook(promise) {
  assertEquals(arguments.length, 1);
  assertTrue(promise instanceof Promise);

  print(`before ${promise.asyncId}`);
  before = promise;
  beforeCount++;
}
function afterHook(promise) {
  assertEquals(arguments.length, 1);
  assertTrue(promise instanceof Promise);

  print(`after ${promise.asyncId}`);
  after = promise;
  afterCount++;
}

function basicTest() {
  d8.promise.setHooks(initHook, beforeHook, afterHook, resolveHook);

  // `new Promise(...)` triggers init event with correct promise
  var done, p1 = new Promise(r => done = r);

  %PerformMicrotaskCheckpoint();

  assertEquals(1, initCount);
  assertEquals(0, beforeCount);
  assertEquals(0, afterCount);
  assertEquals(0, resolveCount);

  assertEquals(init, p1);
  assertEquals(before, undefined);
  assertEquals(after, undefined);
  assertEquals(resolve, undefined);
  assertEquals(parent, undefined);

  reset();

  // `promise.then(...)` triggers init event with correct promise and parent
  var p2 = p1.then(() => { });

  %PerformMicrotaskCheckpoint();

  assertEquals(1, initCount);
  assertEquals(0, beforeCount);
  assertEquals(0, afterCount);
  assertEquals(0, resolveCount);

  assertEquals(init, p2);
  assertEquals(before, undefined);
  assertEquals(after, undefined);
  assertEquals(resolve, undefined);
  assertEquals(parent, p1);

  reset();

  // `resolve(...)` triggers resolve event and any already attached continuations
  done();

  %PerformMicrotaskCheckpoint();

  assertEquals(0, initCount);
  assertEquals(1, beforeCount);
  assertEquals(1, afterCount);
  assertEquals(2, resolveCount);

  assertEquals(init, undefined);
  assertEquals(before, p2);
  assertEquals(after, p2);
  assertEquals(resolve, p2);
  assertEquals(parent, undefined);

  reset();

  // `reject(...)` triggers the resolve event
  var done, p3 = new Promise((_, r) => done = r);
  reset();
  done();

  %PerformMicrotaskCheckpoint();

  assertEquals(0, initCount);
  assertEquals(0, beforeCount);
  assertEquals(0, afterCount);
  assertEquals(1, resolveCount);

  assertEquals(init, undefined);
  assertEquals(before, undefined);
  assertEquals(after, undefined);
  assertEquals(resolve, p3);
  assertEquals(parent, undefined);

  reset();

  // `promise.catch(...)` triggers init event with correct promise and parent
  // When the promise is already completed, the continuation should also run
  // immediately at the next checkpoint.
  var p4 = p3.catch(() => { });

  %PerformMicrotaskCheckpoint();

  assertEquals(1, initCount);
  assertEquals(1, beforeCount);
  assertEquals(1, afterCount);
  assertEquals(1, resolveCount);

  assertEquals(init, p4);
  assertEquals(before, p4);
  assertEquals(after, p4);
  assertEquals(resolve, p4);
  assertEquals(parent, p3);

  reset();
}

function exceptions () {
  function reset () {
    %PerformMicrotaskCheckpoint();
    d8.promise.setHooks();
  }

  function thrower () {
    throw new Error('unexpected!');
  }

  // Throwing in an init hook should not raise or reject the promise
  d8.promise.setHooks(
    thrower
  );

  assertDoesNotThrow(() => {
    Promise.resolve()
      .catch(assertUnreachable);
  });
  reset();

  // Throwing in a before hook should not raise or reject the promise
  d8.promise.setHooks(
    undefined,
    thrower
  );

  assertDoesNotThrow(() => {
    Promise.resolve()
      .then(() => { })
      .catch(assertUnreachable);
  });
  reset();

  // Throwing in an after hook should not raise or reject the promise
  d8.promise.setHooks(
    undefined,
    undefined,
    thrower
  );

  assertDoesNotThrow(() => {
    Promise.resolve()
      .then(() => { })
      .catch(assertUnreachable);
  });
  reset();

  // Throwing in a resolve hook should not raise or reject the promise
  d8.promise.setHooks(
    undefined,
    undefined,
    undefined,
    thrower
  );

  assertDoesNotThrow(() => {
    Promise.resolve()
      .catch(assertUnreachable);
  });
  reset();
}

async function test() {
  await Promise.resolve();
}

function optimizerBailout () {
  %PerformMicrotaskCheckpoint();

  // Warm up test method
  %PrepareFunctionForOptimization(test);
  assertUnoptimized(test);
  test();
  test();
  test();

  %PerformMicrotaskCheckpoint();

  // Verify
  d8.promise.setHooks(initHook, beforeHook, afterHook, resolveHook);

  test();

  %PerformMicrotaskCheckpoint();

  assertEquals(3, initCount);
  assertEquals(1, beforeCount);
  assertEquals(1, afterCount);
  assertEquals(3, resolveCount);

  reset();

  %OptimizeFunctionOnNextCall(test);
  test();
  assertOptimized(test);
  %PerformMicrotaskCheckpoint();

  assertEquals(3, initCount);
  assertEquals(1, beforeCount);
  assertEquals(1, afterCount);
  assertEquals(3, resolveCount);

  reset();

  // Setting JS promise hooks should deopt the function
  d8.promise.setHooks(initHook, beforeHook, afterHook, resolveHook);

  test();
  %PerformMicrotaskCheckpoint();

  assertEquals(3, initCount);
  assertEquals(1, beforeCount);
  assertEquals(1, afterCount);
  assertEquals(3, resolveCount);
}

basicTest();
exceptions();
optimizerBailout();
