// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --no-enable-experimental-regexp-engine

const kNoBacktrackLimit = 0;  // To match JSRegExp::kNoBacktrackLimit.
const re0 = %NewRegExpWithBacktrackLimit("(\\d+)+x", "", kNoBacktrackLimit);
const re1 = %NewRegExpWithBacktrackLimit("(\\d+)+x", "", 50);

// Backtracks remain below the limit on this subject string.
{
  let s = "3333ax3333x";
  assertArrayEquals(["3333x", "3333"], re0.exec(s));
  assertEquals("IRREGEXP", %RegexpTypeTag(re0));

  assertArrayEquals(["3333x", "3333"], re1.exec(s));
  assertEquals("IRREGEXP", %RegexpTypeTag(re1));
}

// A longer subject exceeds the limit, so we should fall back to the
// experimental engine.
{
  let s = "333333333ax3333x";
  assertArrayEquals(["3333x", "3333"], re0.exec(s));
  assertEquals("IRREGEXP", %RegexpTypeTag(re0));

  assertArrayEquals(["3333x", "3333"], re1.exec(s));
  assertEquals("EXPERIMENTAL", %RegexpTypeTag(re1));
}

// ATOM regexp construction with a limit; in this case the limit should just be
// ignored, ATOMs never backtrack.
{
  const re = %NewRegExpWithBacktrackLimit("ax", "", 50);
  let s = "3333ax3333x";
  assertArrayEquals(["ax"], re.exec(s));
}
