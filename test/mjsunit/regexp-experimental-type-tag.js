// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --enable-experimental-regexp-engine

function IsExperimental(regexp) {
  assertEquals(%RegexpTypeTag(regexp), "EXPERIMENTAL");
}

// The empty regexp.
IsExperimental(new RegExp(""));

// Patterns without special operators.
IsExperimental(/asdf/);
IsExperimental(/1 23/);
// Escaped operators, otherwise plain string:
IsExperimental(/123\*\.\(fj\[f\]jf\?/);
// Some two byte values:
IsExperimental(/aa쁰fsd섊ffsd/);
// A pattern with surrogates, but without unicode flag.
IsExperimental(/adf💩fsdf/);

// Disjunction.
IsExperimental(/asdf|123/);
IsExperimental(/asdf|123|fj|f|a/);
IsExperimental(/123|/);

// Character ranges.
IsExperimental(/[abc]/);
IsExperimental(/[0-9]/);
IsExperimental(/[^0-9]/);
IsExperimental(/\w\d/);
// [💩] without unicode flag is a character range matching the two surrogate
// characters that 💩 is composed of.
IsExperimental(/[💩]/);

// Greedy quantifier for 0 or more matches.
IsExperimental(/x*/);
IsExperimental(/asdf*/);

// Non-capturing groups and nested operators.
IsExperimental(/(?:)/);
IsExperimental(/(?:asdf)/);
IsExperimental(/(?:asdf|123)/);
IsExperimental(/(?:asdf[0-9](?:x|yz))*/);

// Global regexps.
IsExperimental(/asdf/g);
