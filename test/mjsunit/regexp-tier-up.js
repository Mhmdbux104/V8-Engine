// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --regexp-tier-up --allow-natives-syntax

// Testing RegExp.test method which calls into Runtime_RegExpExec.
let re = /^.$/;

// Testing first execution of regexp with one-byte string subject.
re.test("a");
assertTrue(%RegexpHasBytecode(re, true));
// Testing second execution of regexp now with a two-byte string subject.
// This will compile to native code because we have a single tick counter
// for both string representations.
re.test("π");
assertTrue(%RegexpHasNativeCode(re,false));
// Testing tier-up when we're back to executing the regexp with a one byte
// string.
re.test("6");
assertTrue(%RegexpHasNativeCode(re,true));
re.test("7");
assertTrue(%RegexpHasNativeCode(re,true));
assertFalse(%RegexpHasBytecode(re,true));

// Testing String.replace method for non-global regexps.
re = /\w1/;
var subject = "a11";
subject.replace(re, "x");
assertTrue(%RegexpHasBytecode(re, true));
subject.replace(re, "x");
assertTrue(%RegexpHasNativeCode(re, true));

// Testing String.replace method for global regexps.
let re_g = /\w111/g;
// This regexp will not match, so it will only execute the bytecode once,
// without tiering-up and recompiling to native code.
subject.replace(re_g, "x");
assertTrue(%RegexpHasBytecode(re_g, true));

// This regexp will match, so it will execute twice, and tier-up.
re_g = /\w1/g;
subject.replace(re_g, "x");
assertTrue(%RegexpHasNativeCode(re_g, true));

// Testing String.replace method for global regexps with a function as a
// parameter. This will tier-up eagerly and compile to native code right
// away, even though the regexp is only executed once.
function f() { return "x"; }
re_g = /\w2/g;
subject.replace(re_g, f);
assertTrue(%RegexpHasNativeCode(re_g, true));
