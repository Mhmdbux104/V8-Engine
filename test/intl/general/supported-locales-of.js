// Copyright 2013 the V8 project authors. All rights reserved.
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions are
// met:
//
//     * Redistributions of source code must retain the above copyright
//       notice, this list of conditions and the following disclaimer.
//     * Redistributions in binary form must reproduce the above
//       copyright notice, this list of conditions and the following
//       disclaimer in the documentation and/or other materials provided
//       with the distribution.
//     * Neither the name of Google Inc. nor the names of its
//       contributors may be used to endorse or promote products derived
//       from this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
// "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
// LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
// A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
// OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
// SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
// LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
// DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
// THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
// (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
// OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

// Tests supportedLocalesOf method.

var undef = Intl.DateTimeFormat.supportedLocalesOf();
assertEquals(undefined, undef[0]);

var empty = Intl.DateTimeFormat.supportedLocalesOf([]);
assertEquals(undefined, empty[0]);

var strLocale = Intl.DateTimeFormat.supportedLocalesOf('sr');
assertEquals('sr', strLocale[0]);

var multiLocale =
    Intl.DateTimeFormat.supportedLocalesOf(['sr-Thai-RS', 'de', 'zh-CN']);
assertEquals('sr-Thai-RS', multiLocale[0]);
assertEquals('de', multiLocale[1]);
assertEquals('zh-CN', multiLocale[2]);

// TODO(bstell): remove this once the C++ version is used for all Intl types.
undef = Intl.Collator.supportedLocalesOf();
assertEquals(undefined, undef[0]);

// TODO(bstell): remove this once the C++ version is used for all Intl types.
empty = Intl.Collator.supportedLocalesOf([]);
assertEquals(undefined, empty[0]);

// TODO(bstell): remove this once the C++ version is used for all Intl types.
strLocale = Intl.Collator.supportedLocalesOf('sr');
assertEquals('sr', strLocale[0]);

// TODO(bstell): remove this once the C++ version is used for all Intl types.
multiLocale =
    Intl.Collator.supportedLocalesOf(['sr-Thai-RS', 'de', 'zh-CN']);
assertEquals('sr-Thai-RS', multiLocale[0]);
assertEquals('de', multiLocale[1]);
assertEquals('zh-CN', multiLocale[2]);

numLocale = Intl.Collator.supportedLocalesOf(1);
assertEquals(undefined, numLocale[0]);

// TODO(bstell): determine if this should throw.
// See https://www.ecma-international.org/ecma-402/1.0/#sec-9.2.6
assertThrows(function() {
  numLocale = Intl.Collator.supportedLocalesOf([1]);
});

extensionLocale = Intl.Collator.supportedLocalesOf('id-u-co-pinyin');
assertEquals('id-u-co-pinyin', extensionLocale[0]);

lookupLocale =
    Intl.Collator.supportedLocalesOf('de',
        { lookupMatcher: 'best fit' });
assertEquals('de', lookupLocale[0]);

// Need a better test for "lookup" once it differs from "best fit".
lookupLocale =
    Intl.Collator.supportedLocalesOf('zh-CN',
        { lookupMatcher: 'lookup' });
assertEquals('zh-CN', lookupLocale[0]);

// TODO(bstell): determine if this should throw.
// See https://www.ecma-international.org/ecma-402/1.0/#sec-9.2.6 item 1.c.ii
// assertThrows(function() {
//     Intl.Collator.supportedLocalesOf('id-u-co-pinyin',
//         { lookupMatcher: 'xyz' });
// };
