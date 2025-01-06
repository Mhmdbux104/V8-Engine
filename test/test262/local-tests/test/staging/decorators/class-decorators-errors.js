// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/*---
description: Test decorators non-callable errors.
features: [decorators]
---*/

(function TestDecoratorIsNotCallable() {
  let decorator1 = 0;
  function decoratorFactory() {
    return 'decorator'
  };
  let object = {decorator: new Proxy({}, {})};

  assert.throws(TypeError, () => {eval('@decorator1 class A {}')});
  assert.throws(TypeError, () => {eval('@decoratorFactory() class B {}')});
  assert.throws(TypeError, () => {eval('@(3) class C {}')})
  assert.throws(TypeError, () => {eval('@object.decorator class D {}')})
})();

(function TestDecoratorReturnNonCallableOrUndefined() {
  function decorator1() {
    return 0;
  }
  function decoratorFactory() {
    return () => 'decorator';
  }
  let object = {decorator: () => new Proxy({}, {})};

  assert.throws(TypeError, () => {eval('@decorator1 class A {}')});
  assert.throws(TypeError, () => {eval('@decoratorFactory() class B {}')});
  assert.throws(TypeError, () => {eval('@(()=>3) class C {}')})
  assert.throws(TypeError, () => {eval('@object.decorator class D {}')})
})();
