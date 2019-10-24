// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --harmony-string-replaceall

assertEquals('a-b-c-d', 'a+b+c+d'.replaceAll('+', '-'));
assertEquals('aaaa', 'abcd'.replaceAll(/./g, 'a'));
assertEquals('', ''.replaceAll('a', 'b'));
assertEquals('b', ''.replaceAll('', 'b'));
assertEquals('_x_x_x_', 'xxx'.replaceAll('', '_'));

{
  let positions = [];
  assertEquals('bcb', 'aca'.replaceAll('a', (searchString, position, string) => {
    assertEquals('a', searchString);
    assertEquals('aca', string);
    positions.push(position);
    return 'b';
  }));
  assertEquals(positions, [0,2]);
}

(function NonGlobalRegex() {
  assertThrows(
      () => { 'ab'.replaceAll(/./, '.'); },
      TypeError);
})();
