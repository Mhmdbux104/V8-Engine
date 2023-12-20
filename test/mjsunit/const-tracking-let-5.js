// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --const-tracking-let --allow-natives-syntax
// Flags: --turbofan --no-always-turbofan

// FIXME: this file can be deleted once we have repl tests.

%RuntimeEvaluateREPL('let myLet = 42;');

// foo() uses LdaGlobal / StaGlobal bytecodes for accessing the top-level
// `let` variable.
%RuntimeEvaluateREPL('function foo() { ++myLet; return myLet; }');

%PrepareFunctionForOptimization(foo);
assertEquals(43, foo());

%OptimizeFunctionOnNextCall(foo);
assertEquals(44, foo());
assertOptimized(foo);

// myLet was not embedded as a constant to foo, so changing it won't
// deopt foo.
myLet = 5;

assertOptimized(foo);
assertEquals(6, foo());
