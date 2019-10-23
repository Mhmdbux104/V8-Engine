// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

var get_count = 0;
var has_count = 0;
var property_descriptor_count = 0;
globalThis.__proto__ = new Proxy({},
                                 {get() {get_count++},
                                  has() {has_count++;},
                                  getOwnPropertyDescriptor() {property_desciptor_count++}});
function checkCounts(count) {
  assertEquals(has_count, count);
  assertEquals(get_count, 0);
  assertEquals(property_descriptor_count, 0);
}

function load_lookup_global() {
  eval("var b = 10");
  x;
}
assertThrows(load_lookup_global, ReferenceError);
checkCounts(1);

%EnsureFeedbackVectorForFunction(load_lookup_global);
assertThrows(load_lookup_global, ReferenceError);
checkCounts(2);
assertThrows(load_lookup_global, ReferenceError);
checkCounts(3);
assertThrows(load_lookup_global, ReferenceError);
checkCounts(4);

function load_global() {
  x;
}
assertThrows(load_global, ReferenceError);
checkCounts(5);

%EnsureFeedbackVectorForFunction(load_global);
assertThrows(load_global, ReferenceError);
checkCounts(6);
assertThrows(load_global, ReferenceError);
checkCounts(7);
