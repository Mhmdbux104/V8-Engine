// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --harmony-regexp-match-indices

// sanity test.
{
  const re = /a+(?<Z>z)?/;
  const s = "xaaaz";
  const m = re.exec(s);

  assertEquals(m.indices, [[1, 5], [4, 5]]);
  assertEquals(m.indices.groups, {'Z': [4, 5]})
}

// capture groups that are not matched return `undefined`.
{
  const re = /a+(?<Z>z)?/;
  const m = re.exec("xaaay");

  assertEquals(m.indices, [[1, 4], undefined]);
  assertEquals(m.indices.groups, {'Z': undefined});
}

// two capture groups.
{
  const re = /a+(?<A>zz)?(?<B>ii)?/;
  const m = re.exec("xaaazzii");

  assertEquals(m.indices, [[1, 8], [4, 6], [6, 8]]);
  assertEquals(m.indices.groups, {'A': [4, 6], 'B': [6, 8]});
}

// no capture groups.
{
  const re = /a+/;
  const m = re.exec("xaaazzii");

  assertEquals(m.indices [[1, 4]]);
  assertEquals(m.indices.groups, undefined);
}

// no match.
{
  const re = /a+/;
  const m = re.exec("xzzii");

  assertEquals(null, m);
}
