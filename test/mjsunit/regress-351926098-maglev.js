// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --allow-natives-syntax --jit-fuzzing --single-threaded

const { setContinuationPreservedEmbedderData } = d8.getExtrasBindingObject();
const { getContinuationPreservedEmbedderDataViaAPIForTesting } = d8;

function f(v) {
  setContinuationPreservedEmbedderData(v);
}

for (let i = 0; i < 5; i += 1) {
  f(i);
  f({});
  %OptimizeMaglevOnNextCall(f);
  getContinuationPreservedEmbedderDataViaAPIForTesting();
}
