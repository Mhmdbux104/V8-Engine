// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

'use strict';

new BenchmarkSuite('FulfillReaction', [1000], [
  new Benchmark('FulfillReaction', false, false, 0, FulfillReaction, FulfillReactionSetup)
]);

new BenchmarkSuite('RejectReaction', [1000], [
  new Benchmark('RejectReaction', false, false, 0, RejectReaction, RejectReactionSetup)
]);

new BenchmarkSuite('ResolveThenable', [1000], [
  new Benchmark('ResolveThenable', false, false, 0, ResolveThenable)
]);

let fulfilledPromise, rejectedPromise;

const thenable = {
  then(cb) {
    cb();
  }
};

function FulfillReactionSetup() {
  fulfilledPromise = Promise.resolve(42);

  %PerformMicrotaskCheckpoint();
}

function FulfillReaction() {
  for (let i = 0; i < 1000; i++) {
    fulfilledPromise.then(() => { });
  }

  %PerformMicrotaskCheckpoint();
}

function RejectReactionSetup() {
  rejectedPromise = Promise.reject(new Error());

  %PerformMicrotaskCheckpoint();
}

function RejectReaction() {
  for (let i = 0; i < 1000; i++) {
    rejectedPromise.catch(() => { });
  }

  %PerformMicrotaskCheckpoint();
}

function ResolveThenable() {
  for (let i = 0; i < 1000; i++) {
    Promise.resolve(thenable);
  }

  %PerformMicrotaskCheckpoint();
}
