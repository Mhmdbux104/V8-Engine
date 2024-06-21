// Copyright (C) 2024 the V8 project authors. All rights reserved.
// This code is governed by the BSD license found in the LICENSE file.

/*---
description: Test if disposed methods are called in correct async syntax.
includes: [asyncHelpers.js, compareArray.js]
flags: [async]
features: [explicit-resource-management]
---*/

// Block ----------------
asyncTest(async function() {
  let blockValues = [];

  {
    await using x = {
      value: 1,
      [Symbol.asyncDispose]() {
        blockValues.push(42);
      }
    };
    await using y = {
      value: 1,
      [Symbol.asyncDispose]() {
        blockValues.push(43);
      }
    };
    blockValues.push(44);
  }

  assert.compareArray(blockValues, [44, 43, 42]);
});

// CaseBlock --------------
asyncTest(async function() {
  let caseBlockValues = [];

  let label = 1;
  switch (label) {
    case 1:
      await using x = {
        value: 1,
        [Symbol.asyncDispose]() {
          caseBlockValues.push(42);
        }
      };
  }
  caseBlockValues.push(43);

  assert.compareArray(caseBlockValues, [42, 43]);
});

// ForStatement --------------
asyncTest(async function() {
  let forStatementValues = [];

  for (let i = 0; i < 3; i++) {
    await using x = {
      value: i,
      [Symbol.asyncDispose]() {
        forStatementValues.push(this.value);
      }
    };
  }
  forStatementValues.push(3);

  assert.compareArray(forStatementValues, [0, 1, 2, 3]);
})

// ForInStatement --------------
asyncTest(async function() {
  let forInStatementValues = [];

  for (let i in [0, 1]) {
    await using x = {
      value: i,
      [Symbol.asyncDispose]() {
        forInStatementValues.push(this.value);
      }
    };
  }
  forInStatementValues.push('2');

  assert.compareArray(forInStatementValues, ['0', '1', '2']);
})


// ForOfStatement --------------
asyncTest(async function() {
  let forOfStatementValues = [];

  for (let i of [0, 1]) {
    await using x = {
      value: i,
      [Symbol.asyncDispose]() {
        forOfStatementValues.push(this.value);
      }
    };
  }
  forOfStatementValues.push(2);

  assert.compareArray(forOfStatementValues, [0, 1, 2]);
})

// FunctionBody --------------
asyncTest(async function() {
  let functionBodyValues = [];

  (async function TestUsingInFunctionBody() {
    await using x = {
      value: 1,
      [Symbol.asyncDispose]() {
        functionBodyValues.push(42);
      }
    };
    await using y = {
      value: 2,
      [Symbol.asyncDispose]() {
        functionBodyValues.push(43);
      }
    };
  })();
  assert.compareArray(functionBodyValues, [43]); // How to complete this test?
})

// GeneratorBody --------------
// FAIL
asyncTest(async function() {
  let generatorBodyValues = [];

  async function* gen() {
    await using x = {
      value: 1,
      [Symbol.asyncDispose]() {
        generatorBodyValues.push(42);
      }
    };
    yield x;
  }

  (async function TestUsingInGeneratorBody() {
    let iter = gen();
    iter.next();
    iter.next();
    generatorBodyValues.push(43);
  })();
  assert.compareArray(generatorBodyValues, [42, 43]);
})

// ClassStaticBlockBody --------------
// FAIL
asyncTest(async function(){
  let classStaticBlockBodyValues = [];

  class staticBlockClass {
    static {
      await using x = {
        value: 1,
        [Symbol.asyncDispose]() {
          classStaticBlockBodyValues.push(42);
        }
      };
    }
  }

  (function TestUsingInAsyncFunctionBody() {
    let example = new staticBlockClass();
  })();
  assert.compareArray(classStaticBlockBodyValues, [42]);
})

// Lack of dispose method
asyncTest(async function() {
  let values = [];

  async function TestUsingWithoutDisposeMethod() {
    {
      await using x = {value: 1};
      values.push(43);
    }
  };
  assert.throws(TypeError, () => TestUsingWithoutDisposeMethod(), 'No dispose method');
})

// More tests are needed for the time method is sync and not async. Also all combinations in for of loop
// How to check if awaits actually happened?
