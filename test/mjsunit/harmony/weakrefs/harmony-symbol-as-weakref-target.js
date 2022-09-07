// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-symbol-as-weakmap-key

(function TestRegisterWithNonObjectOrSymbolTarget() {
  const fg = new FinalizationRegistry(() => {});
  const message = "FinalizationRegistry.prototype.register: target must be an object or a non-registered symbol";
  assertThrows(() => fg.register(1, "holdings"), TypeError, message);
  assertThrows(() => fg.register(false, "holdings"), TypeError, message);
  assertThrows(() => fg.register("foo", "holdings"), TypeError, message);
  assertThrows(() => fg.register(null, "holdings"), TypeError, message);
  assertThrows(() => fg.register(undefined, "holdings"), TypeError, message);
})();

(function TestRegisterWithSymbolTarget() {
  const fg = new FinalizationRegistry(() => { });
  fg.register(Symbol("123"), "holdings");
  const message = "FinalizationRegistry.prototype.register: target must be an object or a non-registered symbol";
  // Registered symbols cannot be the target.
  assertThrows(() => fg.register(Symbol.for("123"), "holdings"), TypeError, message);
})();

(function TestRegisterWithNonObjectOrSymbolUnregisterToken() {
  const fg = new FinalizationRegistry(() => {});
  function getErrorMessage(value){
    return `unregisterToken ('${value}') must be an object or a non-registered symbol`;
  }
  assertThrows(() => fg.register({}, "holdings", 1), TypeError, getErrorMessage(1));
  assertThrows(() => fg.register({}, "holdings", false), TypeError, getErrorMessage(false));
  assertThrows(() => fg.register({}, "holdings", "foo"), TypeError, getErrorMessage("foo"));
  assertThrows(() => fg.register({}, "holdings", null), TypeError, getErrorMessage(null));
})();

(function TestRegisterWithSymbolUnregisterToken() {
  const fg = new FinalizationRegistry(() => { });
  fg.register({}, "holdings", Symbol("123"));
  const message = "unregisterToken ('Symbol(123)') must be an object or a non-registered symbol";
  // Registered symbols cannot be the unregister token.
  assertThrows(() => fg.register({}, "holdings", Symbol.for("123")), TypeError, message);
})();

(function TestRegisterSymbolAndHoldingsSameValue() {
  const fg = new FinalizationRegistry(() => {});
  const obj = Symbol("123");
  // SameValue(target, holdings) not ok.
  assertThrows(() => fg.register(obj, obj), TypeError,
               "FinalizationRegistry.prototype.register: target and holdings must not be same");
  const holdings = {a: 1};
  fg.register(obj, holdings);
})();

(function TestUnregisterWithNonObjectOrSymbolUnregisterToken() {
  const fg = new FinalizationRegistry(() => {});
  assertThrows(() => fg.unregister(1), TypeError);
  assertThrows(() => fg.unregister(1n), TypeError);
  assertThrows(() => fg.unregister('one'), TypeError);
  assertThrows(() => fg.unregister(true), TypeError);
  assertThrows(() => fg.unregister(false), TypeError);
  assertThrows(() => fg.unregister(undefined), TypeError);
  assertThrows(() => fg.unregister(null), TypeError);
})();

(function TestUnregisterWithSymbolUnregisterToken() {
  const fg = new FinalizationRegistry(() => {});
  fg.unregister(Symbol("123"));
  // Registered symbols cannot be the unregister token.
  assertThrows(() => fg.unregister(Symbol.for("123")), TypeError);
})();

(function TestWeakRefConstructorWithNonObjectOrSymbol() {
  const message = "WeakRef: target must be an object or a non-registered symbol";
  assertThrows(() => new WeakRef(), TypeError, message);
  assertThrows(() => new WeakRef(1), TypeError, message);
  assertThrows(() => new WeakRef(false), TypeError, message);
  assertThrows(() => new WeakRef("foo"), TypeError, message);
  assertThrows(() => new WeakRef(null), TypeError, message);
  assertThrows(() => new WeakRef(undefined), TypeError, message);
})();

(function TestWeakRefConstructorWithSymbol() {
  new WeakRef(Symbol("123"));
  const message = "WeakRef: target must be an object or a non-registered symbol";
  // Registered symbols cannot be the WeakRef target.
  assertThrows(() => new WeakRef(Symbol.for("123")), TypeError, message);
})();
