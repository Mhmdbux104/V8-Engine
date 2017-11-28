// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

function TestAddingPropertyToDictionaryPrototype() {
  let foo_func_called = 0;
  let bar_func_called = 0;

  function Foo() {
  }

  Foo.prototype.func = function() { ++foo_func_called; }

  function Bar() {
  }

  // Make sure Bar.prototype is in dictionary mode.
  Bar.prototype = Object.create(Foo.prototype);

  for (let i = 0; i < 2000; ++i) {
    let s = "Bar.prototype.a" + i + " = function() {}";
    eval(s);
  }

  let o = new Bar();

  for (let i = 0; i < 60; ++i) {
    // First, the property is looked up from Foo.
    o.func();

    // Add the property in a dictionary-mode prototype between o and Foo.
    if (i == 49) {
      Bar.prototype.func = function() { ++bar_func_called; }
    }
  }

  assertEquals(foo_func_called, 50);
  assertEquals(bar_func_called, 10);
}

TestAddingPropertyToDictionaryPrototype();

function TestDeletingPropertyFromDictionaryPrototype() {
  let foo_func_called = 0;
  let bar_func_called = 0;

  function Foo() {
  }

  Foo.prototype.func = function() { ++foo_func_called; }

  function Bar() {
  }

  // Make sure Bar.prototype is in dictionary mode.
  Bar.prototype = Object.create(Foo.prototype);

  for (let i = 0; i < 2000; ++i) {
    let s = "Bar.prototype.a" + i + " = function() {}";
    eval(s);
  }
  Bar.prototype.func = function() { ++bar_func_called; }

  let o = new Bar();

  for (let i = 0; i < 60; ++i) {
    // First, the property is looked up from Bar.
    o.func();

    if (i == 49) {
      delete Bar.prototype.func;
    }
  }

  assertEquals(foo_func_called, 10);
  assertEquals(bar_func_called, 50);
}

TestDeletingPropertyFromDictionaryPrototype();
