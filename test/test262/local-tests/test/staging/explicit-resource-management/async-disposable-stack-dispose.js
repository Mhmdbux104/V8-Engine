// Copyright (C) 2024 the V8 project authors. All rights reserved.
// This code is governed by the BSD license found in the LICENSE file.

/*---
description: |
  Test developer exposed AsyncDisposableStack protype methods disposeAsync().
includes: [asyncHelpers.js, compareArray.js]
flags: [async]
features: [explicit-resource-management]
---*/

// use() and dispose() method on normal value --------
// All tests should move to separate files
asyncTest(async function() {
  let valuesNormal = [];

  async function TestAsyncDisposableStackUse() {
    let stack = new AsyncDisposableStack();
    const disposable = {
      value: 1,
      [Symbol.asyncDispose]() {
        valuesNormal.push(42);
      }
    };
    stack.use(disposable);
    await stack.disposeAsync();
  };

  await TestAsyncDisposableStackUse();
  assert.compareArray(valuesNormal, [42]);
});

// disposing a disposed stack should not throw --------
asyncTest(async function() {
  let valuesWithTwiceDisposal = [];

  async function TestAsyncDisposableStackUseDisposingTwice() {
    let stack = new AsyncDisposableStack();
    const disposable = {
      value: 1,
      [Symbol.asyncDispose]() {
        valuesWithTwiceDisposal.push(42);
      }
    };
    stack.use(disposable);
    await stack.disposeAsync();
    await stack.disposeAsync();
  };

  await TestAsyncDisposableStackUseDisposingTwice();
  assert.compareArray(valuesWithTwiceDisposal, [42]);
});

// use() method on disposed stack --------
asyncTest(async function() {
  async function TestAsyncDisposableStackUseOnDisposedStack() {
    let stack = new AsyncDisposableStack();
    const disposable = {
      value: 1,
      [Symbol.asyncDispose]() {
        return 42;
      }
    };
    await stack.disposeAsync();
    stack.use(disposable);
  };

  await assert.throwsAsync(
      ReferenceError, () => TestAsyncDisposableStackUseOnDisposedStack(),
      'Cannot add values to a disposed stack!');
});

// use() method with error inside disposal method --------
asyncTest(async function() {
  async function TestAsyncDisposableStackUseDisposeMethodThrows() {
    {
      let stack = new AsyncDisposableStack();
      const disposable = {
        value: 1,
        [Symbol.asyncDispose]() {
          throw new Test262Error('Symbol.asyncDispose is throwing!');
        }
      };
      stack.use(disposable);
      await stack.disposeAsync();
    }
  };
  await assert.throwsAsync(
      Test262Error, () => TestAsyncDisposableStackUseDisposeMethodThrows(),
      'Symbol.asyncDisposeispose is throwing!');
});

// use() method with suppressed error of two disposal method errors--------
asyncTest(async function() {
  let firstDisposeError =
      new Test262Error('The first Symbol.asyncDispose is throwing!');
  let secondDisposeError =
      new Test262Error('The second Symbol.asyncDispose is throwing!');

  async function TestAsyncDisposableStackUseTwoDisposeMethodsThrow() {
    {
      let stack = new AsyncDisposableStack();
      const firstDisposable = {
        value: 1,
        [Symbol.asyncDispose]() {
          throw firstDisposeError;
        }
      };
      const secondDisposable = {
        value: 1,
        [Symbol.asyncDispose]() {
          throw secondDisposeError;
        }
      };
      stack.use(firstDisposable);
      stack.use(secondDisposable);
      await stack.disposeAsync();
    }
  };

  await assert.throwsAsync(
      SuppressedError,
      () => TestAsyncDisposableStackUseTwoDisposeMethodsThrow(),
      'An error was suppressed during disposal');

  async function RunTestAsyncDisposableStackUseTwoDisposeMethodsThrow() {
    try {
      await TestAsyncDisposableStackUseTwoDisposeMethodsThrow();
    } catch (error) {
      assert(
          error instanceof SuppressedError,
          'error is an instanceof SuppressedError');
      assert.sameValue(error.error, firstDisposeError, 'error.error');
      assert.sameValue(
          error.suppressed, secondDisposeError, 'error.suppressed');
    }
  }
  await RunTestAsyncDisposableStackUseTwoDisposeMethodsThrow();
});

// move() method on disposed stack --------
asyncTest(async function() {
  async function TestAsyncDisposableStackMoveOnDisposedStack() {
    let stack = new AsyncDisposableStack();
    await stack.disposeAsync();
    let newStack = stack.move();
  };

  await assert.throwsAsync(
      ReferenceError, () => TestAsyncDisposableStackMoveOnDisposedStack(),
      'Cannot move elements from a disposed stack!');
});

// move() method --------
asyncTest(async function() {
  let valuesNormal = [];

  async function TestAsyncDisposableStackMove() {
    let stack = new AsyncDisposableStack();
    const firstDisposable = {
      value: 1,
      [Symbol.asyncDispose]() {
        valuesNormal.push(42);
      }
    };
    const secondDisposable = {
      value: 2,
      [Symbol.asyncDispose]() {
        valuesNormal.push(43);
      }
    };
    stack.use(firstDisposable);
    stack.use(secondDisposable);
    let newStack = stack.move();
    await newStack.disposeAsync();
    // stack is already disposed, so the next line should do nothing.
    await stack.disposeAsync();
  };

  await TestAsyncDisposableStackMove();

  assert.compareArray(valuesNormal, [43, 42]);
});

// adopt() method on disposed stack --------
asyncTest(async function() {
  async function TestAsyncDisposableStackAdoptOnDisposedStack() {
    let stack = new AsyncDisposableStack();
    await stack.disposeAsync();
    stack.adopt(42, function(v) {
      return v
    });
  };
  await assert.throwsAsync(
      ReferenceError, () => TestAsyncDisposableStackAdoptOnDisposedStack(),
      'Cannot add values to a disposed stack!');
});

// adopt() method --------
asyncTest(async function() {
  let valuesNormal = [];

  async function TestAsyncDisposableStackAdopt() {
    let stack = new AsyncDisposableStack();
    stack.adopt(42, function(v) {
      valuesNormal.push(v)
    });
    const disposable = {
      value: 1,
      [Symbol.asyncDispose]() {
        valuesNormal.push(43);
      }
    };
    stack.use(disposable);
    stack.adopt(44, function(v) {
      valuesNormal.push(v)
    });
    await stack.disposeAsync();
  };

  await TestAsyncDisposableStackAdopt();
  assert.compareArray(valuesNormal, [44, 43, 42]);
});

// defer() method on disposed stack --------
asyncTest(async function() {
  async function TestAsyncDisposableStackDeferOnDisposedStack() {
    let stack = new AsyncDisposableStack();
    await stack.disposeAsync();
    stack.defer(() => console.log(42));
  };

  await assert.throwsAsync(
      ReferenceError, () => TestAsyncDisposableStackDeferOnDisposedStack(),
      'Cannot add values to a disposed stack!');
});

// defer() method --------
asyncTest(async function() {
  let deferValuesNormal = [];

  async function TestAsyncDisposableStackDefer() {
    let stack = new AsyncDisposableStack();
    stack.defer(() => deferValuesNormal.push(42));
    const disposable = {
      value: 1,
      [Symbol.asyncDispose]() {
        deferValuesNormal.push(43);
      }
    };
    stack.use(disposable);
    stack.defer(() => deferValuesNormal.push(44));
    await stack.disposeAsync();
  };

  await TestAsyncDisposableStackDefer();
  assert.compareArray(deferValuesNormal, [44, 43, 42]);
});
