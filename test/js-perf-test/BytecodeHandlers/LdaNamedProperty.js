// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

function addBenchmark(name, test) {
  new BenchmarkSuite(name, [1000],
      [
        new Benchmark(name, false, false, 0, test)
      ]);
}

addBenchmark('Regular-Smi', regularSmi);
addBenchmark('Cons-Keyed-String', consString);
addBenchmark('Prototype-Chain', prototypeChain);

// TODO(all): might be a good idea to also do with receivers: double, heapobject wit hmap, heapobject, tagged, empty getter / accessor
// Also, element keyed loads, both with strings and numbers for normal and sliced strings (for named properties).
// Also, monomorphic vs poly vs mega

function regularSmi() {
    function constructSmi() {
        this.smi = 0;
    }
    let objectWithSmi = new constructSmi();
    for (var i = 0; i < 1000; ++i) {
        objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi;
        objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi;
        objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi;
        objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi;
        objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi;
        objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi;
        objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi;
        objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi;
        objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi;
        objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi; objectWithSmi.smi;
    }
}

function consString() {
    function constructSmi() {
        this.longNameForConsStringToTrigger = 0;
    }
    let longName = "longNameForConsStringTo";
    longName += "Trigger";
    let objectWithSmi = new constructSmi();
    for (var i = 0; i < 1000; ++i) {
        objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName];
        objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName];
        objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName];
        objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName];
        objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName];
        objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName];
        objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName];
        objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName];
        objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName];
        objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName]; objectWithSmi[longName];
    }
}

function prototypeChain() {
    function objectWithPrototypeChain() {
    }
    objectWithPrototypeChain.prototype.__proto__ = {__proto__:{__proto__:{__proto__:{__proto__:{__proto__:{__proto__:{__proto__:{f(){}}}}}}}}};
    let object = new objectWithPrototypeChain();
    for (var i = 0; i < 1000; ++i) {
        object.f; object.f; object.f; object.f; object.f; object.f; object.f; object.f; object.f; object.f;
        object.f; object.f; object.f; object.f; object.f; object.f; object.f; object.f; object.f; object.f;
        object.f; object.f; object.f; object.f; object.f; object.f; object.f; object.f; object.f; object.f;
        object.f; object.f; object.f; object.f; object.f; object.f; object.f; object.f; object.f; object.f;
        object.f; object.f; object.f; object.f; object.f; object.f; object.f; object.f; object.f; object.f;
        object.f; object.f; object.f; object.f; object.f; object.f; object.f; object.f; object.f; object.f;
        object.f; object.f; object.f; object.f; object.f; object.f; object.f; object.f; object.f; object.f;
        object.f; object.f; object.f; object.f; object.f; object.f; object.f; object.f; object.f; object.f;
        object.f; object.f; object.f; object.f; object.f; object.f; object.f; object.f; object.f; object.f;
        object.f; object.f; object.f; object.f; object.f; object.f; object.f; object.f; object.f; object.f;
    }
}
