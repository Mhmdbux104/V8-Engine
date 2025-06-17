// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

var result1, result2;
import('../harmony/modules-skip-10.mjs').then(
    () => assertUnreachable('Should have failed with a syntax error'),
    error => result1 = error);
import('../harmony/modules-skip-10.mjs').then(
    () => assertUnreachable('Should have failed with a syntax error'),
    error => result2 = error);

%PerformMicrotaskCheckpoint();

assertEquals(result1, result2);
assertInstanceof(result1, SyntaxError);
