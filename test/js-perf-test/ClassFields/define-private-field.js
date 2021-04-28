// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
'use strict';

function addBenchmark(name, test) {
  new BenchmarkSuite(`DefinePrivate-${name}`, [1000],
      [
        new Benchmark(name, false, false, 0, test)
      ]);
}

addBenchmark('Simple', Simple);


class SimpleClass {
  #x = 5;
  #y = 6;
  #z = 7;
  #q = 8;
  #r = 9;
  #a = 10;
};


function Simple() {
  return new SimpleClass;
}
