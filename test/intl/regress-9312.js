// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Test the locales in src/third_party/icu/source/data/locales/ which
// has %%ALIAS output the same as what it alias to instead of root.
alias = [
    {from: 'sh', to: 'sr-Latn'},
    {from: 'in', to: 'id'},
    {from: 'mo', to: 'ro'},
    {from: 'iw', to: 'he'},
    {from: 'no', to: 'nb'},
    {from: 'tl', to: 'fil'},
    {from: 'iw-IL', to: 'he-IL'},
    {from: 'sr-CS', to: 'sr-Cyrl-RS'}
];

var date = new Date();
let number = 123456789.123456789;
for ({from, to} of alias) {
  let fromDTF = new Intl.DateTimeFormat(from, {month: 'long', weekday: 'long'});
  let toDTF = new Intl.DateTimeFormat(to, {month: 'long', weekday: 'long'});
  for (m = 0; m < 12; m++) {
    date.setMonth(m);
    assertEquals(fromDTF.format(date), toDTF.format(date),
        'Expect to see the same output from ' + from + ' and ' + to + '.');
  }
  let fromNF = new Intl.NumberFormat(from);
  let toNF = new Intl.NumberFormat(to);
  assertEquals(fromNF.format(number), toNF.format(number),
      'Expect to see the same output from ' + from + ' and ' + to + '.');
}
