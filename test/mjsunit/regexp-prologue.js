// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --regexp-tier-up --regexp-tier-up-ticks=1
// Flags: --allow-natives-syntax --no-force-slow-path --no-regexp-interpret-all

const kLatin1 = true;
const kUnicode = false;

let re = new RegExp('^.$');
console.log("DOING re.test('a');");
re.test("a");
console.log("DOING re.test('π');");
re.test("π");
console.log("DOING re.test('π');");
re.test("π");
console.log("DOING re.test('6');");
re.test("6");
console.log("after re.test('6');");

assertFalse(%RegexpHasBytecode(re, kLatin1));
assertTrue(!%RegexpHasBytecode(re, kLatin1) &&
            %RegexpHasNativeCode(re,kLatin1));
assertTrue(!%RegexpHasBytecode(re, kUnicode) &&
            %RegexpHasNativeCode(re,kUnicode));
console.log("DOING re.test('7');");
re.test("7");

re.test("π");

re.test("a");

for (var i=0; i < 100; i++) {
    re.test(i + "");
}
%RegexpHasBytecode(re, kUnicode);

assertTrue(!%RegexpHasBytecode(re, kLatin1) &&
            %RegexpHasNativeCode(re,kLatin1));
assertTrue(!%RegexpHasBytecode(re, kUnicode) &&
            %RegexpHasNativeCode(re,kUnicode));

/foo/g.test("foobar");
