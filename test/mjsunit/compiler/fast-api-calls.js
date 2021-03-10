// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// This file excercises basic fast call functionality and is mostly
// there to allow fuzzing of this functionality.

// Flags: --turbo-fast-api-calls --allow-natives-syntax

const res = api.add_primitive(2,3);

function foo() {
  assertEquals(res, api.add_primitive(2,3));
}

%PrepareFunctionForOptimization(foo);
foo();
%OptimizeFunctionOnNextCall(foo);
foo();
