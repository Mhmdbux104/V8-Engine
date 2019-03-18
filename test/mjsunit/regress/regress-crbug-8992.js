// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

let prepareStackTraceCalled = false;

Error.prepareStackTrace = (error, stackTrace) => {
  prepareStackTraceCalled = true;

  const sortFrame = stackTrace[1];
  assertEquals(sortFrame.getFunctionName(), "sort");
  assertTrue(sortFrame.isNative());

  const nextFrame = stackTrace[3];
  assertEquals(nextFrame.getFunctionName(), "next");
  assertTrue(nextFrame.isNative());
}

function* generator() {
  [0,4,2,1].sort((a, b) => {
    throw new Error();
  });
}

const sequence = generator();
try {
  sequence.next();
} catch(err) {
  // Trigger stack trace serialization.
  err.stack;
}
assertTrue(prepareStackTraceCalled);
