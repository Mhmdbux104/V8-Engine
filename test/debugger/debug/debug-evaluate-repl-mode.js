// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.


Debug = debug.Debug

const evaluate = Debug.evaluateGlobalREPL;
// const evaluate = (source) => Debug.evaluateGlobal(source, false).value();

// Re-declare let as let
let result;
result = evaluate("let x = 7;");
result = evaluate("x;");
assertEquals(7, result);

assertDoesNotThrow(() => result = evaluate("let x = 8;"));
result = evaluate("x;");
assertEquals(8, result);

// Re-declare let as const
assertDoesNotThrow(() => result = evaluate("const x = 9;"));
result = evaluate("x;");
assertEquals(9, result);

// Re-declare const as const
assertDoesNotThrow(() => result = evaluate("const x = 10;"));
result = evaluate("x;");
assertEquals(10, result);

// Close over const
result = evaluate("const x = 10; let closure = function() { return x; }");
result = evaluate("x;");
assertEquals(10, result);

evaluate("const x = 11;")
result = evaluate("x;");
assertEquals(11, result);
result = evaluate("closure();");
assertEquals(10, result);

// let zasdasdz = function() {};
