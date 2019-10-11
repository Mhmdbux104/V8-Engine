// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

Debug = debug.Debug

const evaluate = Debug.evaluateGlobalREPL;
// const evaluate = (source) => Debug.evaluateGlobal(source, false).value();

// Declare let and get value
let result;
result = evaluate("let x = 7;");
result = evaluate("x;");
assertEquals(7, result);

// Re-declare in the same script after declaration in another script.
assertThrows(() => result = evaluate("let x = 8; let x = 9;"));
result = evaluate("x;");
assertEquals(7, result);

// Re-declare let as let
assertDoesNotThrow(() => result = evaluate("let x = 8;"));
result = evaluate("x;");
assertEquals(8, result);

// Close over let
result = evaluate("function getter() { return x; }");
assertEquals(undefined, result);
result = evaluate("getter();");
assertEquals(8, result);
result = evaluate("x = 9;");
assertEquals(9, result);
result = evaluate("getter();");
assertEquals(9, result);
// Modifies the original x; does not create a new one/shadow.
result = evaluate("let x = 10;");
assertEquals(10, result);
result = evaluate("getter();");
assertEquals(10, result);


// Re-declare in the same script (no previous declaration).
assertThrows(() => result = evaluate("let y = 7; let y = 8;"));

// Check TDZ; use before intialization.
assertThrows(() => result = evaluate("a; let a;"));

// test for lazy-parsed inner function (check that DeserializeScopeChain does
// the right thing).

// many tests for normal/repl script interactions.

// tests with let x = await

// test lets with names on the object prototype e.g. assign to make sure
// it only works for own properties.


// Re-declare let as const
// assertThrows(() => result = evaluate("const x = 9;"));
// result = evaluate("x;");
// assertEquals(8, result);

// // Re-declare const as const
// assertDoesNotThrow(() => result = evaluate("const x = 10;"));
// result = evaluate("x;");
// assertEquals(10, result);

// // Close over const
// result = evaluate("const x = 10; let closure = function() { return x; }");
// result = evaluate("x;");
// assertEquals(10, result);

// evaluate("const x = 11;")
// result = evaluate("x;");
// assertEquals(11, result);
// result = evaluate("closure();");
// assertEquals(10, result);

// let zasdasdz = function() {};
