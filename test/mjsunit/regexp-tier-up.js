// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --regexp-tier-up

// Testing RegExp.test method which calls into Runtime_RegExpExec.
let re = /^.$/;

// Testing first execution of regexp with one-byte string subject.
re.test("a");
assertTrue(%IsIrregexpBytecode(re, true));
// Testing second execution of regexp now with a two-byte string subject.
// This will compile to native code because we have a single tick counter
// for both string representations.
re.test("π");
assertTrue(%IsIrregexpNativeCode(re,false));
// Testing tier-up when we're back to executing the regexp with a one byte
// string.
re.test("6");
assertTrue(%IsIrregexpNativeCode(re,true));
re.test("7");
assertTrue(%IsIrregexpNativeCode(re,true));
assertFalse(%IsIrregexpBytecode(re,true));

// Testing String.replace method for non-global regexps.
re = /\w1/;
var subject = "a11";
subject.replace(re, "x");
assertTrue(%IsIrregexpBytecode(re, true));
subject.replace(re, "x");
assertTrue(%IsIrregexpNativeCode(re, true));

// Testing String.replace method for global regexps.
let re_g = /\w111/g;
// This regexp will not match, so it will only execute the bytecode once,
// without tiering-up and recompiling to native code.
subject.replace(re_g, "x");
assertTrue(%IsIrregexpBytecode(re_g, true));

// This regexp will match, so it will execute twice, and tier-up.
re_g = /\w1/g;
subject.replace(re_g, "x");
assertTrue(%IsIrregexpNativeCode(re_g, true));

// Testing String.replace method for global regexps with a function as a
// parameter. This will tier-up eagerly and compile to native code right
// away, even though the regexp is only executed once.
function f() { return "x"; }
re_g = /\w2/g;
subject.replace(re_g, f);
assertTrue(%IsIrregexpNativeCode(re_g, true));
