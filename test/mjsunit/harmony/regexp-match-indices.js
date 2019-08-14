// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// sanity test
{
  // indices are relative to start of the input string:
  const re = /a+(?<Z>z)?/;
  const s = "xaaaz";
  const m = re.exec(s);

  // First match
  assertEquals(m.indices[0], [1, 5]);
  assertEquals(s.slice(...m.indices[0]), "aaaz");

  // Second match
  assertEquals(m.indices[1], [4, 5]);
  assertEquals(s.slice(...m.indices[1]), "z");

  // Named capture
  assertEquals(Object.keys(m.indices.groups), ["Z"])
  assertEquals(m.indices.groups["Z"], [4, 5]);
  assertEquals(s.slice(...m.indices.groups["Z"]), "z");
}

// capture groups that are not matched return `undefined`
{
  const re = /a+(?<Z>z)?/;
  const m = re.exec("xaaay");
  assertEquals(m.indices[0], [1, 4]);
  assertEquals(m.indices[1], undefined);
  assertEquals(m.indices.groups["Z"], undefined);
}

// two capture groups
{
  const re = /a+(?<A>zz)?(?<B>ii)?/;
  const m = re.exec("xaaazzii");

  assertEquals(Object.keys(m.indices.groups), ["A", "B"]);
  assertEquals(m.indices[0], [1, 8]);
  assertEquals(m.indices[1], [4, 6]);
  assertEquals(m.indices[2], [6, 8]);
  assertEquals(m.indices.groups["A"], [4, 6]);
  assertEquals(m.indices.groups["B"], [6, 8]);
}

// no capture groups
{
  const re = /a+/;
  const m = re.exec("xaaazzii");

  assertEquals(m.indices[0], [1, 4]);
  assertEquals(m.groups, undefined);
}
