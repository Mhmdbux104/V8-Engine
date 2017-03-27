// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

try {
    let x = new class { constructor() { return 1; }};
    assertUnreachable();
} catch(e) {
    assertTrue(e instanceof TypeError);
    assertEquals('Constructors may only return object or undefined', e.message);
}

try {
    let x = new class { constructor() { return 2147483649; }};
    assertUnreachable();
} catch(e) {
    assertTrue(e instanceof TypeError);
    assertEquals('Constructors may only return object or undefined', e.message);
}

try {
    let x = new class { constructor() { return true; }};
    assertUnreachable();
} catch(e) {
    assertTrue(e instanceof TypeError);
    assertEquals('Constructors may only return object or undefined', e.message);
}

let x;
x = new class { constructor() { return {}; }};
assertEquals({}, x);

x = new class { constructor() { return undefined; }};
assertEquals({}, x);

x = new function() { return 1; };
assertEquals({}, x);

x = new function() { return 2147483649; };
assertEquals({}, x);

x = new function() { return true; };
assertEquals({}, x);

x = new function() { return {}; };
assertEquals({}, x);

x = new function() { return undefined; };
assertEquals({}, x);
