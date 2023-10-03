// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

const { get, set } = d8.promise.continuationPreservedEmbedderData;

// Basic set and get
const foo = { bar: 'baz' };
set(foo);
assertEquals(foo, get());

// Captures at the point a continuation is created
{
  // Resolve path
  set('init');
  let resolve;
  const p = new Promise(r => {
    resolve = r;
  });

  set('resolve');
  resolve();

  set('continuation-created');
  p.then(deferredVerify('continuation-created'));
  set('after');
  %PerformMicrotaskCheckpoint();
}

{
  // Reject path
  set('init');
  let reject;
  const p = new Promise((_, r) => {
    reject = r;
  });

  set('resolve');
  reject();

  set('continuation-created');
  p.catch(deferredVerify('continuation-created'));
  set('after');
  %PerformMicrotaskCheckpoint();
}

// Should propagate through thenables
function thenable(expected) {
  const verify = deferredVerify(expected);
  return {
    then(fulfill) {
      verify();
      fulfill();
    }
  }
}

async function testThenables() {
  set('plain thenable');
  await thenable('plain thenable');

  // TODO(qard): Uncomment this when https://crrev.com/c/4674242 lands
  // set('resolved thenable');
  // await Promise.resolve(thenable('resolved thenable'));

  // TODO(qard): Uncomment this when https://crrev.com/c/4674242 lands
  // set('async returned thenable');
  // await (async () => thenable('async returned thenable'))();
}
testThenables();
%PerformMicrotaskCheckpoint();

//
// Test helpers
//
function deferredVerify(expected) {
  return () => {
    assertEquals(expected, get());
  };
}
