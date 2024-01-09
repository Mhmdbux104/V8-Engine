// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

'use strict';

load('../base.js');
load('./async-continuation-tests.js');

function PrintResult(name, result) {
  print(name + '-AsyncContinuation(Score): ' + result);
}

function PrintError(name, error) {
  PrintResult(name, error);
  success = false;
}

BenchmarkSuite.config.doWarmup = undefined;
BenchmarkSuite.config.doDeterministic = undefined;

BenchmarkSuite.RunSuites({
  NotifyResult: PrintResult,
  NotifyError: PrintError
});
