// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

const SPARSE_LENGTH = 2**25+1;

(function Empty() {
  const b = new Array(SPARSE_LENGTH);

  assertTrue(%HasDictionaryElements(b));
  assertSame('', b.join(''));
  assertSame(','.repeat(SPARSE_LENGTH - 1), b.join());
})();

(function HoleyStart() {
  const b = new Array(SPARSE_LENGTH);
  b[0] = 'a';

  assertTrue(%HasDictionaryElements(b));
  assertSame('a', b.join(''));
  assertSame('a' + ','.repeat(SPARSE_LENGTH - 1), b.join(','));
  assertSame(`a${','.repeat(SPARSE_LENGTH - 1)}`, b.join(','));
})();

(function HoleyEnd() {
  const b = new Array(SPARSE_LENGTH);
  b[SPARSE_LENGTH - 1] = 'a';

  assertTrue(%HasDictionaryElements(b));
  assertSame('a', b.join(''));
  assertSame(`${','.repeat(SPARSE_LENGTH - 1)}a`, b.join(','));
})();

(function HoleyStartEnd() {
  const b = new Array(SPARSE_LENGTH);
  const index = SPARSE_LENGTH >> 1;
  b[index] = 'a';

  assertTrue(%HasDictionaryElements(b));
  assertSame('a', b.join(''));

  const expectedStart = ','.repeat(index);
  const expectedEnd = ','.repeat(SPARSE_LENGTH - index - 1);
  assertSame(`${expectedStart}a${expectedEnd}`, b.join(','));
})();

(function HoleyMiddle() {
  const b = new Array(SPARSE_LENGTH);
  b[0] = 'a';
  b[SPARSE_LENGTH - 1] = 'b';

  assertTrue(%HasDictionaryElements(b));
  assertSame('ab', b.join(''));
  assertSame(`a${','.repeat(SPARSE_LENGTH - 1)}b`, b.join(','));
})();

(function HoleyStartMiddleEnd() {
  const b = new Array(SPARSE_LENGTH);
  b[10] = 'a';
  b[SPARSE_LENGTH - 10] = 'b';

  assertTrue(%HasDictionaryElements(b));
  assertSame('ab', b.join(''));

  const expectedStart = ','.repeat(10);
  const expectedMiddle = ','.repeat(SPARSE_LENGTH - 10 - 10);
  const expectedEnd = ','.repeat(9);
  assertSame(`${expectedStart}a${expectedMiddle}b${expectedEnd}`, b.join(','));
})();
