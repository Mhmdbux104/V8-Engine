// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --always-sparkplug

// This test mainly exists to make ClusterFuzz aware of
// d8.test.verifySourcePositions.

function foo() {
  return 42;
}

foo();

d8.test.verifySourcePositions(foo);
