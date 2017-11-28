// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

let old_foo_called = 0;
let new_foo_called = 0;

function Foo() {
}

Foo.prototype.foo = function() { ++old_foo_called; }

function Bar() {
}

// Make sure Bar.prototype is in dictionary mode.
Bar.prototype = Object.create(Foo.prototype);

for (let i = 0; i < 2000; ++i) {
  let s = "Bar.prototype.a" + i + " = function() {}";
  eval(s);
}

let o = new Bar();

for (let i = 0; i < 100; ++i) {
  // First, the property is looked up from Foo.
  o.foo();

  // Add the property in a dictionary-mode prototype between o and Foo.
  if (i == 49) {
    Bar.prototype.foo = function() { ++new_foo_called; }
  }
}

assertEquals(old_foo_called, 50);
ssertEquals(new_foo_called, 50);
