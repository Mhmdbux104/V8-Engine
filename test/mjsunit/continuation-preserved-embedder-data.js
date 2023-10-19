// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

// Basic set and get
const foo = { bar: 'baz' };
%SetContinuationPreservedEmbedderData(foo);
assertEquals(foo, %GetContinuationPreservedEmbedderData());

// Captures at the point a continuation is created
{
  // Resolve path
  %SetContinuationPreservedEmbedderData('init');
  let resolve;
  const p = new Promise(r => {
    resolve = r;
  });

  %SetContinuationPreservedEmbedderData('resolve');
  resolve();

  %SetContinuationPreservedEmbedderData('continuation-created');
  p.then(deferredVerify('continuation-created'));
  %SetContinuationPreservedEmbedderData('after');
  %PerformMicrotaskCheckpoint();
}

{
  // Reject path
  %SetContinuationPreservedEmbedderData('init');
  let reject;
  const p = new Promise((_, r) => {
    reject = r;
  });

  %SetContinuationPreservedEmbedderData('resolve');
  reject();

  %SetContinuationPreservedEmbedderData('continuation-created');
  p.catch(deferredVerify('continuation-created'));
  %SetContinuationPreservedEmbedderData('after');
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
  %SetContinuationPreservedEmbedderData('plain thenable');
  await thenable('plain thenable');

  // TODO(qard): Uncomment this when https://crrev.com/c/4674242 lands
  // %SetContinuationPreservedEmbedderData('resolved thenable');
  // await Promise.resolve(thenable('resolved thenable'));

  // TODO(qard): Uncomment this when https://crrev.com/c/4674242 lands
  // %SetContinuationPreservedEmbedderData('async returned thenable');
  // await (async () => thenable('async returned thenable'))();
}
testThenables();
%PerformMicrotaskCheckpoint();

//
// Test helpers
//
function deferredVerify(expected) {
  return () => {
    assertEquals(expected, %GetContinuationPreservedEmbedderData());
  };
}
