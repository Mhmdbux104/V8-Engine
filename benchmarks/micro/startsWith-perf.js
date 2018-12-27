// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

const kIterations = 1e7;

const str = [
  'hello world',
  'foo bar',
  'I am 5 miles away of "the" nicest thing!',
  'hello '.repeat(1000)
];
const start = ['h', 'f', 'hello', 'I am 5 miles', 'hello.', 'he'];

let consStr = [];
for (let i = 0; i < str.length; i++) {
  for (let j = 0; j < str.length; j++) {
    const newStr = %ConstructConsString(str[i], str[j]);
    consStr.push(newStr);
  }
}

let consStart = [];
for (let i = 0; i < start.length; i++) {
  for (let j = 0; j < start.length; j++) {
    const newStart = %ConstructConsString(start[i], start[j]);
    consStart.push(newStart);
  }
}

let timerStart = performance.now();
for (let x = 0; x < kIterations; x++) {
  str[x % str.length].startsWith(start[x % start.length]);
}
let timerStop = performance.now();
print(`direct strings and direct search: ${Math.floor((timerStop - timerStart) * 10) / 10} ms`)

timerStart = performance.now();
for (let x = 0; x < kIterations; x++) {
  consStr[x % consStr.length].startsWith(start[x % start.length]);
}
timerStop = performance.now();
print(`cons strings and direct search: ${Math.floor((timerStop - timerStart)*10)/10} ms`)

timerStart = performance.now();
for (let x = 0; x < kIterations; x++) {
  str[x % str.length].startsWith(consStart[x % consStart.length]);
}
timerStop = performance.now();
print(`direct strings and cons search: ${Math.floor((timerStop - timerStart) * 10) / 10} ms`)

timerStart = performance.now();
for (let x = 0; x < kIterations; x++) {
  consStr[x % consStr.length].startsWith(consStart[x % consStart.length]);
}
timerStop = performance.now();
print(`cons strings and cons search: ${Math.floor((timerStop - timerStart)*10)/10} ms`)
