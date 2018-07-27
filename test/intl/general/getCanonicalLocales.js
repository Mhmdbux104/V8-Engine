// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

var locales = ['en-US', 'fr'];
var result = Intl.getCanonicalLocales(locales);
var len = result.length

// TODO(jshin): Remove the following when
// https://github.com/tc39/test262/issues/745 is resolved and
// test262 in v8 is updated.

assertEquals(Object.getPrototypeOf(result), Array.prototype);
assertEquals(result.constructor, Array);

// Ignore the first tag when checking for duplicate subtags.
Intl.getCanonicalLocales("foobar-foobar");

// Ignore duplicate subtags in different namespaces; eg, 'a' vs 'u'.
Intl.getCanonicalLocales("en-a-ca-Chinese-u-ca-Chinese");

// Check duplicate subtags (after the first tag) are detected.
assertThrows(() => Intl.getCanonicalLocales("en-foobar-foobar"), RangeError);
assertThrows(() => Intl.getCanonicalLocales("en-u-ca-gregory-ca-chinese"), RangeError);
