// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --expose-gc

const Probe =function() {
    const ProxyConstructor = Proxy;
    const getPrototypeOf = Object.getPrototypeOf;
    const setPrototypeOf = Object.setPrototypeOf;
    function probe(id, value) {
        let handler = {
        };
            originalPrototype = getPrototypeOf(value);
            newPrototype = new ProxyConstructor(originalPrototype, handler);
            setPrototypeOf(value, newPrototype);
    }
    function probeWithErrorHandling(id, value) {
            probe(id, value);
    }
    return {
        probe: probeWithErrorHandling,
    };
}();
gc();
for (let v2 = 0; v2 < 5; v2++) {
    Probe.probe("v53", Atomics);
    Atomics.h = Atomics.Mutex();
}
