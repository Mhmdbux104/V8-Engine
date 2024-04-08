// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

const Probe =function() {
    const ProxyConstructor = Proxy;
    const setPrototypeOf = Object.setPrototypeOf;
    function probe(id, value) {
        let handler = {
            get() {
            },
        };
            originalPrototype = value;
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
class C1 {
}
class C2 extends C1 {
}
const v3 = new C2();
const v4 = new C2();
const o10 = {
    "d": v4,
    3: 456250167n,
    127: v3,
    [456250167n]: "toString",
    get c() {
        Probe.probe("v101", this);
        try {
            let {...v7} = this;
        } catch(e8) {
            this.d ^= 9;
        }
    },
};
o10.c;
