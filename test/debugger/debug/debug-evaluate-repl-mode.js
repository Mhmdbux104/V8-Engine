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

evaluate("let x = 8;");

// Close over let
result = evaluate("function getter() { return x; }");
assertEquals(undefined, result);
result = evaluate("getter();");
assertEquals(8, result);
result = evaluate("x = 9;");
assertEquals(9, result);
result = evaluate("x;");
assertEquals(9, result);
result = evaluate("getter();");
assertEquals(9, result);
// Modifies the original x; does not create a new one/shadow.
result = evaluate("let x = 10;");
assertEquals(undefined, result);
result = evaluate("x;");
assertEquals(10, result);
result = evaluate("getter();");
assertEquals(10, result);

evaluate("let x = 10");

// Check store from an inner scope.
result = evaluate("{ let z; x = 11; } x;");
assertEquals(11, result);

// Check re-declare from an inner scope does nothing.
result = evaluate("{ let z; let x = 12; } x;");
assertEquals(11, result);

assertThrows(() => result = evaluate("{ let qq = 10; } qq;"),
    ReferenceError, "qq is not defined");

// Re-declare in the same script (no previous declaration).
assertThrows(() => result = evaluate("let y = 7; let y = 8;"),
    SyntaxError, "Identifier 'y' has already been declared");

// Check TDZ; use before intialization.
assertThrows(() => result = evaluate("a; let a = 7;"),
    ReferenceError, "Cannot access 'a' before initialization");
// This error message is different to what we get for non-REPL mode currently,
// which gives the kUndefined "a is not defined" error instead. Actually this
// one seems more suited.
assertThrows(() => result = evaluate("a;"),
    ReferenceError, "Cannot access 'a' before initialization");
// This is different to non-REPL mode, which throws the kUndefined error here.
result = evaluate("a = 7;");

result = evaluate("let a = 8;");
assertEquals(undefined, result);
result = evaluate("a;")
assertEquals(8, result);

// Check TDZ; store before initialization.
assertThrows(() => result = evaluate("b = 10; let b;"),
    ReferenceError, "Cannot access 'b' before initialization");
// Check that b is still broken.
assertThrows(() => result = evaluate("b = 10; let b;"),
    ReferenceError, "Cannot access 'b' before initialization");
// Check that b is still broken when the let defines a value.
assertThrows(() => result = evaluate("b = 10; let b = 7;"),
    ReferenceError, "Cannot access 'b' before initialization");
result = evaluate("let b = 11;");
assertEquals(undefined, result);
// We fixed 'b'!
result = evaluate("b;");
assertEquals(11, result);

// test for lazy-parsed inner function (check that DeserializeScopeChain does
// the right thing).

// many tests for normal/repl script interactions.

// tests with let x = await

// test lets with names on the object prototype e.g. toString to make sure
// it only works for own properties.

// result = evaluate("toString;");

// Re-declare let as const
// evaluate("let z = 10;");
// assertThrows(() => result = evaluate("const z = 9;"));
// result = evaluate("z;");
// assertEquals(10, result);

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
