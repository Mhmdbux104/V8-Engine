// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --async-stack-traces

// Check that Error.prepareStackTrace properly exposes async
// stack frames and special Promise.allSettled() stack frames.
Error.prepareStackTrace = (e, frames) => {
  assertEquals(two, frames[0].getFunction());
  assertEquals(two.name, frames[0].getFunctionName());
  assertEquals(null, frames[0].getPromiseIndex());
  assertFalse(frames[0].isAsync());
  assertEquals(Promise.allSettled, frames[1].getFunction());
  assertEquals(0, frames[1].getPromiseIndex());
  assertTrue(frames[1].isAsync());
  assertTrue(frames[1].isPromiseAllSettled());
  assertEquals(one, frames[2].getFunction());
  assertEquals(one.name, frames[2].getFunctionName());
  assertEquals(null, frames[2].getPromiseIndex());
  assertTrue(frames[2].isAsync());
  assertFalse(frames[2].isPromiseAllSettled());
  return frames;
};

async function one(x) {
  const results = await Promise.allSettled([two(x)]);
  throw results.filter(p => p.status === 'rejected').map(p => p.reason)[0];
}

async function two(x) {
  try {
    x = await x;
    throw new Error();
  } catch (e) {
    return e.stack;
  }
}

one(1).catch(e =>
  setTimeout(_ => {
    if (e) throw e;
  }, 0)
);
