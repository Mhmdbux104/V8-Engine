// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-symbol-as-weakmap-key

(function TestWeakMapWithNonRegisteredSymbolKey() {
  const key = Symbol("123");
  const value = 1;
  const map = new WeakMap()
  assertFalse(map.has(key));
  assertSame(undefined, map.get(key));
  assertFalse(map.delete(key));
  assertSame(map, map.set(key, value));
  assertSame(value, map.get(key));
  assertTrue(map.has(key));
  assertTrue(map.delete(key));
  assertFalse(map.has(key));
  assertSame(undefined, map.get(key));
  assertFalse(map.delete(key));
  assertFalse(map.has(key));
  assertSame(undefined, map.get(key));
}())

(function TestWeakMapWithRegisteredSymbolKey() {
  const key = Symbol.for("123");
  const value = 1;
  const map = new WeakMap()
  assertFalse(map.has(key));
  assertSame(undefined, map.get(key));
  assertFalse(map.delete(key));
  assertThrows(() => {
    map.set(key, value)
  }, TypeError, "Invalid value used as weak map key")
  assertFalse(map.has(key));
  assertSame(undefined, map.get(key));
  assertFalse(map.delete(key));
  assertFalse(map.has(key));
  assertSame(undefined, map.get(key));
}())

(function TestWeakSetWithNonRegisteredSymbolKey() {
  const key = Symbol("123")
  const set = new WeakSet()
  assertFalse(set.has(key));
  assertFalse(set.delete(key));
  assertSame(set, set.add(key));
  assertTrue(set.has(key));
  assertTrue(set.delete(key));
  assertFalse(set.has(key));
  assertFalse(set.delete(key));
  assertFalse(set.has(key));
}())

(function TestWeakSetWithRegisteredSymbolKey() {
  const key = Symbol.for("123")
  const set = new WeakSet()
  assertFalse(set.has(key));
  assertFalse(set.delete(key));

  assertThrows(() => {
    assertSame(set, set.add(key));
  }, TypeError, "Invalid value used in weak set")

  assertTrue(set.has(key));
  assertTrue(set.delete(key));
  assertFalse(set.has(key));
  assertFalse(set.delete(key));
  assertFalse(set.has(key));
}())
