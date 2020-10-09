// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax
// Flags: --no-enable-experimental-regexp-engine
// Flags: --enable-experimental-regexp-engine-on-excessive-backtracks
// Flags: --regexp-backtracks-before-fallback=1000000000

function IsCompiled(regexp) {
  // This works for both native and interpreted regexps; for the latter the
  // native code entry is a trampoline to the interpreter.  All strings in this
  // test are latin1.
  return %RegexpHasNativeCode(regexp, true /* Latin1 */);
}

function WillBeInterpreted(regexp) {
  return !IsCompiled(regexp);
}

function WillBeNativelyExecuted(regexp) {
  return IsCompiled(regexp);
}

// If the backtrack limit from --regexp-backtracks-before-fallback is larger
// than an explicit limit, then we should take the explicit limit.
let regexp = %NewRegExpWithBacktrackLimit(".+".repeat(100) + "x", "", 5000);
let subject = "a".repeat(100) + "x" + "a".repeat(99);
let result = ["a".repeat(100) + "x"];

// First for the irregexp interpreter:
assertTrue(WillBeInterpreted(regexp));
assertArrayEquals(result, regexp.exec(subject));

// Now for native irregexp:
assertTrue(WillBeNativelyExecuted(regexp));
assertArrayEquals(result, regexp.exec(subject));
