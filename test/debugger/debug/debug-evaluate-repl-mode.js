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
evaluate("let z = 10;");
assertThrows(() => result = evaluate("const z = 9;"),
    SyntaxError, "Identifier 'z' has already been declared");
result = evaluate("z;");
assertEquals(10, result);

// Re-declare const as const
result = evaluate("const c = 10;");
assertThrows(() => result = evaluate("const c = 11;"),
    SyntaxError, "Identifier 'c' has already been declared");
result = evaluate("c;");
assertEquals(10, result);

// Const vs. const in same script.
assertThrows(() => result = evaluate("const d = 9; const d = 10;"),
SyntaxError, "Identifier 'd' has already been declared");

// Close over const
result = evaluate("const e = 10; function closure() { return e; }");
result = evaluate("e;");
assertEquals(10, result);

// Assign to const
assertThrows(() => result = evaluate("e = 11;"),
    TypeError, "Assignment to constant variable.");
result = evaluate("e;");
assertEquals(10, result);
result = evaluate("closure();");
assertEquals(10, result);

// Assign to const in TDZ
assertThrows(() => result = evaluate("f; const f = 11;"),
    ReferenceError, "Cannot access 'f' before initialization");
assertThrows(() => result = evaluate("f = 12;"),
    TypeError, "Assignment to constant variable.");

// Re-declare const as let
result = evaluate("const g = 12;");
assertThrows(() => result = evaluate("let g = 13;"),
    SyntaxError, "Identifier 'g' has already been declared");
result = evaluate("g;");
assertEquals(12, result);

// Let vs. const in the same script
assertThrows(() => result = evaluate("let h = 13; const h = 14;"),
    SyntaxError, "Identifier 'h' has already been declared");
assertThrows(() => result = evaluate("const i = 13; let i = 14;"),
    SyntaxError, "Identifier 'i' has already been declared");

// Configurable properties of the global object can be re-declared as let.
result = evaluate(`Object.defineProperty(globalThis, 'j', {
  value: 1,
  configurable: true
});`);
result = evaluate("j;");
assertEquals(1, result);
result = evaluate("let j = 2;");
result = evaluate("j;");
assertEquals(2, result);

// Non-configurable properties of the global object (also created by plain old
// top-level var declarations) cannot be re-declared as let.
result = evaluate(`Object.defineProperty(globalThis, 'k', {
  value: 1,
  configurable: false
});`);
result = evaluate("k;");
assertEquals(1, result);
assertThrows(() => result = evaluate("let k = 2;"),
    SyntaxError, "Identifier 'k' has already been declared");
result = evaluate("k;");
assertEquals(1, result);

// Check var followed by let.
result = evaluate("var l = 1;");
assertThrows(() => result = evaluate("let l = 2;"),
    SyntaxError, "Identifier 'l' has already been declared");

// Check let followed by var.
result = evaluate("let m = 1;");
assertThrows(() => result = evaluate("var m = 2;"),
    SyntaxError, "Identifier 'm' has already been declared");

// let zasdasdz = function() {};
