// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --harmony-struct --allow-natives-syntax

(function TestRegistryHitWithFieldsOnly() {
  let T1 = new SharedStructType(['x', 'y'], "Fields");
  let T2 = new SharedStructType(['x', 'y'], "Fields");
  assertNotSame(T1, T2);
  %HaveSameMap(new T1, new T2);
})();

(function TestRegistryHitWithElementsOnly() {
  let T1 = new SharedStructType([0, 4], "Elements");
  let T2 = new SharedStructType([0, 4], "Elements");
  assertNotSame(T1, T2);
  %HaveSameMap(new T1, new T2);
})();

(function TestRegistryHitWithFieldsAndElements() {
  let T1 = new SharedStructType([0, "x", 4, "y"], "FieldsAndElements");
  let T2 = new SharedStructType([0, "x", 4, "y"], "FieldsAndElements");
  assertNotSame(T1, T2);
  %HaveSameMap(new T1, new T2);
})();

(function TestRegistryMismatchLength() {
  let T1 = new SharedStructType(["x"], "MismatchLength");
  assertThrows(() => {
    new SharedStructType(["x", "y"], "MismatchLength");
  }, TypeError);
})();

(function TestRegistryMismatchOrder() {
  let T1 = new SharedStructType(["y", "x"], "MismatchOrder");
  assertThrows(() => {
    new SharedStructType(["x", "y"], "MismatchOrder");
  }, TypeError);
})();

(function TestRegistryMismatchElementsLength() {
  let T1 = new SharedStructType([0, 1], "MismatchElementsLength");
  assertThrows(() => {
    new SharedStructType([0], "MismatchElementsLength");
  }, TypeError);
})();

(function TestRegistryMismatchElements() {
  let T1 = new SharedStructType([0, 1], "MismatchElements");
  assertThrows(() => {
    new SharedStructType([2, 3], "MismatchElements");
  }, TypeError);
})();
