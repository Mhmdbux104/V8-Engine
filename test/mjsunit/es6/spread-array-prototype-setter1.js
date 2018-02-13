// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax


(function TestPrototypeSetter1() {
  Object.defineProperty(Array.prototype, 3, {set() {throw 666}})
  Object.defineProperty(Array.prototype, 4, {set() {throw 666}})

  function f() {
    return ['a', ...['b', 'c', 'd'], 'e']
  }

  assertArrayEquals(['a', 'b', 'c', 'd', 'e'], f());
  %OptimizeFunctionOnNextCall(f);
  assertArrayEquals(['a', 'b', 'c', 'd', 'e'], f());

  delete Array.prototype[3];
  delete Array.prototype[4];
})();

// XXX
// This passes even when TF treats my IC like KeyedStoreIC because TF doesn't
// optimize when it sees that a prototype has slow elements. Instead it just
// calls into the KeyedStoreIC stub which already does the right thing.

// Comparing results of my benchmark.
// ForOfPush TF code does not contain call to CopyFastSmiOrObjectElements, the
// others do (two each). Doesn't seem to get called though.
// Couldn't see anything interesting via both --prof and linux perf. Maybe just
// due to slightly larger code? Or GC characteristics.
