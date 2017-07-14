// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-symbol-prototype-description

let namedSymbol = Symbol('a name');
assertEquals('a name', namedSymbol.description);

let unnamedSymbol = Symbol();
assertEquals(void 0, unnamedSymbol.description);

let boxedSymbol = Object(Symbol('another name'));
assertEquals('another name', boxedSymbol.description);

assertThrows(() => Symbol.prototype.description, TypeError);
assertThrows(() => Symbol.prototype.description.call({}), TypeError);
assertThrows(() => Symbol.prototype.description.call(''), TypeError);

let descriptor = Object.getOwnPropertyDescriptor(Symbol.prototype, 'description');
assertTrue(descriptor.configurable);
assertFalse(descriptor.enumerable);
assertEquals(void 0, descriptor.set);

let getter = descriptor.get;
assertEquals('get description', getter.name);
