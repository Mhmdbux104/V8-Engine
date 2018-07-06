// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-intl-relative-time-format

let rtf = new Intl.RelativeTimeFormat();
// Test 1.4.5 Intl.RelativeTimeFormat.prototype.resolvedOptions ()
// The default style is 'long'
assertEquals('long', rtf.resolvedOptions().style);

// The default numeric is 'always'
assertEquals('always', rtf.resolvedOptions().numeric);

assertEquals(
    'short',
    (new Intl.RelativeTimeFormat('sr', {style: 'short'}))
        .resolvedOptions().style);

assertEquals(
    'narrow',
    (new Intl.RelativeTimeFormat('sr', {style: 'narrow'}))
        .resolvedOptions().style);

assertEquals(
    'long',
    (new Intl.RelativeTimeFormat('sr', {style: 'long'}))
        .resolvedOptions().style);

assertEquals(
    'auto',
    (new Intl.RelativeTimeFormat('sr', {numeric: 'auto'}))
        .resolvedOptions().numeric);

assertEquals(
    'always',
    (new Intl.RelativeTimeFormat('sr', {numeric: 'always'}))
        .resolvedOptions().numeric);

assertEquals(
    'ar',
    (new Intl.RelativeTimeFormat('ar')).resolvedOptions().locale);

