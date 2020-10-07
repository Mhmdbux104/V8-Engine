// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax
// Flags: --no-enable-experimental-regexp-engine
// Flags: --regexp-tier-up --regexp-tier-up-ticks 1
// Flags: --enable-experimental-regexp-engine-on-excessive-backtracks

const kNoBacktrackLimit = 0;  // To match JSRegExp::kNoBacktrackLimit.

// Backtracks remain below the limit on this subject string.
{
  const re0 = %NewRegExpWithBacktrackLimit("(\\d+)+x", "", kNoBacktrackLimit);
  const re1 = new RegExp("(\\d+)+x", "");
  let s = "3333ax3333x";
  assertArrayEquals(["3333x", "3333"], re0.exec(s));
  assertArrayEquals(["3333x", "3333"], re1.exec(s));
}

// A longer subject exceeds the limit, but we should still return the correct
// result via fallback to the experimental engine. This should be the case for
// cold (interpreted) and warm (native/jitted) regexps.
{
  const re0 = %NewRegExpWithBacktrackLimit("(\\d+)+x", "", kNoBacktrackLimit);
  const re1 = new RegExp("(\\d+)+x", "");
  let s = "333333333ax3333x";

  // First round, via the interpreter.
  assertArrayEquals(["3333x", "3333"], re0.exec(s));
  assertArrayEquals(["3333x", "3333"], re1.exec(s));

  // Second round with jitted code.
  assertArrayEquals(["3333x", "3333"], re0.exec(s));
  assertArrayEquals(["3333x", "3333"], re1.exec(s));
}

// For regexps that are not supported by the experimental engine we should
// return null if we backtrack too much.
{
  const re = %NewRegExpWithBacktrackLimit("(\\d+)+x(?=f)", "", 50);
  let s = "333333333ax3333xf";
  assertEquals(null, re.exec(s));
  assertEquals(null, re.exec(s));
  assertEquals(null, re.exec(s));
}

// We should report accurate results on patterns for which irregexp suffers
// from catastrophic backtracking.
{
  const re = new RegExp(".+".repeat(100) + "x");
  const s = "a".repeat(100) + "x" + "a".repeat(99);

  // Try on the first run; this should start with the irregexp interpreter and
  // then fall back to experimental.
  assertArrayEquals(["a".repeat(100) + "x"], re.exec(s));

  // Warm up regexp.
  re.exec("aa");

  // Try again on bad input string.  This time we execute native irregexp code
  // initially.
  assertArrayEquals(["a".repeat(100) + "x"], re.exec(s));
}

// ATOM regexp construction with a limit; in this case the limit should just be
// ignored, ATOMs never backtrack.
{
  const re = %NewRegExpWithBacktrackLimit("ax", "", 50);
  let s = "3333ax3333x";
  assertArrayEquals(["ax"], re.exec(s));
}
