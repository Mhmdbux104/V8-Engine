// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-shadow-realm

// Utility function for testing that the expected strings occur
// in the stack trace produced when running the given function.
function testTrace(name, fun, expected, unexpected) {
  var threw = false;
  try {
    fun();
  } catch (e) {
    for (var i = 0; i < expected.length; i++) {
      assertTrue(e.stack.indexOf(expected[i]) != -1,
                 name + " doesn't contain expected[" + i + "] stack = " + e.stack);
    }
    if (unexpected) {
      for (var i = 0; i < unexpected.length; i++) {
        assertEquals(e.stack.indexOf(unexpected[i]), -1,
                     name + " contains unexpected[" + i + "]");
      }
    }
    threw = true;
  }
  assertTrue(threw, name + " didn't throw");
}

var shadowRealm = new ShadowRealm();

testTrace('ShadowRealm evaluate throw error', () => shadowRealm.evaluate(`
throw new Error('foo');
`), [
  "at eval",
  "ShadowRealm evaluate threw (Error: foo)",
  "at ShadowRealm.evaluate",
]);

testTrace('ShadowRealm evaluate throw string', () => shadowRealm.evaluate(`
throw 'foo';
`), [
  // No inner stack trace
  "ShadowRealm evaluate threw (foo)",
  "at ShadowRealm.evaluate",
]);
