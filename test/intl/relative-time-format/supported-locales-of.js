// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-intl-relative-time-format

// Test 1.3.2 Intl.RelativeTimeFormat.supportedLocalesOf ( locales [, options ])
var undef = Intl.RelativeTimeFormat.supportedLocalesOf();
assertEquals([], undef);

var empty = Intl.RelativeTimeFormat.supportedLocalesOf([]);
assertEquals([], empty);

var strLocale = Intl.RelativeTimeFormat.supportedLocalesOf('sr');
assertEquals('sr', strLocale[0]);

var multiLocale =
    Intl.RelativeTimeFormat.supportedLocalesOf(['sr', 'de', 'zh-CN']);
assertEquals('sr', multiLocale[0]);
assertEquals('de', multiLocale[1]);
assertEquals('zh-CN', multiLocale[2]);

var multiLocale2 =
    Intl.RelativeTimeFormat.supportedLocalesOf(['sr', 'de', 'xyzabc', 'zh-CN']);
assertEquals('sr', multiLocale2[0]);
assertEquals('de', multiLocale2[1]);
assertEquals('zh-CN', multiLocale2[2]);
