// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

const kIterations = 1e4;

const str = [
  'hello world',
  'foo bar',
  'I am 5 miles away of "the" nicest thing!',
  // 'hello '.repeat(1000)
];
const start = ['h', 'f', 'hello', 'I am 5 miles', 'hello.', 'he'];

function getConsStrings(strings) {
  let cons = [];
  for (let i = 0; i < strings.length; i++) {
    for (let j = 0; j < strings.length; j++) {
      cons.push(%ConstructConsString(strings[i], strings[j]));
    }
  }
  return cons;
}

function benchStrings(strings, starts, description) {
  let timerStart = performance.now();
  for (let x = 0; x < kIterations; x++) {
    for (let y = 0; y < kIterations; y++) {
      strings[x % strings.length].startsWith(starts[y % starts.length]);
    }
  }
  let timerStop = performance.now();
  print(`${description}: ${Math.floor((timerStop - timerStart) * 10) / 10} ms`);
}

benchStrings(str, start, 'direct strings and direct search');
benchStrings(getConsStrings(str), start, 'cons strings and direct search');
benchStrings(str, getConsStrings(start), 'direct strings and cons search');
benchStrings(getConsStrings(str), getConsStrings(start), 'cons strings and cons search');
