// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-intl-list-format

let listFormat = new Intl.ListFormat();
// The default style is 'long'
assertEquals('long', listFormat.resolvedOptions().style);

// The default type is 'conjunction'
assertEquals('conjunction', listFormat.resolvedOptions().type);

assertEquals(
    'short',
    (new Intl.ListFormat('sr', {style: 'short'}))
        .resolvedOptions().style);

assertEquals(
    'narrow',
    (new Intl.ListFormat('sr', {style: 'narrow'}))
        .resolvedOptions().style);

assertEquals(
    'long',
    (new Intl.ListFormat('sr', {style: 'long'}))
        .resolvedOptions().style);

assertEquals(
    'conjunction',
    (new Intl.ListFormat('sr', {type: 'conjunction'}))
        .resolvedOptions().type);

assertEquals(
    'disjunction',
    (new Intl.ListFormat('sr', {type: 'disjunction'}))
        .resolvedOptions().type);

assertEquals(
    'unit',
    (new Intl.ListFormat('sr', {type: 'unit'}))
        .resolvedOptions().type);

assertEquals(
    'ar',
    (new Intl.ListFormat('ar')).resolvedOptions().locale);
