// Copyright (C) 2024 the V8 project authors. All rights reserved.
// This code is governed by the BSD license found in the LICENSE file.

/*---
description: Test developer exposed DisposableStack protype methods.
features: [explicit-resource-management]
---*/

const disposable = {
  value: 1,
  [Symbol.dispose]() {
    console.log('Disposing the object!')
  }
};

// DisposableStack prototype -----------------------------
function TestDisposableStackPrototype() {};

// use() method on null
(function TestDisposableStackUse() {
  let stack = new DisposableStack();
  stack.use(null);
  assert.sameValue(stack.length, 0, 'Length of the stack is 0');
})();

// use() method on undefined
(function TestDisposableStackUse() {
  let stack = new DisposableStack();
  stack.use(undefined);
  assert.sameValue(stack.length, 0, 'Length of the stack is 0');
})();

// use() method on normal value
(function TestDisposableStackUse() {
  let stack = new DisposableStack();
  stack.use(disposable);
  assert.sameValue(stack.length, 1, 'Length of the stack is 1');
})();

// use() method on diposed stack
function TestDisposableStackUseOnDisposedStack() {
  let stack = new DisposableStack();
  stack.dispose();
  stack.use(disposable);
};

assert.throws(
    ReferenceError, () => TestDisposableStackUseOnDisposedStack(),
    'Cannot add values to a disposed stack!');
