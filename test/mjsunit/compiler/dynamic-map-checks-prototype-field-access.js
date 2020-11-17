// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --turboprop --turboprop-dynamic-map-checks --opt
// Flags: --no-always-opt

function load(obj) {
    return obj.x;
}

%PrepareFunctionForOptimization(load);
proto = {};
proto.x = 1;
obj = Object.create(proto);

//get mono feedback
load(obj);
proto.x = 2;
load(obj);
%OptimizeFunctionOnNextCall(load);

load(obj);
assertOptimized(load);
