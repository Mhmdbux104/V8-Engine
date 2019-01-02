// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Tests if class declarations in parameter list are correctly handled.
function v_2(
v_3 = class v_4 {
    get [[] = ';']() { }
}
) { }
v_2();

// Test object inside a class in a parameter list
(function f(
v_3 = class v_4 {
    get [{} = ';']() { }
}
) { })();

// Test array destructuring in parameters
(function f(p1 = [1, 2, 3]) {})();

// Test destructuring array with spread in parameters
var a = [1, 2, 3];
(function f1(p = [0, ...a, 4]) { })();

// Test object destructuring in parameters
(function f1(p = {a: 1, b: 2}) { })()
