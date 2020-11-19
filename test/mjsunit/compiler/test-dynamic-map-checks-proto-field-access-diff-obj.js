// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --allow-natives-syntax --turboprop --turboprop-dynamic-map-checks
// Flags: --opt --no-always-opt --deopt-every-n-times=0

function b(prop) {
    return prop;
}

function load(obj, should_bailout) {
    let x = b(obj.x);
    let did_bailout = (%GetOptimizationStatus(load) &
        V8OptimizationStatus.kTopmostFrameIsTurboFanned) == 0;
    assertEquals(should_bailout, did_bailout);
    return x;
}

const proto = {};
proto.x = 1;
const obj = Object.create(proto);

const midProto = Object.create(proto);
const obj1 = Object.create(midProto);

const anotherMidProto = Object.create(midProto);
const obj2 = Object.create(anotherMidProto);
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

// handle polymorphic access in builtin
assertEquals(load(obj1, false), 2);
assertEquals(load(obj, false), 2);

// bailout on polymorphic access
assertEquals(load(obj2, true), 2);
assertOptimized(load);

// handle polymorphic access in builtin
assertEquals(load(obj2, false), 2);
assertEquals(load(obj1, false), 2);
assertEquals(load(obj, false), 2);
