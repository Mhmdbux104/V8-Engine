// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --d8-web-snapshot-api

function callString(f) {
    return '(' + f.toString() + ')()';
}

function use() {
    result = {};
    Realm.shared['exports'].forEach(x => result[x] = globalThis[x]);
    return result;
}

function takeAndUseWebSnapshot(initialize, exports) {
    // Make the exports list available across Realms.
    Realm.shared = { 'exports': exports };
    // Take a snapshot in Realm r1.
    const r1 = Realm.create();
    Realm.eval(r1, callString(initialize));
    const snapshot = Realm.takeWebSnapshot(r1, exports);
    // Use the snapshot in Realm r2.
    const r2 = Realm.create();
    const success = Realm.useWebSnapshot(r2, snapshot);
    assertTrue(success);
    return Realm.eval(r2, callString(use));
}

(function TestMinimal() {
    function initialize() {
        globalThis.foo = {
            'str': 'hello',
            'n': 42,
        };
    }
    const exports = takeAndUseWebSnapshot(initialize, ['foo']);
    assertEquals(exports.foo.str, 'hello');
    assertEquals(exports.foo.n, 42);
})();
