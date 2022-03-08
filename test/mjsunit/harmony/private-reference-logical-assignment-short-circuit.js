// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

'use strict';

function doNotCall() {
  throw new Error("The right-hand side should not be evaluated");
}

{
  class C {
    get #readOnlyFalse() {
      return false;
    }

    get #readOnlyTrue() {
      return true;
    }

    get #readOnlyOne() {
      return 1;
    }

    shortCircuitedAndFalse() {
      return this.#readOnlyFalse &&= doNotCall();
    }

    shortCircuitedOrTrue() {
      return this.#readOnlyTrue ||= doNotCall();
    }

    shortCircuitedNullishOne() {
      return this.#readOnlyOne ??= doNotCall();
    }
  }

  const o = new C();
  assertEquals(
    o.shortCircuitedAndFalse(),
    false,
    "The expression should evaluate to the short-circuited value");
  assertEquals(
    o.shortCircuitedOrTrue(),
    true,
    "The expression should evaluate to the short-circuited value");
  assertEquals(
    o.shortCircuitedNullishOne(),
    1,
    "The expression should evaluate to the short-circuited value");
}

{
  class C {
    #privateMethod() { }

    getPrivateMethod() {
      return this.#privateMethod;
    }

    shortCircuitedNullishPrivateMethod() {
      return this.#privateMethod ??= doNotCall();
    }

    shortCircuitedOrPrivateMethod() {
      return this.#privateMethod ||= doNotCall();
    }
  }

  const o = new C();
  assertEquals(
    o.shortCircuitedNullishPrivateMethod(),
    o.getPrivateMethod(),
    "The expression should evaluate to the short-circuited value");

  assertEquals(
    o.shortCircuitedNullishPrivateMethod(),
    o.getPrivateMethod(),
    "The expression should evaluate to the short-circuited value");
}
