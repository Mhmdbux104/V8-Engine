// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --allow-natives-syntax

function TestDetachSucceeds(originalKey, detachKey) {
  const ab = new ArrayBuffer(100);
  %ArrayBufferSetDetachKey(ab, originalKey);
  %ArrayBufferDetach(ab, detachKey);
  assertEquals(0, ab.byteLength);
}

function TestDetachFails(originalKey, detachKey) {
  const ab = new ArrayBuffer(100);
  %ArrayBufferSetDetachKey(ab, originalKey);
  assertThrows(() => { %ArrayBufferDetach(ab, detachKey); });
  assertEquals(100, ab.byteLength);
}

(function DetachWithKey() {
  TestDetachSucceeds("foo", "foo");
  const part1 = "fo";
  const part2 = "o";
  TestDetachSucceeds("foo", part1 + part2);
  TestDetachSucceeds(1337, 1337);
  TestDetachSucceeds(null, null);
  const obj = {a: 1};
  TestDetachSucceeds(obj, obj);
  // If the detach key is undefined, anything goes.
  TestDetachSucceeds(undefined, "foo");

  TestDetachFails("foo", "bar");
  TestDetachFails("foo", undefined);
  TestDetachFails(1337, 1338);
  TestDetachFails(1337, undefined);
  TestDetachFails(null, 0);
  TestDetachFails(null, undefined);
  TestDetachFails({a: 1}, {a: 1});
})();

(function DetachTwice() {
  // If the detach key is wrong, and error is thrown even if the buffer was
  // already detached.
  const ab = new ArrayBuffer(100);
  %ArrayBufferSetDetachKey(ab, "foo");

  %ArrayBufferDetach(ab, "foo");
  assertEquals(0, ab.byteLength);

  assertThrows(() => { %ArrayBufferDetach(ab, "bar"); });
})();
