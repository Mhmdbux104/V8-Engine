// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --harmony-import-assertions --harmony-top-level-await

var result1;
var result2;

import('modules-skip-2.json', { assert: { type: "json" } }).then(
    () => assertUnreachable('Should have failed due invalid JSON'),
    error => result1 = error.message);

// Try running the failed module a second time.
import('modules-skip-2.json', { assert: { type: "json" } }).then(
    () => assertUnreachable('Should have failed due invalid JSON'),
    error => result2 = error.message);

%PerformMicrotaskCheckpoint();

const jsonSyntaxError = 'Unexpected end of JSON input';
assertEquals(jsonSyntaxError, result1);
assertEquals(jsonSyntaxError, result2);

