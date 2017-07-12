// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

let fileName = 'mjsunit-assertion-error.js';

function addDefaultFrames(frameExpectations) {
  // The last frame contains the error instantiation.
  frameExpectations.unshift('new MjsUnitAssertionError.*mjsunit.js');
  // Frist frame is the top-level script.
  frameExpectations.push(fileName);
}

function assertErrorMessage(frameExpectations, error) {
  let stack = error.stack.split("\n");
  let title = stack.shift();
  addDefaultFrames(frameExpectations);
  // Add default frames to the expectations.
  assertEquals(frameExpectations.length, stack.length);
  for (let i = 0; i < stack.length; i++) {
    let frame = stack[i];
    let expectation = frameExpectations[i];
    assertTrue(frame.search(expectation) != -1,
        `Frame ${i}: Did not find '${expectation}' in '${frame}'`);
  }
}

// Toplevel
try {
  throw new MjsUnitAssertionError("");
} catch(e) {
  assertErrorMessage([], e);
}

// Single function.
function fail() {
  throw new MjsUnitAssertionError("");
}
try {
  fail();
  assertFail("should throw");
} catch(e) {
  assertErrorMessage(['fail'], e);
}

// Nested function.
function outer() {
  fail();
}
try {
  outer();
  assertFail("should throw");
} catch(e) {
  assertErrorMessage(['fail', 'outer'], e);
}

// Test Array helper nesting
function mapper() {
  throw new MjsUnitAssertionError("");
}
try {
  [1].map(mapper);
  assertFail("should throw");
} catch(e) {
  assertErrorMessage(['mapper', 'Array.map'], e);
}
try {
  Array.prototype.map.call([1], mapper);
  assertFail("should throw");
} catch(e) {
  assertErrorMessage(['mapper', 'Array.map'], e);
}

// Test eval
try {
  eval("throw new MjsUnitAssertionError();");
} catch(e) {
  assertErrorMessage(['eval'], e);
}

(function testNestedEval() {
  try {
    eval("throw new MjsUnitAssertionError();");
  } catch(e) {
    assertErrorMessage(['eval', 'testNestedEval'], e);
  }
})();


(function testConstructor() {
  class Failer {
    constructor() {
      throw new MjsUnitAssertionError("");
    }
  }
  try {
    new Failer();
  } catch(e) {
    assertErrorMessage(['new Failer', 'testConstructor'], e);
  }
})();
