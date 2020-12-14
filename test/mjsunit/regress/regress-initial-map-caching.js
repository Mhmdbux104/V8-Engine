// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

(function TestManualCloning() {
  function Clone(o) {
    let c = Object.create(o.__proto__);
    for (k in o) {
      if (!o.hasOwnProperty(k)) continue;
      c[k] = o[k];
    }
    return c;
  }

  function A() {
    this.x = 0;
    this.y = 5;
    this.z = 123;
  }
  A.prototype.foo = function() { return 42; }
  A.prototype.bar = function() { return 153; }

  for (let i = 0; i < 100; i++) {
    let o = new A();
    let c = Clone(o);
    // Ensure that initial map for constructors with small number of in-object
    // properties is cached in Object.create() slot of prototype info.
    assertTrue(%HaveSameMap(o, c));
  }
})();


(function TestInheritanceSetup() {
  let prototype_factory_instance = null;

  function inherit(superclass, subclass) {
    function prototype_factory() { this.constructor = subclass };
    prototype_factory.prototype = superclass.prototype;
    if (!prototype_factory_instance) {
      prototype_factory_instance = new prototype_factory();
    }
    let new_prototype = new prototype_factory();
    // Ensure that all objects created via 'new prototype_factory()' share
    // initial map via superclass.prototype's Object.create() map cache.
    assertTrue(%HaveSameMap(prototype_factory_instance, new_prototype));

    subclass.prototype = new_prototype;
  }

  function Base() {
    this.a = 0;
    this.b = 0;
  }
  let base = new Base();

  for (let i = 0; i < 100; i++) {
    let F = new Function('return 42;');
    inherit(Base, F);
  }
})();
