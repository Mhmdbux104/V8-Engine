// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/*---
description: Test class fields decorator functionality.
features: [decorators]
---*/

function TestThrowsTypeError(decorator) {
  assert.throws(TypeError, () => {
    class C {
      @decorator
      x() {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @decorator
      get x() {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @decorator
      set x(val) {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @decorator
      static x() {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @decorator
      static get x() {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @decorator
      static set x(val) {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @decorator
      #x() {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @decorator
      get #x() {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @decorator
      set #x(val) {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @decorator
      static #x() {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @decorator
      static get #x() {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @decorator
      static set #x(val) {
      };
    }
  });

  const decorator_obj = {decorator};
  assert.throws(TypeError, () => {
    class C {
      @decorator_obj
          .decorator x() {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @decorator_obj
          .decorator get x() {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @decorator_obj
          .decorator set x(val) {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @decorator_obj
          .decorator static x() {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @decorator_obj
          .decorator static get x() {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @decorator_obj
          .decorator static set x(val) {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @decorator_obj
          .decorator #x() {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @decorator_obj
          .decorator get #x() {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @decorator_obj
          .decorator set #x(val) {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @decorator_obj
          .decorator static #x() {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @decorator_obj
          .decorator static get #x() {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @decorator_obj
          .decorator static set #x(val) {
      };
    }
  });

  const decorator_fun = () => decorator;
  assert.throws(TypeError, () => {
    class C {
      @decorator_fun()
      x() {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @decorator_fun()
      get x() {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @decorator_fun()
      set x(val) {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @decorator_fun()
      static x() {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @decorator_fun()
      static get x() {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @decorator_fun()
      static set x(val) {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @decorator_fun()
      #x() {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @decorator_fun()
      get #x() {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @decorator_fun()
      set #x(val) {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @decorator_fun()
      static #x() {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @decorator_fun()
      static get #x() {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @decorator_fun()
      static set #x(val) {
      };
    }
  });

  assert.throws(TypeError, () => {
    class C {
      @(decorator) x() {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @(decorator) get x() {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @(decorator) set x(val) {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @(decorator) static x() {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @(decorator) static get x() {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @(decorator) static set x(val) {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @(decorator) #x() {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @(decorator) get #x() {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @(decorator) set #x(val) {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @(decorator) static #x() {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @(decorator) static get #x() {
      };
    }
  });
  assert.throws(TypeError, () => {
    class C {
      @(decorator) static set #x(val) {
      };
    }
  });
}

(function TestDecoratorReturnNonCallableThrow() {
  const decorator = () => 'invalid';
  TestThrowsTypeError(decorator);
})();

(function TestDecoratorAddInitializerNonCallableThrow() {
  const decorator = (value, context) => {
    context.addInititalizer('invalid');
  };
  TestThrowsTypeError(decorator);
})();
