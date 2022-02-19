// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-intl-number-format-v3

const nf = new Intl.NumberFormat("en-US");
const string = "987654321987654321";
const string2 = "987654321987654322";
assertEquals("987,654,321,987,654,321", nf.format(string));
assertEquals("987,654,321,987,654,321–987,654,321,987,654,322",
    nf.formatRange(string, string2));
assertEquals("123–456", nf.formatRange("123", "456"));
// Test string constructed by one byte substrings
assertEquals("123–456", nf.formatRange("X123".substring(1), "Y456".substring(1)));
// Test string constructed by two bytes substrings
assertEquals("123–456", nf.formatRange("日123".substring(1), "日456".substring(1)));
