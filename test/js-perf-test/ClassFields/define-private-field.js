// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
'use strict';

var DefaultConstructorBenchmark = new BenchmarkSuite('ClassFields',
    [100], [
      new Benchmark('DefinePrivateSimple', false, false, 0, DefinePrivateSimple)
    ]);


class SimpleClass {
  #x = 5;
  #y = 6;
  #z = 7;
  #q = 8;
  #r = 9;
  #a = 10;
};


function DefinePrivateSimple() {
  return new SimpleClass;
}
