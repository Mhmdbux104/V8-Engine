// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax
// Flags: --no-enable-experimental-regexp-engine
// Flags: --regexp-tier-up --regexp-tier-up-ticks 1

const kNoBacktrackLimit = 0;  // To match JSRegExp::kNoBacktrackLimit.
const re0 = %NewRegExpWithBacktrackLimit("(\\d+)+x", "", kNoBacktrackLimit);
const re1 = %NewRegExpWithBacktrackLimit("(\\d+)+x", "", 50);

// Backtracks remain below the limit on this subject string.
{
  let s = "3333ax3333x";
  assertArrayEquals(["3333x", "3333"], re0.exec(s));
  assertArrayEquals(["3333x", "3333"], re1.exec(s));
}

// A longer subject exceeds the limit, but we should still return the correct
// result via fallback to the experimental engine. This should be the case for
// cold (interpreted) and warm (native/jit) regexps.
{
  const re0 = %NewRegExpWithBacktrackLimit("(\\d+)+x", "", kNoBacktrackLimit);
  const re1 = %NewRegExpWithBacktrackLimit("(\\d+)+x", "", 50);
  let s = "333333333ax3333x";
  assertArrayEquals(["3333x", "3333"], re0.exec(s));
  assertArrayEquals(["3333x", "3333"], re1.exec(s));
  assertArrayEquals(["3333x", "3333"], re0.exec(s));
  assertArrayEquals(["3333x", "3333"], re1.exec(s));
}

// For regexps that are not supported by the experimental engine we should
// return null if we backtrack too much.
{
  const re = %NewRegExpWithBacktrackLimit("(\\d+)+x(?=f)", "", 50);
  let s = "333333333ax3333xf";
  assertEquals(null, re.exec(s));
}

// ATOM regexp construction with a limit; in this case the limit should just be
// ignored, ATOMs never backtrack.
{
  const re = %NewRegExpWithBacktrackLimit("ax", "", 50);
  let s = "3333ax3333x";
  assertArrayEquals(["ax"], re.exec(s));
}
