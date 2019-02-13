// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

new BenchmarkSuite('StringToLocaleUpperCaseTR', [100], [
  new Benchmark('StringToLocaleUpperCaseTR', false, false, 0,
  StringToLocaleUpperCaseTR)
]);
new BenchmarkSuite('StringToLocaleLowerCaseTR', [100], [
  new Benchmark('StringToLocaleLowerCaseTR', false, false, 0,
  StringToLocaleLowerCaseTR),
]);
new BenchmarkSuite('StringToLocaleUpperCase', [100], [
  new Benchmark('StringToLocaleUpperCase', false, false, 0,
  StringToLocaleUpperCase)
]);
new BenchmarkSuite('StringToLocaleLowerCase', [100], [
  new Benchmark('StringToLocaleLowerCase', false, false, 0,
  StringToLocaleLowerCase),
]);

var array = [
    "XYZ", "mno", "abc", "EFG", "ijk", "123", "tuv", "234", "efg", "I",
    "Îñţérñåţîöñåļîžåţîöñ",
    "Ļöçåļîžåţîöñ",
    "החןןם שםוןמ",
    "Γρεεκ ισ φθν",
    "一二三"];

function StringToLocaleUpperCase() {
  for (var j = 0; j < array.length; ++j) {
    array[j].toLocaleUpperCase();
  }
}
function StringToLocaleLowerCase() {
  for (var j = 0; j < array.length; ++j) {
    array[j].toLocaleLowerCase();
  }
}
function StringToLocaleUpperCaseTR() {
  for (var j = 0; j < array.length; ++j) {
    array[j].toLocaleUpperCase(["tr"]);
  }
}
function StringToLocaleLowerCaseTR() {
  for (var j = 0; j < array.length; ++j) {
    array[j].toLocaleLowerCase(["tr"]);
  }
}
