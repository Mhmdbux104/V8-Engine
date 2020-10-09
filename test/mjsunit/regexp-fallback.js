// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax
// Flags: --no-enable-experimental-regexp-engine
// Flags: --enable-experimental-regexp-engine-on-excessive-backtracks
// Flags: --regexp-tier-up --regexp-tier-up-ticks 1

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

// We should report accurate results on patterns for which irregexp suffers
// from catastrophic backtracking.
let regexp = new RegExp("a+".repeat(100) + "x");
let match = "a".repeat(100) + "x";
let subject = match.repeat(3);

// First for the irregexp interpreter:
assertTrue(WillBeInterpreted(regexp));
assertArrayEquals([match], regexp.exec(subject));

// Now for native irregexp:
assertTrue(WillBeNativelyExecuted(regexp));
assertArrayEquals([match], regexp.exec(subject));


// Now the same again with String.replace and a replacement function to
// exercise the RegExpGlobalCache.
regexp = new RegExp(regexp.source, 'g');
assertTrue(WillBeInterpreted(regexp));
assertEquals("", subject.replace(regexp, function () { return ""; }));
assertTrue(WillBeNativelyExecuted(regexp));
assertEquals("", subject.replace(regexp, function () { return ""; }));


// If an explicit backtrack limit is larger than the default, then we should
// take the default limit.
regexp = %NewRegExpWithBacktrackLimit(regexp.source, regexp.flags, 1000000000)
assertTrue(WillBeInterpreted(regexp));
assertArrayEquals([match], regexp.exec(subject));
assertTrue(WillBeNativelyExecuted(regexp));
assertArrayEquals([match], regexp.exec(subject));
