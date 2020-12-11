// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --allow-natives-syntax --turboprop --turbo-dynamic-map-checks
// Flags: --opt --no-always-opt --deopt-every-n-times=0

function b(prop) {
    return prop;
}

function load(obj, should_bailout) {
    let x = b(obj.x);
    let did_bailout = %IsBeingInterpreted();
    assertEquals(should_bailout, did_bailout);
    return x;
}

const proto = {};
proto.x = 1;
const obj = Object.create(proto);

const midProto = Object.create(proto);
const obj1 = Object.create(midProto);

%PrepareFunctionForOptimization(load);

// get mono feedback
assertEquals(load(obj, true), 1);

// makes `x` mutable so it's not constant folded
proto.x = 2;
assertEquals(load(obj, true), 2);

%OptimizeFunctionOnNextCall(load);

// handle monomorphic access in optimized code
assertEquals(load(obj, false), 2);
assertOptimized(load);

// bailout on polymorphic access
assertEquals(load(obj1, true), 2);
assertOptimized(load);

// the above load would bailout to the interpreter and update the IC
// feedback to have a non-minimorphic handler which would cause a
// deopt on a subsequent call.
assertEquals(load(obj1, true), 2);
assertUnoptimized(load);
