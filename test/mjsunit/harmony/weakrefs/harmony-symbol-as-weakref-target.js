// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-symbol-as-weakmap-key

(function TestRegisterWithNonObjectOrSymbolTarget() {
  const fg = new FinalizationRegistry(() => {});
  assertThrows(() => fg.register(1, "holdings"), TypeError);
  assertThrows(() => fg.register(false, "holdings"), TypeError);
  assertThrows(() => fg.register("foo", "holdings"), TypeError);
  assertThrows(() => fg.register(null, "holdings"), TypeError);
  assertThrows(() => fg.register(undefined, "holdings"), TypeError);
})();

(function TestRegisterWithSymbolTarget() {
  const fg = new FinalizationRegistry(() => { });
  fg.register(Symbol("123"), "holdings");
  // Registered symbols cannot be the target.
  assertThrows(() => fg.register(Symbol.for("123"), "holdings"), TypeError);
})();

(function TestRegisterWithNonObjectOrSymbolUnregisterToken() {
  const fg = new FinalizationRegistry(() => {});
  assertThrows(() => fg.register({}, "holdings", 1), TypeError);
  assertThrows(() => fg.register({}, "holdings", false), TypeError);
  assertThrows(() => fg.register({}, "holdings", "foo"), TypeError);
  assertThrows(() => fg.register({}, "holdings", null), TypeError);
})();

(function TestRegisterWithSymbolUnregisterToken() {
  const fg = new FinalizationRegistry(() => { });
  fg.register({}, "holdings", Symbol("123"));
  // Registered symbols cannot be the unregister token.
  assertThrows(() => fg.register({}, "holdings", Symbol.for("123")), TypeError);
})();

(function TestRegisterSymbolAndHoldingsSameValue() {
  const fg = new FinalizationRegistry(() => {});
  const obj = Symbol("123");
  // SameValue(target, holdings) not ok.
  assertThrows(() => fg.register(obj, obj), TypeError);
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
  assertThrows(() => new WeakRef(), TypeError);
  assertThrows(() => new WeakRef(1), TypeError);
  assertThrows(() => new WeakRef(false), TypeError);
  assertThrows(() => new WeakRef("foo"), TypeError);
  assertThrows(() => new WeakRef(null), TypeError);
  assertThrows(() => new WeakRef(undefined), TypeError);
})();

(function TestWeakRefConstructorWithSymbol() {
  new WeakRef(Symbol("123"));
  // Registered symbols cannot be the WeakRef target.
  assertThrows(() => new WeakRef(Symbol.for("123")), TypeError);
})();
