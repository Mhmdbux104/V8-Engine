// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --harmony-struct --allow-natives-syntax

(function TestRegistryHitWithFieldsOnly() {
  let T1 = new SharedStructType(['x', 'y'], "Fields");
  let T2 = new SharedStructType(['x', 'y'], "Fields");
  %HaveSameMap(new T1, new T2);
})();

(function TestRegistryHitWithElementsOnly() {
  let T1 = new SharedStructType([0, 4], "Elements");
  let T2 = new SharedStructType([0, 4], "Elements");
  %HaveSameMap(new T1, new T2);
})();

(function TestRegistryHitWithFieldsAndElements() {
  let T1 = new SharedStructType([0, "x", 4, "y"], "FieldsAndElements");
  let T2 = new SharedStructType([0, "x", 4, "y"], "FieldsAndElements");
  %HaveSameMap(new T1, new T2);
})();

assertThrows(function TestRegistryMismatchLength() {
  let T1 = new SharedStructType(["x"], "MismatchLength");
  let T2 = new SharedStructType(["x", "y"], "MismatchLength");
}, TypeError);

assertThrows(function TestRegistryMismatchOrder() {
  let T1 = new SharedStructType(["y", "x"], "MismatchOrder");
  let T2 = new SharedStructType(["x", "y"], "MismatchOrder");
}, TypeError);

assertThrows(function TestRegistryMismatchElementsLength() {
  let T1 = new SharedStructType([0, 1], "MismatchElementsLength");
  let T2 = new SharedStructType([0], "MismatchElementsLength");
}, TypeError);

assertThrows(function TestRegistryMismatchElements() {
  let T1 = new SharedStructType([0, 1], "MismatchElements");
  let T2 = new SharedStructType([2, 3], "MismatchElements");
}, TypeError);
