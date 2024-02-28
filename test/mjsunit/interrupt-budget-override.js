// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --turbofan --nosparkplug --invocation-count-for-turbofan=2 --invocation-count-for-feedback-allocation=10 --allow-natives-syntax --nomaglev --minimum-invocations-before-optimization=0

function f() {
  let s = 0;
  return s;
}

%EnsureFeedbackVectorForFunction(f);
f();
f();
f();
f();
%FinalizeOptimization();
assertOptimized(f);
