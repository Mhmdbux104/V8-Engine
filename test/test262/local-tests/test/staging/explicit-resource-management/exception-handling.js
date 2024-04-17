// Copyright (C) 2024 the V8 project authors. All rights reserved.
// This code is governed by the BSD license found in the LICENSE file.

/*---
description: Test exception handling.
features: [explicit-resource-management]
---*/

// User code throws -----------------------------
function TestUserCodeThrowsBeforeUsingStatements() {
  {
    throw new Test262Error('User code is throwing!');
    using x = {
      value: 1,
      [Symbol.dispose]() {
        return 42;
      }
    };
  }
};

assert.throws(
    Test262Error, () => TestUserCodeThrowsBeforeUsingStatements(),
    'User code is throwing!');

function TestUserCodeThrowsAfterUsingStatements() {
  {
    using x = {
      value: 1,
      [Symbol.dispose]() {
        return 42;
      }
    };
    throw new Test262Error('User code is throwing!');
  }
};
assert.throws(
    Test262Error, () => TestUserCodeThrowsAfterUsingStatements(),
    'User code is throwing!');

// Dispose method throws -----------------------------
function TestDisposeMethodThrows() {
  {
    using x = {
      value: 1,
      [Symbol.dispose]() {
        throw new Test262Error('Symbol.dispose is throwing!');
      }
    };
  }
};
assert.throws(
    Test262Error, () => TestDisposeMethodThrows(),
    'Symbol.dispose is throwing!');

// Dispose method is not a function -----------------------------
function TestDisposeMethodNotAFunction() {
  using x = 42;
};
assert.throws(
    TypeError, () => TestDisposeMethodNotAFunction(),
    'Symbol.Dispose is not a function');

// A suppressed error -----------------------------
function TestDisposeMethodAndUserCodeThrow() {
  {
    using x = {
      value: 1,
      [Symbol.dispose]() {
        throw new Test262Error('Symbol.dispose is throwing!');
      }
    };
    throw new Test262Error('User code is throwing!');
  }
};
assert.throws(
    SuppressedError, () => TestDisposeMethodAndUserCodeThrow(),
    'A SuppressedError created during the disposal');

function TestTwoDisposeMethodsThrow() {
  {
    using x = {
      value: 1,
      [Symbol.dispose]() {
        throw new Test262Error('Symbol.dispose is throwing!');
      }
    };
    using y = {
      value: 1,
      [Symbol.dispose]() {
        throw new Test262Error('Symbol.dispose is throwing!');
      }
    };
  }
};
assert.throws(
    SuppressedError, () => TestTwoDisposeMethodsThrow(),
    'A SuppressedError created during the disposal');
