// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --harmony-import-assertions

var result1;
var result2;
var result3;
var result4;
var result5;
var result6;
var result7;
var result8;
var result9;
var result10;
import('modules-skip-1.json', null).then(
    () => assertUnreachable("Should have failed due to non-object parameter"),
    error => result1 = error.message);
import('modules-skip-1.json', 7).then(
    () => assertUnreachable("Should have failed due to non-object parameter"),
    error => result2 = error.message);
import('modules-skip-1.json', "string").then(
        () => assertUnreachable("Should have failed due to non-object parameter"),
        error => result3 = error.message);
import('modules-skip-1.json', { assert: null}).then(
    () => assertUnreachable("Should have failed due to bad assert object"),
    error => result4 = error.message);
import('modules-skip-1.json', { assert: 7}).then(
    () => assertUnreachable("Should have failed due to bad assert object"),
    error => result5 = error.message);
import('modules-skip-1.json', { assert: "string"}).then(
    () => assertUnreachable("Should have failed due to bad assert object"),
    error => result6 = error.message);
import('modules-skip-1.json', { assert: { a: null }}).then(
    () => assertUnreachable("Should have failed due to bad assert object"),
    error => result7 = error.message);
import('modules-skip-1.json', { assert: { a: undefined }}).then(
    () => assertUnreachable("Should have failed due to bad assertion value"),
    error => result8 = error.message);
import('modules-skip-1.json', { assert: { a: 7 }}).then(
    () => assertUnreachable("Should have failed due to bad assertion value"),
    error => result9 = error.message);
    import('modules-skip-1.json', { assert: { a: { } }}).then(
        () => assertUnreachable("Should have failed due to bad assertion value"),
        error => result10 = error.message);

%PerformMicrotaskCheckpoint();

const notObjectError = "import() called on non-object";
const notStringError = "Import assertion value must be a string";

assertEquals(notObjectError, result1);
assertEquals(notObjectError, result2);
assertEquals(notObjectError, result3);
assertEquals(notObjectError, result4);
assertEquals(notObjectError, result5);
assertEquals(notObjectError, result6);
assertEquals(notStringError, result7);
assertEquals(notStringError, result8);
assertEquals(notStringError, result9);
assertEquals(notStringError, result10);
